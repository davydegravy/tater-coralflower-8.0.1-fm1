#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import subprocess
import sys
import tempfile
from compile_course import compile_course, condition, setup, RHYTHMS, KITS
from pack_course import envelope
with tempfile.TemporaryDirectory(prefix='cf4-play-') as tmp:
    lesson=Path(__file__).resolve().parent/'examples/01-playback.md'
    course=Path('build/parity/play.tc4')
    course.write_bytes(compile_course([lesson],Path(sys.argv[1]).resolve()))
    # Test-only adapter records. No user pack, target or physical transport.
    sheet=Path(tmp)/'01-panel.md'
    rhythm=Path(tmp)/'panel.tc4'
    targets=[
        ('press SEQ','page metronome'), ('turn SELECT','destination Rhythm machine'),
        ('press SEQ','page rhythm machine'), ('turn SELECT','rhythm House'),
        ('turn KNOB 1','rhythm kit Hand'), ('turn KNOB 2','rhythm volume 74%'),
        ('turn KNOB 3','rhythm tempo 124'), ('turn KNOB 4','rhythm swing above 15%'),
        ('press PLAY','rhythm playing House'),
        ('turn SELECT','rhythm MathRock 5/4 and rhythm playing MathRock 5/4'),
        ('press HOME','page home'), ('press PLAY','stopped'), ('press PLAY','rhythm playing MathRock 5/4')]
    body=''.join(f'{i}. **Card:** Panel {i}\n   - **Do:** {move}\n   - **Until:** {target}\n'
                 for i,(move,target) in enumerate(targets,1))
    heading='# Lesson 1: Rhythm controls\n## Steps\n'
    sheet.write_text(heading+body.replace('Panel 4\n','Turn [SELECT] to House.\n')+
                     '14. **Card:** End\n   - **OCT+:** Finish\n')
    validator=Path(sys.argv[1]).resolve()
    rhythm.write_bytes(compile_course([sheet],validator))
    routes=Path(tmp)/'routes.tc4'
    sheet.write_text(heading+'''1. **Card:** Open the metronome.
   - **Do:** press SEQ
   - **Until:** page metronome
2. **Card:** Open the sequencer.
   - **Do:** press SEQ
   - **Until:** page sequencer
3. **Card:** Go home.
   - **Do:** press HOME
   - **Until:** page home
4. **Card:** Check home again.
   - **Do:** press HOME
   - **Until:** page home
5. **Card:** Practice the button.
   - **Do:** press HOME
6. **Card:** Start.
   - **Do:** press PLAY
   - **Until:** playing
7. **Card:** Keep it running.
   - **Do:** press PLAY
   - **Until:** playing
8. **Card:** Stop.
   - **Do:** press PLAY
   - **Until:** stopped
9. **Card:** Keep it quiet.
   - **Do:** press PLAY
   - **Until:** stopped
10. **Card:** Done.
   - **OCT+:** Finish
''')
    routes.write_bytes(compile_course([sheet],validator))
    subprocess.run([sys.argv[2],'routes',routes],check=True,timeout=20)
    seq=Path(tmp)/'tracks.tc4'
    actions=[
        ('press SEQ','page metronome'), ('press SEQ','page sequencer'),
        ('turn SELECT','pattern A'), ('turn ALGORITHM','track Drums'),
        ('turn KNOB 1','track drums volume below 50%'), ('turn KNOB 4','track drums mute on'),
        ('turn KNOB 4','track drums mute off'), ('press PLAY','pattern playing A'),
        ('turn SELECT','pattern B and pattern playing B'), ('press PLAY','stopped'),
        ('turn SELECT','pattern Song'), ('turn ALGORITHM','song slot 2'),
        ('press PLAY','song playing 2'), ('press PLAY','stopped'),
        ('press HOME','page home'), ('press PLAY','song playing 2')]
    sheet.write_text('# Lesson 1: Tracks\n## Steps\n'+''.join(
        f'{i}. **Strip:** Test {i}\n   - **Do:** {move}\n   - **Until:** {target}\n'
        for i,(move,target) in enumerate(actions,1))+f'{len(actions)+1}. **Card:** Done\n   - **OCT+:** Finish\n')
    seq.write_bytes(compile_course([sheet],validator))
    for bad in ('pattern K','pattern playing Song','song slot 0','song playing 33','song slot 33',
                'track piano','track bass volume above 100%','track layer mute yes','rhythm Bossa','rhythm MathRock','rhythm playing Waltz','rhythm kit Unknown',
                'rhythm swing 12%','rhythm volume 101%','rhythm tempo 29','rhythm swing above 100%'):
        sheet.write_text(heading+f'1. **Card:** Test\n   - **Until:** {bad}\n')
        try: compile_course([sheet],validator)
        except ValueError: pass
        else: raise AssertionError(bad)
    take=lesson.with_name('01-three-knocks.md')
    fixture=Path(tmp)/'take.tc4'
    packed_take=compile_course([take],validator)
    fixture.write_bytes(packed_take)
    for mode in ('take','leave-take'):
        subprocess.run([sys.argv[2],mode,fixture],check=True,timeout=20)
    for old,bad in [('layer A 3','bass A 3'),('layer A 3','layer B 3'),
                    ('layer A 3','layer A 17'),('layer A 3','layer A 0'),
                    ('layer A 3','drums A 3'),('press REC','press PLAY'),
                    ('record layer','record chords'),('3 events','3 events and playing')]:
        sheet.write_text(take.read_text().replace(old,bad))
        try: compile_course([sheet],validator)
        except ValueError: pass
        else: raise AssertionError(bad)
    for index,bad in [(2,1),(3,3),(4,17),(4,0)]:
        raw=bytearray(packed_take)
        raw[raw.index(condition('record layer A 3 events'))+index]=bad
        result=subprocess.run([validator],input=len(raw).to_bytes(4,'little')+raw,
                              capture_output=True,check=True,timeout=10)
        assert result.stdout==bytes([0])
    street=lesson.with_name('01-side-street.md')
    street_pack=compile_course([street],validator)
    fixture.write_bytes(street_pack)
    subprocess.run([sys.argv[2],'drum-take',fixture],check=True,timeout=20)
    for old,bad in [('rim 3 hits','hat 3 hits'),('rim 3 hits','rim 17 hits'),
                    ('rim 3 hits','ghost 3 hits'),('drum A rim','drum B rim'),
                    ('bell at least 2','bell at least 0'),('at least 5','at least 17'),
                    ('bass A at least','bass B at least'),('2 hits','2 hits and playing')]:
        sheet.write_text(street.read_text().replace(old,bad))
        try: compile_course([sheet],validator)
        except ValueError: pass
        else: raise AssertionError(bad)
    for target,at,bad in [('record drum A rim 3 hits',5,11),('record drum A rim 3 hits',5,0),
                          ('drum A bell at least 2 hits',3,255),('bass A at least 5 events',4,17)]:
        raw=bytearray(street_pack)
        raw[raw.index(condition(target))+at]=bad
        result=subprocess.run([validator],input=len(raw).to_bytes(4,'little')+raw,
                              capture_output=True,check=True,timeout=10)
        assert result.stdout==bytes([0])
    example=lesson.with_name('01-grid-sets.md')
    sets=example.read_text()
    for old,bad in [('until bar 3','until bar 0'),('until bar 3','until bar 65536'),
                    ('1 7 13 on','1 7 7 on'),('1 7 13 on','1 7 17 on'),
                    ('drum A bar 1','drum A bar 2'),('bass A bar 1','bass A bar 2'),
                    ('7:D3','1:D3'),('13:E3','13:G10'),('13:E3','13:E3 and playing'),
                    ('13:E3','13:E3\n   - **Do:** tap WHITE 6'),
                    ('13:E3','13:E3\n   - **Page:** bass grid B'),
                    ('1 7 13 on','1 7 13 on\n   - **Keys:** silent')]:
        sheet.write_text(sets.replace(old,bad))
        try: compile_course([sheet],validator)
        except ValueError: pass
        else: raise AssertionError(bad)
    guided=Path(tmp)/'sets.tc4'
    content=compile_course([example],validator)
    guided.write_bytes(content)
    # Bypass the authoring checks. Reject invalid targets at mount as well.
    drums=condition('drum A bar 1 kick steps 1 7 13 on')
    notes=condition('bass A bar 1 notes 1:C3 7:D3 13:E3')
    for op,bad in [(drums,drums[:5]+bytes(2)+drums[7:]),(drums,drums[:-1]+bytes([2])),
                   (notes,notes[:4]+bytes([255]*16)),(notes,notes[:-1]+bytes([128]))]:
        assert content.count(op)==1
        raw=content.replace(op,bad)
        result=subprocess.run([validator],input=len(raw).to_bytes(4,'little')+raw,
                              capture_output=True,check=True,timeout=10)
        assert result.stdout==bytes([0])
    subprocess.run([sys.argv[2],'sets',guided],check=True,timeout=20)
    # A shorter opening note leaves two genuinely empty bass cells for Show me.
    sheet.write_text(sets.replace('1:C3/8','1:C3/4'))
    guided.write_bytes(compile_course([sheet],validator))
    subprocess.run([sys.argv[2],'assist',guided],check=True,timeout=20)
    sheet.write_text(sets.replace('tempo 120','tempo 300'))
    guided.write_bytes(compile_course([sheet],validator))
    subprocess.run([sys.argv[2],'assist',guided],check=True,timeout=20)
    if len(sys.argv)>3:
        from walk import walk
        walk(example,Path(sys.argv[3]))
        # Vacate the requested part. Other instruments still play their backing.
        for part,turn in [('bass','turn ALGORITHM right 1'),
                          ('chords','turn ALGORITHM right 1, turn ALGORITHM left 1')]:
            lines=[line for line in take.read_text().splitlines() if not line.startswith(part+' 1 ')]
            sheet.write_text('\n'.join(lines).replace('layer',part).replace('turn ALGORITHM right 2',turn)+'\n')
            walk(sheet,Path(sys.argv[3]))
        # A long C3 from step 1 is not an onset at 7. It must be re-struck.
        sheet.write_text(sets.replace('7:D3','7:C3').replace('tap WHITE 6,','tap WHITE 5,'))
        walk(sheet,Path(sys.argv[3]))
        # The same guidance also removes existing hits.
        sheet.write_text(sets.replace(
            'kick 94 x... .... .... ....','kick 94 .... ..x. .... x...').replace('1 7 13 on','1 7 13 off'))
        walk(sheet,Path(sys.argv[3]))
    bridge=lesson.with_name('01-breakdown.md')
    source=bridge.read_text()
    song=Path(tmp)/'breakdown.tc4'
    song.write_bytes(compile_course([bridge],validator))
    for mode in ('breakdown','shifted','shadow'):
        subprocess.run([sys.argv[2],mode,song],check=True,timeout=20)
    if len(sys.argv)>3:
        actual=subprocess.check_output([Path(sys.argv[3])/'test_ui','--factory'],text=True)
        assert [s for s in actual.splitlines() if s.startswith('CF4_FACTORY(')]==(
            bridge.parent.parent/'factory.inc').read_text().splitlines()[2:]
    # A mute-only pattern inherits factory keys. Explicit numeric overrides stay local.
    pattern_b_sounds='sounds B VA:WARM PAD, VA:DEEP SUB, VA:DREAM BELLS'
    sheet.write_text(source.replace(pattern_b_sounds,''))
    assert bytes([6,10,1,10,13,145,5]) in compile_course([sheet],validator)
    sheet.write_text(source.replace(pattern_b_sounds,'sounds B 024 006 048'))
    numeric=compile_course([sheet],validator)
    assert bytes([6,8,1,10,24,6,48]) in numeric
    # Bad native FX values, invalid track mask and wrong-part or unknown sound.
    chain=setup('fx filter LPF 3.4 kHz 12%, reverb Hall 65% 24%')
    override=bytes([6,10,1,10,129,144,157])
    for row,at,value in ((chain,3,3),(chain,4,100),(chain,6,0),(chain,9,101),
                         (override,3,16),(override,5,0),(override,6,161),(override,5,129),
                         (override,2,0),(bytes([6,8,1,10,24,6,48]),6,161)):
        raw=bytearray(numeric if row[1]==8 else song.read_bytes())
        raw[raw.index(row)+at]=value
        result=subprocess.run([validator],input=len(raw).to_bytes(4,'little')+raw,
                              capture_output=True,check=True,timeout=10)
        assert result.stdout==bytes([0])
    sheet.write_text(source.replace('fx reverb Room 30% 8%','fx off').replace(
        'fx filter LPF 3.4 kHz 12%, reverb Hall 65% 24%',
        'fx chorus 0.63 Hz 45% 50%, delay 75 ms 35% 15%, distortion 40% 50% 70%, phaser 0.10 Hz 60% 60%'))
    compile_course([sheet],validator)
    if len(sys.argv)>3:
        import wave
        wav=Path(tmp)/'test.wav'
        walk(bridge,Path(sys.argv[3]),wav)
        with wave.open(str(wav),'rb') as audio:
            assert (audio.getnchannels(),audio.getframerate(),audio.getsampwidth())==(2,44100,2)
            assert 13*44100<audio.getnframes()<15*44100
            for second in (2,6,11):
                audio.setpos(second*44100)
                assert any(audio.readframes(44100))
    for old,bad in [(pattern_b_sounds,'sounds B 024 006 000'),
                    ('VA:WARM PAD','FM6:WARM PAD'),('VA:DEEP SUB','VA:BELLS'),
                    ('FM6:CLAVINET','VA:DEEP SUB'),('VA:DREAM BELLS','VA:UNKNOWN'),
                    ('VA:WARM PAD,','VA:WARM PAD'),
                    ('mute B bass drums','mute B bass bass'),('mute B bass drums','mute A drums\nmute A bass'),
                    ('mute B bass drums','mute C bass'),('mute B bass drums','mute B kick'),
                    ('Room 30% 8%','Room 105% 8%'),('Room 30% 8%','Room 30% 8%, reverb Plate 30% 10%'),
                    ('3.4 kHz','1 kHz'),('LPF','LPQ'),('Room 30% 8%','Room 30%')]:
        sheet.write_text(source.replace(old,bad))
        try: compile_course([sheet],validator)
        except ValueError: pass
        else: raise AssertionError(bad)
    # Disposable score, exercised with both a populated song and a blank emulator.
    score="""# Lesson 1: Backing check
## Backing
tempo 120
kit 808
swing 20
sounds 004 003 002
mix 62 76 51 70
song A B A
pattern A 1
kick 94 x... ..x. x... ....
hat 43 ..x. ..x. ..x. ..x.
chords 1 1:D3+F3+A3+C4/7 11:G3+B3+D4/2
bass 1 1:D2/4 7:A1/2 11:C2/2
layer 1 1:E5/3 13:Bb4/1
pattern B 2
snare 65 .... x... .... x... | .... x... ...x x...
bass 1 1:G1/4
bass 2 1:B1/3
## Steps
1. **Setup:** backing
2. **Strip:** Press [PLAY].
   - **Do:** press PLAY
   - **Until:** song playing 1
3. **Wait:** until
   - **Until:** song playing 2
4. **Strip:** Press [PLAY] to stop.
   - **Do:** press PLAY
   - **Until:** stopped
5. **Card:** Open the metronome.
   - **Do:** press SEQ
   - **Until:** page metronome
6. **Card:** Open the sequencer.
   - **Do:** press SEQ
   - **Until:** page sequencer
7. **Strip:** Choose pattern B.
   - **Do:** turn SELECT
   - **Until:** pattern B
   - **Robot:** turn SELECT left 9
8. **Strip:** Choose Drums.
   - **Do:** turn ALGORITHM
   - **Until:** track drums
   - **Robot:** turn ALGORITHM right 3
9. **Strip:** Open the drum grid.
   - **Do:** press EDIT
   - **Until:** page drum grid B
10. **Strip:** Start B.
   - **Do:** press PLAY
   - **Until:** pattern playing B
11. **Strip:** Pick the kick.
   - **Do:** tap BLACK 1
   - **Until:** drum B lane kick
12. **Strip:** Find bar 2.
   - **Do:** turn SELECT
   - **Until:** drum B bar 2
   - **Robot:** turn SELECT right 1
13. **Strip:** Put a kick on [7].
   - **Do:** tap WHITE 7
   - **Until:** drum B bar 2 kick step 7 on
14. **Strip:** Try any hits for two bars.
   - **Page:** drum grid B
   - **Wait:** 2 bars
15. **Strip:** Take the kick off [7].
   - **Do:** tap WHITE 7
   - **Until:** drum B bar 2 kick step 7 off
16. **Strip:** Return to the tracks.
   - **Do:** press SAVE
   - **Until:** page sequencer
17. **Strip:** Stop the loop.
   - **Do:** press PLAY
   - **Until:** stopped
18. **Strip:** Pick Bass.
   - **Do:** turn ALGORITHM
   - **Until:** track bass
   - **Robot:** turn ALGORITHM left 2
19. **Strip:** Open Bass.
   - **Do:** press EDIT
   - **Until:** page bass grid B
20. **Strip:** Move to step 7.
   - **Do:** turn SELECT
   - **Until:** bass B bar 1 step 7
   - **Robot:** turn SELECT right 6
21. **Strip:** Play D.
   - **Do:** tap WHITE 6
   - **Until:** bass B bar 1 step 7 note D3
22. **Strip:** Stretch the note.
   - **Do:** turn KNOB 1
   - **Until:** bass B bar 1 step 7 length 3
   - **Robot:** turn KNOB 1 right 2
23. **Strip:** Back to tracks.
   - **Do:** press SAVE
   - **Until:** page sequencer
24. **Strip:** Pick Layer.
   - **Do:** turn ALGORITHM
   - **Until:** track layer
   - **Robot:** turn ALGORITHM right 1
25. **Strip:** Open Layer.
   - **Do:** press EDIT
   - **Until:** page layer grid B
26. **Strip:** Move to step 7.
   - **Do:** turn SELECT
   - **Until:** layer B bar 1 step 7
   - **Robot:** turn SELECT right 6
27. **Strip:** Add an E.
   - **Do:** tap WHITE 7
   - **Until:** layer B bar 1 step 7 note E3
28. **Strip:** Back to tracks.
   - **Do:** press SAVE
   - **Until:** page sequencer
29. **Strip:** Pick Chords.
   - **Do:** turn ALGORITHM
   - **Until:** track chords
   - **Robot:** turn ALGORITHM left 2
30. **Strip:** Open Chords.
   - **Do:** press EDIT
   - **Until:** page chords grid B
31. **Strip:** Pick minor seven.
   - **Do:** tap BLACK 7
32. **Strip:** Move to step 7.
   - **Do:** turn SELECT
   - **Until:** chords B bar 1 step 7
   - **Robot:** turn SELECT right 6
33. **Strip:** Play D minor seven.
   - **Do:** tap WHITE 6
   - **Until:** chords B bar 1 step 7 chord Dm7
34. **Strip:** Play the loop.
   - **Do:** press PLAY
   - **Until:** pattern playing B
35. **Strip:** Add another chord.
   - **Page:** chords grid B
   - **Wait:** 2 bars
36. **Strip:** Stop the pattern.
   - **Do:** press PLAY
   - **Until:** stopped
37. **Strip:** Back to the tracks.
   - **Do:** press SAVE
   - **Until:** page sequencer
38. **Strip:** Choose Song.
   - **Do:** turn SELECT
   - **Until:** pattern Song
   - **Robot:** turn SELECT right 9
39. **Strip:** Add B at the end.
   - **Do:** tap BLACK 2
   - **Until:** song order A B A B
40. **Strip:** Move B to the front.
   - **Do:** turn KNOB 2 left
   - **Until:** song order B A B A
   - **Robot:** turn KNOB 2 left 3
41. **Strip:** Remove that first B.
   - **Do:** press SEL
   - **Until:** song order A B A
42. **Strip:** Pick the last A.
   - **Do:** turn ALGORITHM
   - **Until:** song slot 3
   - **Robot:** turn ALGORITHM right 2
43. **Strip:** Change A to B.
   - **Do:** turn KNOB 1 right
   - **Until:** song order A B B
44. **Strip:** Cue the first A.
   - **Do:** turn ALGORITHM
   - **Until:** song slot 1
   - **Robot:** turn ALGORITHM left 2
45. **Strip:** Play from the top.
   - **Do:** press PLAY
   - **Until:** song playing 1
46. **Wait:** until
   - **Until:** song playing 3
47. **Card:** Done.
   - **OCT+:** Finish
"""
    track=Path(tmp)/'backing.tc4'
    for old,bad in [('A B A','A C A'),('A B A','A'*33),('swing 20','swing 101'),
                    ('76 51','76 101'),('004','000'),('D2/4','D2+F2/4'),('D2/4','D2/0'),
                    ('7:A1','17:A1'),('7:A1','1:A1'),('x... ..x.','x.. ..x.'),('pattern B 2','pattern B 1'),
                    ('kick step 7 on','hat step 17 on'),('drum B bar 2 kick','drum A bar 2 kick'),
                    ('BLACK 1','BLACK 2'),('WHITE 7','WHITE 8'),('drum B lane kick','drum B lane other'),
                    ('note D3','note G10'),('note D3','chord Dm7'),('step 7 note E3','step 17 note E3'),
                    ('length 3','length 27'),('layer B bar 1 step 7','layer B bar 3 step 7'),
                    ('song order A B A B','song order A B A A'),('song order A B B','song order A C B'),
                    ('song order B A B A','song order B B A A'),('turn KNOB 1 right','turn KNOB 1 left'),('turn KNOB 1 right','turn KNOB 3 right'),
                    ('song order A B B','song order '+'A '*33),('press SEL','press PLAY')]:
        sheet.write_text(score.replace(old,bad))
        try: compile_course([sheet],validator)
        except ValueError: pass
        else: raise AssertionError(bad)
    # A-only backing, initially empty song. An existing project B is never eligible.
    solo=score.split('pattern B 2')[0].replace('song A B A\n','')+"""## Steps
1. **Setup:** backing
2. **Strip:** Open the metronome.
   - **Do:** press SEQ
   - **Until:** page metronome
3. **Strip:** Open the sequencer.
   - **Do:** press SEQ
   - **Until:** page sequencer
4. **Strip:** Choose Song.
   - **Do:** turn SELECT
   - **Until:** pattern Song
   - **Robot:** turn SELECT right 10
5. **Strip:** Add A.
   - **Do:** tap BLACK 1
   - **Until:** song order A
6. **Strip:** Remove A.
   - **Do:** press SEL
   - **Until:** song order empty
7. **Card:** Finish
   - **OCT+:** Finish
"""
    if len(sys.argv)>3:
        from walk import walk
        for fixture in (score,solo):
            sheet.write_text(fixture)
            walk(sheet,Path(sys.argv[3]))
        print('PASS blank emulator: A/B arrangement and empty Song round trip')
    sheet.write_text(solo)
    compile_course([sheet],validator)
    for bad in (solo.replace('BLACK 1','BLACK 2').replace('order A','order B'),
                solo.replace('1. **Setup:** backing','1. **Setup:** tempo 120')):
        sheet.write_text(bad)
        try: compile_course([sheet],validator)
        except ValueError as error: assert 'matching lesson backing' in str(error),error
        else: raise AssertionError('Missing backing accepted')
    # Validate the aggregate bound in the native reader, across event rows.
    dense=score.split('pattern A')[0].replace('song A B A\n','')+'pattern A 8\n'
    dense+=''.join(f'bass {b} '+ ' '.join(f'{i}:D2/1' for i in range(1,17))+'\n' for b in range(1,7))
    end='## Steps\n1. **Setup:** backing\n2. **Card:** End\n   - **OCT+:** Finish\n'
    sheet.write_text(dense+end)
    compile_course([sheet],validator)
    sheet.write_text(dense+'bass 7 1:D2/1\n'+end)
    try: compile_course([sheet],validator)
    except ValueError as error: assert 'native C4 validation' in str(error),error
    else: raise AssertionError('97 events in one pattern')
    sheet.write_text(score)
    packed=envelope(compile_course([sheet],validator))
    track.write_bytes(packed[64:])
    print(f'PASS backing pack: {len(packed)} bytes, 96 events accepted, 97 rejected')
    subprocess.run([str(Path(sys.argv[2]).resolve()),str(course),str(rhythm),str(seq),str(track),*RHYTHMS,*KITS],
                   check=True,timeout=20)
    # Exercise both Keep routes with distinct assignments, even on a blank FM-1.
    sheet.write_text(score.replace('pattern B 2','sounds B VA:WARM PAD, VA:DEEP SUB, VA:DREAM BELLS\nmute A layer\npattern B 2'))
    track.write_bytes(compile_course([sheet],validator))
    for mode in ('keep','loops'):
        for action in (mode,'reload-'+mode):
            subprocess.run([str(Path(sys.argv[2]).resolve()),action,str(track),str(Path(tmp)/'kept.bin')],
                           check=True,timeout=20)
