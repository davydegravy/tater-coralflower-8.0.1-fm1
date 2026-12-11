/* SPDX-License-Identifier: GPL-3.0-only
 * Initial native binding adapter, included after CoralFlower and engine.h.
 * Read the same settings as ui_knob_info(), including KEY's disabled state.
 * Development-only until the complete C4 player replaces the old player. */
#ifndef TATER_CF4_CHORD_OBSERVER_H
#define TATER_CF4_CHORD_OBSERVER_H
#include "bindings.h"
#include "dial.h"
typedef struct { uint32_t serial; uint8_t major_played, major_selected, no_bass, octave_bass; } cf4_chord_observer;
static int cf4_chord_supports(unsigned tag,const uint8_t *p,unsigned size)
{
    /* Only bindings implemented by this adapter may mount. */
    return cf4_binding_ok(tag,p,size);
}
static void cf4_chord_begin(void *ctx)
{
    cf4_chord_observer *o=ctx;
    o->serial=cf_sn.out.serial; o->major_played=o->major_selected=o->no_bass=o->octave_bass=0;
}
static void cf4_chord_observe(cf4_chord_observer *observer)
{
    const cf_chord_out_t *o=&cf_sn.out;
    if (o->buttons==(1u<<8) && (cu.pkeys&(1u<<20))) observer->major_selected=1;
    if (!o->single && o->sounding && o->type==CF_T_MAJ && o->n>=3 &&
        o->root_note==cf_key_root_note(&cs.chord,7) && o->serial!=observer->serial &&
        (cu.pkeys&(1u<<7))) {
        observer->major_played=1;
        if (!cs.bass_on && !cf_sn.nb) observer->no_bass=1;
        if (cs.bass_on && cs.octaver && cf_sn.nb==2 && cf_sn.bass[1]==cf_sn.bass[0]+12)
            observer->octave_bass=1;
    }
}
static unsigned cf4_current_page(void)
{
    return cu.scr==SCR_HOME?CF4_HOME:cu.scr==SCR_SEQ?CF4_METRO:
           cu.scr==SCR_BASS?CF4_BASS:CF4_PAGES;
}
static int cf4_chord_page(void *ctx,const uint8_t *p,unsigned size)
{
    (void)ctx;
    return size==1 && p[0]<CF4_PAGES && p[0]==cf4_current_page() && !cu.pop;
}
static cf4_dial cf4_native_dial(unsigned page,unsigned encoder)
{
    cf4_dial d={0,0,0,0,0};
    if (page>=CF4_PAGES || page!=cf4_current_page()) return d;
    /* The native popup shows this encoder's value. Other readings remain hidden.
     * The page gate still waits for the popup to close before advancing. */
    if (cu.pop && (page || !((encoder==0 && cu.pop==POP_SOUND_BASS) ||
        (encoder==6 && cu.pop==POP_SOUND_CHORD) || (encoder==1 && cu.pop==POP_ALGO)))) return d;
    d.available=1;
    if (page==0 && (encoder==0 || encoder==6)) {
        unsigned part=encoder==0?CF_PART_BASS:CF_PART_CHORD;
        d.minimum=1; d.maximum=cf_snd_count(part); d.wraps=1;
        d.value=cf_snd_pos(part)+1;
        uint32_t engine,pos;
        sq_snd_want(sq_cur_pat(),part,&engine,&pos);
        d.available=!cf_stage[part].taken && cf_snd[part].engine==engine && cf_snd[part].pos==pos &&
            trk[part].engine==trk[part].eng_req && !trk[part].xf_on;
    } else if (page==0 && encoder==1) {
        /* ui_algo uses Lock first in each pair, unlike the stored enum. */
        d.value=cs.chord.algo==CF_ALG_TOP_LOCK?0:cs.chord.algo==CF_ALG_TOP?1:
                cs.chord.algo==CF_ALG_SIDE_LOCK?2:3;
        d.maximum=3;
    } else if (page==1 && encoder==0) { d.value=dm_seq_to; d.maximum=1; }
    else if (page==0 && encoder==2) { d.value=cs.chord.quantize; d.maximum=2; }
    else if (page==0 && encoder==3) { d.value=cs.chord.tonic; d.maximum=11; d.wraps=1; d.available=cs.chord.quantize!=CF_Q_OFF; }
    else if (page==0 && encoder==4) {
        d.value=cs.chord.scale; d.maximum=CF_NSCALES-1; d.available=cs.chord.quantize!=CF_Q_OFF;
    } else if (page==0 && encoder==5) {
        int g=trk[CF_PART_CHORD].p[P_GLIDE];
        d.value=g>0?(int)cfe_glide_ms(g):0; d.maximum=1463;
    }
    else if (page==1 && encoder==3) { d.value=cs.click; d.maximum=CF_NCLICKS-1; d.wraps=1; }
    else if (page==1 && encoder==2) { d.value=cs.metro_level; d.maximum=100; }
    else if (page==1 && encoder==4) { d.value=cs.bpm; d.minimum=30; d.maximum=300; d.available=!cf_sn.ext_clock; }
    else if (page==1 && encoder==5) { d.value=cs.beats; d.minimum=2; d.maximum=7; d.available=!cf_sn.dm_on; }
    else if (page==CF4_BASS && encoder==2) { d.value=cs.bass_on; d.maximum=1; }
    else if (page==CF4_BASS && encoder==3) { d.value=cs.bass_level*100/127; d.maximum=100; }
    else if (page==CF4_BASS && encoder==4) { d.value=cs.bass_oct; d.minimum=-2; d.maximum=2; }
    else if (page==CF4_BASS && encoder==5) { d.value=cs.octaver; d.maximum=1; }
    else d.available=0;
    return d;
}
static cf4_dial cf4_chord_key(void) { return cf4_native_dial(0,3); }
static int cf4_chord_condition(void *ctx,const uint8_t *p,unsigned size)
{
    cf4_chord_observer *o=ctx;
    if (!cf4_binding_ok(CF4_UNTIL,p,size)) return 0;
    switch (*p) {
    case CF4C_MAJOR_SELECTED: return o->major_selected;
    case CF4C_MAJOR_PLAYED: return o->major_played;
    case CF4C_MAJOR_NO_BASS: return o->no_bass;
    case CF4C_MAJOR_OCTAVE_BASS: return o->octave_bass;
    case CF4C_DIAL: {
        cf4_dial d=cf4_native_dial(p[1],p[2]);
        int target=(int16_t)tc_u16(p+4);
        return cf4_dial_valid(d,target) && d.value==target;
    }
    case CF4C_PAGE: return cf4_chord_page(ctx,p+1,1);
    case CF4C_PLAYING: return cf_sn.running || cf_sn.sq_on || cf_sn.dm_on;
    case CF4C_STOPPED: return !cf_sn.running && !cf_sn.sq_on && !cf_sn.dm_on && cf_evq_w==cf_evq_r;
    default: return 0;
    }
}
#endif
