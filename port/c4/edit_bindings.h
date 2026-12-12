/* SPDX-License-Identifier: GPL-3.0-only
 * EDIT section IDs follow the physical keys, grouped by part then engine.
 * Page and value occupy three and seven bits. Five more encode adjacent
 * positions with one display label, for example VA's LP>BP. */
#ifndef TATER_CF4_EDIT_BINDINGS_H
#define TATER_CF4_EDIT_BINDINGS_H
static int cf4_edit_section(unsigned page)
{
    return page>=CF4_EDIT_FIRST && page<CF4_EDIT_END;
}
/* VA oscillators use two physical pages. Additional slots distinguish the
 * same knob under different modes and noise types. Only the layered VA MOD
 * section needs a fourth page bit (Glide is page 9). */
enum { CF4_OS_MORPH=2, CF4_OS_PERCENT, CF4_OS_NOISE, CF4_OS_COLOR, CF4_OS_DENS, CF4_OS_WHITE };
static int cf4_osc(unsigned page)
{
    unsigned sec=(page-CF4_EDIT_FIRST)%16;
    return sec>=8 && sec<12;
}
static unsigned cf4_edit_shift(unsigned page)
{
    return page==CF4_EDIT_FIRST+47?11:10;
}
static unsigned cf4_edit_slot(unsigned page,unsigned v)
{
    return (v&((1u<<cf4_edit_shift(page))-1))>>7;
}
static unsigned cf4_edit_count(unsigned page)
{
    static const uint8_t count[]={6,6,6,6,6,6,2,3, 2,2,2,2,2,8,6,8};
    unsigned id=page-CF4_EDIT_FIRST;
    return count[id%16]+(id==39 || id==47);
}
/* Maximum normalized index per knob. Zero means an empty column.
 * Checked against the engine descriptors in test_dials. */
static unsigned cf4_edit_limit(unsigned page,unsigned pg,unsigned k)
{
    static const uint8_t fm[][4]={
        {99,99,99,99},{99,99,99,99},{14,31,99,1},{3,7,99,0},{99,99,99,0},{3,3,7,0},
        {31,7,1,48},{5,99,99,99},{99,7,1,0}
    };
    static const uint8_t va[][4]={
        {5,127,48,127},{2,127,1,0},{2,127,1,1},
        {127,127,127,127},{127,0,127,127},{127,127,0,0},{127,0,0,0},
        {127,4,127,127},{1,1,1,1},{12,29,127,0}
    };
    unsigned sec=(page-CF4_EDIT_FIRST)%16;
    if (k>=4) return 0;
    if (cf4_osc(page) && pg>=2) {
        if (pg==CF4_OS_MORPH) return k==0?127:0;
        if (pg==CF4_OS_NOISE) return k==0?2:0;
        return pg<=CF4_OS_WHITE && k==1?127:0;
    }
    if (pg>=cf4_edit_count(page)) return 0;
    if ((sec==7 && pg==3) || (sec==15 && pg==8)) {
        static const uint8_t glide[]={3,127,2,0};
        return glide[k];
    }
    if (sec<8) return fm[sec==7?6+pg:pg][k];
    if (sec<12) return va[pg?1+(sec&1):0][k];
    if (sec==12) return va[3+pg][k];
    if (sec==13) return va[pg%2?(pg==1?5:6):3][k];
    if (sec==14) return va[pg<4?7:pg==4?8:6][k];
    return va[9][k];
}
static int cf4_edit_operand(const uint8_t *p,unsigned v)
{
    if (!p[1]) return p[2]==CF4_IS && v<cf4_edit_count(p[0]);
    if (p[1]<2 || p[1]>5 || v>=32768) return 0;
    unsigned lo=v&127, hi=lo+(v>>cf4_edit_shift(p[0]));
    unsigned max=cf4_edit_limit(p[0],cf4_edit_slot(p[0],v),p[1]-2);
    if (!max || hi>max) return 0;
    if (p[2]==CF4_IS) return 1;
    if (p[2]==CF4_IS_NOT) return lo || hi<max;
    return lo==hi && (p[2]==CF4_AT_LEAST || p[2]==CF4_AT_MOST);
}
#endif
