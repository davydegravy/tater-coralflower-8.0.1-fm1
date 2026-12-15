# SPDX-License-Identifier: GPL-3.0-only
"""Pack a lesson's optional ## Backing section into C4 setup operations."""
import re
import struct
from pathlib import Path

LANES=('kick','snare','clap','hat','open-hat','low-tom','mid-tom','high-tom','rim','bell','crash')
PARTS=('chords','bass','layer')
PITCH={'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}

# Same keys as the native validator. A saved patch can change a list number.
FACTORY={(int(part),name):int(key) for part,key,name in re.findall(
    r'CF4_FACTORY\((\d), (\d+), "([^"]+)"\)',Path(__file__).with_name('factory.inc').read_text())}

def sound_choices(args):
    if not any(':' in word for word in args):
        numbers=list(map(int,args))
        if len(numbers)!=3 or any(not 1<=v<=160 for v in numbers):
            raise ValueError('Give three sound numbers from 001 to 160')
        return 8,numbers
    names=[s.strip().upper() for s in ' '.join(args).split(',')]
    if len(names)!=3:
        raise ValueError('Separate three factory sounds with commas, e.g. FM6:CLAVINET, VA:PUNCH BASS, FM6:MARIMBA')
    keys=[]
    for i,name in enumerate(names):
        key=FACTORY.get((i%2,name))
        if key is None: raise ValueError(f'Unknown factory sound for {PARTS[i]}: {name}')
        keys.append(key)
    return 10,keys

def pitch(name):
    m=re.fullmatch(r'([a-g])([#b]?)(-?\d)',name)
    if not m: raise ValueError(f'Expected a pitch with octave, got {name}')
    note=12*(int(m[3])+1)+PITCH[m[1]]+{'':0,'#':1,'b':-1}[m[2]]
    if not 0<=note<=127: raise ValueError(f'Pitch outside MIDI range: {name}')
    return note

def packet(data):
    return bytes([len(data),*data])

def backing(path,kits):
    return backing_text(path.read_text(encoding='utf-8'),kits)

def backing_text(text,kits):
    settings={}
    patterns=[]
    rows=bytearray()
    seen=set()
    inside=False
    for raw in text.splitlines():
        line=raw.lower().strip()
        if line.startswith('## '):
            inside=line[3:].strip()=='backing'
            continue
        if not inside or not line or line.startswith(('<!--','```')): continue
        name,*args=line.split()
        if name in ('mute','sounds') and args and args[0] in ('a','b'):
            key=(name,args[0])
            if key in settings: raise ValueError(f'Duplicate {name} {args[0].upper()}')
            settings[key]=args[1:]
            continue
        if name in ('tempo','kit','swing','sounds','mix','song'):
            if name in settings or not args: raise ValueError(f'Duplicate or empty {name}')
            settings[name]=args
            continue
        if name=='pattern':
            if len(args)!=2 or len(patterns)>=2 or args[0]!='ab'[len(patterns)] or not 1<=int(args[1])<=8:
                raise ValueError('Use pattern A then optional B, each with 1 to 8 bars')
            patterns.append(int(args[1]))
            continue
        if not patterns: raise ValueError('Write pattern A before the backing rows')
        pat=len(patterns)-1
        if name in LANES and len(args)>=2:
            bars=''.join(args[1:]).split('|')
            if len(bars)!=patterns[pat] or not all(re.fullmatch('[x.]{16}',bar) for bar in bars):
                raise ValueError(f'{name} needs 16 x or . per bar, separated by |')
            data=bytearray([5,pat,LANES.index(name),int(args[0])])
            for bar in bars:
                mask=sum(1<<i for i,c in enumerate(bar) if c=='x')
                data.extend(struct.pack('<H',mask))
            key=(pat,name)
        elif name in PARTS and len(args)>=2:
            bar=int(args[0])-1
            if not 0<=bar<patterns[pat]: raise ValueError(f'Invalid bar for {name}')
            data=bytearray([6,pat,PARTS.index(name),bar])
            for token in args[1:]:
                m=re.fullmatch(r'(\d+):([^/]+)/(\d+)',token)
                if not m: raise ValueError(f'Use step:notes/length, got {token}')
                notes=[pitch(x) for x in m[2].split('+')]
                if len(notes)>6 or (name=='bass' and len(notes)!=1) or len(set(notes))!=len(notes):
                    raise ValueError(f'Invalid voicing: {token}')
                data.extend((int(m[1])-1,int(m[3]),len(notes),*notes))
            key=(pat,name,bar)
        else: raise ValueError(f'Unknown or incomplete backing row: {raw}')
        if key in seen: raise ValueError(f'Duplicate backing row: {raw}')
        seen.add(key)
        rows.extend(packet(data))
    if not patterns or not all(k in settings for k in ('tempo','kit','sounds','mix')):
        raise ValueError('Backing requires tempo, kit, sounds, mix and pattern A')
    tempo=int(' '.join(settings['tempo']))
    if not 30<=tempo<=300: raise ValueError('Backing tempo must be 30..300')
    mode,defaults=sound_choices(settings['sounds'])
    # Named triples are always explicit pattern rows. Keep the legacy header valid.
    sounds=defaults if mode==8 else [1,1,1]
    mix=list(map(int,settings['mix']))
    if len(mix)!=4: raise ValueError('Expected four levels')
    kit=kits.index(' '.join(settings['kit']))
    swing=int(' '.join(settings.get('swing',['0'])))
    order=['ab'.index(x) for x in ''.join(settings.get('song',[]))]
    if len(order)>32 or any(i>=len(patterns) for i in order):
        raise ValueError('Song needs up to 32 blocks using only the declared patterns')
    for pat,letter in enumerate(('a','b')):
        override=settings.get(('sounds',letter))
        if override is None and ('mute',letter) not in settings and (mode==8 or pat>=len(patterns)): continue
        if pat>=len(patterns): raise ValueError('Missing pattern '+letter.upper())
        op,choices=sound_choices(override) if override is not None else (mode,defaults)
        muted=settings.get(('mute',letter),[])
        tracks=PARTS+('drums',)
        if (('mute',letter) in settings and not muted) or len(set(muted))!=len(muted) or not set(muted)<=set(tracks):
            raise ValueError('Mute needs distinct track names: chords, bass, layer or drums')
        mask=sum(1<<tracks.index(track) for track in muted)
        rows.extend(packet([op,pat,mask,*choices]))
    header=[4,tempo&255,tempo>>8,kit,swing,*sounds,*mix,patterns[0],patterns[1] if len(patterns)>1 else 0,*order]
    return packet(header)+rows
