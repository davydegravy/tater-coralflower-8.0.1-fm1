#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Host transfer checks against the actual native dispatcher, without MIDI access."""
from pathlib import Path
import os
import select
import struct
import subprocess
import sys
from pack_course import envelope, validate
from send_course import install, PREFIX, IDENT, pack7

pack=envelope(Path(sys.argv[2]).read_bytes())
Path(sys.argv[2]).with_suffix('.tcf4').write_bytes(pack)
checks=0
for reply in [PREFIX+[0,0]+list(IDENT+b'\0')+[0]*8,
              PREFIX+[0,0]+list(b'TCF4\2')+list(IDENT+b'\0')+[0]*8]:
    calls=[]
    def incompatible(frame): calls.append(frame); return reply
    try: install(pack,incompatible)
    except RuntimeError: pass
    else: raise AssertionError('incompatible firmware accepted')
    assert len(calls)==1 and calls[0][8]==0
    checks+=1
for change in (4,8,24,28,36,64):
    bad=bytearray(pack); bad[change]^=1
    try: validate(bad)
    except ValueError: checks+=1
    else: raise AssertionError('corrupt envelope accepted')
process=subprocess.Popen([sys.argv[1],'rpc'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
def read_exact(n):
    result=b''
    while len(result)<n:
        if not select.select([process.stdout],[],[],10)[0]: raise TimeoutError('native dispatcher timed out')
        part=os.read(process.stdout.fileno(),n-len(result))
        if not part: raise RuntimeError('native dispatcher stopped')
        result+=part
    return result
calls=[]
def exchange(frame):
    calls.append(frame[8]); data=bytes(frame)
    process.stdin.write(struct.pack('<I',len(data))+data); process.stdin.flush()
    n=struct.unpack('<I',read_exact(4))[0]
    assert n<=400
    return list(read_exact(n))
try:
    install(pack,exchange)
    assert calls[0:2]==[0,1] and calls[-1]==3 and all(op==2 for op in calls[2:-1])
    exchange(PREFIX+list(b'TCF4')+[1]+pack7(pack[:64])) # sender disconnects after accepted BEGIN
    calls.clear(); install(pack,exchange)
    assert calls[:3]==[0,4,1] and calls[-1]==3
    process.stdin.close()
    assert process.wait(timeout=10)==0,process.stderr.read().decode()
finally:
    if process.poll() is None: process.kill(); process.wait()
print(f'PASS C4 sender: {checks} rejection checks; real native discovery, reconnect, {calls.count(2)} writes and verified commit; no MIDI accessed')
