/* SPDX-License-Identifier: GPL-3.0-only
 * Initial native binding adapter, included after CoralFlower and engine.h.
 * Read the same settings as ui_knob_info(), including KEY's disabled state.
 * Development-only until the complete C4 player replaces the old player. */
#ifndef TATER_CF4_CHORD_OBSERVER_H
#define TATER_CF4_CHORD_OBSERVER_H
#include "bindings.h"
#include "dial.h"
typedef struct { uint32_t serial; uint8_t major_played, major_selected; } cf4_chord_observer;
static int cf4_chord_supports(unsigned tag,const uint8_t *p,unsigned size)
{
    /* Only bindings implemented by this adapter may mount. */
    if (tag==CF4_UNTIL && size && (p[0]==CF4C_PLAYING || p[0]==CF4C_STOPPED)) return 0;
    return cf4_binding_ok(tag,p,size);
}
static void cf4_chord_begin(void *ctx)
{
    cf4_chord_observer *o=ctx;
    o->serial=cf_sn.out.serial; o->major_played=o->major_selected=0;
}
static void cf4_chord_observe(cf4_chord_observer *observer)
{
    const cf_chord_out_t *o=&cf_sn.out;
    if (o->buttons==(1u<<8) && (cu.pkeys&(1u<<20))) observer->major_selected=1;
    if (!o->single && o->sounding && o->type==CF_T_MAJ && o->n>=3 &&
        o->root_note==cf_key_root_note(&cs.chord,7) && o->serial!=observer->serial &&
        (cu.pkeys&(1u<<7))) observer->major_played=1;
}
static int cf4_chord_page(void *ctx,const uint8_t *p,unsigned size)
{
    (void)ctx;
    return size==1 && !p[0] && cu.scr==SCR_HOME && !cu.pop;
}
static cf4_dial cf4_chord_key(void)
{
    cf4_dial value={(int16_t)cs.chord.tonic,0,11,
        cu.scr==SCR_HOME && !cu.pop && cs.chord.quantize!=CF_Q_OFF,1};
    return value;
}
static int cf4_chord_condition(void *ctx,const uint8_t *p,unsigned size)
{
    cf4_chord_observer *o=ctx;
    if (!cf4_binding_ok(CF4_UNTIL,p,size)) return 0;
    switch (*p) {
    case CF4C_MAJOR_SELECTED: return o->major_selected;
    case CF4C_MAJOR_PLAYED: return o->major_played;
    case CF4C_DIAL: {
        cf4_dial d=cf4_chord_key();
        return cf4_dial_valid(d,tc_u16(p+4)) && d.value==(int)tc_u16(p+4);
    }
    /* Transport conditions require a deliberate mapping of the separate players.
     * Do not guess whether running, sq_on or dm_on is the intended transport. */
    default: return 0;
    }
}
#endif
