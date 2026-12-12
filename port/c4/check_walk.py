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
walk(root/"port/c4/examples/01-bass.md",build)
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
    lesson.write_text("""# Lesson 1: Layer preview
## Steps
1. **Card:** Open [EDIT].
   - **Do:** press EDIT
   - **Until:** page edit
2. **Card:** Choose the layer.
   - **Do:** tap F#5
   - **Until:** page edit layer
3. **Strip:** Turn [PRESETS] to layer sound 004.
   - **Do:** turn PRESETS
   - **Until:** layer sound 004
4. **Card:** Return to [HOME].
   - **Do:** press HOME
   - **Until:** page home
5. **Card:** Done.
   - **OCT+:** Finish
""")
    walk(lesson,build)
    bass=(root/'port/c4/examples/01-bass.md').read_text()
    for target,knob,step in [('major without bass','turn KNOB 1 right',3),
                             ('major with octave bass','turn KNOB 4 left',9)]:
        # Right root, wrong bass state. The real key tap must not suffice.
        line='   - **Until:** '+target
        lesson.write_text(bass.replace(line,line+'\n   - **Robot:** '+knob+', tap C4'))
        try: walk(lesson,build)
        except ValueError as error: assert f'step {step} still waiting' in str(error),error
        else: raise AssertionError('wrong bass passed '+target)
print('PASS C4 simulator walk: original, guided, sound, layer preview and bass lessons, wrong bass rejected at 3 and 9, wrong root and correction, identical pack, rejected REC')
