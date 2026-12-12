#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Native demonstration/echo and audio-clock fixture; no physical device."""
from pathlib import Path
import subprocess
import struct
import sys
import tempfile
from compile_course import compile_course
from tater_course_stream import Step, FIELD as F, write_transfer
from tater_scene import compile_scene

root = Path(__file__).resolve().parents[2]
def rejected(step):
    wire=write_transfer([(1,'Rejected capability',[step])],b'','coral8.0.1')
    data=wire[32:32+struct.unpack_from('<I',wire,24)[0]]
    result=subprocess.run([str(Path(sys.argv[1]).resolve())],
        input=struct.pack('<I',len(data))+data,capture_output=True,check=True,timeout=10)
    assert result.stdout==b'\0'
for kind,value in [(4,0),(5,0),(6,0),(7,0),(8,1)]:
    rejected(Step(7,0,((F['WAIT'],bytes((kind,value,0))),)))
rejected(Step(1,0,((F['TEXT'],compile_scene('card','Unsupported choice setup.')),
    (F['RIGHT'],b'Go\0\x04\x04\x02\x01\x01'))))
with tempfile.TemporaryDirectory(prefix='cf4-performance-') as temp:
    lesson = Path(temp) / '01-performance.md'
    lesson.write_text('''# Lesson 1: Listen and repeat
- **Phrase THREE:** C4 E4 G4
## Steps
1. **Strip corner:** Listen, then play [5] [7] [9].
   - **Play:** fast THREE
   - **Echo:** THREE
2. **Wait:** 2 beats
3. **Wait:** 1 bar
4. **Setup:** tempo 180, beats 7, beat start
5. **Wait:** 1 bar
6. **Wait:** 0.5 bar
7. **Wait:** 0.75 beats
8. **Setup:** beat stop
9. **Card:** Finished.
   - **OCT+:** Finish
''')
    course = root / 'build/parity/performance.tc4'
    course.write_bytes(compile_course([lesson], Path(sys.argv[1]).resolve()))
    subprocess.run([str(Path(sys.argv[2]).resolve()), str(course)], check=True, timeout=15)
