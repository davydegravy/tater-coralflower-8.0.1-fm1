#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Walk one authored C4 lesson with the native emulator. No MIDI access."""
from pathlib import Path
import argparse
import subprocess
import tempfile
import wave
from compile_course import Lesson, compile_course, robot_moves, keys, moves

def gestures(lesson, step, phase):
    fields=dict(step.subs)
    if phase=='echo':
        phrase=step.text if step.kind.lower()=='echo' else fields['Echo']
        return b''.join(bytes((3,k,0)) for k in keys(phrase,lesson.phrases))
    if 'Robot' in fields:
        return robot_moves(fields['Robot'],lesson.phrases,take=fields.get('Until','').lower().startswith('record '))
    if phase=='choice':
        return bytes((1,int('OCT+' in fields),0))
    # The number of turns to a sound depends on the simulator's current bank.
    if fields.get('Do','').lower() in ('turn presets','turn select') and ' sound ' in fields.get('Until','').lower():
        return moves(fields['Do'],lesson.phrases)
    return robot_moves(fields.get('Do','idle'),lesson.phrases)

def walk(source, build, wav=None):
    from pack_course import envelope
    pack=envelope(compile_course([source],build/'test_schema_ui'))
    walk_pack([source],pack,build/'test_ui',wav=wav)

def walk_pack(sources,pack,simulator,*,wav=None):
    if wav and (wav.suffix.lower()!='.wav' or len(sources)!=1 or wav.exists()):
        raise ValueError('Choose a new .wav file for a single lesson')
    # Mount the actual compiled payload, including any appended credit cards.
    course=pack[64:]
    if len(sources)!=course[6]: raise ValueError('Source count differs from the pack')
    with tempfile.TemporaryDirectory(prefix='cf4-walk-') as tmp:
        path=Path(tmp)/'walk.tc4'
        path.write_bytes(course)
        for index,source in enumerate(sources,1):
            try:
                pcm=Path(tmp)/'walk.pcm' if wav else None
                walk_lesson(Lesson(source),index,path,simulator,pcm)
                if wav:
                    wav.parent.mkdir(parents=True,exist_ok=True)
                    with pcm.open('rb') as audio, wav.open('xb') as file, wave.open(file,'wb') as out:
                        out.setparams((2,2,44100,0,'NONE',''))
                        while chunk:=audio.read(65536): out.writeframesraw(chunk)
            except ValueError as exc:
                raise ValueError(f'{source} (lesson {index}): {exc}') from exc

def walk_lesson(lesson,index,path,simulator,pcm=None):
    args=[simulator,'--walk',path,str(index)]
    if pcm: args.append(pcm)
    with subprocess.Popen(args,stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE,text=True) as panel:
        try:
            last=None
            for _ in range(16384):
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
                        step=lesson.steps[int(number)-1] if int(number)<=len(lesson.steps) else None
                        if step is None:
                            if phase!='choice': raise ValueError(f'unexpected credit step {number}')
                            actions=bytes((1,1,0))
                        else:
                            try: actions=gestures(lesson,step,phase)
                            except ValueError as exc: raise ValueError(f'step {number}: {exc}') from exc
                        last=status
                        # A queued rhythm can take a full 7/4 bar at 30 BPM,
                        # then display the meter change before advancing.
                        until=dict(step.subs).get('Until','').lower() if step else ''
                        grace=330 if any(s in until for s in ('rhythm playing ','pattern playing ','song playing ')) else 40
                    if actions:
                        action=actions[:3]; actions=actions[3:]
                    elif grace:
                        grace-=1; action=(10,0,0)
                    else:
                        raise ValueError(f'step {number} still waiting after the scripted {phase}')
                print(*action,file=panel.stdin,flush=True)
            raise ValueError(f'walk exceeded 16384 simulator commands at step {number}')
        finally:
            if panel.poll() is None: panel.kill()

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('lesson',type=Path)
    parser.add_argument('--build',type=Path,default=Path('build/parity'))
    parser.add_argument('--wav',type=Path,help='record the simulated lesson to a new stereo WAV')
    args=parser.parse_args()
    try: walk(args.lesson,args.build.resolve(),args.wav)
    except (OSError,ValueError) as error: parser.error(str(error))
    print(f'PASS native lesson walk: {args.lesson.name}')
