#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the public packer from an author's directory, without MIDI."""
from pathlib import Path
import json
import subprocess
import sys
import tempfile
from pack_course import validate

here=Path(__file__).resolve().parent
simulator=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix='cf4-contributors-') as tmp:
    folder=Path(tmp)
    a,b=folder/'Beat one.md',folder/'Different author.md'
    a.write_bytes((here/'examples/01-starter.md').read_bytes())
    # Both authors call their lesson 1 and use the same phrase name.
    second="""# Lesson 1: Reverse the call
- **Phrase ANSWER:** E4 C4

## Steps
1. **Card:** Listen, then play [7] [5].
   - **Play:** fast ANSWER
   - **Echo:** ANSWER
2. **Card:** Again?
   - **OCT-:** Repeat → go to 1
   - **OCT+:** Finish
"""
    b.write_text(second)
    credits=folder/'credits.json'
    credits.write_text(json.dumps({'credits':[{'name':'Fixture artist','lessons':[2],
        'videos':[{'title':'Test clip','url':'https://youtu.be/abcdefghijk'}]}]}))
    out=folder/'combined.tcf4'
    def pack(*options,error=None):
        result=subprocess.run([sys.executable,'-B',here/'pack_course.py',*options,
            '--credits',credits.name,out.name,a.name,b.name],cwd=folder,
            capture_output=True,text=True,timeout=30)
        if error is None:
            assert not result.returncode,result.stderr
            return validate(out.read_bytes())
        assert result.returncode and error in result.stderr and 'Traceback' not in result.stderr,result.stderr
        assert out.read_bytes()==original
    options=('--independent','--walk',simulator)
    original=pack(*options)
    assert original[70]==2 and b'Fixture artist' in original and b'abcdefghijk' in original
    assert a.read_bytes()==(here/'examples/01-starter.md').read_bytes() and b.read_text()==second
    pack(error='expected Lesson 2')
    b.write_text(second.replace('Lesson 1','Lesson 2'))
    assert pack('--validator',simulator.parent/'test_schema_ui')==original
    b.write_text(second.replace('fast ANSWER','fast X9'))
    pack(*options,error='Different author.md:5 (step 1)')
    b.write_text(second.replace('go to 1','go to 99'))
    pack(*options,error='Different author.md:8 (step 2)')
    b.write_text(second.replace('2. **Card:** Again?', '2. **Card:** Play C.\n   - **Do:** tap C4\n   - **Robot:** tap G4\n3. **Card:** Again?'))
    pack(*options,error='Different author.md (lesson 2): step 2 still waiting')
print('PASS contributions: independent numbering, phrase isolation, credits, route failure, source locations, preserved output')
