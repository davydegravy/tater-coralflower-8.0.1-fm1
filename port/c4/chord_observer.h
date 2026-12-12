/* SPDX-License-Identifier: GPL-3.0-only
 * Initial native binding adapter, included after CoralFlower and engine.h.
 * Read the same settings as ui_knob_info(), including KEY's disabled state.
 * Development-only until the complete C4 player replaces the old player. */
#ifndef TATER_CF4_CHORD_OBSERVER_H
#define TATER_CF4_CHORD_OBSERVER_H
#include "bindings.h"
#include "dial.h"
typedef struct {
    uint32_t serial, strike_serial, mask;
    uint8_t major_played, major_selected, no_bass, octave_bass;
    uint8_t pending_key, root, inv, bass, drum_changed, pitch_written, song_confirmed, take_done;
} cf4_chord_observer;
static int cf4_chord_supports(unsigned tag,const uint8_t *p,unsigned size)
{
    /* Only bindings implemented by this adapter may mount. */
    return cf4_binding_ok(tag,p,size);
}
static void cf4_chord_begin(void *ctx)
{
    cf4_chord_observer *o=ctx;
    *o=(cf4_chord_observer){.serial=cf_sn.out.serial,.pending_key=255};
}
/* Only a fresh physical root in the action phase can arm a chord check.
 * A dial edit, demo note or existing latch alone must never count. */
static void cf4_chord_strike(cf4_chord_observer *o,unsigned key)
{
    if (cf_key_role(cs.chord.algo,key,0)!=CF_ROLE_ROOT) return;
    o->pending_key=key; o->strike_serial=cf_sn.out.serial; o->mask=0;
}
static void cf4_chord_observe(cf4_chord_observer *observer)
{
    const cf_chord_out_t *o=&cf_sn.out;
    if (observer->pending_key<CF_NKEYS && o->serial!=observer->strike_serial && cf_evq_w==cf_evq_r) {
        unsigned key=observer->pending_key;
        observer->pending_key=255;
        if ((cu.pkeys&(1u<<key)) && !o->single && o->sounding && o->n>=2 &&
            o->root_note==cf_key_root_note(&cs.chord,key)) {
            observer->mask=o->mask; observer->root=o->root_pc; observer->inv=o->inv;
            observer->bass=cf_sn.nb?cf_sn.bass[0]%12:255;
        }
    }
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
_Static_assert(SQ_NPAT==CF4_PATTERNS && SQ_SONG==CF4_SLOTS && SQ_NTRK==4 &&
    SQ_CHORDS==0 && SQ_BASS==1 && SQ_LAYER==2 && SQ_DRUMS==3,"review sequencer bindings");
_Static_assert(DM_N==CF4_RHYTHMS && SQ_NKIT==CF4_KITS,"review rhythm bindings after bank changes");
_Static_assert(CF_NTYPES==8 && CF_NADDS==19 && CF_INV_AUTO==-1,"review SEL bindings");
static int cf4_sel_index(unsigned key)
{
    int index;
    if (cf_key_role(cs.chord.algo,key,&index)!=CF_ROLE_BUTTON || cf_is_off(&cs.chord,index)) return -1;
    return index;
}
static unsigned cf4_current_page(void)
{
    _Static_assert(CFX_FILTER==0 && CFX_REVERB==1 && CFX_DELAY==2 && CFX_DIST==3 &&
        CFX_CHORUS==4 && CFX_PHASER==5 && CFX_N==6,"review FX bindings after chain changes");
    if (cu.scr==SCR_EDIT) {
        if (!cfe_fm6(cu.edit_part) && !cfe_va(cu.edit_part)) return CF4_EDIT;
        return CF4_EDIT_FIRST+16*cu.edit_part+8*cfe_va(cu.edit_part)+cu.edit_sec;
    }
    if (cu.scr==SCR_ENV) return CF4_ENV_LINKED+cu.env_tgt;
    if (cu.scr==SCR_SEL) return CF4_SEL;
    if (cu.scr==SCR_FX) return CF4_FX_FILTER+cfx_sel();
    if (cu.scr==SCR_SQED && squ.pat<2)
        return (squ.trk==SQ_DRUMS?CF4_GRID_A:CF4_CHORDS_A+2*squ.trk)+squ.pat;
    if (cu.scr==SCR_SQ) return squ.pat==SQ_SONGPG?CF4_SONG:CF4_TRACK_CHORDS+squ.trk;
    if (cu.scr==SCR_DRUM) return CF4_RHYTHM;
    if (cu.scr==SCR_ARP) return cu.page[SCR_ARP]?CF4_FEEL:CF4_PATTERN;
    return cu.scr==SCR_HOME?CF4_HOME:cu.scr==SCR_SEQ?CF4_METRO:
           cu.scr==SCR_BASS?CF4_BASS:CF4_PAGES;
}
static int cf4_on_page(unsigned page)
{
    if (page==CF4_SEQ) return cu.scr==SCR_SQ;
    if (page==CF4_TRACKS) return cu.scr==SCR_SQ && squ.pat<SQ_NPAT;
    if (page==CF4_EDIT) return cu.scr==SCR_EDIT;
    if (page>=CF4_EDIT_CHORD && page<=CF4_EDIT_LAYER)
        return cu.scr==SCR_EDIT && cu.edit_part==page-CF4_EDIT_CHORD;
    if (page==CF4_ENV) return cu.scr==SCR_ENV;
    if (page==CF4_FX) return cu.scr==SCR_FX;
    return page==CF4_ARP?cu.scr==SCR_ARP:page<CF4_PAGES && page==cf4_current_page();
}
static int cf4_chord_page(void *ctx,const uint8_t *p,unsigned size)
{
    (void)ctx;
    return size==1 && cf4_on_page(p[0]) && !cu.pop;
}
/* Match cf_env_fmt at each precision change. Number consecutive labels
 * instead of packing a minute in tenths of milliseconds in a 16-bit dial. */
static unsigned cf4_env_time(uint32_t ms10)
{
    if (ms10<100) return ms10;
    if (ms10<10000) return 90+(ms10+5)/10;
    if (ms10<100000) return 990+(ms10+50)/100;
    if (ms10<600000) return 1890+(ms10+500)/1000;
    return CF4_ENV_TIME_MAX;
}
static int cf4_sound_ready(unsigned part)
{
    uint32_t engine,pos;
    sq_snd_want(sq_cur_pat(),part,&engine,&pos);
    return !cf_stage[part].taken && cf_snd[part].engine==engine && cf_snd[part].pos==pos &&
        trk[part].engine==trk[part].eng_req && !trk[part].xf_on;
}
static int cf4_env_ready(unsigned target)
{
    if (target==0) return cf4_sound_ready(CF_PART_CHORD) && cf4_sound_ready(CF_PART_BASS);
    return cf4_sound_ready(target==1?CF_PART_CHORD:target==2?CF_PART_BASS:CF_PART_LAYER);
}
/* Interpret a dynamic column according to the live VA mode, as va_desc
 * does. Only the first knob on page 1 and second on page 2 change roles. */
static unsigned cf4_live_slot(unsigned page,unsigned encoder)
{
    unsigned pg=cu.page[SCR_EDIT],part=cu.edit_part;
    if (!cf4_osc(page) || pg>1 || encoder!=pg+2) return pg;
    const eng_deep_t *dp=cfe_deep(part);
    if (!dp) return pg;
    unsigned base=2*cu.edit_sec;
    int mode=dp->get(&trk[part],base+1,0);
    if (mode==1) return pg?CF4_OS_PERCENT:CF4_OS_MORPH;
    if (mode!=2) return pg;
    if (!pg) return CF4_OS_NOISE;
    int noise=dp->get(&trk[part],base,0);
    return noise==1?CF4_OS_COLOR:noise==2?CF4_OS_DENS:CF4_OS_WHITE;
}
static cf4_dial cf4_edit_dial(unsigned page,unsigned encoder)
{
    cf4_dial d={0};
    unsigned part=cu.edit_part,sec=cu.edit_sec,pg=cu.page[SCR_EDIT];
    if (!cf4_sound_ready(part)) return d;
    if (encoder==0) {
        d.value=pg; d.maximum=cfe_npages(part,sec)-1; d.available=1;
        return d;
    }
    unsigned k=encoder-2,limit=cf4_edit_limit(page,cf4_live_slot(page,encoder),k);
    if (!limit) return d;
    if (cfe_glide_pg(part,sec,pg)) {
        const int16_t *p=trk[part].p;
        d.value=p[k==0?P_VOICE:k==1?P_GLIDE:P_PRIO];
    } else if (cfe_fm6(part)) {
        const cfe_col_t *c=&cfe_fm6_page(sec,pg)->col[k];
        if (c->view==EV_NONE || c->max-c->min!=(int)limit) return d;
        d.value=fm6_patch[part][cfe_byte(sec,c)]-c->min;
    } else {
        const eng_deep_t *dp=cfe_deep(part);
        unsigned idx=CFE_VA_SEC[sec][0]+pg;
        if (!dp || idx>=dp->npages) return d;
        const param_desc_t *pd=dp->desc?dp->desc(&trk[part],idx,k):0;
        if (!pd) pd=&dp->pages[idx].col[k];
        if (!pd->label || pd->max-pd->min!=(int)limit) return d;
        d.value=dp->get(&trk[part],idx,k)-pd->min;
    }
    d.maximum=limit; d.available=1;
    return d;
}
static unsigned cf4_pitch_pos(void) { return squ.bar*16u+squ.step; }
/* Derive both the guidance and the completion check from the current
 * pattern. Correct existing cells count, independent of tap order. */
static unsigned cf4_drum_missing(const uint8_t *p)
{
    unsigned hits=sq_cur()->hit[p[2]][p[3]];
    return tc_u16(p+4)&(p[6]?~hits:hits);
}
static unsigned cf4_note_missing(const uint8_t *p)
{
    const sq_pat_t *pat=sq_cur();
    unsigned missing=0;
    for (unsigned i=0;i<16;i++) if (p[3+i]!=255) missing|=1u<<i;
    for (unsigned i=0;i<pat->nev && missing;i++) {
        const sq_ev_t *e=&pat->ev[i];
        if (e->trk!=squ.trk || e->bar!=p[2] || e->n!=1 || e->pos>=96 || e->pos%6) continue;
        unsigned step=e->pos/6;
        if (e->note[0]==p[3+step]) missing&=~(1u<<step);
    }
    return missing;
}
/* sq_at can return a sustained note from an earlier cell. A lesson only
 * accepts an event beginning at the frame, including for length changes. */
static const sq_ev_t *cf4_pitch_event(void)
{
    const sq_pat_t *pat=sq_cur();
    int i=sq_at(pat,squ.trk,squ.bar,squ.step);
    if (i<0) return 0;
    const sq_ev_t *e=&pat->ev[i];
    return e->bar==squ.bar && e->pos==6*squ.step?e:0;
}
static int cf4_pitch_matches(const sq_ev_t *e,const uint8_t *p,unsigned n)
{
    if (!e || !cf4_on_page(p[1]) || p[2]!=cf4_pitch_pos()) return 0;
    if (n==4) return e->n==1 && e->note[0]==p[3];
    cf_form_t form={p[4],CF_ADDS[p[5]],0,0};
    return e->n>=2 && e->root==p[3] && e->mask==(cf_form_mask(&form)&0xfffu);
}
static cf4_dial cf4_native_dial(unsigned page,unsigned encoder)
{
    cf4_dial d={0,0,0,0,0};
    if (!cf4_on_page(page)) return d;
    /* The native popup shows this encoder's value. Other readings remain hidden.
     * The page gate still waits for the popup to close before advancing. */
    if (page==CF4_EDIT_LAYER && encoder==6) {
        d.minimum=1; d.maximum=cf_snd_count(CF_PART_LAYER); d.wraps=1;
        d.value=cf_snd_pos(CF_PART_LAYER)+1;
        d.available=(!cu.pop || cu.pop==POP_SOUND_LAYER) && cf4_sound_ready(CF_PART_LAYER);
        return d;
    }
    if (cu.pop && (page || !((encoder==0 && cu.pop==POP_SOUND_BASS) ||
        (encoder==6 && cu.pop==POP_SOUND_CHORD) || (encoder==1 && cu.pop==POP_ALGO)))) return d;
    if (cf4_edit_section(page)) return cf4_edit_dial(page,encoder);
    d.available=1;
    if (cf4_pitch_page(page) && encoder==0) {
        d.minimum=1; d.maximum=sq_cur()->bars*16; d.value=cf4_pitch_pos()+1; d.wraps=1;
    } else if (cf4_pitch_page(page) && encoder==2) {
        const sq_ev_t *e=cf4_pitch_event();
        if (!e) return (cf4_dial){0};
        d.minimum=1; d.maximum=sq_room(sq_cur(),e)/6;
        d.value=sq_len_steps(sq_cur(),e);
    } else if (cf4_grid_page(page) && encoder==0) {
        d.minimum=1; d.maximum=sq_tbars(sq_cur(),SQ_DRUMS); d.value=squ.bar+1; d.wraps=1;
    } else if (page==CF4_SEQ && encoder==0) { d.value=squ.pat; d.maximum=SQ_SONGPG; }
    else if (page==CF4_TRACKS && encoder==1) { d.value=squ.trk; d.maximum=SQ_NTRK-1; }
    else if (page==CF4_SONG && encoder==1) {
        d.minimum=1; d.value=squ.slot+1; d.maximum=sq_st.song.n; d.available=squ.slot<sq_st.song.n;
    } else if (cf4_track_page(page) && encoder==2) { d.value=sq_level(squ.trk)*100/127; d.maximum=100; }
    else if (cf4_track_page(page) && encoder==5) { d.value=(sq_cur()->mute>>squ.trk)&1; d.maximum=1; }
    else if (page==0 && (encoder==0 || encoder==6)) {
        unsigned part=encoder==0?CF_PART_BASS:CF_PART_CHORD;
        d.minimum=1; d.maximum=cf_snd_count(part); d.wraps=1;
        d.value=cf_snd_pos(part)+1;
        d.available=cf4_sound_ready(part);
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
    else if (page==CF4_FX && encoder==0) { d.value=cu.fx_pos; d.maximum=CFX_N-1; }
    else if (page==CF4_ENV && encoder==0) {
        d.value=cu.env_tgt; d.maximum=3; d.wraps=1;
    } else if (cf4_env_page(page) && encoder>=2 && encoder<=5 && cf4_env_ready(cu.env_tgt)) {
        uint32_t value=cf_env_val(env_part(),encoder-2);
        d.value=encoder==4?value:cf4_env_time(value);
        d.maximum=encoder==4?100:CF4_ENV_TIME_MAX;
    }
    else if (page==CF4_SEL) {
        const cf_form_t *form=sel_form();
        if (encoder==0) {
            d.value=cu.sel_btn; d.wraps=1;
            d.maximum=(cs.chord.algo>=CF_ALG_SIDE?CF_SIDE_NBTN:CF_TOP_NBTN)-1;
        } else if (cf_is_off(&cs.chord,cu.sel_btn)) d.available=0;
        else if (encoder==2) { d.value=form->type; d.maximum=CF_NTYPES-1; }
        else if (encoder==3) { d.value=cf_adds_index(form->add); d.maximum=CF_NADDS-1; }
        else if (encoder==4) { d.value=form->inv-CF_INV_AUTO; d.maximum=4; }
        else if (encoder==5) { d.value=form->bass; d.maximum=5; }
        else d.available=0;
    }
    else if (page>=CF4_FX_FILTER && page<=CF4_FX_PHASER) {
        unsigned e=cfx_sel();
        if (encoder==1) { d.value=cu.fx_pos+1; d.minimum=1; d.maximum=CFX_N; }
        else if (encoder==2) { d.value=cfx_is_on(e); d.maximum=1; }
        else if (encoder>=3 && encoder<=5 && cfx_is_on(e)) {
            d.value=cs.fx.v[e][encoder-3];
            d.maximum=encoder==3 && (e==CFX_FILTER || e==CFX_REVERB)?2:
                encoder==4 && e==CFX_FILTER?99:100;
        } else d.available=0;
    }
    else if (page==CF4_RHYTHM) {
        unsigned r=dm_cur();
        if (encoder==0) { d.value=r; d.maximum=DM_N-1; d.available=!sqk.on; }
        else if (encoder==2) {
            /* Internal kit IDs are not in the order used by the knob. */
            unsigned i=0;
            while (i<SQ_NKIT && SQ_KIT_ORDER[i]!=dm_kit(r)) i++;
            d.value=i; d.maximum=SQ_NKIT-1; d.available=!sqk.on && i<SQ_NKIT;
        } else if (encoder==3) { d.value=cs.level_drums*100/127; d.maximum=100; }
        else if (encoder==4) { d.value=cs.bpm; d.minimum=30; d.maximum=300; d.available=!cf_sn.ext_clock; }
        else if (encoder==5) { d.value=dm_swing(r); d.maximum=100; d.available=!sqk.on; }
        else d.available=0;
    }
    else if (page==CF4_ARP && encoder==0) { d.value=cu.page[SCR_ARP]; d.maximum=1; d.wraps=1; }
    else if (page==CF4_PATTERN && encoder==2) { d.value=cu.arp_on; d.maximum=1; }
    else if (page==CF4_PATTERN && encoder==3) { d.value=cs.arp.mode; d.maximum=CF_ARP_NMODES-1; }
    else if (page==CF4_PATTERN && encoder==4) { d.value=cs.arp.oct; d.minimum=1; d.maximum=4; }
    else if (page==CF4_PATTERN && encoder==5) {
        if (CF_ARP_STRUMMING(cs.arp.mode)) {
            d.value=CF4_STRUM_BASE+cs.arp.strum_ms;
            d.minimum=CF4_STRUM_BASE+5; d.maximum=CF4_STRUM_BASE+250;
        } else { d.value=cs.arp.rate; d.maximum=CF_ARP_NRATES-1; }
    }
    else if (page==CF4_FEEL && encoder==2) {
        d.value=cs.bpm; d.minimum=30; d.maximum=300; d.available=!cf_sn.ext_clock;
    } else if (page==CF4_FEEL && encoder==3) {
        d.value=cs.arp.gate; d.minimum=20; d.maximum=100; d.available=!CF_ARP_STRUMMING(cs.arp.mode);
    } else if (page==CF4_FEEL && encoder==4) {
        d.value=cs.arp.swing; d.minimum=50; d.maximum=75; d.available=!CF_ARP_STRUMMING(cs.arp.mode);
    } else if (page==CF4_FEEL && encoder==5) { d.value=cs.arp.latch; d.maximum=1; }
    else d.available=0;
    return d;
}
/* A completed range fills the frame even after crossing the boundary.
 * Show me uses the same first acceptable value as the framed control. */
static int cf4_dial_goal(const uint8_t *p,cf4_dial d)
{
    int target=(int16_t)tc_u16(p+3);
    if (cf4_pitch_page(p[0]) && p[1]==2) return cf4_pitch_pos()==p[4]?p[3]:-1;
    if (cf4_edit_section(p[0]) && p[1]) {
        if (!d.available || cf4_edit_slot(p[0],target)!=cf4_live_slot(p[0],p[1])) return -1;
        int lo=target&127,hi=lo+(target>>cf4_edit_shift(p[0]));
        if (p[2]==CF4_IS) return clampi(d.value,lo,hi);
        if (p[2]==CF4_IS_NOT) {
            if (d.value<lo || d.value>hi) return d.value;
            return lo && (hi==d.maximum || d.value-lo<=hi-d.value)?lo-1:hi+1;
        }
        target=lo;
    }
    if (p[0]==CF4_SEL) {
        int index=cf4_sel_index(p[4]);
        if (!p[1]) return index;
        return index==cu.sel_btn?p[3]:-1;
    }
    if (p[0]==CF4_FX) {
        for (unsigned i=0;i<CFX_N;i++) if (cs.fx.order[i]==target) return (int)i;
        return -1;
    }
    if (cf4_fx_scaled(p[0],p[1]) && (p[2]==CF4_IS || p[2]==CF4_IS_NOT)) {
        int lo=target&255,hi=target>>8;
        if (p[2]==CF4_IS) return clampi(d.value,lo,hi);
        if (d.value<lo || d.value>hi) return d.value;
        return lo && (hi==d.maximum || d.value-lo<=hi-d.value)?lo-1:hi+1;
    }
    int step=(int)cf4_linear_step(p[0],p[1]);
    switch (p[2]) {
    case CF4_ABOVE: return d.value>target?d.value:target+step;
    case CF4_BELOW: return d.value<target?d.value:target-step;
    case CF4_AT_LEAST: return d.value>=target?d.value:target;
    case CF4_AT_MOST: return d.value<=target?d.value:target;
    case CF4_IS_NOT: return d.value!=target?d.value:target==d.maximum?target-step:target+step;
    default: return target;
    }
}
static cf4_dial cf4_chord_key(void) { return cf4_native_dial(0,3); }
/* Both live takes and grid prompts count stored onsets, including all bars. */
static unsigned cf4_event_count(unsigned pat,unsigned track,unsigned lane)
{
    const sq_pat_t *pattern=&sq_st.pat[pat];
    unsigned count=0;
    if (track==SQ_DRUMS) {
        for (unsigned bar=0;bar<pattern->bars;bar++) {
            unsigned bits=pattern->hit[lane][bar]&0xffffu;
            while (bits) { bits&=bits-1; count++; }
        }
    } else {
        for (unsigned i=0;i<pattern->nev;i++) count+=pattern->ev[i].trk==track;
    }
    return count;
}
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
        int target=cf4_dial_goal(p+1,d);
        return cf4_dial_valid(d,target) && d.value==target;
    }
    case CF4C_CHORD: {
        cf_form_t f={p[2],CF_ADDS[p[3]],0,0};
        return o->root==p[1] && o->mask==cf_form_mask(&f) &&
            (p[4]==255 || o->inv==p[4]) && (p[5]==255 || o->bass==p[5]);
    }
    case CF4C_COUNT:
        return cf4_on_page(p[1]) && !cu.pkeys && sq_beats==4 &&
            (squ.trk!=SQ_DRUMS || squ.lane==p[2]) &&
            cf4_event_count(squ.pat,squ.trk,p[2])>=p[3];
    case CF4C_TAKE:
        return o->take_done && squ.pat==p[1] && squ.trk==p[2] && cf_sn.sq_rec==255;
    case CF4C_WRITTEN:
        return o->pitch_written && cf4_on_page(p[1]) && cf4_pitch_matches(cf4_pitch_event(),p,size);
    case CF4C_DRUM_LANE: return cf4_on_page(p[1]) && squ.lane==p[2];
    case CF4C_DRUM_SET:
        return cf4_on_page(p[1]) && sq_beats==4 && !cu.pkeys && squ.lane==p[2] &&
            squ.bar==p[3] && !cf4_drum_missing(p);
    case CF4C_NOTE_SET:
        return cf4_on_page(p[1]) && sq_beats==4 && !cu.pkeys && squ.bar==p[2] && !cf4_note_missing(p);
    case CF4C_DRUM_HIT:
        return o->drum_changed && cf4_on_page(p[1]) && squ.lane==p[2] && squ.bar==p[3] &&
            ((sq_cur()->hit[p[2]][p[3]]>>p[4])&1u)==p[5];
    case CF4C_PATTERN_PLAYING:
        return cf_sn.sq_on && !cf_sn.sq_song && cf_sn.sq_pat==p[1] &&
            cf_sn.sq_next==0xff && cf_evq_w==cf_evq_r;
    case CF4C_SONG_ORDER:
        return o->song_confirmed && cf4_on_page(CF4_SONG) && sq_st.song.n==size-1 &&
            !memcmp(sq_st.song.pat,p+1,size-1);
    case CF4C_SONG_PLAYING:
        return cf_sn.sq_on && cf_sn.sq_song && cf_sn.sq_slot+1==p[1] &&
            cf_sn.sq_next==0xff && cf_evq_w==cf_evq_r;
    case CF4C_RHYTHM_PLAYING:
        return dm_plays(p[1]) && cf_sn.dm_next==0xff && cf_evq_w==cf_evq_r;
    case CF4C_ARP_LATCHED: return cf_sn.arp_on && cf_sn.arp_latched && cf_sn.arp_n;
    case CF4C_PAGE: return cf4_chord_page(ctx,p+1,1);
    case CF4C_PLAYING: return cf_sn.running || cf_sn.sq_on || cf_sn.dm_on;
    case CF4C_STOPPED: return !cf_sn.running && !cf_sn.sq_on && !cf_sn.dm_on && cf_evq_w==cf_evq_r;
    default: return 0;
    }
}
#endif
