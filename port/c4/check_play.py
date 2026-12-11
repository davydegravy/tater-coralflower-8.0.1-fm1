#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import subprocess
import sys
import tempfile
from compile_course import compile_course
with tempfile.TemporaryDirectory(prefix='cf4-play-') as tmp:
    lesson=Path(__file__).resolve().parent/'examples/01-playback.md'
    course=Path('build/parity/play.tc4')
    course.write_bytes(compile_course([lesson],Path(sys.argv[1]).resolve()))
    subprocess.run([str(Path(sys.argv[2]).resolve()),str(course)],check=True,timeout=15)
