#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Synthetic CoralFlower backup -> guided repair. Native simulator only."""
import argparse
import base64
import copy
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import zlib

from collection import create
from compare_music import compare
from compile_course import compile_course
from inspect_song import read_backup, inventory, project, verify
from pack_course import envelope
from walk import walk_pack

OPEN = """3. **Strip:** [PLAY] Hear the pickup.
   - **Do:** press PLAY
   - **Until:** song playing 1
4. **Strip:** The bass jumps ahead. / Listen for the kick.
   - **Wait:** until bar 4
5. **Strip:** [PLAY] Stop the loop.
   - **Do:** press PLAY
   - **Until:** stopped
"""
REPAIR = """6. **Strip:** [SEQ] Open the clock.
   - **Do:** press SEQ
   - **Until:** page metronome
7. **Strip:** [SEQ] Open the tracks.
   - **Do:** press SEQ
   - **Until:** page sequencer
8. **Strip:** [SELECT] Find A.
   - **Do:** turn SELECT
   - **Until:** pattern A
   - **Robot:** turn SELECT left 10
9. **Strip:** [ALGORITHM] Drums.
   - **Do:** turn ALGORITHM
   - **Until:** track drums
   - **Robot:** turn ALGORITHM right 3
10. **Strip:** [EDIT] Open the grid.
   - **Do:** press EDIT
   - **Until:** page drum grid A
11. **Strip:** [BLACK 1] Pick Kick.
   - **Do:** tap BLACK 1
   - **Until:** drum A lane kick
12. **Strip:** Tap [7] to add a kick.
   - **Until:** drum A bar 1 kick steps 1 7 13 on
   - **Robot:** tap WHITE 7
   - **Hint:** Tap white [7]. / Keep [1] and [13] lit.
13. **Strip:** [SAVE] Back to tracks.
   - **Do:** press SAVE
   - **Until:** page sequencer
14. **Strip:** [SELECT] Find Song.
   - **Do:** turn SELECT
   - **Until:** pattern Song
   - **Robot:** turn SELECT right 10
15. **Strip:** [PLAY] Hear them land.
   - **Do:** press PLAY
   - **Until:** song playing 1
16. **Strip:** Play with the pickup.
   - **Wait:** 4 bars
17. **Strip corner:** Jam or [OCT+] finish.
   - **OCT+:** Finish
"""
LISTEN = OPEN.replace('until bar 4','until bar 5')+"""6. **Strip corner:** [OCT+] Finish.
   - **OCT+:** Finish
"""

def rejected(fn,why):
    try:
        fn()
    except ValueError as e:
        assert why in str(e), str(e)
    else:
        raise AssertionError('Unexpectedly accepted '+why)

def fixture(build,root):
    result = subprocess.run([build/'test_author_music',root/'direct.pcm',root/'before.ppm',root/'after.ppm'],
                            capture_output=True,check=True,text=True,timeout=25)
    objects = []
    for line in result.stdout.splitlines():
        if line.startswith('OBJECT '):
            _,key,data = line.split(' ',2)
            raw = bytes.fromhex(data)
            objects.append(dict(id=int(key),size=len(raw),crc=zlib.crc32(raw),
                                data=base64.b64encode(raw).decode()))
    doc = dict(format='felucca-backup',version=1,firmware='CoralFlower 8.0.1',objects=objects)
    archive = root/'performance.json'
    archive.write_text(json.dumps(doc))
    return archive,doc

def run(build,root):
    ui = build/'test_ui'
    validator = build/'test_schema_ui'
    archive,doc = fixture(build,root)
    original = archive.read_bytes()
    song = read_backup(archive,ui,reference=root/'source.wav',source='song')
    assert song['song']=='DFD' and song['tempo']==120 and set(song['patterns'])==set('DFJ')
    summary = inventory(song,'D','bass')
    assert summary['patterns']['D']['bass'][1]['notes']==['A2']
    assert summary['patterns']['D']['bass'][1]['tick']==36
    assert 'drums' not in summary['patterns']['D'] and 'F' not in summary['patterns']
    assert 'delay 75 ms' in summary['active_fx']
    assert inventory(song,'D','layer')['patterns']['D']['layer'][0]['resolved']
    rejected(lambda:project(song,'J'),'missing user slot 4')
    assert project(song,'F',omit=['bass'])[0].find('\nbass ')==-1
    linked = copy.deepcopy(song)
    linked['bass_on'] = 1
    p = linked['patterns']['D']
    p['events'] = [e for e in p['events'] if e[0]!=1]
    next(e for e in p['events'] if e[0]==0)[5] = [38]
    only_bass = project(linked,'D',omit=['chords','layer','drums'])[0]
    assert '\nbass 1 3:D2/2' in only_bass and '\nchords ' not in only_bass
    p['mute'] = 1
    assert '\nbass ' not in project(linked,'D')[0]
    rejected(lambda:project(song,'DFJ'),'two distinct')
    rejected(lambda:project(song,'D',leave=['D:1:kick:5']),'Unmatched')
    rejected(lambda:project(dict(song,beats=3),'D'),'4/4')
    rejected(lambda:project(dict(song,levels=[104]*4),'D'),'Rounding')
    assert project(dict(song,levels=[104]*4),'D',rounding=True)[1]['notices'][0].startswith('chords level')
    for change,reason in [('tweak','sound edit'),('user','user slot'),('grid','unsupported tick'),
                          ('arp','arpeggiator'),('kit','mixed kit')]:
        changed = copy.deepcopy(song)
        p = changed['patterns']['D']
        if change=='tweak': p['sounds'][0][2]=63
        if change=='user': p['sounds'][0]=[255,7,0,1,1]
        if change=='grid': p['events'][0][2]=13
        if change=='arp': p['arp']=1
        if change=='kit': p['drums'][0][0]=1
        rejected(lambda:project(changed,'D'),reason)
        if change=='user':
            assert 'VA:CLAV' in project(changed,'D',replacements=['D:chords=VA:CLAV'])[0]
        project(changed,'F')  # An unrelated dependency never forces a replacement.
    for issue in ('duplicate','missing','crc','internal','family'):
        bad = copy.deepcopy(doc)
        objs = bad['objects']
        if issue=='duplicate': objs.append(objs[0])
        if issue=='missing': objs.pop()
        if issue=='family': bad['firmware']='Other 8.0.1'
        if issue in ('crc','internal'):
            o = next(x for x in objs if x['id']==50)
            raw = bytearray(base64.b64decode(o['data']))
            raw[-1]^=1
            o['data']=base64.b64encode(raw).decode()
            if issue=='internal': o['crc']=zlib.crc32(raw)
        path = root/'bad.json'
        path.write_text(json.dumps(bad))
        rejected(lambda:read_backup(path,ui),dict(duplicate='duplicate',missing='Missing',crc='checksum',
                 internal='CFQ6',family='CoralFlower')[issue])
    sources = []
    drafts = []
    manifest = []
    for i,(slug,title,steps,gaps) in enumerate([
            ('pickup','Double the pickup',OPEN+REPAIR,['D:1:kick:7']),
            ('original','Hear the original',LISTEN,[])]):
        draft,report = project(song,'song',leave=gaps)
        assert report['patterns']==dict(D='A',F='B') and 'song A B A' in draft
        assert 'pattern J' not in draft and 'F4+Ab4+C5' not in draft
        assert draft.count('kick 94 x... ..x. .... x...')==1+i
        src = root/(slug+'.md')
        src.write_text(f'# Lesson 1: {title}\n\n'+draft+steps)
        path = root/(slug+'.tcf4')
        pack = envelope(compile_course([src],validator))
        path.write_bytes(pack)
        verify(draft,path,1,validator)
        walk_pack([src],pack,ui,wav=root/(slug+'.wav'),screens=root/(slug+'-screens'))
        if i==0:
            walk_pack([src],pack,ui,wrong={12:'tap WHITE 8'})
        sources.append(src)
        drafts.append(draft)
        manifest.append(dict(id=slug,title='Practice' if i==0 else 'Listening',
                             author=f'Test author {i+1}',pack=path.name))
    for name,offset in [('source',0),('original',0),('pickup',8.5)]:
        result=compare(root/(name+'.wav'),root/'direct.pcm',6,start=offset)
        print(name,result)
        # The oscillators run freely. Compare dynamics, then listen separately.
        assert result['envelope']>0.95 and abs(result['level_delta_db'])<0.5
    listing = root/'courses.json'
    listing.write_text(json.dumps(manifest))
    packfile = root/'pair.tcf4'
    create(listing,packfile,validator)
    create(listing,root/'site',validator,web=True)
    for i,draft in enumerate(drafts,1): verify(draft,packfile,i,validator)
    rejected(lambda:verify(drafts[0],packfile,2,validator),'differs')
    rejected(lambda:verify(drafts[0].replace('40% 13%','40% 14%'),packfile,1,validator),'effects')
    walk_pack(sources,packfile.read_bytes(),ui)
    assert archive.read_bytes()==original
    print('PASS native backup, rejection cases, partial step, wrong key, both routes, bank and FX')
    print('Pack SHA256',hashlib.sha256(packfile.read_bytes()).hexdigest())

if __name__=='__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--build',type=Path,default=Path('build/authoring'))
    parser.add_argument('--output',type=Path)
    args = parser.parse_args()
    if args.output:
        if Path('build').resolve() not in args.output.resolve().parents:
            parser.error('Choose a new directory under build/')
        args.output.mkdir(parents=True,exist_ok=False)
        run(args.build,args.output)
    else:
        with tempfile.TemporaryDirectory(dir=args.build) as tmp:
            run(args.build,Path(tmp))
