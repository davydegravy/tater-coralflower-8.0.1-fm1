#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Drive real TCH4 packets and separate simulator panel events. No MIDI backend."""
from pathlib import Path
import sys
import tempfile
from compile_course import compile_course
from pack_course import envelope
from send_course import install, PREFIX
from native_pipe import NativePipe
from lead import Leader, MARK, STATUS, START, PING, NEXT, RETRY, END, READY, STEP, LIST, DONE, RESTORE
from walk import gestures, Lesson

root=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix='cf4-connected-') as tmp:
    second=Path(tmp)/'02-connected.md'
    second.write_text('''# Lesson 2: Connected practice
## Steps
1. **Card:** Connected. *(connected only)*
   - **OCT+:** Begin
2. **Card:** Start the beat with [PLAY].
   - **Do:** press PLAY
   - **Until:** playing
3. **Card:** Listen and try.
   - **Play:** slow C4 E4 G4
   - **Echo:** C4 E4 G4
4. **Card:** Done.
   - **OCT+:** Finish
''')
    source=root/'port/c4/examples/01-follow.md'
    guided=Path(tmp)/'03-follow.md'
    guided.write_text(source.read_text().replace('# Lesson 1:', '# Lesson 3:'))
    pack=envelope(compile_course([root/'lessons/01-major-chord.md',second,guided],Path(sys.argv[2]).resolve()))

pipe=NativePipe(sys.argv[1])
panel=pipe.panel
send=pipe.exchange
def advance(controller,step):
    s=controller.reconnect()
    assert s.step==step and s.phase==READY,(step,s)
    controller.poll()
    panel(value=250)
    return controller.reconnect()

def refused(call):
    try: call()
    except RuntimeError: return
    raise AssertionError('invalid command accepted')

try:
    install(pack,send)
    baseline=panel()
    first=Leader(pack,1,send)
    start=first.start()
    panel(value=350)
    initial=first.reconnect()
    assert initial.active and initial.step==1 and initial.view==STEP
    refused(lambda: first.request(NEXT,initial))
    refused(lambda: Leader(pack,2,send).start())
    # A fresh retry invalidates the earlier revision even at the same step.
    first.request(RETRY,initial)
    panel()
    panel(1,1)
    refused(lambda: first.request(NEXT,initial))
    ready=first.reconnect()
    assert ready.phase==READY and ready.step==1
    # A lost NEXT acknowledgement cannot advance the following step.
    def lost(frame):
        send(frame)
        raise TimeoutError
    first.exchange=lost
    try: first.request(NEXT,ready)
    except TimeoutError: pass
    first.exchange=send
    panel()
    assert first.reconnect().step==2
    refused(lambda: first.request(NEXT,ready))
    panel(2,19)
    assert first.poll().step==2
    panel(2,20); advance(first,2)
    panel(2,9)
    assert first.poll().step==3
    panel(2,7); advance(first,3)
    panel(3,1,1)
    assert first.poll().step==4
    panel(3,1,1); advance(first,4)
    panel(1,1); advance(first,5)
    panel(1,1); finished=advance(first,6)
    assert finished.view==DONE and not finished.active
    restored=panel()
    assert restored[5]==1 and restored[:5]==baseline[:5]

    # Replay the same guided author script through the host-controlled device.
    guide=Leader(pack,3,send)
    guide.start(); panel(value=350)
    lesson=Lesson(source)
    for step in lesson.steps:
        s=guide.reconnect()
        assert s.step==step.n,(s,step.n)
        if s.phase!=READY:
            actions=gestures(lesson,step,'choice' if s.phase==5 else 'action')
            for i in range(0,len(actions),3):
                op,k,v=actions[i:i+3]
                if op==6: panel(3,k-2,v if v<128 else v-256)
                elif op==3: panel(2,k)
                elif op==1: panel(1,k)
                elif op==9: panel(value=10*(k+256*v))
                else: raise AssertionError(op)
                if guide.request(PING,s).phase==READY: break
        advance(guide,step.n)
    assert guide.reconnect().view==DONE and panel()[5]==5
    # Simulate losing START after the firmware has acted on it.
    second=Leader(pack,2,lambda f: lost(f) if f[8]==START else send(f))
    try: second.start()
    except TimeoutError: pass
    second.exchange=send
    panel(value=350)
    assert second.reconnect().step==1
    panel(1,1); advance(second,1)
    panel(5,6,1); panel(5,0,1); panel(5,1,2)
    preview=panel(value=1550)
    assert preview[8]!=baseline[8] and preview[9]!=baseline[9]
    panel(1,12)
    assert panel()[1]
    advance(second,2)
    assert panel(value=40)[6] # demonstration owns a sounding key
    s=second.reconnect()
    assert send(PREFIX+MARK+[NEXT,1])[5]==1
    # Discovery and invalid commands must not keep a disconnected client alive.
    panel(value=3000)
    assert second.reconnect().active
    # Corrupt each identity field on the wire, past the client-side guards.
    def corrupt(frame):
        for at in (10,15,20,25,30):
            forged=frame.copy()
            forged[at]^=1
            assert send(forged)[5]!=0
        forged=frame.copy(); forged[14]=16
        assert send(forged)[5]==1
        raise TimeoutError
    second.exchange=corrupt
    try: second.request(PING,s)
    except TimeoutError: pass
    second.exchange=send
    state=panel(value=2400)
    assert state[:5]==baseline[:5] and state[8:]==baseline[8:] and not state[6],state
    assert second.reconnect().view==LIST and not second.reconnect().active
    refused(lambda: second.request(NEXT,s))
    # Stale END cannot cancel the next controller. A held key delays restoration.
    new=Leader(pack,2,send)
    new.start(); panel(value=350)
    refused(lambda: second.request(END,s))
    panel(1,1); advance(new,1)
    panel(4,7,1)
    stopped=new.request(END,new.reconnect())
    assert stopped.view==RESTORE
    assert panel()[0]
    panel(4,7,0)
    assert panel(value=300)[:5]==baseline[:5]
    # With local control restored the connected-only step is skipped.
    panel(1,1)
    local=new.request(STATUS)
    assert local.view==STEP and not local.active and local.step==2,local
    refused(lambda: new.start())
    pipe.process.stdin.close()
    assert pipe.process.wait(timeout=5)==0
finally:
    if pipe.process.poll() is None: pipe.process.kill(); pipe.process.wait()
print('PASS C4 host: chord and guided lessons, stale/early commands, lost START/NEXT, timeout during sound preview/PLAY/demo, held-key restore, local return')
