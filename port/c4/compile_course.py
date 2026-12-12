#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compile development C4 courses; output is NOT loadable by the tater4 firmware.

Uses the universal author, scene, phrase, credit and stream tools. The native
fit validator is the authority before any output file is written.
"""
from pathlib import Path
from decimal import Decimal
from bisect import bisect_left, bisect_right
from fx_values import VALUES, units
import edit_values
from backing import backing, LANES, pitch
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
from tater_sequence import phrase_keys, note_key, NOTE_OFFSETS, BLACK_KEYS, WHITE_KEYS
from tater_pack import BUTTONS, KNOBS
from tater_credits import read_credits
from tater_credit_cards import credit_steps

KINDS = dict(setup=0, card=1, big=2, strip=3, **{'strip top':4,'strip corner':5}, reply=6, wait=7, play=8, echo=9)
FX = {
    'filter': ('type','cutoff','resonance'), 'reverb': ('type','decay','mix'),
    'delay': ('time','feedback','mix'), 'distortion': ('drive','tone','level'),
    'chorus': ('rate','depth','mix'), 'phaser': ('rate','depth','mix'),
}
ENV_TARGETS=('linked','chord','bass','layer')
TRACKS=('chords','bass','layer','drums')
PAGES = ('home','metronome','bass','arp','arp pattern','arp feel','rhythm machine','fx',
         *('fx '+name for name in FX),'sel','env',*('env '+name for name in ENV_TARGETS),*edit_values.PAGES,
         'sequencer','tracks',*('track '+name for name in TRACKS),'song','drum grid a','drum grid b',
         *(f'{track} grid {pat}' for track in TRACKS[:3] for pat in 'ab'))
SEL_TYPES=('none','major','minor','diminished','augmented','sus2','sus4','power')
SEL_ADDS=('none','7','maj7','6','add9','9','maj9','6/9','add2','add4','11','13',
          '7 add11','maj7#11','7b9','7#9','add11','dim7','maj13')
INVERSIONS=('auto','root','1st','2nd','3rd')
BASS_TONES=('root','2nd tone','3rd tone','4th tone','5th tone','6th tone')
# SELECT and KIT follow their displayed order. Disambiguate the two MathRock entries.
RHYTHMS = ('pop','funk','hiphop','lo-fi','house','garage','techno','break','jungle','dnb',
           'breakcore','jersey','hyperpop','drill','grime','halftime','amapiano','baile','dembow',
           'poprock','tamborzao','mathrock 5/4','mathrock 7/4')
KITS = ('x lo-fi','x club','x deep','x live','x tech','x break','std','808','909','tight','boom','lo-fi','hand','crush')
ARP_MODES = ('up','down','inclusive','exclusive','random','order','repeat','strum up','strum down')
ARP_RATES = ('1/1','1/2','1/4','1/4t','1/8','1/8t','1/16','1/16t','1/32')
COMPARISONS = ('above','below','is','is not','at least','at most')
STRUM_BASE = 256  # K4 milliseconds occupy a separate range from note divisions.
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

def robot_moves(text,phrases,*,take=False):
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
                if op==1 and key in (0,1,2,3,4,5,6,8,9,10,11,12): pass
                elif take and op==1 and key==13: pass
                elif op==2 and key in (2,3,4,5,6,8,10,11): pass
                elif op in (3,4,5,8,10): pass
                elif op==6 and key<7 and count: pass
                else: raise ValueError(f'Robot needs a concrete supported gesture: {clause}')
            out.extend(seq)
    return bytes(out)

def wait(text):
    absolute=re.fullmatch(r'until bar ([1-9][0-9]{0,4})',text,re.I)
    if absolute:
        bar=int(absolute[1])
        if bar>65535: raise ValueError('Bar must be in 1..65535')
        return struct.pack('<BH',5,bar)
    if text.lower() in ('until','until song ends'):
        return bytes((3 if text.lower()=='until' else 4,0,0))
    m=re.fullmatch(r'(\d+(?:\.\d+)?) (seconds?|beats?|bars?)',text,re.I)
    if not m: raise ValueError(f'unsupported Wait: {text}')
    unit=m[2].lower(); kind=0 if unit.startswith('second') else 1 if unit.startswith('bar') else 2
    amount=Decimal(m[1])
    if kind==0: amount*=100
    elif amount!=int(amount):
        # Eight subdivisions use whole pulses even in a one-beat bar.
        kind+=5
        amount*=8
    if not 1<=amount<=65535 or amount!=int(amount):
        raise ValueError('Use hundredths of a second or eighths of a beat or bar within range')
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

def fx_condition(value):
    effect,_,rest=value.partition(' ')
    page=PAGES.index('fx '+effect)
    if rest in ('on','off'):
        return (page,2,int(rest=='on')),2
    field,_,goal=rest.partition(' ')
    encoder=1 if field=='position' else 3+FX[effect].index(field)
    if field=='type':
        names=('room','hall','plate') if effect=='reverb' else ('lpf','bpf','hpf')
        if goal in ('low pass','band pass','high pass') and effect=='filter':
            goal=names[('low pass','band pass','high pass').index(goal)]
        return (page,encoder,names.index(goal)),2
    m=re.fullmatch(r'(?:(above|below|is not|is|at least|at most) )?([0-9]{1,5}(?:\.[0-9]{1,3})?) ?(%|ms|hz|khz)?',goal)
    if not m: raise ValueError(f'Invalid FX target: {value}')
    op=m[1] or 'is'
    if field in ('cutoff','rate','time'):
        labels=VALUES[effect]
        x=units(effect,m[2],m[3])
        left,right=bisect_left(labels,x),bisect_right(labels,x)
        if op in ('is','is not'):
            if left==right: raise ValueError(f'No matching FX label: {value}')
            v=left | ((right-1)<<8)
        elif op in ('above','at least'):
            v=right if op=='above' else left
            op='at least'
        else:
            v=(left if op=='below' else right)-1
            op='at most'
        if v<0 or (op in ('at least','at most') and v>=len(labels)):
            raise ValueError(f'Unreachable FX target: {value}')
    else:
        if m[3] and (m[3]!='%' or field=='position'): raise ValueError(f'Wrong unit: {value}')
        v=int(m[2])
    return (page,encoder,v),COMPARISONS.index(op)

def env_time_ms(ms):
    """Index of a displayed duration, matching cf4_env_time at unit changes."""
    if not 0<=ms<=60000: raise ValueError('ENV duration must be 0 ms to 60 s')
    if ms<10: v=ms*10
    elif ms<1000: v=90+ms
    elif ms<10000: v=990+ms/10
    else: v=1890+ms/100
    if v!=int(v): raise ValueError('Use the precision shown on the ENV page')
    return int(v)

def env_target(value):
    rest=value[4:].replace('chord + bass','linked')
    if rest in ENV_TARGETS:
        return (PAGES.index('env'),0,ENV_TARGETS.index(rest)),2
    m=re.fullmatch(r'(linked|chord|bass|layer) (attack|decay|sustain|release) '
                   r'(?:(above|below|is not|is|at least|at most) )?([0-9]{1,5}(?:\.[0-9]{1,4})?) ?(ms|s|%)',rest)
    if not m: raise ValueError(f'Unknown envelope target: {value}')
    encoder=2+('attack','decay','sustain','release').index(m[2])
    if encoder==4:
        if m[5]!='%' or not m[4].isdigit(): raise ValueError('Use a whole percentage for sustain')
        v=int(m[4])
        if v>100: raise ValueError('Sustain must be 0% to 100%')
    else:
        if m[5]=='%': raise ValueError('Use ms or s for envelope times')
        v=env_time_ms(Decimal(m[4])*(1000 if m[5]=='s' else 1))
    return (PAGES.index('env '+m[1]),encoder,v),COMPARISONS.index(m[3] or 'is')

def sel_target(value):
    page=PAGES.index('sel')
    if value.startswith('sel button '):
        return page,0,note_key(value[11:])<<8
    _,key,field,label=value.split(' ',3)
    controls={'type':(2,SEL_TYPES),'add':(3,SEL_ADDS),'inversion':(4,INVERSIONS),'bass':(5,BASS_TONES)}
    if field not in controls: raise ValueError(f'Unknown SEL control: {field}')
    encoder,labels=controls[field]
    return page,encoder,(note_key(key)<<8) | labels.index(label)

def pitch_class(note):
    return (NOTE_OFFSETS[note[0].upper()]+{'':0,'#':1,'b':-1}[note[1:]])%12

def chord_target(value):
    match=re.fullmatch(r'chord ([a-g][#b]?)(\S*)(?: inversion (root|1st|2nd|3rd))?(?: bass ([a-g][#b]?))?',value)
    if not match: raise ValueError(f'Invalid played chord: {value}')
    root,suffix,inv,bass=match.groups()
    suffix=re.sub(r'\((add[249]|add11)\)$',r'\1',suffix)
    # Store the native form IDs. The player compares the resolved interval
    # mask after quantization, including the register of added tones.
    forms={'':('major','none'),'m':('minor','none'),'dim':('diminished','none'),
           'dim7':('diminished','dim7'),'aug':('augmented','none'),
           'sus2':('sus2','none'),'sus4':('sus4','none'),'5':('power','none')}
    for add in SEL_ADDS[1:]:
        if add!='dim7' and ' ' not in add:
            forms[add]=('major',add)
            forms['m'+add]=('minor',add)
    if suffix not in forms: raise ValueError(f'Unsupported chord: {value}')
    kind,add=forms[suffix]
    return bytes((6,11,pitch_class(root),SEL_TYPES.index(kind),SEL_ADDS.index(add),
                  INVERSIONS.index(inv)-1 if inv else 255,pitch_class(bass) if bass else 255))

def grid_positions(items,notes=False):
    seen=set()
    for item in items.split():
        cell,sep,label=item.partition(':')
        if not re.fullmatch(r'[1-9]|1[0-6]',cell) or bool(sep)!=notes:
            raise ValueError('Use steps 1..16, adding :pitch for notes')
        if cell in seen: raise ValueError('Duplicate grid step '+cell)
        seen.add(cell)
        yield int(cell)-1,label
    if not seen: raise ValueError('List at least one grid step')

def condition(text):
    names={'major selected':1,'major played':2,'playing':4,'stopped':5,
           'major without bass':7,'major with octave bass':8,'arp latched':9}
    if text.lower() in names: return bytes((1,names[text.lower()]))
    value=text.lower()
    drum=re.fullmatch(r'record drum ([ab]) ([a-z-]+) ([1-9][0-9]{0,2}) hits?',value)
    if drum:
        return bytes((5,20,'ab'.index(drum[1]),3,int(drum[3]),LANES.index(drum[2])))
    count=re.fullmatch(r'drum ([ab]) ([a-z-]+) at least ([1-9][0-9]{0,2}) hits?',value)
    if count:
        return bytes((4,21,PAGES.index('drum grid '+count[1]),LANES.index(count[2]),int(count[3])))
    count=re.fullmatch(r'(chords|bass|layer) ([ab]) at least ([1-9][0-9]?) events?',value)
    if count:
        return bytes((4,21,PAGES.index(f'{count[1]} grid {count[2]}'),255,int(count[3])))
    take=re.fullmatch(r'record (chords|bass|layer) ([ab]) ([1-9][0-9]?) events?',value)
    if take:
        return bytes((4,20,'ab'.index(take[2]),TRACKS.index(take[1]),int(take[3])))
    if value.startswith('chord ') and not value.startswith('chord sound '):
        # Preserve the conventional distinction between CM7 and Cm7.
        symbol=re.sub(r'^([a-gA-G][#b♯♭]?)M(?=7|9|13)',r'\1maj',text[6:])
        return chord_target('chord '+symbol.lower().replace('♯','#').replace('♭','b'))
    drum=re.fullmatch(r'drum ([ab]) bar ([1-8]) ([a-z-]+) steps (.+) (on|off)',value)
    if drum:
        mask=sum(1<<i for i,_ in grid_positions(drum[4]))
        return struct.pack('<BBBBBHB',7,18,PAGES.index('drum grid '+drum[1]),
                           LANES.index(drum[3]),int(drum[2])-1,mask,drum[5]=='on')
    notes=re.fullmatch(r'(chords|bass|layer) ([ab]) bar ([1-8]) notes (.+)',value)
    if notes:
        targets=bytearray([255]*16)
        for i,label in grid_positions(notes[4],True): targets[i]=pitch(label)
        page=PAGES.index(f'{notes[1]} grid {notes[2]}')
        return bytes((19,19,page,int(notes[3])-1))+targets
    cell=re.fullmatch(r'(chords|bass|layer) ([ab]) bar ([1-8]) step ([1-9]|1[0-6])(?: (note|chord|length) (\S+))?',value)
    if cell:
        track,pat,bar,step,kind,label=cell.groups()
        page=PAGES.index(f'{track} grid {pat}')
        pos=(int(bar)-1)*16+int(step)-1
        if kind=='note': return bytes((4,16,page,pos,pitch(label)))
        if kind=='chord':
            if track=='bass': raise ValueError('Bass writes a single note')
            chord=condition('chord '+text.split()[-1])
            return bytes((6,16,page,pos))+chord[2:5]
        if kind=='length':
            if not label.isdecimal() or not 1<=int(label)<=128-pos: raise ValueError('Invalid step length')
            return bytes((6,3,page,2,2,int(label),pos))
        return bytes((6,3,page,0,2,pos+1,0))
    lane=re.fullmatch(r'drum ([ab]) lane ([a-z-]+)',value)
    if lane:
        return bytes((3,14,PAGES.index('drum grid '+lane[1]),LANES.index(lane[2])))
    hit=re.fullmatch(r'drum ([ab]) bar ([1-8]) ([a-z-]+) step ([1-9]|1[0-6]) (on|off)',value)
    if hit:
        return bytes((6,15,PAGES.index('drum grid '+hit[1]),LANES.index(hit[3]),
                      int(hit[2])-1,int(hit[4])-1,int(hit[5]=='on')))
    if re.fullmatch(r'pattern playing [a-j]',value):
        return bytes((2,12,ord(value[-1])-ord('a')))
    if value.startswith('song order '):
        order=value.split()[2:]
        if order==['empty']: order=[]
        if len(order)>32 or any(x not in ('a','b') for x in order):
            raise ValueError('Song order needs up to 32 A or B blocks, or empty')
        return bytes((1+len(order),17,*('ab'.index(x) for x in order)))
    if re.fullmatch(r'song playing [1-9][0-9]?',value):
        return bytes((2,13,int(value.split()[-1])))
    if value.startswith('rhythm playing ') and value[15:] in RHYTHMS:
        return bytes((2,10,RHYTHMS.index(value[15:])))
    if value=='knob 2 says d': value='key d'
    if value.startswith('page ') and value[5:] in PAGES:
        return bytes((2,6,PAGES.index(value[5:])))
    comparison=2
    numeric=re.fullmatch(r'(tempo|beats|metronome level|bass level|bass octave|arp (?:octave|tempo|gate|swing)|rhythm (?:volume|tempo|swing)|track (?:chords|bass|layer|drums) volume) '
                         r'(above|below|is not|is|at least|at most) ([+-]?[0-9]+%?)',value)
    if numeric:
        comparison=COMPARISONS.index(numeric[2])
        value=numeric[1]+' '+numeric[3]
    target=None
    algorithms=('top lock','top','side lock','side')
    if re.fullmatch(r'drum [ab] bar [1-8]',value):
        target=(PAGES.index('drum grid '+value[5]),0,int(value[-1]))
    elif re.fullmatch(r'pattern (?:[a-j]|song)',value):
        target=(PAGES.index('sequencer'),0,10 if value.endswith('song') else ord(value[-1])-ord('a'))
    elif re.fullmatch(r'song slot [1-9][0-9]?',value):
        target=(PAGES.index('song'),1,int(value.split()[-1]))
    elif value.startswith('track ') and value[6:] in TRACKS:
        target=(PAGES.index('tracks'),1,TRACKS.index(value[6:]))
    elif re.fullmatch(r'track (chords|bass|layer|drums) (volume [0-9]{1,3}%?|mute (on|off))',value):
        name,control,amount=value.rsplit(' ',2)
        target=(PAGES.index(name),2,int(amount.rstrip('%'))) if control=='volume' else (
                PAGES.index(name),5,int(amount=='on'))
    elif value.startswith('edit '):
        target,comparison=edit_values.target(value,PAGES,COMPARISONS)
    elif value.startswith('env '):
        target,comparison=env_target(value)
    elif value.startswith('sel '):
        target=sel_target(value)
    elif value.startswith('fx ') and value[3:] in FX:
        target=(PAGES.index('fx'),0,tuple(FX).index(value[3:]))
    elif value.partition(' ')[0] in FX:
        target,comparison=fx_condition(value)
    elif value.startswith('rhythm ') and value[7:] in RHYTHMS:
        target=(6,0,RHYTHMS.index(value[7:]))
    elif value.startswith('rhythm kit ') and value[11:] in KITS:
        target=(6,2,KITS.index(value[11:]))
    elif re.fullmatch(r'rhythm (volume|swing) [0-9]{1,3}%?',value):
        target=(6,3 if value.split()[1]=='volume' else 5,int(value.split()[2].rstrip('%')))
    elif re.fullmatch(r'rhythm tempo [0-9]{1,3}',value):
        target=(6,4,int(value.split()[2]))
    elif value=='rhythm swing off':
        target=(6,5,0)
    elif value in ('arp page pattern','arp page feel'):
        target=(3,0,int(value.endswith('feel')))
    elif value in ('arp on','arp off'):
        target=(4,2,int(value.endswith(' on')))
    elif value.startswith('arp mode ') and value[9:] in ARP_MODES:
        target=(4,3,ARP_MODES.index(value[9:]))
    elif value.startswith('arp rate ') and value[9:] in ARP_RATES:
        target=(4,5,ARP_RATES.index(value[9:]))
    elif re.fullmatch(r'arp octave [1-4]',value):
        target=(4,4,int(value[-1]))
    elif re.fullmatch(r'arp strum [0-9]{1,3} ms',value):
        target=(4,5,STRUM_BASE+int(value.split()[2]))
    elif re.fullmatch(r'arp tempo [0-9]{1,3}',value):
        target=(5,2,int(value.split()[2]))
    elif re.fullmatch(r'arp (gate|swing) [0-9]{1,3}%?',value):
        target=(5,3 if value.split()[1]=='gate' else 4,int(value.split()[2].rstrip('%')))
    elif value in ('arp latch on','arp latch off'):
        target=(5,5,int(value.endswith(' on')))
    elif re.fullmatch(r'(bass|octaver) (on|off)',value):
        target=(2,2 if value.startswith('bass ') else 5,int(value.endswith(' on')))
    elif re.fullmatch(r'bass octave [+-]?[0-2]',value):
        target=(2,4,int(value.split()[2]))
    elif re.fullmatch(r'bass level [0-9]{1,3}%?',value):
        target=(2,3,int(value.split()[2].rstrip('%')))
    elif value.startswith('algorithm ') and value[10:] in algorithms:
        target=(0,1,algorithms.index(value[10:]))
    elif value in ('destination sequencer','destination rhythm machine'):
        target=(1,0,int(value.endswith('rhythm machine')))
    elif re.fullmatch(r'layer sound [0-9]{1,3}',value):
        target=(PAGES.index('edit layer'),6,int(value.split()[2]))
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
        return bytes((6,3,page,encoder,comparison))+struct.pack('<h',v)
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

def fx_setup(text):
    """One ordered chain. Resolve units with the existing native display tables."""
    chain=bytearray([9])
    seen=set()
    if text!='off':
        for clause in text.split(','):
            words=re.sub(r'(?<=\d)\s+(?=khz|hz|ms|%)','',clause).split()
            if len(words)!=4 or words[0] not in FX:
                raise ValueError('Use fx followed by each effect and its three knob values')
            effect=words[0]
            if effect in seen: raise ValueError('Duplicate effect '+effect)
            seen.add(effect)
            chain.append(tuple(FX).index(effect))
            for field,label in zip(FX[effect],words[1:]):
                (_,_,value),op=fx_condition(f'{effect} {field} {label}')
                if op!=2: raise ValueError('FX setup needs exact values')
                if field in ('cutoff','rate','time'): value&=255 # first matching detent
                if value>100: raise ValueError(f'Invalid {effect} {field}: {label}')
                chain.append(value)
    return bytes([len(chain)])+chain

def setup(text):
    if text.lower().startswith('fx '): return fx_setup(text[3:].strip().lower())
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
    if kind=='setup':
        if authored.text.lower()=='backing':
            if authored.n!=1: raise ValueError('Backing must be the first lesson step')
            put('SETUP',backing(lesson.path,KITS))
        else: put('SETUP',setup(authored.text))
    if kind=='wait': put('WAIT',wait(authored.text))
    if kind in ('play','echo'): put(kind.upper(),performance(authored.text,lesson.phrases,kind=='play'))
    seen=set()
    for name,text in authored.subs:
        if name in seen and name!='Hint': raise ValueError(f'duplicate {name}')
        seen.add(name)
        if name in ('Hint','Right','Wrong'): continue
        if name in ('OCT-','OCT+'): put('LEFT' if name=='OCT-' else 'RIGHT',answer(text))
        elif name=='Do': put('DO',moves(text,lesson.phrases))
        elif name=='Robot': robot_moves(text,lesson.phrases,take=dict(authored.subs).get('Until','').lower().startswith('record '))
        elif name=='Until': put('UNTIL',b''.join(condition(s.strip()) for s in re.split(r'\band\b',text)))
        elif name=='Wait': put('WAIT',wait(text))
        elif name in ('Play','Echo','Lights','Follow'):
            put(name.upper(),performance(text,lesson.phrases,name=='Play'))
        elif name=='Keys' and text=='silent': put('SILENT',b'')
        elif name=='Page' and text.lower() in PAGES: put('PAGE',bytes((PAGES.index(text.lower()),)))
        else: raise ValueError(f'CoralFlower field not bound: {name}: {text}')
    arranging=False
    # Tie a guided write to its track page and a fresh key tap. Drum keys
    # map directly to steps. Pitched keys resolve against live chord settings.
    for tag,data in tuple(fields):
        if tag!=F['UNTIL']: continue
        at=0
        while at<len(data):
            op=data[at+1:at+1+data[at]]
            at+=len(op)+1
            if op[0]==20:
                page=bytes((PAGES.index('track '+TRACKS[op[2]]),))
                if (len(data)!=len(op)+1 or dict(fields).get(F['DO'])!=bytes((1,13,0)) or
                    seen-{'Do','Until','Robot','Page','Hint'} or
                    kind not in ('card','big','strip','strip top','strip corner')):
                    raise ValueError('A take needs Do: press REC and one recording target')
                if 'Page' not in seen: put('PAGE',page)
                elif dict(fields)[F['PAGE']]!=page: raise ValueError('Wrong track for recording')
                continue
            if op[0] in (18,19,21):
                if (len(data)!=len(op)+1 or seen-{'Until','Robot','Page','Hint'} or
                    kind not in ('card','big','strip','strip top','strip corner')):
                    raise ValueError('A grid set needs one Until, with optional Page, Hint and Robot')
                if 'Page' not in seen: put('PAGE',op[1:2])
                elif dict(fields)[F['PAGE']]!=op[1:2]: raise ValueError('Wrong track grid')
                continue
            if op[0]==17:
                action=dict(fields).get(F['DO'],b'')
                page=bytes((PAGES.index('song'),))
                if (len(data)!=len(op)+1 or 'Keys' in seen or len(action)!=3 or
                    not (action in (bytes((3,1,0)),bytes((3,3,0)),bytes((1,3,0))) or
                         (action[0]==6 and action[1] in (2,3) and action[2] in (1,255)))):
                    raise ValueError('Song order needs one A/B tap, SEL press or directed KNOB 1/2 turn')
                if 'Page' not in seen: put('PAGE',page)
                elif dict(fields)[F['PAGE']]!=page: raise ValueError('Song order needs the Song page')
                arranging=True
                continue
            if op[0] not in (14,15,16): continue
            action=dict(fields).get(F['DO'],b'')
            if len(action)!=3 or action[0]!=3 or 'Keys' in seen:
                raise ValueError('A guided write needs a single key tap')
            if op[0]!=16:
                key=BLACK_KEYS[op[2]] if op[0]==14 else WHITE_KEYS[op[4]]
                if action[1]!=key: raise ValueError('Tap the matching drum or step key')
            if 'Page' not in seen: put('PAGE',op[1:2])
            elif dict(fields)[F['PAGE']]!=op[1:2]: raise ValueError('Wrong track grid')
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
    elif not arranging and any(tag==F['DO'] and any(data[i]==6 for i in range(0,len(data),3)) for tag,data in fields):
        warnings.warn('Click-count gesture: no readable dial target supplied',UserWarning)
    return Step(KINDS[kind],sum(FLAGS[t] for t in authored.tags),tuple(fields))

def song_change(order,action,goal):
    # Check the entire result, independent of the user's current slot.
    kind,control,amount=action
    if kind==3: return goal==order+bytes((int(control==3),))
    direction=1 if amount==1 else -1
    for i,block in enumerate(order):
        rest=order[:i]+order[i+1:]
        if kind==1:
            if rest==goal: return True
        elif control==2:
            if block+direction in (0,1) and rest[:i]+bytes((block+direction,))+rest[i:]==goal: return True
        elif order!=goal:
            for j in range(i+direction,len(order) if direction>0 else -1,direction):
                if rest[:j]+bytes((block,))+rest[j:]==goal: return True
    return False

def check_grids(steps):
    if not steps: return
    header=dict(steps[0].fields).get(F['SETUP'],b'')
    bars=header[13:15] if header[1:2]==bytes([4]) else b''
    order=header[15:1+header[0]] if bars else b''
    occupied=set()
    events=[[0,0,0] for _ in range(2)]
    at=1+header[0] if bars else len(header)
    while at<len(header):
        row=header[at+1:at+1+header[at]]
        if row[0]==5 and any(row[4:]):
            occupied.add((row[1],3+row[2]))
        if row[0]==6:
            occupied.add((row[1],row[2]))
            j=4
            while j<len(row):
                events[row[1]][row[2]]+=1
                j+=3+row[j+2]
        at+=1+header[at]
    for step in steps:
        fields=dict(step.fields)
        pages=[(p,1) for p in fields.get(F['PAGE'],b'')]
        data=fields.get(F['UNTIL'],b'')
        while data:
            op,data=data[1:data[0]+1],data[1+data[0]:]
            if op[0] in (20,21):
                if op[0]==20:
                    pat,track,count=op[1:4]
                    if track==3: track+=op[4]
                    if (pat,track) in occupied:
                        raise ValueError('Leave the recording track or drum lane empty in the backing')
                else:
                    grid=op[1]-PAGES.index('drum grid a')
                    pat,track,count=grid%2,3+op[2] if grid<2 else grid//2-1,op[3]
                if not bars or count>16*bars[pat]:
                    raise ValueError('Count exceeds the steps in this backing pattern')
                occupied.add((pat,track))
                if track<3:
                    events[pat][track]=max(events[pat][track],count)
                    if sum(events[pat])>96: raise ValueError('Count exceeds the pattern event budget')
                continue
            if op[0]==17:
                if not bars or any(not bars[x] for x in op[1:]):
                    raise ValueError('Song order needs matching lesson backing patterns')
                if not song_change(order,fields[F['DO']],op[1:]):
                    raise ValueError('This action cannot produce the requested song order')
                order=op[1:]
                continue
            if op[0] not in (3,6,14,15,16,18,19): continue
            bar=1
            if op[0] in (15,18): bar=op[3]+1
            elif op[0]==16: bar=op[2]//16+1
            elif op[0]==19: bar=op[2]+1
            if op[0]==3:
                if op[1]>=PAGES.index('chords grid a'):
                    pos=op[4]-1 if op[2]==0 else op[5]
                    bar=pos//16+1
                    if op[2]==2 and (not bars or pos+op[4]>16*bars[(op[1]-PAGES.index('chords grid a'))%2]):
                        raise ValueError('Length exceeds the lesson backing pattern')
                else: bar=op[4]
            pages.append((op[1],bar))
        for page,bar in pages:
            index=page-PAGES.index('drum grid a')
            if 0<=index<8 and (not bars or bar>bars[index%2]):
                raise ValueError('Track grid needs a matching lesson backing pattern and bar')

def compile_course(paths,validator,credits=None,*,independent=False):
    lessons=[Lesson(p) for p in paths]
    entries=read_credits(Path(credits),len(lessons)) if credits else []
    compiled=[]
    for i,lesson in enumerate(lessons,1):
        if lesson.number<1 or (not independent and lesson.number!=i):
            raise ValueError(f'{lesson.path}: expected Lesson {i}. Use --independent to number files in pack order.')
        if not lesson.title or not lesson.title.isascii() or not lesson.title.isprintable():
            raise ValueError(f'{lesson.path}: use a printable ASCII lesson title')
        if not lesson.steps: raise ValueError(f'{lesson.path}: no numbered steps under ## Steps')
        steps=[]
        for s in lesson.steps:
            try:
                steps.append(compile_step(lesson,s))
            except (ValueError,KeyError,IndexError,OverflowError,struct.error) as exc:
                raise ValueError(f'{lesson.path}:{s.line} (step {s.n}): {exc}') from exc
        try:
            check_grids(steps)
            steps.extend(credit_steps(entries,i,len(lessons)))
        except ValueError as exc:
            raise ValueError(f'{lesson.path}: {exc}') from exc
        if len(steps)>127: raise ValueError(f'{lesson.path}: at most 127 steps including credits')
        compiled.append((i,lesson.title,steps))
    wire=write_transfer(compiled,b'','coral8.0.1')
    content=wire[32:32+struct.unpack_from('<I',wire,24)[0]]
    result=subprocess.run([str(validator)],input=struct.pack('<I',len(content))+content,
                          stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True,timeout=10)
    if result.stdout!=b'\1':
        detail='native C4 validation rejected the course'
        # The UI validator reports the first rejected record across lessons.
        match=re.search(rb'bad step (\d+)',result.stderr)
        if match:
            number=int(match[1])
            for lesson,(_,_,steps) in zip(lessons,compiled):
                if number<=len(steps):
                    if number<=len(lesson.steps):
                        s=lesson.steps[number-1]
                        detail=f'{lesson.path}:{s.line} (step {s.n}): {detail}. Check the controls, targets and jumps.'
                    else: detail=f'{lesson.path}: {detail} in contributor credits'
                    break
                number-=len(steps)
        raise ValueError(detail)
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
