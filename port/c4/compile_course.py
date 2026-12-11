#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compile development C4 courses; output is NOT loadable by the tater4 firmware.

Uses the universal author, scene, phrase, credit and stream tools. The native
fit validator is the authority before any output file is written.
"""
from pathlib import Path
import argparse
import re
import struct
import subprocess
import sys
import warnings
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from tater_author import Lesson
from tater_course_stream import FIELD as F, Step, write_transfer
from tater_course_scenes import course_scenes
from tater_sequence import phrase_keys
from tater_pack import BUTTONS, KNOBS
from tater_credits import read_credits
from tater_credit_cards import credit_steps

KINDS = dict(setup=0, card=1, big=2, strip=3, **{'strip top':4,'strip corner':5}, reply=6, wait=7, play=8, echo=9)
PAGES = ('home','metronome','bass')
FLAGS = {'beginners only':1, 'connected only':2}

def keys(text, phrases):
    return phrase_keys(text.replace(',', ' ').split(), phrases)

def moves(text, phrases):
    out=bytearray()
    for clause in text.split(', '):
        m=re.fullmatch(r'turn (SELECT|ALGORITHM|PRESETS|KNOB [1-4])(?: (left|right)(?: (\d+))?)?',clause,re.I)
        if m:
            count=int(m[3] or 1) if m[2] else 0
            if not 0<=count<=127 or (m[2] and count==0):
                raise ValueError('explicit turn count must be between 1 and 127')
            out.extend((6,KNOBS.index(m[1].upper()),(-count if m[2] and m[2].lower()=='left' else count)&255)); continue
        m=re.fullmatch(r'(press|hold) (.+)',clause,re.I)
        if m and m[2].upper() in BUTTONS:
            out.extend((1 if m[1].lower()=='press' else 2,BUTTONS.index(m[2].upper()),0)); continue
        m=re.fullmatch(r'(tap|long|hold) (.+)',clause,re.I)
        if m:
            phrase=m[2]
            if phrase.lower()=='any key': out.extend((7,255,0)); continue
            any_key=phrase.lower().endswith(' or any key')
            if any_key: phrase=phrase[:-11]
            for key in keys(phrase,phrases): out.extend((7 if any_key else {'tap':3,'long':4,'hold':5}[m[1].lower()],key,0))
            continue
        if clause.lower() in ('let go','idle'):
            out.extend((8 if clause.lower()=='let go' else 10,0,0)); continue
        raise ValueError(f'unsupported Do: {clause}')
    if not out: raise ValueError('empty Do')
    return bytes(out)

def robot_moves(text,phrases):
    """Offline gestures only. Never place the tester's script in the device pack."""
    out=bytearray()
    for clause in text.split(', '):
        if clause.lower() in ('answer left','answer right'):
            out.extend((1,int(clause.lower().endswith('right')),0))
        elif re.fullmatch(r'wait [0-9]+(?:[.][0-9]+)?',clause,re.I):
            out.extend(bytes((9,))+wait(clause[5:]+' seconds')[1:])
        else:
            seq=moves(clause,phrases)
            for i in range(0,len(seq),3):
                op,key,count=seq[i:i+3]
                if op==1 and key in (0,1,5,8,11,12): pass
                elif op==2 and key in (5,8,11): pass
                elif op in (3,4,5,8,10): pass
                elif op==6 and key<7 and count: pass
                else: raise ValueError(f'Robot needs a concrete supported gesture: {clause}')
            out.extend(seq)
    return bytes(out)

def wait(text):
    if text.lower() in ('until','until song ends'):
        return bytes((3 if text.lower()=='until' else 4,0,0))
    m=re.fullmatch(r'(\d+(?:\.\d+)?) (seconds?|beats?|bars?)',text,re.I)
    if not m: raise ValueError(f'unsupported Wait: {text}')
    unit=m[2].lower(); kind=0 if unit.startswith('second') else 1 if unit.startswith('bar') else 2
    amount=float(m[1])*(100 if kind==0 else 1)
    if not amount.is_integer() or not 1<=amount<=65535: raise ValueError('invalid wait duration')
    return bytes((kind,))+struct.pack('<H',int(amount))

# CoralFlower 8.0.1 CF_SCALES and CF_CLICKS order. Native tests check the display names.
SCALES = (
    'major',
    'natural minor',
    'major pentatonic',
    'minor pentatonic',
    'dorian',
    'mixolydian',
    'lydian',
    'phrygian',
    'locrian',
    'harmonic minor',
    'melodic minor',
    'blues',
    'major blues',
    'harmonic major',
    'phrygian dominant',
    'lydian dominant',
    'altered',
    'whole tone',
    'diminished w-h',
    'diminished h-w',
    'hungarian minor',
    'double harmonic',
    'hirajoshi',
    'in sen',
    'iwato',
    'kumoi',
    'chromatic',
)
CLICKS = ('beep','wood','click','hat','rim')

def condition(text):
    names={'major selected':1,'major played':2,'playing':4,'stopped':5,
           'major without bass':7,'major with octave bass':8}
    if text.lower() in names: return bytes((1,names[text.lower()]))
    value=text.lower()
    if value=='knob 2 says d': value='key d'
    if value.startswith('page ') and value[5:] in PAGES:
        return bytes((2,6,PAGES.index(value[5:])))
    target=None
    algorithms=('top lock','top','side lock','side')
    if re.fullmatch(r'(bass|octaver) (on|off)',value):
        target=(2,2 if value.startswith('bass ') else 5,int(value.endswith(' on')))
    elif re.fullmatch(r'bass octave [+-]?[0-2]',value):
        target=(2,4,int(value.split()[2]))
    elif re.fullmatch(r'bass level [0-9]{1,3}%?',value):
        target=(2,3,int(value.split()[2].rstrip('%')))
    elif value.startswith('algorithm ') and value[10:] in algorithms:
        target=(0,1,algorithms.index(value[10:]))
    elif value in ('destination sequencer','destination rhythm machine'):
        target=(1,0,int(value.endswith('rhythm machine')))
    elif re.fullmatch(r'(chord|bass) sound [0-9]{1,3}',value):
        target=(0,6 if value.startswith('chord') else 0,int(value.split()[2]))
    elif value.startswith('scale ') and value[6:] in SCALES:
        target=(0,4,SCALES.index(value[6:]))
    elif value.startswith('click ') and value[6:] in CLICKS:
        target=(1,3,CLICKS.index(value[6:]))
    elif value=='glide off':
        target=(0,5,0)
    elif re.fullmatch(r'glide [1-9][0-9]* ms',value):
        target=(0,5,int(value.split()[1]))
    elif value.startswith('key '):
        notes={'c':0,'c#':1,'d':2,'d#':3,'e':4,'f':5,'f#':6,'g':7,'g#':8,'a':9,'a#':10,'b':11}
        if value[4:] in notes: target=(0,3,notes[value[4:]])
    elif value.startswith('quantize ') and value[9:] in ('off','basic','full'):
        target=(0,2,('off','basic','full').index(value[9:]))
    else:
        m=re.fullmatch(r'(tempo|metronome level|beats) (\d+)',value)
        if m: target=(1,{'tempo':4,'metronome level':2,'beats':5}[m[1]],int(m[2]))
    if target:
        page,encoder,v=target
        if (page,encoder)==(1,2) and v%5:
            raise ValueError('metronome level must be a multiple of 5')
        if not -32768<=v<=32767: raise ValueError('dial target out of range')
        return bytes((6,3,page,encoder,2))+struct.pack('<h',v)
    raise ValueError(f'CoralFlower condition not bound: {text}')

def answer(text):
    label,_,effect=text.partition('→')
    label=label.strip()
    if not label or not label.isascii() or not label.isprintable(): raise ValueError('invalid choice label')
    out=bytearray(label.encode()+b'\0')
    for action in filter(None,(s.strip().lower() for s in effect.split(';'))):
        if action in ('right','wrong'): out.extend((1,2 if action=='right' else 3))
        else:
            m=re.fullmatch(r'go to (\d+)',action)
            if not m or not 1<=int(m[1])<=127: raise ValueError(f'unsupported choice effect: {action}')
            out.extend((2,1,int(m[1])-1))
    return bytes(out)

def performance(text, phrases, timed):
    words=text.split(); speed=38
    if words and words[0].lower() in ('slow','fast'):
        speed=50 if words.pop(0).lower()=='slow' else 8
    notes=keys(' '.join(words),phrases)
    return bytes((speed,))+notes if timed else notes

def setup(text):
    out=bytearray()
    for clause in text.lower().split(', '):
        if clause in ('beat start','beat stop'):
            out.extend((2,1,int(clause=='beat start')))
        elif re.fullmatch(r'tempo \d+',clause):
            value=int(clause.split()[1])
            if not 30<=value<=300: raise ValueError('tempo must be 30..300')
            out.extend(bytes((3,2))+struct.pack('<H',value))
        elif re.fullmatch(r'beats \d+',clause):
            value=int(clause.split()[1])
            if not 1<=value<=12: raise ValueError('beats must be 1..12')
            out.extend((2,3,value))
        else: raise ValueError(f'CoralFlower Setup not bound: {clause}')
    return bytes(out)

def has_dial_condition(fields):
    for tag,data in fields:
        if tag!=F['UNTIL']: continue
        at=0
        while at<len(data):
            size=data[at]
            if data[at+1]==3: return True
            at+=1+size
    return False

def compile_step(lesson, authored):
    kind=authored.kind.lower()
    if kind not in KINDS or authored.tags-FLAGS.keys(): raise ValueError('unsupported step kind or flag')
    fields=[]
    def put(tag,data): fields.append((F[tag],data))
    scenes=course_scenes(kind,authored.text,[(k,v) for k,v in authored.subs if k!='Robot'])
    for tag,values in scenes.items():
        for scene in values: put(tag,scene)
    if kind=='setup': put('SETUP',setup(authored.text))
    if kind=='wait': put('WAIT',wait(authored.text))
    if kind in ('play','echo'): put(kind.upper(),performance(authored.text,lesson.phrases,kind=='play'))
    seen=set()
    for name,text in authored.subs:
        if name in seen and name!='Hint': raise ValueError(f'duplicate {name}')
        seen.add(name)
        if name in ('Hint','Right','Wrong'): continue
        if name in ('OCT-','OCT+'): put('LEFT' if name=='OCT-' else 'RIGHT',answer(text))
        elif name=='Do': put('DO',moves(text,lesson.phrases))
        elif name=='Robot': robot_moves(text,lesson.phrases)
        elif name=='Until': put('UNTIL',b''.join(condition(s.strip()) for s in re.split(r'\band\b',text)))
        elif name=='Wait': put('WAIT',wait(text))
        elif name in ('Play','Echo','Lights','Follow'):
            put(name.upper(),performance(text,lesson.phrases,name=='Play'))
        elif name=='Keys' and text=='silent': put('SILENT',b'')
        elif name=='Page' and text.lower() in PAGES: put('PAGE',bytes((PAGES.index(text.lower()),)))
        else: raise ValueError(f'CoralFlower field not bound: {name}: {text}')
    # A readable target is authoritative. Its Do is guidance, never an extra click-count requirement.
    dial=has_dial_condition(fields)
    if dial:
        targets=[]
        for tag,data in fields:
            if tag!=F['UNTIL']: continue
            at=0
            while at<len(data):
                n=data[at]
                if data[at+1]==3: targets.append((data[at+2],data[at+3]))
                at+=n+1
        if len(targets)!=1: raise ValueError('one dial target per step is supported')
        page,encoder=targets[0]
        if 'Page' not in seen: put('PAGE',bytes((page,)))
        elif next(data for tag,data in fields if tag==F['PAGE'])!=bytes((page,)):
            raise ValueError('Page does not match the dial target')
        normalized=[]
        for tag,data in fields:
            if tag==F['DO']:
                if len(data)==3 and data[:2]==bytes((6,encoder)):
                    data=bytes((6,encoder,0))
                elif not (len(data)==9 and data[0] in (2,5) and 2<=encoder<=5 and
                          data[3:5]==bytes((6,encoder)) and data[5] in (1,255) and data[6]==8):
                    raise ValueError('Do must name the target encoder, optionally with a hold, direction and let go')
            normalized.append((tag,data))
        fields=normalized
    elif any(tag==F['DO'] and any(data[i]==6 for i in range(0,len(data),3)) for tag,data in fields):
        warnings.warn('Click-count gesture: no readable dial target supplied',UserWarning)
    return Step(KINDS[kind],sum(FLAGS[t] for t in authored.tags),tuple(fields))

def compile_course(paths,validator,credits=None):
    lessons=[Lesson(p) for p in paths]
    entries=read_credits(Path(credits),len(lessons)) if credits else []
    compiled=[]
    for i,lesson in enumerate(lessons,1):
        steps=[compile_step(lesson,s) for s in lesson.steps]
        steps.extend(credit_steps(entries,i,len(lessons)))
        compiled.append((lesson.number,lesson.title,steps))
    wire=write_transfer(compiled,b'','coral8.0.1')
    content=wire[32:32+struct.unpack_from('<I',wire,24)[0]]
    result=subprocess.run([str(validator)],input=struct.pack('<I',len(content))+content,
                          stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True,timeout=10)
    if result.stdout!=b'\1': raise ValueError('native C4 validation rejected the course')
    return content

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--validator',required=True,type=Path)
    p.add_argument('--credits',type=Path)
    p.add_argument('output',type=Path)
    p.add_argument('lessons',nargs='+',type=Path)
    a=p.parse_args()
    if a.output.suffix!='.tc4' or a.output.resolve() in [s.resolve() for s in a.lessons]: p.error('use a separate .tc4 development output')
    data=compile_course(a.lessons,a.validator.resolve(),a.credits)
    a.output.parent.mkdir(parents=True,exist_ok=True); a.output.write_bytes(data)
    print(f'{len(a.lessons)} lessons; {len(data)} bytes; native validation passed. Development C4 only, not installable yet.')
if __name__=='__main__': main()
