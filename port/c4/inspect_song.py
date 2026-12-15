#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read a CoralFlower backup locally. Extract only an explicitly chosen C4 score."""
import argparse
import base64
import json
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import wave
import zlib

from backing import FACTORY, LANES, PARTS, backing_text
from collection import check_image, extract
from compile_course import KITS, FX, TRACKS, VALUES, setup as compile_setup
from tater_collection import read_bank
from tater_course_stream import FIELD

# cf_backup.c CRB_IDS and cf_seqd.c SQ_KIT_ORDER. The native reader uses the
# same object order. Require the sound/edit records even when size is zero.
IDS = (*range(6,12),30,31,*range(50,56),68,*range(56,68))
KIT_ORDER = (10,8,9,11,12,13,0,1,2,3,4,5,6,7)
NAMES = {(t,key):name for (t,name),key in FACTORY.items()}
DEFAULT = Path('build/authoring')

def require(ok, message):
    if not ok:
        raise ValueError(message)

def unique(pairs):
    d = dict(pairs)
    require(len(d)==len(pairs), 'Duplicate JSON property')
    return d

def archive_data(path):
    require(path.stat().st_size <= 2_000_000, 'Unexpected backup size')
    doc = json.loads(path.read_bytes(),object_pairs_hook=unique)
    require(isinstance(doc,dict) and doc.get('format')=='felucca-backup' and
            type(doc.get('version')) is int and doc['version']==1 and
            isinstance(doc.get('objects'),list), 'Expected a version 1 FM-1 backup')
    require(re.fullmatch(r'CoralFlower 8\.0\.1(?:-[a-zA-Z0-9.-]+)?',str(doc.get('firmware'))),
            'Expected CoralFlower 8.0.1 firmware identity')
    data = {}
    for obj in doc['objects']:
        require(isinstance(obj,dict) and all(type(obj.get(k)) is int for k in ('id','size','crc'))
                and isinstance(obj.get('data'),str), 'Malformed backup object')
        k,size = obj['id'],obj['size']
        require(k in IDS and k not in data and 0<=size<=3840, f'Unexpected, duplicate or oversized object {k}')
        raw = base64.b64decode(obj['data'],validate=True)
        require(len(raw)==size and zlib.crc32(raw)==obj['crc'],f'Bad size or checksum in object {k}')
        data[k] = raw
    require(len(data)==len(IDS),f'Missing backup objects {sorted(set(IDS)-set(data))}')
    wire = b''.join(struct.pack('<H',len(data[k]))+data[k] for k in IDS)
    return doc['firmware'],[k for k in (6,7,8,9,10,11,31,*range(56,59),*range(60,68)) if data[k]],wire

def native(simulator,wire,*args):
    result = subprocess.run([simulator,*args],input=wire,capture_output=True,timeout=30)
    require(not result.returncode and b'\nCF4 ' in result.stdout,
            result.stderr.decode(errors='replace').strip() or 'Build the current native test_ui')
    return json.loads(result.stdout.split(b'\nCF4 ',1)[1].splitlines()[0])

def read_backup(path, simulator, *, reference=None, source=None, seconds=8):
    firmware,separate,wire = archive_data(path)
    song = native(simulator,wire,'--author-read')
    song['firmware'] = firmware
    song['separate_objects'] = separate
    if reference:
        require(source,'Choose --source for a direct render')
        require(1<=seconds<=60,'Choose 1-60 seconds')
        require(Path('build').resolve() in reference.resolve().parents and reference.suffix=='.wav'
                and not reference.exists(),'Choose a new build/...wav path')
        # Always compare with the intact selection, before learner gaps or edits.
        project(song,source,rounding=True)
        with tempfile.TemporaryDirectory() as tmp:
            pcm = Path(tmp)/'direct.pcm'
            native(simulator,wire,'--author-reference',order_for(song,source),str(seconds),pcm)
            reference.parent.mkdir(parents=True,exist_ok=True)
            with reference.open('xb') as file, wave.open(file,'wb') as out:
                out.setparams((2,2,44100,0,'NONE',''))
                out.writeframes(pcm.read_bytes())
    return song

def note(n):
    require(0<=n<128,'Invalid MIDI pitch')
    return 'C C# D Eb E F F# G Ab A Bb B'.split()[n%12]+str(n//12-1)

def sound(t, record):
    key,slot,edit,own,found = record
    if slot!=255:
        return ('custom' if found else 'missing')+f' user slot {slot}'+(f' + sound edit object {edit}' if edit else '')
    name = NAMES.get((t%2,key))
    if edit:
        return f'{name or "unknown"} + sound edit object {edit}'
    return name or ('INIT or unsupported sound' if found else 'unresolved sound reference')

def effect_text(values,changes):
    out = []
    for e,a,b,c in values:
        name = tuple(FX)[e]
        fields = []
        for label,v in zip(FX[name],(a,b,c)):
            if label=='type':
                fields.append((('LPF','BPF','HPF') if e==0 else ('Room','Hall','Plate'))[v])
            elif label in ('cutoff','rate','time'):
                labels = VALUES[name]
                require(v<len(labels),f'Unsupported {name} value')
                shown = labels[v]
                if labels.index(shown)!=v:
                    changes.append(f'{name} {label} index {v} -> {labels.index(shown)} (same display label)')
                fields.append(f'{shown/100:.2f} Hz' if label=='rate' else
                              f'{shown} ms' if label=='time' else f'{shown} Hz')
            else:
                fields.append(f'{v}%')
        out.append(' '.join([name,*fields]))
    text = 'fx '+(', '.join(out) or 'off')
    compile_setup(text)
    return text

def inventory(song,source=None,track=None):
    report = {k:v for k,v in song.items() if k!='patterns'}
    changes = []
    report['active_fx'] = effect_text(report.pop('fx'),changes)
    report['rounding'] = changes
    report['mix_percent'] = mix_percent(song,changes)
    report['patterns'] = {}
    if source:
        order = order_for(song,source)
    else:
        order = song['patterns']
    for letter in dict.fromkeys(order):
        p = song['patterns'][letter]
        row = {k:p[k] for k in ('bars','swing','mute','follow','arp','windows')}
        row['kit'] = KITS[KIT_ORDER.index(p['kit'])]
        row['sounds'] = {PARTS[t]:sound(t,r) for t,r in enumerate(p['sounds'])}
        row['owners'] = ['pattern' if r[3] else 'HOME' for r in p['sounds']]
        row['starts'] = [sum(e[0]==t for e in p['events']) for t in range(3)]
        row['hits'] = sum(bin(x).count('1') for lane in p['drums'] for x in lane[2:])
        for t,name in enumerate(PARTS):
            if track in (name,'all'):
                row[name] = [dict(bar=b+1,tick=x,ticks=d,notes=list(map(note,ns)),bass=list(map(note,bs)),
                                  root_key=k,buttons=m,algorithm_octave=o,resolved=bool(r))
                             for tr,b,x,d,ns,bs,k,m,o,r in p['events'] if tr==t]
        if track in ('drums','all'):
            row['drums'] = {l:dict(kit=KITS[KIT_ORDER.index(kit)],level=lev,
                                steps=[[i+1 for i in range(32) if x>>i&1] for x in hits])
                            for l,(kit,lev,*hits) in zip(LANES,p['drums']) if any(hits)}
        report['patterns'][letter] = row
    if source or song['song']:
        try:
            _,info = project(song,source or 'song',rounding=True)
            report['intact_selection'] = info
        except ValueError as exc:
            report['intact_selection_blocked'] = str(exc)
    return report

def mix_percent(song,changes):
    levels = []
    for part,level in zip(TRACKS,song['levels']):
        # Inverse of tcf_apply_backing. The FM-1 stores 128 levels, C4 has 101.
        def actual(x): return (x*127+99)//100
        v = min(range(101),key=lambda x:abs(actual(x)-level))
        if level!=actual(v):
            changes.append(f'{part} level {level} -> {actual(v)} of 127')
        levels.append(v)
    return levels

def order_for(song,source):
    order = song['song'] if source=='song' else source
    require(order and re.fullmatch('[A-J]{1,32}',order),'Choose song or 1-32 pattern letters A-J')
    missing = sorted(set(order)-set(song['patterns']))
    require(not missing,f'Empty or missing pattern(s) {missing}')
    return order

def project(song,source,omit=(),leave=(),rounding=False,replacements=()):
    order = order_for(song,source)
    mapped = {letter:chr(65+i) for i,letter in enumerate(dict.fromkeys(order))}
    require(len(mapped)<=2,'C4 allows two distinct patterns. Select a shorter passage.')
    require(song['beats']==4,'C4 backing requires 4/4')
    require(song['external']!=1,'External clock tempo is unknown. Confirm it in an internal-clock export.')
    require(set(omit)<=set(TRACKS),'Unknown omitted track')
    require(len(set(leave))==len(leave),'Duplicate gap')
    gaps = set(leave)
    changes = []
    mix = mix_percent(song,changes)
    effects = effect_text(song['fx'],changes)
    require(not changes or rounding,'Rounding needs approval (--allow-rounding): '+', '.join(changes))
    notices = [*changes,'Active effects only. Performance controls, key gestures and unused project data stay outside C4.',
               f"Source velocity {song['velocity']}. Playback uses the learner's global performance settings."]
    if song['separate_objects']:
        notices.append(f"Separate banks, legacy loop or edits in objects {song['separate_objects']} are not embedded.")
    override = {}
    for change in replacements:
        key,sep,value = change.partition('=')
        require(sep and key not in override,'Use one --sound D:bass=VA:PUNCH BASS per dependency')
        override[key] = value.upper()
    header = [f"tempo {song['tempo']}","mix "+' '.join(map(str,mix)),
              'song '+' '.join(mapped[x] for x in order)]
    body = []
    timing = None
    for letter,dest in mapped.items():
        p = song['patterns'][letter]
        bars = p['bars']
        clock = (p['kit'],p['swing'])
        require(timing is None or clock==timing, f'{letter}: C4 shares kit and swing between patterns')
        if timing is None:
            header.extend(['kit '+KITS[KIT_ORDER.index(clock[0])],f'swing {clock[1]}'])
        timing = clock
        names = []
        for t,r in enumerate(p['sounds']):
            original = sound(t,r)
            key = f'{letter}:{PARTS[t]}'
            name = override.pop(key,original)
            require((t%2,name) in FACTORY,f'{key} requires {original}. Specify an approved --sound replacement.')
            if original!=name:
                notices.append(f'{key} explicitly changed from {original} to {name}')
            names.append(name)
        header.append(('sounds ' if dest=='A' else 'sounds B ')+', '.join(names))
        muted = [name for t,name in enumerate(TRACKS) if p['mute']>>t&1]
        if muted: header.append('mute '+dest+' '+' '.join(muted))
        body.extend(['',f'pattern {dest} {bars}'])
        if p['follow']: notices.append(f'{letter}: Follow rendered at the saved key and scale as fixed pitches.')
        if p['arp'] & ~sum(1<<t for t,x in enumerate(TRACKS) if x in omit):
            raise ValueError(f'{letter}: track arpeggiator cannot be transferred as C4 notes')
        events = {}
        hidden = 0
        def window(t):
            start,length = p['windows'][t]
            return [start+i%length for i in range(bars)]
        if any(x!=[0,bars] for x in p['windows']):
            notices.append(f'{letter}: expanded the song block using each track window. Independent loop lengths become fixed.')
        def keep(part,bar,step):
            key = f'{letter}:{bar+1}:{part}:{step}'
            if key not in gaps: return True
            gaps.remove(key)
            return False
        audible = False
        if 'drums' not in omit:
            for lane,(kit,level,*raw) in zip(LANES,p['drums']):
                masks = [raw[b] for b in window(3)]
                hidden += sum(bin(x).count('1') for b,x in enumerate(raw) if b not in window(3))
                require(not any(x>>16 for x in masks),f'{letter}: {lane} hits beyond the 16-step grid')
                require(kit==p['kit'] or not any(masks),f'{letter}: mixed kit on {lane}')
                rows = []
                for b,mask in enumerate(masks):
                    row = ''.join('x' if mask>>i&1 and keep(lane,b,i+1) else '.' for i in range(16))
                    audible |= 'x' in row
                    rows.append(' '.join(row[i:i+4] for i in range(0,16,4)))
                if any(masks) or level!=100:
                    body.append(f'{lane} {level} '+' | '.join(rows))
        auto = song['bass_on'] and not any(t==1 and b in window(1) and x<96 for t,b,x,*_ in p['events'])
        count = 0
        for t,b,x,d,ns,bs,*_ in p['events']:
            if b not in window(t) or x>=96:
                hidden+=1
                continue
            # The chord can drive a bass even when we leave its upper voices
            # to the learner. A muted chord does not trigger this bass.
            derived = t==0 and auto and bs and 'bass' not in omit and not (p['mute']&3)
            if PARTS[t] in omit and not derived: continue
            require(x%6==0 and d%6==0 and d<=768,f'{letter} {PARTS[t]} bar {b+1}: unsupported tick {x} or duration {d}. No quantization applied.')
            for j,start in enumerate(window(t)):
                if start!=b: continue
                pairs = [] if PARTS[t] in omit else [(t,ns)]
                if derived:
                    require(not p['arp']&1,f'{letter}: arpeggiated chord bass cannot be transferred')
                    require(len(bs)==1,f'{letter}: octave chord bass cannot fit one bass voice')
                    pairs.append((1,bs))
                    if f'{letter}: chord bass expanded to a bass line. Chord Glide will not carry to that line.' not in notices:
                        notices.append(f'{letter}: chord bass expanded to a bass line. Chord Glide will not carry to that line.')
                for part,notes in pairs:
                    require(part!=1 or len(notes)==1,'Polyphonic bass cannot be packed')
                    step = x//6+1
                    if not keep(PARTS[part],j,step): continue
                    row = events.setdefault((part,j),{})
                    require(step not in row,f'{letter}: simultaneous starts in one track')
                    row[step] = '+'.join(map(note,notes))+f'/{d//6}'
                    count+=1
        if hidden: notices.append(f'{letter}: {hidden} inactive starts outside playing windows excluded.')
        require(count<=96,f'{letter}: {count} pitched starts exceed 96')
        require(count or audible,f'{letter}: selection would be empty')
        for (part,b),row in sorted(events.items()):
            body.append(f'{PARTS[part]} {b+1} '+' '.join(f'{i}:{row[i]}' for i in sorted(row)))
    require(not override and not gaps,f'Unmatched sound overrides or gaps {sorted(override)} {sorted(gaps)}')
    text = '\n'.join(['## Backing',*header,*body,'','## Steps','1. **Setup:** backing',f'2. **Setup:** {effects}',''])
    backing_text(text,KITS)
    return text,dict(order=order,patterns=mapped,omit=list(omit),leave=list(leave),notices=notices)

def verify(text,pack,number,validator):
    """Compare the selected setup operations after real validation and bank lookup."""
    expected = backing_text(text,KITS)
    fx = compile_setup(text.split('2. **Setup:** ')[1].strip())
    data,check,bank = check_image(pack.read_bytes(),validator)
    require(1<=number<=data[6],'Lesson number out of range')
    begin = struct.unpack_from('<H',data,10+2*(number-1))[0]
    start = data.index(0,begin+2)+1
    if bank:
        end = sum(struct.unpack_from('<H',data,i)[0] for i in (4,8))
        actual = read_bank(data[end:],data[6],check)[number-1][2]
    else:
        end = struct.unpack_from('<H',data,10+2*number if number<data[6] else 4)[0]
        actual = extract(bytearray(data[begin:end]))
    require(expected==actual,'Selected music differs from the compiled lesson')
    def setup(at):
        length = struct.unpack_from('<H',data,at)[0]
        pos = at+4
        while pos<at+length:
            tag,size = struct.unpack_from('<BH',data,pos)
            if tag==FIELD['SETUP']: return data[pos+3:pos+3+size]
            pos+=3+size
    require(data[begin+1]>=2 and setup(start)==(b'\1\7' if bank else expected)
            and setup(start+struct.unpack_from('<H',data,start)[0])==fx,
            'Expected backing and active effects as the first two setup steps')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('backup',type=Path)
    parser.add_argument('--build',type=Path,default=DEFAULT)
    parser.add_argument('--source',help='song or an explicit pattern sequence such as DFD')
    parser.add_argument('--track',choices=(*TRACKS,'all'))
    parser.add_argument('--omit',action='append',choices=TRACKS,default=[])
    parser.add_argument('--leave',action='append',default=[],metavar='D:1:kick:7')
    parser.add_argument('--sound',action='append',default=[],metavar='D:bass=VA:PUNCH BASS')
    parser.add_argument('--allow-rounding',action='store_true')
    parser.add_argument('--extract',type=Path,help='write a new backing and opening setup fragment under build/')
    parser.add_argument('--reference',type=Path,help='render the intact selected native patterns to a new WAV')
    parser.add_argument('--seconds',type=int,default=8)
    parser.add_argument('--verify',type=Path)
    parser.add_argument('--lesson',type=int,default=1)
    args = parser.parse_args()
    try:
        song = read_backup(args.backup,args.build/'test_ui',reference=args.reference,
                           source=args.source,seconds=args.seconds)
        report = inventory(song,args.source,args.track)
        if args.extract or args.verify or args.omit or args.leave or args.sound:
            require(args.source,'Choose --source song or a pattern sequence')
            draft,selection = project(song,args.source,args.omit,args.leave,args.allow_rounding,args.sound)
            report['selection'] = selection
            if args.verify:
                verify(draft,args.verify,args.lesson,args.build/'test_schema_ui')
                report['verified_lesson'] = args.lesson
            if args.extract:
                dest = args.extract.resolve()
                require(Path('build').resolve() in dest.parents and dest.suffix=='.md','Use a new build/...md path')
                dest.parent.mkdir(parents=True,exist_ok=True)
                with dest.open('x',encoding='ascii') as f: f.write(draft)
        print(json.dumps(report,ensure_ascii=True,indent=2 if args.track else None))
    except (OSError,ValueError,IndexError,subprocess.SubprocessError) as exc:
        parser.error(str(exc))

if __name__=='__main__':
    main()
