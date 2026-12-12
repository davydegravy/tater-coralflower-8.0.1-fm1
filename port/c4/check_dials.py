#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import subprocess
import sys
import tempfile
from compile_course import compile_course, SCALES, CLICKS, ARP_MODES, ARP_RATES, SEL_TYPES, SEL_ADDS, condition
from pack_course import envelope
from fx_values import VALUES, units
import edit_values
root=Path(__file__).resolve().parents[2]
validator=Path(sys.argv[1]).resolve()
course=root/'build/parity/dials.tc4'
course.write_bytes(compile_course([root/'port/c4/examples/01-tempo.md'],validator))
with tempfile.TemporaryDirectory(prefix='cf4-dials-') as tmp:
    bad=Path(tmp)/'01-bad.md'
    for target in ('tempo 29','tempo 301','metronome level 101','beats 8','quantize other','metronome level 51','click noise','glide 10 ms','scale other','tempo 120 and tempo 130','algorithm unknown','bass sound 000','chord sound 161','destination unknown','bass level 101%','bass octave -3','bass maybe','octaver 2',
                   'arp mode loop','arp rate 1/12','arp octave 5','arp tempo 301','arp swing 76%',
                   'arp gate 72%','arp latch yes','arp strum 4 ms','arp strum 41 ms','arp page gate',
                   'arp swing above 75%','arp gate below 20','tempo above 300','bass octave below -2',
                   'layer sound 000','layer sound 161','edit bass fm6 glo page 4','edit chord va mod page 9',
                   'edit layer va mod 9 glide above 1463 ms','edit layer fm6 glo 4 priority first',
                   'edit chord va os1 1 noise pink','edit layer va os4 2 dens above 100%',
                   'edit chord fm6 op1 3 detune -8','edit bass fm6 glo 1 algo 0','edit layer va mod 9 src LFO1',
                   'edit chord va flt 1 cut above 16 kHz','edit chord va flt 1 res 110%','edit chord va flt page 0',
                   'edit bass va mod 1 dst drums','edit layer fm6 pit page 3','edit chord fm6 glo 1 feedback above 7',
                   'env chord sustain above 100%','env linked decay below 0 ms','env bass attack 0.01 ms',
                   'env chord sustain 1 s','env layer release 61 s','env chord attack 25%','env drums',
                   'sel button F#5','sel button C4','sel C#5 type Flat','sel C#5 add 8','sel C#5 inversion 4th',
                   'sel C#5 bass 7th tone','chord H7','chord Dm7 inversion Auto','chord Am7 bass 3rd',
                   'fx echo','filter cutoff 1 kHz','filter cutoff above 20 kHz','filter type Room',
                   'reverb position 7','reverb mix 101%','delay time 5 Hz','delay time below 16 ms',
                   'distortion mix 20%','chorus rate 0.085 Hz','phaser rate 600 Hz','filter type above 0',
                   'arp mode above 2','arp rate at least 1/8','metronome level above 100'):
        bad.write_text('# Lesson 1: Bad\n## Steps\n1. **Card:** Target\n   - **Until:** '+target+'\n')
        try: compile_course([bad],validator)
        except ValueError: pass
        else: raise AssertionError(target)
    for gesture in ('hold REC, turn KNOB 1 left, let go','hold SEQ, turn KNOB 1 left, let go',
                    'hold LFO, turn KNOB 1 left','hold LFO, turn KNOB 2 left, let go'):
        bad.write_text('# Lesson 1: Bad\n## Steps\n1. **Card:** Target\n   - **Do:** '+gesture+'\n   - **Until:** bass Off\n')
        try: compile_course([bad],validator)
        except ValueError: pass
        else: raise AssertionError(gesture)
native=Path(sys.argv[2]).resolve()
extra=subprocess.check_output([native,'--extra-labels'],text=True,timeout=5).splitlines()
assert len(extra)==128
for row in extra:
    i,label,ms=row.lower().split('|')
    i=int(i)
    _,lo,span=edit_values._indices(edit_values.MORPH,label)
    assert lo<=i<=lo+span and span<=31,row
    _,lo,span=edit_values._indices('glide',ms+' ms' if i else 'off')
    assert lo<=i<=lo+span and span<=15 and (i==0 or lo>0),row
columns=subprocess.check_output([native,'--edit-labels'],text=True,timeout=5).splitlines()
assert len(columns)==sum(bool(c) for rows in edit_values.COLUMNS.values() for row in rows for c in row)
for row in columns:
    sec,pg,k,label,limit,*values=row.lower().split('|')
    section=(edit_values.FM6+edit_values.VA)[int(sec)]
    name,domain=edit_values.COLUMNS[section][int(pg)][int(k)]
    assert name==label,(name,label)
    if values:
        for i,value in enumerate(values):
            op,lo,span=edit_values._indices(domain,value)
            assert op=='is' and lo<=i<=lo+span and span<=31,(label,value,i)
    else:
        count=domain+1 if isinstance(domain,int) else len(domain) if isinstance(domain,tuple) else (
            100 if domain=='note' else len(edit_values.SCALES[domain]))
        assert count==int(limit)+1,(label,limit)
with tempfile.TemporaryDirectory(prefix='cf4-edit-') as tmp:
    source=Path(tmp)/'01-panel.md'
    targets=[
        ('press EDIT','page edit'), ('tap C#5','page edit bass'), ('tap A#4','page edit bass fm6 glo'),
        ('turn KNOB 2','edit bass fm6 glo 1 feedback 7'), ('turn SELECT','edit bass fm6 glo page 2'),
        ('turn KNOB 1','edit bass fm6 glo 2 wave Sine'), ('tap F#3','page edit bass fm6 op1'),
        ('turn SELECT','edit bass fm6 op1 page 3'), ('turn KNOB 1','edit bass fm6 op1 3 detune -7'),
        ('tap D#5','page edit chord'), ('tap D#4','page edit chord va flt'),
        ('turn KNOB 1','edit chord va flt 1 cut above 1 kHz'), ('turn KNOB 2','edit chord va flt 1 res above 60%'),
        ('turn SELECT','edit chord va flt page 2'), ('turn KNOB 4','edit chord va flt 2 drive 100%'),
        ('tap F#5','page edit layer'), ('tap A#4','page edit layer va mod'),
        ('turn KNOB 1','edit layer va mod 1 src LFO1'), ('turn KNOB 2','edit layer va mod 1 dst Cut'),
        ('turn KNOB 3','edit layer va mod 1 amt above 30%'),
        ('turn SELECT','edit layer va mod page 9'), ('turn KNOB 1','edit layer va mod 9 voice Legato'),
        ('turn KNOB 2','edit layer va mod 9 glide above 100 ms'), ('turn KNOB 3','edit layer va mod 9 priority High'),
        ('tap F#3','page edit layer va os1'), ('turn KNOB 1','edit layer va os1 2 mode Morph'),
        ('turn SELECT','edit layer va os1 page 1'), ('turn KNOB 1','edit layer va os1 1 morph Saw'),
        ('turn SELECT','edit layer va os1 page 2'), ('turn KNOB 2','edit layer va os1 2 morph above 50%'),
        ('turn KNOB 2','edit layer va os1 2 color below 30%'), ('turn SELECT','edit layer va os1 page 1'),
        ('turn KNOB 1','edit layer va os1 1 noise Vinyl'), ('turn SELECT','edit layer va os1 page 2'),
        ('turn KNOB 2','edit layer va os1 2 dens above 50%'), ('turn KNOB 2','edit layer va os1 2 white shape 0%'),
        ('turn PRESETS','layer sound 001'), ('tap A#4','page edit layer fm6 glo'),
        ('turn SELECT','edit layer fm6 glo page 4'), ('turn KNOB 2','edit layer fm6 glo 4 glide 1463 ms'),
        ('turn KNOB 2','edit layer fm6 glo 4 glide Off'), ('press HOME','page home')]
    body=''.join(f'{i}. **Card:** Test {i}\n   - **Do:** {move}\n   - **Until:** {target}\n'
                 for i,(move,target) in enumerate(targets,1))
    body=body.replace('Test 4\n','Turn [KNOB2] for feedback.\n')
    source.write_text('# Lesson 1: EDIT\n## Steps\n'+body+f'{len(targets)+1}. **Card:** End\n   - **OCT+:** Finish\n')
    edit=Path(tmp)/'panel.tc4'
    edit.write_bytes(compile_course([source],validator))
    subprocess.run([native,'--edit',edit],check=True,timeout=30)
labels=subprocess.check_output([native,'--env-labels'],text=True,timeout=5).splitlines()
assert len(labels)==142
for row in labels:
    index,label=row.split('|')
    if label=='1 min+': label='60 s'
    assert int.from_bytes(condition('env chord attack '+label)[-2:],'little')==int(index),row
with tempfile.TemporaryDirectory(prefix='cf4-env-') as tmp:
    source=Path(tmp)/'01-panel.md'
    targets=[
        ('press ENV','page env'), ('turn SELECT','env Chord'), ('turn KNOB 1','env chord attack 120 ms'),
        ('turn KNOB 2','env chord decay below 10 ms'), ('turn KNOB 3','env chord sustain below 50%'),
        ('turn KNOB 4','env chord release 1.06 s'), ('turn SELECT','env Bass'),
        ('turn KNOB 3','env bass sustain at least 90%'), ('turn SELECT','env Layer'),
        ('turn KNOB 1','env layer attack 1.2 ms'), ('turn SELECT','env Chord + bass'),
        ('turn KNOB 3','env linked sustain 100%')]
    body=''.join(f'{i}. **Card:** Test {i}\n   - **Do:** {move}\n   - **Until:** {target}\n'
                 for i,(move,target) in enumerate(targets,1))
    body=body.replace('Test 3\n','Turn [KNOB1] to 120 ms.\n')
    source.write_text('# Lesson 1: ENV\n## Steps\n'+body+'13. **Card:** End\n   - **OCT+:** Finish\n')
    env=Path(tmp)/'panel.tc4'
    env.write_bytes(compile_course([source],validator))
    subprocess.run([native,'--env',env],check=True,timeout=30)
assert condition('chord B♭maj7')==condition('chord A#maj7')
assert condition('chord CM7')==condition('chord Cmaj7')!=condition('chord Cm7')
assert condition('chord D♭m(add9)')==condition('chord C#madd9')
for symbol,root_pc,kind,add in (
        ('Dm7',2,2,1), ('Gm7',7,2,1), ('B♭maj7',10,1,2), ('A',9,1,0), ('G',7,1,0),
        ('Cmaj7',0,1,2), ('Em7',4,2,1), ('Am7',9,2,1), ('Fmaj7',5,1,2), ('Fm',5,2,0),
        ('Cadd9',0,1,4), ('Cm(add9)',0,2,4), ('D♭m(add9)',1,2,4), ('G♭',6,1,0)):
    assert condition('chord '+symbol)==bytes((6,11,root_pc,kind,add,255,255)),symbol
assert condition('chord Dbmadd9')==condition('chord C#madd9')
assert condition('chord Cadd9')!=condition('chord C9')
with tempfile.TemporaryDirectory(prefix='cf4-sel-') as tmp:
    source=Path(tmp)/'01-panel.md'
    targets=[
        ('press SEL','page sel'), ('turn SELECT','sel button C#5'), ('turn KNOB 1','sel C#5 type Minor'),
        ('turn KNOB 2','sel C#5 add 7'), ('turn KNOB 3','sel C#5 inversion 1st'),
        ('turn KNOB 4','sel C#5 bass 2nd tone'), ('tap D4','chord Dm7 inversion 1st bass F'),
        ('tap D4','chord Dm7'), ('turn SELECT','sel button F3'), ('turn KNOB 3','sel F3 inversion Auto')]
    body=''.join(f'{i}. **Card:** Test {i}\n   - **Do:** {move}\n   - **Until:** {target}\n'
                 for i,(move,target) in enumerate(targets,1))
    body=body.replace('Test 2\n','Turn [SELECT] to the chord key.\n')
    source.write_text('# Lesson 1: SEL\n## Steps\n'+body+'11. **Card:** End\n   - **OCT+:** Finish\n')
    sel=Path(tmp)/'panel.tc4'
    sel.write_bytes(compile_course([source],validator))
    subprocess.run([Path(sys.argv[2]).resolve(),'--sel',sel,*SEL_TYPES,*SEL_ADDS],check=True,timeout=30)
# Compare every scaled knob position with the real display formatter.
seen=set()
for line in subprocess.check_output([native,'--fx-labels'],text=True,timeout=5).splitlines():
    name,index,label=line.lower().split('|')
    assert VALUES[name][int(index)]==units(name,*label.split()),line
    seen.add((name,int(index)))
assert len(seen)==sum(map(len,VALUES.values()))
with tempfile.TemporaryDirectory(prefix='cf4-fx-') as tmp:
    source=Path(tmp)/'01-panel.md'
    targets=[
        ('press FX','page fx'), ('turn SELECT','fx Filter'), ('turn KNOB 1','filter On'),
        ('turn KNOB 2','filter type HPF'), ('turn KNOB 3','filter cutoff 1.1 kHz'),
        ('turn KNOB 3','filter cutoff below 1100 Hz'), ('turn KNOB 4','filter resonance 25%'),
        ('turn ALGORITHM','filter position 3'), ('turn SELECT','fx Delay'),
        ('turn KNOB 2','delay time 16 ms'), ('turn KNOB 2','delay time is not 16 ms'),
        ('turn KNOB 3','delay feedback 30%'), ('turn KNOB 4','delay mix 20%'),
        ('turn SELECT','fx Reverb'), ('turn KNOB 2','reverb type Plate'),
        ('turn KNOB 3','reverb decay 60%'), ('turn KNOB 4','reverb mix 25%'),
        ('turn SELECT','fx Distortion'), ('turn KNOB 2','distortion drive 41%'),
        ('turn KNOB 3','distortion tone 51%'), ('turn KNOB 4','distortion level 69%'),
        ('turn SELECT','fx Chorus'), ('turn KNOB 1','chorus On'), ('turn KNOB 2','chorus rate 0.63 Hz'),
        ('turn KNOB 3','chorus depth 50%'), ('turn KNOB 4','chorus mix 51%'),
        ('turn SELECT','fx Phaser'), ('turn KNOB 1','phaser On'), ('turn KNOB 2','phaser rate 0.10 Hz'),
        ('turn KNOB 3','phaser depth 61%'), ('turn KNOB 4','phaser mix 61%'), ('turn KNOB 1','phaser Off')]
    body=''.join(f'{i}. **Card:** Test {i}\n   - **Do:** {move}\n   - **Until:** {target}\n'
                 for i,(move,target) in enumerate(targets,1))
    body=body.replace('Test 5\n','Turn [KNOB3] to 1.1 kHz.\n')
    source.write_text('# Lesson 1: FX\n## Steps\n'+body+'33. **Card:** End\n   - **OCT+:** Finish\n')
    fx=Path(tmp)/'panel.tc4'
    fx.write_bytes(compile_course([source],validator))
    subprocess.run([native,'--fx',fx],check=True,timeout=30)
guide=root/'build/parity/follow.tcf4'
guide.write_bytes(envelope(compile_course([root/'port/c4/examples/01-follow.md'],validator)))
sounds=root/'build/parity/sounds.tcf4'
sounds.write_bytes(envelope(compile_course([root/'port/c4/examples/01-sounds.md'],validator)))
bass=root/'build/parity/bass.tcf4'
bass.write_bytes(envelope(compile_course([root/'port/c4/examples/01-bass.md'],validator)))
# Isolated control fixture. Never include it in a learner pack.
with tempfile.TemporaryDirectory(prefix='cf4-arp-') as tmp:
    source=Path(tmp)/'01-panel.md'
    targets=[
        ('press ARP','page arp'), ('turn KNOB 1','arp On'), ('turn KNOB 2','arp mode Inclusive'),
        ('turn KNOB 3','arp octave is not 1'), ('turn KNOB 4','arp rate 1/8T'), ('turn SELECT','arp page Feel'),
        ('turn KNOB 1','arp tempo at least 124'), ('turn KNOB 2','arp gate below 60%'), ('turn KNOB 3','arp swing above 57%'),
        ('turn KNOB 4','arp latch On'), ('tap C#5','major selected'), ('tap C4','arp latched'),
        ('turn SELECT','arp page Pattern'), ('turn KNOB 2','arp mode Strum down'), ('turn KNOB 4','arp strum 5 ms')]
    body=''.join(f'{i}. **Card:** Test {i}\n   - **Do:** {move}\n   - **Until:** {target}\n'
                 for i,(move,target) in enumerate(targets,1))
    # The frame must render before the first click to establish the starting value.
    body=body.replace('Test 3\n','Turn [KNOB2] to Inclusive.\n')
    source.write_text('# Lesson 1: Panel\n## Steps\n'+body+'16. **Card:** End\n   - **OCT+:** Finish\n')
    arp=Path(tmp)/'panel.tc4'
    arp.write_bytes(compile_course([source],validator))
    subprocess.run([str(Path(sys.argv[2]).resolve()),str(course),str(guide),*SCALES,*CLICKS,
                    *ARP_MODES,*ARP_RATES,str(arp),str(sounds),str(bass)],check=True,timeout=30)
