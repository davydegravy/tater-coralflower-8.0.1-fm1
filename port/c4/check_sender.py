#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Host transfer checks against the actual native dispatcher, without MIDI access."""
from pathlib import Path
from native_pipe import NativePipe
import sys
from pack_course import envelope, validate
from send_course import install, PREFIX, IDENT, pack7

pack=envelope(Path(sys.argv[2]).read_bytes())
Path(sys.argv[2]).with_suffix('.tcf4').write_bytes(pack)
checks=0
for reply in [PREFIX+[5,0]+list(IDENT+b'\0')+[0]*8,
              PREFIX+[5,0]+list(b'TCF4\1')+list(IDENT+b'\0')+[0]*8,
              PREFIX+[5,0]+list(b'TCF4\2')+list(IDENT+b'\0')+[0]*8,
              PREFIX+[5,0]+list(b'TCF4\3')+list(IDENT+b'\0')+[0]*8,
              PREFIX+[5,0]+list(b'TCF4\4')+list(IDENT+b'\0')+[0]*8,
              PREFIX+[5,0]+list(b'TCF4\5')+list(b'X'+IDENT[1:]+b'\0')+[0]*8]:
    calls=[]
    def incompatible(frame): calls.append(frame); return reply
    try: install(pack,incompatible)
    except RuntimeError: pass
    else: raise AssertionError('incompatible firmware accepted')
    assert len(calls)==1 and calls[0][8]==5
    checks+=1
for change in (4,8,24,28,36,64):
    bad=bytearray(pack); bad[change]^=1
    try: validate(bad)
    except ValueError: checks+=1
    else: raise AssertionError('corrupt envelope accepted')
pipe=NativePipe(sys.argv[1])
process=pipe.process
def exchange(frame):
    calls.append(frame[8])
    return pipe.exchange(frame)
calls=[]
try:
    install(pack,exchange)
    assert calls[0:2]==[5,1] and calls[-1]==3 and all(op==2 for op in calls[2:-1])
    exchange(PREFIX+list(b'TCF4')+[1]+pack7(pack[:64])) # sender disconnects after accepted BEGIN
    calls.clear(); install(pack,exchange)
    assert calls[:3]==[5,4,1] and calls[-1]==3
    process.stdin.close()
    assert process.wait(timeout=10)==0,process.stderr.read().decode()
finally:
    if process.poll() is None: process.kill(); process.wait()
print(f'PASS C4 sender: {checks} rejection checks; real native discovery, reconnect, {calls.count(2)} writes and verified commit; no MIDI accessed')
