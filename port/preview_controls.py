#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make a visual fixture with the kit's real knob and key glyphs; no instrument actions."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import tater_scene

fields = {'Card': '[KNOB1] / [KNOB2] / [KNOB3] / [BLACK 9] and [5]',
          'Do': 'turn KNOB 1 right; turn KNOB 2 left',
          'OCT-': 'Just play', 'OCT+': 'Next'}
scene = tater_scene.compile_step_scene(fields)
path = Path('build/lesson-test/controls.scene')
path.parent.mkdir(parents=True, exist_ok=True)
path.write_bytes(scene)
print(f'{path}: visual fixture; interactive knob checks run in test_lesson.c')
