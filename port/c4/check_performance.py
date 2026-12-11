#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Native demonstration/echo and audio-clock fixture; no physical device."""
from pathlib import Path
import subprocess
import sys
import tempfile
from compile_course import compile_course

root = Path(__file__).resolve().parents[2]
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
6. **Setup:** beat stop
7. **Card:** Finished.
   - **OCT+:** Finish
''')
    course = root / 'build/parity/performance.tc4'
    course.write_bytes(compile_course([lesson], Path(sys.argv[1]).resolve()))
    subprocess.run([str(Path(sys.argv[2]).resolve()), str(course)], check=True, timeout=15)
