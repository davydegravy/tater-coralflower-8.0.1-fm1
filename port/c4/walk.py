#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Walk one authored C4 lesson with the native emulator. No MIDI access."""
from pathlib import Path
import argparse
import subprocess
import tempfile
from compile_course import Lesson, compile_course, robot_moves, keys, moves
from pack_course import envelope

def gestures(lesson, step, phase):
    fields=dict(step.subs)
    if phase=='echo':
        phrase=step.text if step.kind.lower()=='echo' else fields['Echo']
        return b''.join(bytes((3,k,0)) for k in keys(phrase,lesson.phrases))
    if 'Robot' in fields:
        return robot_moves(fields['Robot'],lesson.phrases)
    if phase=='choice':
        return bytes((1,int('OCT+' in fields),0))
    # The number of turns to a sound depends on the simulator's current bank.
    if fields.get('Do','').lower() in ('turn presets','turn select') and ' sound ' in fields.get('Until','').lower():
        return moves(fields['Do'],lesson.phrases)
    return robot_moves(fields.get('Do','idle'),lesson.phrases)

def walk(source, build):
    lesson=Lesson(source)
    course=envelope(compile_course([source],build/'test_schema_ui'))[64:]
    with tempfile.TemporaryDirectory(prefix='cf4-walk-') as tmp:
        path=Path(tmp)/'walk.tc4'
        path.write_bytes(course)
        with subprocess.Popen([build/'test_ui','--walk',path],stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE,text=True) as panel:
            try:
                last=None
                for _ in range(4096):
                    status=panel.stdout.readline().strip()
                    if status.startswith('boot: '): continue
                    if status=='done':
                        if panel.wait(timeout=5): raise ValueError('simulator did not finish')
                        return
                    if not status: raise ValueError(f'simulator stopped after {last}')
                    number,_,phase=status.split()
                    if phase=='wait':
                        action=(10,0,0)
                    else:
                        # Discard leftover actions when the learner advances early.
                        if status!=last:
                            actions=gestures(lesson,lesson.steps[int(number)-1],phase)
                            last=status
                            grace=40  # Allow the 1.4 second native value popup to close.
                        if actions:
                            action=actions[:3]; actions=actions[3:]
                        elif grace:
                            grace-=1; action=(10,0,0)
                        else:
                            raise ValueError(f'step {number} still waiting after the scripted {phase}')
                    print(*action,file=panel.stdin,flush=True)
                raise ValueError('walk exceeded 4096 simulator commands')
            finally:
                if panel.poll() is None: panel.kill()

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('lesson',type=Path)
    parser.add_argument('--build',type=Path,default=Path('build/parity'))
    args=parser.parse_args()
    try: walk(args.lesson,args.build.resolve())
    except ValueError as error: parser.error(str(error))
    print(f'PASS native lesson walk: {args.lesson.name}')
