/* SPDX-License-Identifier: GPL-3.0-only
 * First CoralFlower C4 binding schemas. Validation is not execution support.
 * All numbers here are fit-specific, not SLOOP operation or page numbers. */
#ifndef TATER_CF4_BINDINGS_H
#define TATER_CF4_BINDINGS_H
#include "schema.h"
enum { CF4C_MAJOR_SELECTED=1, CF4C_MAJOR_PLAYED, CF4C_DIAL, CF4C_PLAYING, CF4C_STOPPED, CF4C_PAGE,
       CF4C_MAJOR_NO_BASS, CF4C_MAJOR_OCTAVE_BASS };
enum { CF4S_BEAT=1, CF4S_TEMPO, CF4S_METRE };
enum { CF4_HOME, CF4_METRO, CF4_BASS, CF4_PAGES };
static unsigned cf4_page_button(unsigned page)
{
    return page==CF4_HOME?8:page==CF4_METRO?11:5;
}
/* Dial operand: page, encoder, comparator, signed little-endian target.
 * Comparator numbers match the shared course convention; currently equality only. */
static int cf4_dial_operand_ok(const uint8_t *p,unsigned n)
{
    if (n!=5 || p[2]!=2) return 0;
    unsigned v=tc_u16(p+3);
    if (p[0]==CF4_BASS) {
        if (p[1]==2 || p[1]==5) return v<=1;
        if (p[1]==3) return v<=100;
        return p[1]==4 && (int16_t)v>=-2 && (int16_t)v<=2;
    }
    if (p[0]==0 && (p[1]==0 || p[1]==6)) return v>=1 && v<=160;
    if (p[0]==0 && p[1]==1) return v<4;
    if (p[0]==1 && p[1]==0) return v<=1;
    if (p[0]==0 && p[1]==5) {
        /* Native HOME GLIDE detents, expressed in displayed milliseconds. */
        static const uint16_t ms[]={0,6,13,23,33,44,57,71,87,105,131,160,192,236,285,349,420,510,625,768,944,1158,1463};
        for (unsigned i=0;i<sizeof ms/sizeof ms[0];i++) if (v==ms[i]) return 1;
        return 0;
    }
    if (p[0]==0) return (p[1]==2 && v<=2) || (p[1]==3 && v<12) || (p[1]==4 && v<27);
    if (p[0]==1) return (p[1]==2 && v<=100) || (p[1]==3 && v<5) || (p[1]==4 && v>=30 && v<=300) ||
        (p[1]==5 && v>=2 && v<=7);
    return 0;
}
static int cf4_binding_ok(unsigned tag,const uint8_t *p,unsigned n)
{
    if (tag==CF4_PAGE) return n==1 && p[0]<CF4_PAGES;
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
    case CF4C_MAJOR_NO_BASS: case CF4C_MAJOR_OCTAVE_BASS:
    case CF4C_PLAYING: case CF4C_STOPPED: return n==1;
    case CF4C_PAGE: return n==2 && p[1]<CF4_PAGES;
    case CF4C_DIAL: return cf4_dial_operand_ok(p+1,n-1);
    default: return 0;
    }
}
#endif
