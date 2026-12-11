/* SPDX-License-Identifier: GPL-3.0-only
 * First CoralFlower C4 binding schemas. Validation is not execution support.
 * All numbers here are fit-specific, not SLOOP operation or page numbers. */
#ifndef TATER_CF4_BINDINGS_H
#define TATER_CF4_BINDINGS_H
#include "schema.h"
enum { CF4C_MAJOR_SELECTED=1, CF4C_MAJOR_PLAYED, CF4C_DIAL, CF4C_PLAYING, CF4C_STOPPED };
enum { CF4S_BEAT=1, CF4S_TEMPO, CF4S_METRE };
/* Dial operand: page, encoder, comparator, signed little-endian target.
 * Comparator numbers match the shared course convention; currently equality only. */
static int cf4_dial_operand_ok(const uint8_t *p,unsigned n)
{
    return n==5 && p[0]==0 && p[1]==3 && p[2]==2 && tc_u16(p+3)<12;
}
static int cf4_binding_ok(unsigned tag,const uint8_t *p,unsigned n)
{
    if (tag==CF4_PAGE) return n==1 && p[0]==0; /* HOME */
    if (tag==CF4_DIAL) return cf4_dial_operand_ok(p,n);
    if (tag==CF4_SETUP_FIELD && n) {
        if (p[0]==CF4S_BEAT) return n==2 && p[1]<=1;
        if (p[0]==CF4S_TEMPO) return n==3 && tc_u16(p+1)>=30 && tc_u16(p+1)<=300;
        if (p[0]==CF4S_METRE) return n==2 && p[1]>=1 && p[1]<=12;
        return 0;
    }
    if (tag!=CF4_UNTIL || !n) return 0;
    switch (p[0]) {
    case CF4C_MAJOR_SELECTED: case CF4C_MAJOR_PLAYED:
    case CF4C_PLAYING: case CF4C_STOPPED: return n==1;
    case CF4C_DIAL: return cf4_dial_operand_ok(p+1,n-1);
    default: return 0;
    }
}
#endif
