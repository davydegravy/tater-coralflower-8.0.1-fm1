#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Lead a matching installed C4 course over an explicitly chosen MIDI port."""
import argparse
from dataclasses import dataclass
from pathlib import Path
import secrets
import time
from pack_course import validate, IDENT
from send_course import PREFIX, number

MARK=list(b'TCH4')
SIGNATURE=b'TCH4\1'+IDENT+b'\0'
STATUS,START,PING,NEXT,RETRY,END=range(6)
WELCOME,LIST,STEP,MENU,DONE,ENTER,RESTORE,FAULT=range(1,9)
PHASES=('idle','painting','listen','echo','action','choice','wait','reply',
        'ready','finished','help','setup','error','show me')
READY=PHASES.index('ready')

@dataclass(frozen=True)
class State:
    crc:int
    length:int
    epoch:int
    token:int
    lesson:int
    step:int
    revision:int
    view:int
    phase:int
    active:int

def decode(op,reply):
    head=6+len(SIGNATURE)
    if (len(reply)!=head+30 or reply[:5]!=PREFIX+[op] or
        bytes(reply[6:head])!=SIGNATURE or any(not 0<=x<128 for x in reply)):
        raise ValueError('Unexpected computer-led lesson reply')
    data=reply[head:]
    def read(i):
        if data[i+4]>15: raise ValueError('Invalid 32-bit field')
        return sum(data[i+j]<<(7*j) for j in range(5))
    state=State(read(0),read(5),read(10),read(15),*data[20:22],read(22),*data[27:])
    if state.view>FAULT or state.phase>=len(PHASES) or state.active>1:
        raise ValueError('Invalid lesson status')
    if reply[5]: raise RuntimeError(f'Command {op} refused ({reply[5]})')
    return state

class Leader:
    def __init__(self,pack,lesson,exchange):
        validate(pack)
        if not 1<=lesson<=pack[64+6]: raise ValueError('Lesson outside this pack')
        self.crc=int.from_bytes(pack[28:32],'little')
        self.length=len(pack)
        self.lesson=lesson
        self.exchange=exchange
        self.token=secrets.randbelow(0xffffffff)+1
        self.epoch=None

    def request(self,op,state=None):
        frame=PREFIX+MARK+[op,1]
        if op!=STATUS:
            if state is None: raise ValueError('Missing session')
            if op!=START and not self.owns(state): raise RuntimeError('Session changed')
            step=state.step if op in (NEXT,RETRY) else 0
            revision=state.revision if op in (START,NEXT,RETRY) else 0
            frame+=number(self.crc)+number(self.length)+number(state.epoch)+number(self.token)
            frame+=[self.lesson,step]+number(revision)
        reply=decode(op,self.exchange(frame))
        if (reply.crc,reply.length)!=(self.crc,self.length):
            raise ValueError('Load the matching lesson pack first')
        if op!=STATUS and not self.matches(reply):
            raise RuntimeError('Unexpected session in reply')
        return reply

    def matches(self,s):
        return (s.token,s.lesson,s.epoch)==(self.token,self.lesson,self.epoch)

    def owns(self,s):
        return self.matches(s) and s.active

    def start(self):
        s=self.request(STATUS)
        if s.active: raise RuntimeError('A computer is already leading this lesson')
        self.epoch=(s.epoch+1)&0xffffffff
        return self.request(START,s)

    def reconnect(self):
        # After a lost reply, inspect the actual revision before doing anything.
        # Do not replay START, NEXT, or a gesture.
        s=self.request(STATUS)
        if not self.matches(s): raise RuntimeError('Session changed or expired')
        return s

    def poll(self):
        s=self.reconnect()
        if not s.active: return s
        if s.view==STEP and s.phase==READY: return self.request(NEXT,s)
        return self.request(PING,s)

def run(pack,lesson,port):
    import mido
    leader=Leader(pack,lesson,None)
    last=None
    deadline=time.monotonic()+4
    while True:
        try:
            with mido.open_input(port) as incoming,mido.open_output(port) as outgoing:
                def exchange(frame):
                    for _ in incoming.iter_pending(): pass
                    outgoing.send(mido.Message('sysex',data=frame))
                    until=time.monotonic()+0.8
                    while time.monotonic()<until:
                        for msg in incoming.iter_pending():
                            if msg.type=='sysex' and list(msg.data[:5])==PREFIX+[frame[8]]:
                                return list(msg.data)
                        time.sleep(.005)
                    raise TimeoutError('No computer-led reply')
                leader.exchange=exchange
                if leader.epoch is None: leader.start()
                try:
                    while True:
                        s=leader.poll()
                        deadline=time.monotonic()+4
                        if s.view==FAULT: raise RuntimeError('Release controls and use Retry on the FM-1')
                        if not s.active and s.view!=RESTORE:
                            print('Lesson complete.' if s.view==DONE else 'Computer control ended.')
                            return
                        if (s.view,s.step,s.phase)!=last:
                            last=s.view,s.step,s.phase
                            print(f'Lesson {lesson}, step {s.step} — {PHASES[s.phase]}' if s.view==STEP
                                  else {MENU:'Lesson menu',ENTER:'Preparing',RESTORE:'Restoring'}.get(s.view,'Waiting'))
                        time.sleep(.15)
                except KeyboardInterrupt:
                    s=leader.reconnect()
                    if leader.owns(s): leader.request(END,s)
                    return
        except OSError:
            if time.monotonic()>=deadline: raise
            time.sleep(.2)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pack',type=Path)
    parser.add_argument('--lesson',type=int,default=1)
    parser.add_argument('--port',required=True,help='Exact MIDI port name')
    args=parser.parse_args()
    try: run(args.pack.read_bytes(),args.lesson,args.port)
    except (OSError,RuntimeError,ValueError) as error: parser.error(str(error))
