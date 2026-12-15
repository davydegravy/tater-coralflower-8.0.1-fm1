#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare native stereo excerpts. Adapted from SLOOP c2a2fd8 compare_loop.py."""
import argparse
from array import array
import json
import math
from pathlib import Path
import sys
import wave

RATE = 44100

def excerpt(path,start,frames):
    if path.suffix=='.pcm':
        with path.open('rb') as f:
            f.seek(round(start*RATE)*4)
            raw = f.read((frames+RATE)*4)
    else:
        with wave.open(str(path),'rb') as f:
            if f.getparams()[:3]!=(2,2,RATE):
                raise ValueError('Need 44.1 kHz 16-bit stereo')
            f.setpos(round(start*RATE))
            raw = f.readframes(frames+RATE)
    samples = array('h',raw)
    if sys.byteorder!='little': samples.byteswap()
    # Above the tiny tail left over after stopping to edit the pattern.
    offset = next((i//2 for i,v in enumerate(samples) if abs(v)>128),None)
    if offset is None or offset>=RATE or offset+frames>len(samples)//2:
        raise ValueError('Need a clear onset in the first second and a complete excerpt')
    return offset, samples[2*offset:2*(offset+frames)]

def compare(actual,reference,seconds,start=0,direct_start=0):
    if not (0.1<=seconds<=60 and 0<=start and 0<=direct_start):
        raise ValueError('Compare 0.1 to 60 seconds with nonnegative start times')
    n = round(RATE*seconds)
    a,x = excerpt(actual,start,n)
    b,y = excerpt(reference,direct_start,n)
    def energy(s): return sum(v*v for v in s)
    def contour(s):
        # Centered 50 ms RMS contour in addition to the phase-sensitive waveform.
        size = RATE//10  # interleaved stereo
        z = [math.sqrt(energy(s[i:i+size])/size) for i in range(0,len(s)-size+1,size)]
        avg = sum(z)/len(z)
        return [v-avg for v in z]
    def correlation(x,y):
        norm = math.sqrt(energy(x)*energy(y))
        return round(sum(i*j for i,j in zip(x,y))/norm,6) if norm else None
    return dict(seconds=seconds,lesson_onset=round(start*RATE)+a,direct_onset=round(direct_start*RATE)+b,
                equal=x==y,correlation=correlation(x,y),envelope=correlation(contour(x),contour(y)),
                level_delta_db=round(10*math.log10(energy(x)/energy(y)),3))

if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('lesson',type=Path)
    parser.add_argument('reference',type=Path)
    parser.add_argument('--seconds',type=float,default=6)
    parser.add_argument('--start',type=float,default=0)
    parser.add_argument('--direct-start',type=float,default=0)
    args=parser.parse_args()
    try:
        print(json.dumps(compare(args.lesson,args.reference,args.seconds,args.start,args.direct_start)))
    except (OSError,ValueError,EOFError,wave.Error) as exc:
        parser.error(str(exc))
