#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Transfer C4 only after matching marker, schema and fit identity discovery.

No automatic port selection, firmware flashing or fallback to the old protocol.
The MIDI dependency is imported only by the explicit command-line entry point.
"""
import argparse
from pathlib import Path
import sys
import time
import tempfile
from pack_course import IDENT, validate, local_validator
from collection import check_image
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from send_lesson import PREFIX, number, pack7

def install(blob,exchange):
    # Earlier schema-1 players share the fit ID but support fewer commands.
    # Require the current capability even for newly authored inline packs.
    with tempfile.TemporaryDirectory() as tmp:
        check_image(blob,local_validator(Path(tmp)))
    def request(op,data=()):
        r=exchange(PREFIX+list(b'TCF4')+[op]+list(data))
        identity_end=11+len(IDENT)+1
        if len(r)!=identity_end+8 or r[:4]!=PREFIX or r[4]!=op or bytes(r[6:11])!=(b'TCF4\5' if op==5 else b'TCF4\1') or bytes(r[11:identity_end])!=IDENT+b'\0':
            raise RuntimeError('wrong fit or C4 schema. Update the fitted firmware before sending.')
        if r[5]: raise RuntimeError(f'C4 operation {op} refused: status {r[5]}')
        return sum(r[identity_end+i]<<(7*i) for i in range(5)),*r[identity_end+5:]
    _,_,_,active=request(5) # No erase until discovery agrees on this protocol and fit.
    if active: request(4) # Recover a disconnected sender before starting its replacement.
    started=False
    try:
        position,_,_,active=request(1,pack7(blob[:64])); started=True
        if position!=64 or not active: raise RuntimeError('bad C4 begin acknowledgement')
        for at in range(64,len(blob),256):
            part=blob[at:at+256]
            position,_,_,active=request(2,number(at)+pack7(part))
            if position!=at+len(part) or not active: raise RuntimeError('C4 transfer position mismatch')
        _,mounted,_,active=request(3)
        if not mounted or active: raise RuntimeError('C4 pack did not mount')
    except Exception:
        if started:
            try: request(4)
            except Exception: pass
        raise

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('pack',type=Path)
    p.add_argument('--port',required=True,help='exact MIDI port name')
    a=p.parse_args(); blob=validate(a.pack.read_bytes())
    import mido
    with mido.open_input(a.port) as incoming,mido.open_output(a.port) as outgoing:
        def exchange(data):
            for _ in incoming.iter_pending(): pass
            outgoing.send(mido.Message('sysex',data=data))
            until=time.monotonic()+12
            while time.monotonic()<until:
                for msg in incoming.iter_pending():
                    if msg.type=='sysex' and list(msg.data[:4])==PREFIX: return list(msg.data)
                time.sleep(.005)
            raise TimeoutError('No C4 reply; resend the complete lesson pack.')
        install(blob,exchange)
    print('C4 lessons loaded; firmware was not reflashed. Previous lesson progress was reset.')
if __name__=='__main__': main()
