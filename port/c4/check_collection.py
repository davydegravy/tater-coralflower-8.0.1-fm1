#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""End-to-end tests for the shared collections. Never open a MIDI port."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib
from collection import create, check_image
from compile_course import compile_course
from pack_course import envelope
from native_pipe import NativePipe
from lead import Leader, END, READY
from send_course import install, PREFIX, IDENT
from tater_collection import read_bank
from tater_course_stream import read_content
from walk import walk_pack

build = Path(sys.argv[1]).resolve()
validator, simulator = build/'test_schema_ui', build/'test_storage'
fast = """tempo 118
kit 808
swing 18
sounds FM6:CLAVINET, VA:PUNCH BASS, VA:WARM PAD
mix 62 76 51 70
song A B
pattern A 1
kick 94 x... ..x. .... x...
bass 1 1:D2/3 7:A1/3 13:C2/2
pattern B 1
snare 72 .... x... .... x...
"""
slow = """tempo 72
kit Hand
sounds 001 002 003
mix 77 49 32 41
song A
pattern A 1
chords 1 1:C3+E3+G3+B3/12
layer 1 9:G5/4
"""
steps = """## Steps
1. **Setup:** backing
2. **Strip:** Start [PLAY].
   - **Do:** press PLAY
   - **Until:** song playing 1
3. **Strip:** Stop [PLAY].
   - **Do:** press PLAY
   - **Until:** stopped
4. **Card:** Another time?
   - **OCT-:** Again → go to 2
   - **OCT+:** Finish
"""
def reject(fn):
    try: fn()
    except (ValueError,RuntimeError): return
    raise AssertionError('invalid input accepted')

with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    sources = []
    for i,(title,score) in enumerate([('Morning',fast),('Reprise',fast),('Orbit',slow),('Silence','')]):
        source = root/f'{i}.md'
        source.write_text(f'# Lesson 1: {title}\n'+('## Backing\n'+score+steps if score else
                          '## Steps\n1. **Card:** Rest.\n   - **OCT+:** Finish\n'))
        sources.append(source)
    credits=root/'first.credits.json'
    credits.write_text(json.dumps(dict(credits=[
        dict(name='Mira',lessons=[1],about='Rhythms from home',videos=[
            dict(title='First take',url='https://youtu.be/abcdefghijk')]),
        dict(name='Vale',lessons=[2])])))
    first=compile_course(sources[:2],validator,credits,independent=True)
    second=compile_course(sources[2:],validator,independent=True)
    (root/'first.tcf4').write_bytes(envelope(first))
    (root/'second.tcf4').write_bytes(envelope(second))
    manifest=root/'manifest.json'
    manifest.write_text(json.dumps([
        dict(id='a',title='First Light',pack='first.tcf4'),
        dict(id='b',title='Night Sky',author='Vale',pack='second.tcf4')]))
    out=root/'mix.tcf4'
    create(manifest,out,validator)
    pack=out.read_bytes()
    content,check,bank=check_image(pack,validator)
    assert bank and b'abcdefghijk' in content
    programs,raw=read_content(content,lambda *args: None)
    rows=read_bank(raw,4,check)
    assert raw[4]==3 and rows[0][2]==rows[1][2]!=rows[2][2] and rows[3][2]==b'\0'
    assert raw.count(rows[0][2])==1
    assert [r[:2] for r in rows]==[('Mira','First Light'),('Vale','First Light'),('Vale','Night Sky'),('Vale','Night Sky')]
    assert len(programs)==4
    for original,combined in zip([*read_content(first,lambda *args: None)[0],*read_content(second,lambda *args: None)[0]],programs):
        assert original[1:]==combined[1:]  # Includes local jumps and credit cards.
    for index,value in [(9,255),(9,2),(-1,255),(5,0)]:
        bad=bytearray(pack)
        bad[len(pack)-len(raw)+index if index>=0 else index]=value
        struct.pack_into('<I',bad,28,zlib.crc32(bad[64:]))
        struct.pack_into('<I',bad,36,zlib.crc32(bad[:36]))
        reject(lambda: check_image(bad,validator))
    calls=[]
    def old(frame):
        calls.append(frame[8])
        return PREFIX+[frame[8],0]+list(b'TCF4\1'+IDENT+b'\0')+[0]*8
    reject(lambda: install(pack,old))
    assert calls==[5]
    # Re-cataloguing a compiled collection preserves labels and deduplication.
    nested=root/'nested.json'
    nested.write_text(json.dumps([dict(id='mix',title='Collected',pack='mix.tcf4')]))
    create(nested,root/'nested.tcf4',validator)
    assert (root/'nested.tcf4').read_bytes()==pack
    create(manifest,root/'site',validator,True)
    subprocess.run(['node',Path(__file__).with_name('check_installer.mjs'),root,simulator],check=True,timeout=30)
    subset=(root/'orbit.tcf4').read_bytes()
    selected,check,_=check_image(subset,validator)
    single,bank=read_content(selected,lambda *args: None)
    assert len(single)==1 and single[0]==programs[2] and read_bank(bank,1,check)==[rows[2]]
    walk_pack([sources[2]],subset,build/'test_ui')
    pipe=NativePipe(simulator)
    try:
        install(pack,pipe.exchange)
        for lesson,tempo in ((3,72),(1,118)):
            leader=Leader(pack,lesson,pipe.exchange)
            leader.start()
            state=pipe.panel(value=900)
            assert state[11]+256*state[12]==tempo
            current=leader.reconnect()
            assert current.phase==READY and current.step==1
            leader.request(END,current)
            assert not pipe.panel(value=900)[0]
        pipe.process.stdin.close()
        assert pipe.process.wait(timeout=10)==0,pipe.process.stderr.read()
    finally:
        if pipe.process.poll() is None: pipe.process.kill(); pipe.process.wait()
    # Include a standalone lesson without a byline in the panel fixture.
    (root/'solo.tcf4').write_bytes(envelope(compile_course([sources[3]],validator,independent=True)))
    panel=root/'panel.json'
    panel.write_text(json.dumps(json.loads(manifest.read_text())+[
        dict(id='solo',title='After Hours',pack='solo.tcf4')]))
    create(panel,root/'panel.tcf4',validator)
    for mode in ('collection','collection-restart'):
        subprocess.run([simulator,root/'panel.tcf4',root/'flash',mode],check=True,timeout=30)
    walk_pack(sources,pack,build/'test_ui')
    # Reuse an independent contributor's grid lesson after renumbering.
    grid=Path(__file__).resolve().parent/'examples/01-grid-sets.md'
    (root/'grid.tcf4').write_bytes(envelope(compile_course([grid],validator)))
    bridge=grid.with_name('01-breakdown.md')
    (root/'bridge.tcf4').write_bytes(envelope(compile_course([bridge],validator)))
    take=grid.with_name('01-three-knocks.md')
    (root/'take.tcf4').write_bytes(envelope(compile_course([take],validator)))
    drums=grid.with_name('01-side-street.md')
    (root/'drums.tcf4').write_bytes(envelope(compile_course([drums],validator)))
    mixed=root/'with-grid.json'
    mixed.write_text(json.dumps([dict(id='a',title='First Light',pack='first.tcf4'),
                                 dict(id='grid',title='Writing',author='Vale',pack='grid.tcf4'),
                                 dict(id='bridge',title='Breaks',author='Mira',pack='bridge.tcf4'),
                                 dict(id='take',title='Writing',author='Vale',pack='take.tcf4'),
                                 dict(id='drums',title='Percussion',author='Vale',pack='drums.tcf4')]))
    create(mixed,root/'with-grid.tcf4',validator)
    walk_pack([*sources[:2],grid,bridge,take,drums],(root/'with-grid.tcf4').read_bytes(),build/'test_ui')
    print('PASS renumbered grid, breakdown, pitched and drum take lessons with their own collection backings')
    print('PASS shared resources, local jumps, credits, bad bank refusals, old firmware refusal, both senders, host selection, four lesson walks and an isolated subset')
