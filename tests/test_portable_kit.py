# SPDX-License-Identifier: GPL-3.0-only
"""Check the shared lesson tools without a fitted firmware or a connected FM-1."""
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from tater_author import Lesson
from tater_course2 import HEADER
from tater_course_scenes import course_scenes
from tater_course_stream import FIELD, Step, read_transfer, write_transfer
from tater_credit_cards import credit_steps
from tater_credits import read_credits
from tater_pack import FONT, validate_fonts
from tater_scene import compile_scene, validate_scene


def card(text):
    return Step(1, 0, ((FIELD["TEXT"], compile_scene("card", text)),))


class PortableKitTests(unittest.TestCase):
    def test_markdown_to_course(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "lesson.md"
            source.write_text(
                "# Lesson 1: One note\n\n## Steps\n\n"
                "1. **Card:** Play a note.\n"
                "   - **Hint:** Try the first key.\n"
                "   - **Hint:** Look for [1].\n", encoding="utf-8")
            lesson = Lesson(source)

        authored, = lesson.steps
        scenes = course_scenes(authored.kind, authored.text, authored.subs)
        step = Step(1, 0, tuple((FIELD[tag], scene)
                               for tag, values in scenes.items() for scene in values))
        self.assertEqual(len(step.all("HINT")), 2)
        self.assertIn(b"Try the first key.", step.all("HINT")[0])
        visited = []
        def check(record, count, supports):
            self.assertEqual((record.kind, count), (1, 1))
            for _, scene in record.fields:
                validate_scene(scene)
            visited.append(record)

        resource = b"\x00\x88\xff"
        image = write_transfer([(lesson.number, lesson.title, [step])], resource, "demo")
        lessons, restored = read_transfer(image, check)
        self.assertEqual((lessons, restored, visited), ([[step]], resource, [step]))
        font_offset, = struct.unpack_from("<H", image, HEADER.size + 4)
        size, = struct.unpack_from("<H", image, HEADER.size + 8)
        start = HEADER.size + font_offset
        font = image[start:start+size]
        self.assertEqual(font, FONT.read_bytes())
        validate_fonts(font)
        with self.assertRaises(ValueError):
            read_transfer(image[:-1], check)

    def test_author_credits(self):
        with tempfile.TemporaryDirectory() as tmp:
            sidecar = Path(tmp) / "demo.credits.json"
            sidecar.write_text(json.dumps({"credits": [{
                "name": "Demo artist", "lessons": [1],
                "videos": [{"title": "Play along", "url": "https://www.youtube.com/watch?v=EXAMPLE_001"}],
            }, {"name": "Course editor"}]}), encoding="utf-8")
            credits = read_credits(sidecar, 2)

        first = list(credit_steps(credits, 1, 2))
        last = list(credit_steps(credits, 2, 2))
        self.assertEqual([s.all("RIGHT") for s in first], [[b"Next\0"], [b"Done\0"]])
        self.assertIn(b"Demo artist", first[0].all("TEXT")[0])
        self.assertIn(b"youtu.be/EXAMPLE_001", first[1].all("TEXT")[0])
        self.assertEqual(len(last), 1)
        self.assertIn(b"Course editor", last[0].all("TEXT")[0])
        self.assertEqual(list(credit_steps([], 1, 1)), [])
        for step in first + last:
            validate_scene(step.all("TEXT")[0])

    @unittest.skipUnless(shutil.which("cc"), "a C compiler is needed for the device reader test")
    def test_c_reader_accepts_python_pack(self):
        image = write_transfer([(1, "One note", [card("Play a note.")])], b"", "demo")
        _, _, _, _, _, content_size, _ = HEADER.unpack_from(image)
        content = image[HEADER.size:HEADER.size + content_size]
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "read_course"
            subprocess.run(["cc", "-std=c11", "-I", str(ROOT / "player"),
                            str(Path(__file__).with_name("read_course.c")), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], input=content, check=True)
            # Truncating a byte from the only font invalidates the directory.
            invalid = subprocess.run([str(exe)], input=content[:-1])
            self.assertEqual(invalid.returncode, 1)


if __name__ == "__main__":
    unittest.main()
