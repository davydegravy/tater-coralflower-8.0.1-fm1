#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CoralFlower envelope and two musical checks around the universal TATER card packer."""
import argparse
from pathlib import Path
import re
import struct
import sys
import tempfile
import zlib
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import tater_pack
import tater_scene

IDENT = b'CF8.0.1-TATER'
MAX_SIZE = 0xD000
CHECKS = {'major selected': 1, 'major played': 2, 'key D': 3}

def validate(blob):
    if len(blob) < 64 or blob[:8] != b'TCF1\x04\x40\0\0' or blob[8:24] != IDENT.ljust(16, b'\0'):
        raise ValueError('not a CoralFlower 8.0.1 TATER pack')
    size, crc, course_len, count = struct.unpack_from('<4I', blob, 24)
    scene_len = struct.unpack_from('<I', blob, 40)[0]
    if size != len(blob) or size > MAX_SIZE or any(blob[44:64]) or course_len < 10 or not 1 <= count <= 127 or 64 + course_len + count + scene_len != size:
        raise ValueError('invalid pack bounds')
    if zlib.crc32(blob[64:]) != crc:
        raise ValueError('pack checksum mismatch')
    course = blob[64:64 + course_len]
    tater_pack.validate_content(course)
    if course[6] != 1:
        raise ValueError('this first fit supports one lesson per pack')
    start = struct.unpack_from('<H', course, 8)[0]
    if course[start + 1] != count:
        raise ValueError('musical check count differs from steps')
    at = course.index(0, start + 2) + 1
    actions = []
    for check in blob[64 + course_len:64 + course_len + count]:
        r = course[at:at + 1 + course[at]]
        actions.append(r[3])
        if r[2] != 1 or check > 3 or not ((r[3:6] == bytes([1, 1, 1]) and r[1] == 1 and not check) or
                (r[3] == 3 and not r[1] and check < 3) or
                (r[3] == 6 and 43 <= r[4] <= 46 and not r[1] and check in (0, 3))):
            raise ValueError('only OCT+ choices, sounding key taps and HOME KNOB 1-4 turns are supported')
        if check == 1 and r[4] != 34:
            raise ValueError('major selected requires BLACK 9 (C#5)')
        if check == 2 and (53 + r[4] - 14) % 12 not in (0, 2, 4, 5, 7, 9, 11):
            raise ValueError('major played requires a white root key')
        if check == 3 and (r[3] != 6 or r[4] != 44): raise ValueError('key D requires a KNOB 2 turn')
        at += len(r)
    at = 64 + course_len + count
    for step in range(count):
        if at + 2 > size: raise ValueError('missing scene length')
        n = struct.unpack_from('<H', blob, at)[0]; at += 2
        if not n or at + n > size: raise ValueError('invalid scene')
        tater_scene.validate_scene(blob[at:at+n], version=3)
        if blob[at]:
            height = blob[at+1] if blob[at] == 240 else 240 - blob[at]
            if height > 81 or actions[step] not in (3, 6): raise ValueError('strips require a key tap or knob turn and at most three lines')
        at += n
    if at != size: raise ValueError('trailing scene data')
    padded = blob.ljust(MAX_SIZE, b'\xff')
    for off in range(3840, MAX_SIZE, 4096):
        if padded[off + 6:off + 8] == b'AT' and padded[off:off + 2] != b'\0\0':
            raise ValueError('pack resembles an updater record; change a card to shift its layout')
    return blob

def pack(path):
    lines, checks = [], []
    for line in path.read_text().splitlines():
        if re.match(r'\d+\. \*\*(Card|Strip|Strip top):', line):
            checks.append(0)
            # The shared gesture record keeps its text; the separate scene selects the display kind.
            line = re.sub(r'\*\*Strip(?: top)?:', '**Card:', line)
        m = re.fullmatch(r'\s*- \*\*Until:\*\* (.+)', line)
        if m:
            if not checks or checks[-1] or m[1] not in CHECKS: raise ValueError('unsupported or duplicate Until')
            checks[-1] = CHECKS[m[1]]
        else: lines.append(line)
    with tempfile.TemporaryDirectory() as temp:
        source = Path(temp) / path.name
        source.write_text('\n'.join(lines) + '\n')
        original = tater_pack.pack([source], 'CORAL8.0.1')
    course_len = struct.unpack_from('<I', original, 24)[0]
    scenes = bytearray()
    for fields in tater_scene.read_authored_lesson(path)[3]:
        # The universal compiler supplies the original control borders, icons and footer geometry.
        fields = dict(fields)
        if 'Card' in fields:
            fields['OCT-'] = 'Just play'
        elif any(k in fields for k in ('Strip', 'Strip top')):
            if 'OCT-' in fields or 'OCT+' in fields: raise ValueError('strips cannot show OCT choices')
        else:
            raise ValueError('this fit supports Card, Strip and Strip top')
        scene = tater_scene.compile_step_scene(fields)
        scenes.extend(struct.pack('<H', len(scene)) + scene)
    payload = original[32:32 + course_len] + bytes(checks) + scenes
    header = struct.pack('<4sBBBB16s5I20x', b'TCF1', 4, 64, 0, 0, IDENT, 64 + len(payload), zlib.crc32(payload), course_len, len(checks), len(scenes))
    return validate(header + payload)

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('lesson', type=Path)
    p.add_argument('output', type=Path)
    a = p.parse_args()
    blob = pack(a.lesson)
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_bytes(blob)
    print(f'{a.output}: {len(blob)} bytes; card widths, font, checks, CRC and updater-record exclusion passed')
