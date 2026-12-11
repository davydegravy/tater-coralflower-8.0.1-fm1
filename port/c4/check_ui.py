#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compile the two-lesson screen fixture and run actual native UI input checks."""
from pathlib import Path
import subprocess
import sys
import tempfile
from compile_course import compile_course
root=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix='cf4-ui-') as temp:
    second=Path(temp)/'02-ui.md'
    second.write_text('''# Lesson 2: Corner reminder
## Steps
1. **Strip corner:** Play [5].
   - **Do:** tap C4
   - **Hint:** Try [5], the fifth white key.
2. **Big:** A bigger card.
   - **OCT+:** Next
3. **Strip:** Turn [KNOB2] to D.
   - **Do:** turn KNOB 2
   - **Until:** key D
4. **Reply:** Well done.
''')
    course=root/'build/parity/ui.tc4'
    course.write_bytes(compile_course([root/'lessons/01-major-chord.md',second],Path(sys.argv[1]).resolve()))
    subprocess.run([str(Path(sys.argv[2]).resolve()),str(course)],check=True,timeout=15)
