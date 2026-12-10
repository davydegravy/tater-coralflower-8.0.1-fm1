#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the C4 fit boundary using real kit scenes, fonts and course directories.

Offline architecture fixture only. It does not make these features playable yet.
Pass the compiled test_schema executable as the sole argument.
"""
from pathlib import Path
import struct
import subprocess
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from tater_course_stream import FIELD as F, Step, write_transfer
from tater_scene import compile_scene
from tater_credit_cards import credit_steps

def course(steps, second=None):
    lessons=[(1,'Capability fixture',steps)]
    if second is not None: lessons.append((2,'Second lesson',second))
    wire=write_transfer(lessons,b'','coral8.0.1')
    size=struct.unpack_from('<I',wire,24)[0]
    return wire[32:32+size]

def card(*extra):
    return Step(1,0,((F['TEXT'],compile_scene('card','A card.')), *extra))

steps=[card((F['RIGHT'],b'Next\0'))]
for kind,name in [(2,'big'),(3,'strip'),(4,'strip top'),(5,'strip corner'),(6,'reply')]:
    steps.append(Step(kind,0,((F['TEXT'],compile_scene(name,'Play [5].')),)))
steps += [Step(8,0,((F['PLAY'],bytes([38,7,11,14])),)),
          Step(9,0,((F['ECHO'],bytes([7,11,14])),)),
          Step(7,0,((F['WAIT'],bytes([1,4,0])),)),
          card((F['LEFT'],b'Again\0\x02\x01\x00'),(F['RIGHT'],b'Yes\0\x01\x02'),
               (F['HINT'],compile_scene('card','Try [5].')),
               (F['HINT'],compile_scene('card','Try again.')),
               (F['SILENT'],b''),(F['DO'],bytes([2,2,0,6,2,2,8,0,0])))]
credits=[dict(name='Example contributor',about='A fixture.',lessons=[],channel='',videos=[])]
steps.extend(credit_steps(credits,1,1))
valid=course(steps,[card((F['RIGHT'],b'Done\0'))])
cases=[('shared C4 displays/actions/credits and two lessons',valid,True)]
for tag,data in [('DO',bytes([6,7,1])),('DO',bytes([6,2,128])),('DO',bytes([3,27,0])),
                 ('DO',bytes([1,1])),('PLAY',bytes([0,7])),('ECHO',bytes([27])),
                 ('WAIT',bytes([0,0,0])),('WAIT',bytes([3,0,0])),
                 ('LEFT',b'Bad jump\0\x02\x01\x01'),('LEFT',b'No terminator'),
                 ('PAGE',b'\0'),('UNTIL',b'\x01\x01'),('SETUP',b'\x01\x01'),
                 ('SILENT',b'x'),('DO',bytes([6,2,0]))]:
    cases.append((tag+' rejected',course([card((F[tag],data))]),False))
cases += [('duplicate choice',course([card((F['RIGHT'],b'A\0'),(F['RIGHT'],b'B\0'))]),False),
          ('unknown field',course([card((19,b'x'))]),False),
          ('untyped trailing resource',valid+b'x',False)]
for n in (0,1,4,10,11,15,len(valid)-1): cases.append(('truncated stream',valid[:n],False))
for offset in (4,10):
    damaged=bytearray(valid); damaged[offset:offset+2]=b'\xff\xff'
    cases.append(('bad directory',bytes(damaged),False))
payload=b''.join(struct.pack('<I',len(data))+data for _,data,_ in cases)
run=subprocess.run([sys.argv[1]],input=payload,stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True,timeout=10)
expected=bytes(int(ok) for _,_,ok in cases)
assert run.stdout==expected, [(name,want,got) for (name,_,want),got in zip(cases,run.stdout) if want!=bool(got)]
print(f'PASS C4 schema: {len(cases)} cases; multi-lesson scenes/credits accepted, malformed and unbound operations rejected')
