#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Automated gestures must be unable to bypass the musical observation."""
from pathlib import Path
from tempfile import TemporaryDirectory
from walk import walk, compile_course

root=Path(__file__).resolve().parents[2]
build=root/'build/parity'
original=root/'lessons/01-major-chord.md'
walk(original,build)
walk(root/"port/c4/examples/01-follow.md",build)
walk(root/"port/c4/examples/01-sounds.md",build)
with TemporaryDirectory(prefix='cf4-robot-') as tmp:
    lesson=Path(tmp)/original.name
    text=original.read_text()
    def script(action):
        lesson.write_text(text.replace('   - **Until:** major played',
            '   - **Until:** major played\n   - **Robot:** '+action))
        assert compile_course([lesson],build/'test_schema_ui')==compile_course([original],build/'test_schema_ui')
    script('tap D4')
    try: walk(lesson,build)
    except ValueError as error: assert 'step 3 still waiting' in str(error),error
    else: raise AssertionError('wrong root passed')
    script('tap D4, wait 0.3, tap C4')
    walk(lesson,build)
    lesson.write_text(text.replace('   - **Until:** major played',
        '   - **Until:** major played\n   - **Robot:** press REC'))
    try: compile_course([lesson],build/'test_schema_ui')
    except ValueError as error: assert 'Robot' in str(error)
    else: raise AssertionError('unsupported action accepted')
print('PASS C4 simulator walk: original, guided and sound lessons, wrong root stops at step 3, correction, identical pack, rejected REC')
