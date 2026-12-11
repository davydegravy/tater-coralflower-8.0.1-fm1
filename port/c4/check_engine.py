#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compile a compact capability course and exercise the allocation-free C runner."""
from pathlib import Path
import subprocess
import sys
import tempfile
from compile_course import compile_course

root=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix='cf4-engine-') as temp:
    base=Path(temp)
    second=base/'02-runtime.md'
    second.write_text('''# Lesson 2: Runner fixture
- **Phrase TRIAD:** C4 E4 G4
## Steps
1. **Card:** Choose an answer.
   - **OCT-:** Again → wrong; go to 1
   - **OCT+:** Yes → right
   - **Right:** Correct.
   - **Wrong:** Try again.
2. **Strip corner:** Hold and turn.
   - **Do:** hold SEQ, turn KNOB 1 right 2, let go
   - **Hint:** Hold [SEQ].
3. **Card:** Listen and repeat.
   - **Play:** fast TRIAD
   - **Echo:** TRIAD
4. **Wait:** 2 beats
5. **Reply:** Well done.
6. **Card:** A silent key.
   - **Do:** tap C4
   - **Keys:** silent
7. **Card:** A long key.
   - **Do:** long C4
8. **Wait:** until song ends
9. **Card:** Done.
   - **OCT+:** Finish
''')
    course=base/'course.tc4'
    import warnings
    with warnings.catch_warnings():
        warnings.simplefilter('ignore')
        course.write_bytes(compile_course([root/'lessons/01-major-chord.md',second],Path(sys.argv[1]).resolve()))
    subprocess.run([str(Path(sys.argv[2]).resolve()),str(course)],check=True,timeout=10)
