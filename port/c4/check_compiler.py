#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline author-to-C4 checks, including rejection before writing any output."""
from pathlib import Path
import json
import struct
import subprocess
import sys
import tempfile
import warnings
from compile_course import compile_course, compile_step, Lesson, F, moves, wait

validator=Path(sys.argv[1]).resolve()
root=Path(__file__).resolve().parents[2]
checks=0

def check(value):
    global checks
    assert value
    checks+=1

def rejected(fn):
    global checks
    try: fn()
    except (ValueError, KeyError): checks+=1
    else: raise AssertionError('invalid authoring accepted')

example=compile_course([root/'lessons/01-major-chord.md'],validator)
check(example[:4]==b'T2C4' and example[6]==1)
lesson=Lesson(root/'lessons/01-major-chord.md')
dial=dict(compile_step(lesson,lesson.steps[3]).fields)
check(dial[F['DO']]==bytes((6,3,0)) and dial[F['PAGE']]==b'\0')

with tempfile.TemporaryDirectory(prefix='cf4-author-') as temp:
    base=Path(temp)
    second=base/'02-fixture.md'
    second.write_text('''# Lesson 2: Capability fixture
- **Phrase TRIAD:** C4 E4 G4

## Steps
1. **Big:** Try a phrase.
   - **Do:** hold SEQ, turn KNOB 1 right 2, let go
   - **Hint:** Hold [SEQ].
   - **Hint:** Turn [KNOB1].
2. **Play:** slow TRIAD
3. **Echo:** TRIAD
   - **Keys:** silent
4. **Wait:** 2 beats
5. **Strip corner:** Keep playing.
   - **Wait:** 0.5 seconds
6. **Card:** Was it major?
   - **OCT-:** Again → wrong; go to 2
   - **OCT+:** Yes → right
   - **Right:** Yes, a major chord.
   - **Wrong:** Listen again.
7. **Reply:** Well done.
''')
    credits=base/'credits.json'
    credits.write_text(json.dumps({'credits':[{'name':'Example contributor','about':'Fixture only.','lessons':[2]}]}))
    with warnings.catch_warnings(record=True) as seen:
        warnings.simplefilter('always')
        result=compile_course([lesson.path,second],validator,credits)
    check(result[6]==2 and b'Example contributor' in result)
    check(len(seen)==1 and 'Click-count' in str(seen[0].message))
    check(compile_course([lesson.path],validator)==example)
    bad=base/'01-bad.md'
    for fields in [
        '**Setup:** fresh song',
        '**Setup:** tempo 301',
        '**Setup:** beats 0',
        '**Setup:** beat toggle',
        '**Card:** Bad\n   - **Page:** SEQ',
        '**Card:** Bad\n   - **Until:** unknown',
        '**Card:** Bad\n   - **OCT+:** Jump → go to 2',
        '**Card:** Bad\n   - **Do:** turn KNOB 2',
        '**Card:** Bad\n   - **Do:** turn KNOB 1 right\n   - **Until:** key D',
        '**Card:** Bad\n   - **Page:** HOME\n   - **Page:** HOME',
        '**Wait:** until',
        '**Echo:** C6',
    ]:
        bad.write_text('# Lesson 1: Rejection fixture\n## Steps\n1. '+fields+'\n')
        with warnings.catch_warnings():
            warnings.simplefilter('ignore')
            rejected(lambda: compile_course([bad],validator))
    bad.write_text('# Lesson 1: Cycle\n- **Phrase LOOP:** LOOP\n## Steps\n1. **Echo:** LOOP\n')
    rejected(lambda: compile_course([bad],validator))
    rejected(lambda: compile_course([second],validator))
    rejected(lambda: moves('turn KNOB 2 right 0',{}))
    check(wait('0.5 beats')==bytes((7,4,0)))
    check(wait('1.125 bars')==bytes((6,9,0)))
    check(wait('2.0 beats')==bytes((2,2,0)))
    check(wait('until bar 65535')==bytes((5,255,255)))
    rejected(lambda: wait('0.1 beats'))
    rejected(lambda: wait('8192.5 bars'))
    rejected(lambda: wait('0 seconds'))
    # A rejected invocation must leave an existing output intact.
    output=base/'unchanged.tc4'; output.write_bytes(b'untouched')
    run=subprocess.run([sys.executable,str(root/'port/c4/compile_course.py'),'--validator',str(validator),
                        str(output),str(bad)],capture_output=True,timeout=10)
    check(run.returncode!=0 and output.read_bytes()==b'untouched')
    # Raw binding validation must reject a forged HOME key target outside its domain.
    invalid=bytearray(example)
    pattern=bytes((F['UNTIL'],7,0,6,3,0,3,2,2,0))
    at=invalid.index(pattern); invalid[at+8]=12
    run=subprocess.run([str(validator)],input=struct.pack('<I',len(invalid))+invalid,capture_output=True,check=True,timeout=10)
    check(run.stdout==b'\0')
print(f'PASS C4 compiler: {checks} checks; original lesson, two lessons/credits, branches, warnings and rejection safety')
