#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import subprocess
import sys
import tempfile
from compile_course import compile_course, SCALES, CLICKS
from pack_course import envelope
root=Path(__file__).resolve().parents[2]
validator=Path(sys.argv[1]).resolve()
course=root/'build/parity/dials.tc4'
course.write_bytes(compile_course([root/'port/c4/examples/01-tempo.md'],validator))
with tempfile.TemporaryDirectory(prefix='cf4-dials-') as tmp:
    bad=Path(tmp)/'01-bad.md'
    for target in ('tempo 29','tempo 301','metronome level 101','beats 8','quantize other','metronome level 51','click noise','glide 10 ms','scale other','tempo 120 and tempo 130','algorithm unknown','bass sound 000','chord sound 161','destination unknown'):
        bad.write_text('# Lesson 1: Bad\n## Steps\n1. **Card:** Target\n   - **Until:** '+target+'\n')
        try: compile_course([bad],validator)
        except ValueError: pass
        else: raise AssertionError(target)
guide=root/'build/parity/follow.tcf4'
guide.write_bytes(envelope(compile_course([root/'port/c4/examples/01-follow.md'],validator)))
sounds=root/'build/parity/sounds.tcf4'
sounds.write_bytes(envelope(compile_course([root/'port/c4/examples/01-sounds.md'],validator)))
subprocess.run([str(Path(sys.argv[2]).resolve()),str(course),str(guide),*SCALES,*CLICKS,str(sounds)],check=True,timeout=30)
