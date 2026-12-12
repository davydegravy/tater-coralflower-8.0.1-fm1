# SPDX-License-Identifier: GPL-3.0-only
"""CoralFlower 8.0.1 EDIT names, in native key, page and knob order."""
from bisect import bisect_left, bisect_right
from decimal import Decimal
import re

PARTS=('chord','bass','layer')
FM6=('op1','op2','op3','op4','op5','op6','pit','glo')
VA=('os1','os2','os3','os4','flt','env','lfo','mod')
SECTIONS={f'edit {part} {engine} {section}':section for part in PARTS
          for engine,sections in (('fm6',FM6),('va',VA)) for section in sections}
PAGES=('edit',*('edit '+p for p in PARTS),*SECTIONS)

# Each column pairs its visible label with its value domain. Blank knobs
# stay blank. When a section has repeated labels the page number matters.
RATES=tuple((f'rate {i}',99) for i in range(1,5))
LEVELS=tuple((f'level {i}',99) for i in range(1,5))
CURVES=('-lin','-exp','+exp','+lin')
SWITCH=('off','on')
OP=(RATES,LEVELS,
    (('detune','det'),('coarse',31),('fine',99),('mode',('ratio','fixed'))),
    (('am sens',3),('vel sens',7),('level',99)),
    (('l depth',99),('r depth',99),('break','note')),
    (('l curve',CURVES),('r curve',CURVES),('rate scl',7)))
GLO=((('algo','algo'),('feedback',7),('osc sync',SWITCH),('transp','transp')),
     (('wave',('tri','saw dn','saw up','square','sine','s&h')),('speed',99),('pmd',99),('amd',99)),
     (('delay',99),('pms',7),('lfo sync',SWITCH)))
OSC=(('wave',('saw','sqr','tri','sin','pwm','nois')),('level','pct'),('coarse','st'),('fine','ct'))
OSC2=(('mode',('basic','morph','noise')),('shape','pct'),('ktrk',SWITCH))
# Page aliases in edit_bindings.h. Morph positions follow N_VA_MPOS.
MORPH=tuple(label for label,n in zip(
    ('sin','sin>tri','tri','tri>saw','saw','saw>rmp','ramp','rmp>sqr','sqr','sqr>pls','pulse'),
    (4,17,7,17,7,17,7,17,7,24,4)) for _ in range(n))
OSC_ALIASES={(0,'morph'):(2,MORPH),(1,'morph'):(3,'pct'),
             (0,'noise'):(4,('white','brown','vinyl')),(1,'color'):(5,'pct'),
             (1,'dens'):(6,'pct'),(1,'white shape'):(7,'pct')}
GLIDE=(('voice',('poly','mono','legato','unison')),('glide','glide'),
       ('priority',('last','low','high')))
FILTER=((('cut','cut'),('res','pct'),('ftype','ftype'),('fenv','bipct')),
        (('ktrk','pct'),None,('spread','pct'),('drive','pct')))
ADSR=(('atk','time'),('dec','time'),('sus','pct'),('rel','time'))
ENV=(ADSR,(('hold','time'),('vel','pct')))+(ADSR,(('hold','time'),))*3
LFO=((('rate','hz'),('wave',('sin','tri','saw','sqr','s&h')),('depth','pct'),('fade','time')),)*4+(
    tuple((f'sync{i}',SWITCH) for i in range(1,5)),(('uspread','pct'),))
MOD=((('src',tuple('off env1 env2 env3 env4 lfo1 lfo2 lfo3 lfo4 vel key rand modw'.split())),
      ('dst',tuple('off pitch pit1 pit2 pit3 pit4 lvl1 lvl2 lvl3 lvl4 shp1 shp2 shp3 shp4 cut res amp pan rate1 rate2 rate3 rate4 ftype drive sprd fenv dep1 dep2 dep3 dep4'.split())),
      ('amt','bipct')),)*8
COLUMNS={**dict.fromkeys(FM6[:6],OP),'pit':(RATES,LEVELS),'glo':GLO,
         'os1':(OSC,OSC2),'os2':(OSC,OSC2+(('sync',SWITCH),)),
         'os3':(OSC,OSC2),'os4':(OSC,OSC2+(('ring',SWITCH),)),
         'flt':FILTER,'env':ENV,'lfo':LFO,'mod':MOD}

def _number(label,domain):
    m=re.fullmatch(r'([+-]?(?:[0-9]+(?:\.[0-9]+)?|\.[0-9]+)) *(%|st|ct|ms|s|hz|khz)?',label)
    if not m: raise ValueError(f'Invalid EDIT value: {label}')
    x=Decimal(m[1])
    if domain=='glide':
        if m[2]!='ms' or x<0: raise ValueError('Layer glide needs milliseconds or Off')
        return x
    if domain=='time' and m[2] in ('ms','s'): return x*(10 if m[2]=='ms' else 10000)
    if domain=='cut' and m[2] in ('hz','khz'): return x*(1 if m[2]=='hz' else 1000)
    if domain=='hz' and m[2]=='hz': return x*100
    unit={'st':'st','ct':'ct','pct':'%','bipct':'%'}.get(domain)
    if m[2]!=unit or domain in ('time','cut','hz'): raise ValueError(f'Wrong unit: {label}')
    return x

def _indices(domain,goal):
    match=re.fullmatch(r'(?:(at least|at most|above|below|is not|is) )?(.+)',goal)
    op,label=match[1] or 'is',match[2]
    if domain=='glide' and label=='off':
        if op not in ('is','is not'): raise ValueError('Use a time for glide comparisons')
        return op,0,0
    if domain is MORPH and label not in domain:
        label=next((name for name in domain if name[:5]==label),label)
    if domain=='ftype':
        domain=tuple(name for name in ('lp','lp>bp','bp','bp>hp','hp','hp>nt','notch','nt>lp')
                     for _ in range(31 if '>' in name else 1))
    if domain=='note':
        names='c c# d d# e f f# g g# a a# b'.split()
        domain=tuple(names[n%12]+str(n//12-1) for n in range(21,121))
    if isinstance(domain,tuple):
        if op not in ('is','is not') or label not in domain: raise ValueError(f'Invalid EDIT label: {goal}')
        lo=domain.index(label)
        return op,lo,domain.count(label)-1
    values=range(domain+1) if isinstance(domain,int) else SCALES[domain]
    x=_number(label,domain)
    left,right=bisect_left(values,x),bisect_right(values,x)
    if op in ('is','is not'):
        if left==right: raise ValueError(f'No matching EDIT label: {label}')
        return op,left,right-left-1
    if op in ('above','at least'):
        pos=right if op=='above' else left
        if pos<len(values): return 'at least',pos,0
    else:
        pos=(left if op=='below' else right)-1
        if pos>=0: return 'at most',pos,0
    raise ValueError(f'Unreachable EDIT target: {goal}')

def target(text,pages,comparisons):
    """edit bass fm6 glo page 1 / edit bass fm6 glo 1 feedback above 4"""
    head=text.split(' ',4)
    section=' '.join(head[:4])
    if len(head)!=5 or section not in SECTIONS: raise ValueError(f'Unknown EDIT section: {text}')
    page=pages.index(section)
    sec=SECTIONS[section]
    rows=COLUMNS[sec]
    if head[1]=='layer' and sec in ('glo','mod'): rows=rows+(GLIDE,)
    word,_,rest=head[4].partition(' ')
    pg=int(rest if word=='page' else word)-1
    if not 0<=pg<len(rows): raise ValueError(f'Invalid EDIT page: {text}')
    if word=='page': return (page,0,pg),comparisons.index('is')
    if sec in VA[:4]:
        for (row,name),(slot,domain) in OSC_ALIASES.items():
            if row==pg and rest.startswith(name+' '):
                op,lo,span=_indices(domain,rest[len(name)+1:])
                return (page,pg+2,lo|(slot<<7)|(span<<10)),comparisons.index(op)
    shift=11 if head[1]=='layer' and sec=='mod' else 10
    for k,col in enumerate(rows[pg]):
        if col and rest.startswith(col[0]+' '):
            op,lo,span=_indices(col[1],rest[len(col[0])+1:])
            return (page,k+2,lo|(pg<<7)|(span<<shift)),comparisons.index(op)
    raise ValueError(f'Unknown EDIT column: {text}')

# VA values follow param_format, which truncates seconds and kHz here.
# Keep these in the authoring tool only. check_dials compares native labels.
SCALES={
    # Index 0 is Off. The first nonzero positions can display 0 ms.
    'glide':(-1,)+tuple((1+g*g//8)*32000//44100 for g in range(1,128)),
    'algo':range(1,33),'det':range(-7,8),'transp':range(-24,25),'st':range(-24,25),'ct':range(-64,64),
    'pct':tuple((v*100+63)//127 for v in range(128)),
    'bipct':tuple(int(v*100/64) for v in range(-64,64)),
}

SCALES['time']=(
    10,11,12,12,13,14,15,17,18,19,21,22,24,26,28,30,
    32,34,37,40,43,46,49,53,57,61,66,71,76,82,88,95,
    100,110,120,130,140,150,160,170,180,200,210,230,240,260,280,300,
    330,350,380,400,430,470,500,540,580,620,670,720,780,830,900,960,
    1040,1120,1200,1290,1390,1490,1600,1720,1850,1990,2140,2300,2480,2660,2860,3080,
    3310,3560,3830,4110,4420,4760,5110,5500,5910,6360,6830,7350,7900,8490,9130,9820,
    10500,11300,12200,13100,14100,15100,16300,17500,18800,20200,21800,23400,25200,27100,29100,31300,
    33600,36200,38900,41800,45000,48400,52000,55900,60100,64700,69500,74800,80400,86400,93000,100000,
)

SCALES['hz']=(
    5,5,6,6,6,7,7,7,8,8,8,9,9,10,10,11,
    12,12,13,14,14,15,16,17,18,19,20,21,22,23,24,26,
    27,28,30,32,33,35,37,39,41,43,46,48,51,53,56,59,
    63,66,69,73,77,81,86,90,95,100,106,112,118,124,131,138,
    145,153,161,170,179,189,199,210,221,233,246,259,273,288,303,320,
    337,355,374,395,416,439,462,487,514,541,571,601,634,668,704,742,
    782,825,869,916,966,1010,1070,1130,1190,1250,1320,1390,1470,1550,1630,1720,
    1810,1910,2010,2120,2240,2360,2490,2620,2760,2910,3070,3240,3410,3600,3790,4000,
)

SCALES['cut']=(
    30,32,33,35,37,38,40,42,45,47,49,52,54,57,60,63,
    66,70,73,77,81,85,89,94,98,103,108,114,120,126,132,139,
    146,153,161,169,178,187,196,206,217,228,239,251,264,278,292,306,
    322,338,355,373,392,412,433,455,478,502,528,555,583,612,643,676,
    710,746,784,824,865,909,955,1000,1000,1100,1100,1200,1200,1300,1400,1400,
    1500,1600,1700,1800,1900,2000,2100,2200,2300,2400,2500,2600,2800,2900,3100,3200,
    3400,3600,3800,4000,4200,4400,4600,4800,5100,5300,5600,5900,6200,6500,6900,7200,
    7600,8000,8400,8800,9200,9700,10200,10700,11300,11800,12400,13100,13700,14400,15200,16000,
)
