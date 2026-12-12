/* SPDX-License-Identifier: GPL-3.0-only
 * First CoralFlower C4 binding schemas. Validation is not execution support.
 * All numbers here are fit-specific, not SLOOP operation or page numbers. */
#ifndef TATER_CF4_BINDINGS_H
#define TATER_CF4_BINDINGS_H
#include "schema.h"
enum { CF4C_MAJOR_SELECTED=1, CF4C_MAJOR_PLAYED, CF4C_DIAL, CF4C_PLAYING, CF4C_STOPPED, CF4C_PAGE,
       CF4C_MAJOR_NO_BASS, CF4C_MAJOR_OCTAVE_BASS, CF4C_ARP_LATCHED, CF4C_RHYTHM_PLAYING, CF4C_CHORD,
       CF4C_PATTERN_PLAYING, CF4C_SONG_PLAYING, CF4C_DRUM_LANE, CF4C_DRUM_HIT, CF4C_WRITTEN, CF4C_SONG_ORDER,
       CF4C_DRUM_SET, CF4C_NOTE_SET, CF4C_TAKE, CF4C_COUNT };
enum { CF4S_BEAT=1, CF4S_TEMPO, CF4S_METRE, CF4S_BACKING, CF4S_DRUMS, CF4S_NOTES,
       CF4S_COLLECTION, CF4S_PATTERN, CF4S_FX, CF4S_FACTORY };
enum { CF4_HOME, CF4_METRO, CF4_BASS, CF4_ARP, CF4_PATTERN, CF4_FEEL, CF4_RHYTHM,
       CF4_FX, CF4_FX_FILTER, CF4_FX_REVERB, CF4_FX_DELAY, CF4_FX_DIST, CF4_FX_CHORUS, CF4_FX_PHASER,
       CF4_SEL, CF4_ENV, CF4_ENV_LINKED, CF4_ENV_CHORD, CF4_ENV_BASS, CF4_ENV_LAYER,
       CF4_EDIT, CF4_EDIT_CHORD, CF4_EDIT_BASS, CF4_EDIT_LAYER, CF4_EDIT_FIRST,
       CF4_EDIT_END=CF4_EDIT_FIRST+48, CF4_SEQ=CF4_EDIT_END, CF4_TRACKS,
       CF4_TRACK_CHORDS, CF4_TRACK_BASS, CF4_TRACK_LAYER, CF4_TRACK_DRUMS, CF4_SONG,
       CF4_GRID_A, CF4_GRID_B, CF4_CHORDS_A, CF4_CHORDS_B,
       CF4_BASS_A, CF4_BASS_B, CF4_LAYER_A, CF4_LAYER_B, CF4_PAGES };
static int cf4_grid_page(unsigned page) { return page>=CF4_GRID_A && page<CF4_PAGES; }
static int cf4_pitch_page(unsigned page) { return page>=CF4_CHORDS_A && page<CF4_PAGES; }
static unsigned cf4_grid_pat(unsigned page) { return (page-CF4_GRID_A)%2; }
static unsigned cf4_grid_track(unsigned page) { return cf4_pitch_page(page)?(page-CF4_CHORDS_A)/2:3; }
enum { CF4_PATTERNS=10, CF4_SLOTS=32 };
static int cf4_track_page(unsigned page) { return page>=CF4_TRACK_CHORDS && page<=CF4_TRACK_DRUMS; }
static int cf4_seq_page(unsigned page) { return page>=CF4_SEQ && page<=CF4_SONG; }
enum { CF4_ENV_TIME_MAX=2490 }; /* Displayed times, 0.0 ms through 60 s. */
static int cf4_env_page(unsigned page) { return page>=CF4_ENV_LINKED && page<=CF4_ENV_LAYER; }
enum { CF4_RHYTHMS=23, CF4_KITS=14 };
#include "backing_schema.h"
/* K4 has two native units. Tag milliseconds so 5 ms cannot match rate 1/8T. */
enum { CF4_STRUM_BASE=256 };
static unsigned cf4_page_button(unsigned page)
{
    if (cf4_grid_page(page)) return 6;
    if (cf4_seq_page(page)) return 11;
    if (page>=CF4_EDIT && page<CF4_EDIT_END) return 6;
    if (page==CF4_ENV || cf4_env_page(page)) return 4;
    if (page==CF4_SEL) return 3;
    if (page>=CF4_FX && page<=CF4_FX_PHASER) return 2;
    return page==CF4_HOME?8:(page==CF4_METRO || page==CF4_RHYTHM)?11:page==CF4_BASS?5:10;
}
/* Dial operand: page, encoder, comparator, signed little-endian target.
 * The first six comparison codes follow the SLOOP author vocabulary.
 * Order only makes sense on linear numeric controls, not preset or mode IDs. */
enum { CF4_ABOVE, CF4_BELOW, CF4_IS, CF4_IS_NOT, CF4_AT_LEAST, CF4_AT_MOST };
#include "edit_bindings.h"
static int cf4_fx_scaled(unsigned page,unsigned encoder)
{
    return (page==CF4_FX_FILTER && encoder==4) ||
        (encoder==3 && (page==CF4_FX_DELAY || page==CF4_FX_CHORUS || page==CF4_FX_PHASER));
}
static unsigned cf4_linear_step(unsigned page,unsigned encoder)
{
    if (cf4_track_page(page)) return encoder==2;
    if (cf4_env_page(page)) return encoder>=2 && encoder<=5;
    if (page>=CF4_FX_FILTER && page<=CF4_FX_PHASER)
        return encoder==1 || encoder==4 || encoder==5 || (encoder==3 && page>=CF4_FX_DELAY);
    if (page==CF4_RHYTHM) return encoder==5?5:encoder==3 || encoder==4;
    if (page==CF4_METRO) return encoder==2?5:encoder==4 || encoder==5;
    if (page==CF4_BASS) return encoder==3 || encoder==4;
    if (page==CF4_PATTERN) return encoder==4;
    if (page==CF4_FEEL) return encoder==3?5:encoder==2 || encoder==4;
    return 0;
}
static int cf4_dial_value_ok(const uint8_t *p,unsigned v)
{
    /* Pitched SELECT is a one-based position. LENGTH tags its exact
     * zero-based position in the high byte, with 1..128 in the low byte. */
    if (cf4_pitch_page(p[0])) return p[1]==0?(v>=1 && v<=128):
        p[1]==2 && (v>>8)<128 && (v&255)>=1 && (v&255)<=128-(v>>8);
    if (cf4_grid_page(p[0])) return p[1]==0 && v>=1 && v<=CF4_BARS;
    if (p[0]==CF4_SEQ) return p[1]==0 && v<=CF4_PATTERNS;
    if (p[0]==CF4_TRACKS) return p[1]==1 && v<4;
    if (p[0]==CF4_SONG) return p[1]==1 && v>=1 && v<=CF4_SLOTS;
    if (cf4_track_page(p[0])) return (p[1]==2 && v<=100) || (p[1]==5 && v<=1);
    if (p[0]==CF4_EDIT_LAYER) return p[1]==6 && v>=1 && v<=160;
    if (p[0]==CF4_ENV) return p[1]==0 && v<4;
    if (cf4_env_page(p[0])) return p[1]>=2 && p[1]<=5 && v<=(p[1]==4?100:CF4_ENV_TIME_MAX);
    if (p[0]==CF4_FX) return p[1]==0 && v<6;
    if (p[0]==CF4_SEL) {
        /* High byte names the physical key in either layout. F#5 is HOLD. */
        unsigned key=v>>8, value=v&255;
        if (!(key<=6 || key==8 || key==10 || key==13 || key==15 ||
              key==17 || key==20 || key==22)) return 0;
        if (p[1]==0) return !value;
        if (p[1]==2) return value<8;
        if (p[1]==3) return value<19;
        if (p[1]==4) return value<5;
        return p[1]==5 && value<6;
    }
    if (p[0]>=CF4_FX_FILTER && p[0]<=CF4_FX_PHASER) {
        if (p[1]==1) return v>=1 && v<=6;
        if (p[1]==2) return v<=1;
        if (p[1]==3 && p[0]<=CF4_FX_REVERB) return v<=2;
        if (p[1]==4 && p[0]==CF4_FX_FILTER) return v<=99;
        return p[1]>=3 && p[1]<=5 && v<=100;
    }
    if (p[0]==CF4_RHYTHM) {
        if (p[1]==0) return v<CF4_RHYTHMS;
        if (p[1]==2) return v<CF4_KITS;
        if (p[1]==3) return v<=100;
        if (p[1]==4) return v>=30 && v<=300;
        return p[1]==5 && v<=100 && v%5==0;
    }
    if (p[0]==CF4_ARP) return p[1]==0 && v<=1;
    if (p[0]==CF4_PATTERN) {
        if (p[1]==2) return v<=1;
        if (p[1]==3) return v<9;
        if (p[1]==4) return v>=1 && v<=4;
        return p[1]==5 && (v<9 || (v>=CF4_STRUM_BASE+5 && v<=CF4_STRUM_BASE+250 &&
            (v<=CF4_STRUM_BASE+40 || (v-CF4_STRUM_BASE)%5==0)));
    }
    if (p[0]==CF4_FEEL) {
        if (p[1]==2) return v>=30 && v<=300;
        if (p[1]==3) return v>=20 && v<=100 && v%5==0;
        if (p[1]==4) return v>=50 && v<=75;
        return p[1]==5 && v<=1;
    }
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
    if (p[0]==1) return (p[1]==2 && v<=100 && v%5==0) || (p[1]==3 && v<5) || (p[1]==4 && v>=30 && v<=300) ||
        (p[1]==5 && v>=2 && v<=7);
    return 0;
}
static int cf4_dial_operand_ok(const uint8_t *p,unsigned n)
{
    if (n!=5 || p[2]>CF4_AT_MOST) return 0;
    unsigned v=tc_u16(p+3);
    if (cf4_edit_section(p[0])) return cf4_edit_operand(p,v);
    /* A rounded FX label can cover adjacent detents. Equality stores both
     * endpoints. Inequalities are compiled to a single inclusive boundary. */
    if (cf4_fx_scaled(p[0],p[1])) {
        if (p[2]==CF4_IS || p[2]==CF4_IS_NOT)
            return (v&255)<=(v>>8) && cf4_dial_value_ok(p,v>>8) &&
                (p[2]==CF4_IS || (v&255) || cf4_dial_value_ok(p,(v>>8)+1));
        if (p[2]!=CF4_AT_LEAST && p[2]!=CF4_AT_MOST) return 0;
    }
    if (!cf4_dial_value_ok(p,v)) return 0;
    if (p[2]==CF4_IS) return 1;
    unsigned step=cf4_linear_step(p[0],p[1]);
    if (!step) return 0;
    if (p[2]==CF4_ABOVE) return cf4_dial_value_ok(p,(uint16_t)(v+step));
    if (p[2]==CF4_BELOW) return cf4_dial_value_ok(p,(uint16_t)(v-step));
    return 1;
}
static int cf4_binding_ok(unsigned tag,const uint8_t *p,unsigned n)
{
    if (tag==CF4_PAGE) return n==1 && p[0]<CF4_PAGES;
    if (tag==CF4_DIAL) return cf4_dial_operand_ok(p,n);
    if (tag==CF4_SETUP_FIELD && n) {
        if (*p==CF4S_FX) {
            if (n>25 || (n-1)%4) return 0;
            unsigned seen=0;
            for (unsigned i=1;i<n;i+=4) {
                unsigned id=p[i];
                if (id>=6 || (seen&(1u<<id))) return 0;
                seen|=1u<<id;
                for (unsigned k=0;k<3;k++) {
                    uint8_t dial[2]={CF4_FX_FILTER+id,3+k};
                    if (!cf4_dial_value_ok(dial,p[i+1+k])) return 0;
                }
            }
            return 1;
        }
        if (p[0]>=CF4S_BACKING) return cf4_backing_op(p,n);
        if (p[0]==CF4S_BEAT) return n==2 && p[1]<=1;
        if (p[0]==CF4S_TEMPO) return n==3 && tc_u16(p+1)>=30 && tc_u16(p+1)<=300;
        if (p[0]==CF4S_METRE) return n==2 && p[1]>=1 && p[1]<=12;
        return 0;
    }
    if (tag!=CF4_UNTIL || !n) return 0;
    switch (p[0]) {
    case CF4C_MAJOR_SELECTED: case CF4C_MAJOR_PLAYED:
    case CF4C_MAJOR_NO_BASS: case CF4C_MAJOR_OCTAVE_BASS:
    case CF4C_ARP_LATCHED:
    case CF4C_PLAYING: case CF4C_STOPPED: return n==1;
    case CF4C_CHORD: return n==6 && p[1]<12 && p[2]>=1 && p[2]<8 && p[3]<19 &&
        (p[4]==255 || p[4]<=3) && (p[5]==255 || p[5]<12);
    case CF4C_TAKE:
        return n>=4 && p[1]<2 && p[3] &&
            (p[2]==3 ? n==5 && p[4]<CF4_LANES && p[3]<=16*CF4_BARS :
                       n==4 && p[2]<3 && p[3]<=CF4_EVENTS);
    case CF4C_COUNT:
        return n==4 && cf4_grid_page(p[1]) && p[3] &&
            (cf4_pitch_page(p[1]) ? p[2]==255 && p[3]<=CF4_EVENTS :
                                     p[2]<CF4_LANES && p[3]<=16*CF4_BARS);
    case CF4C_WRITTEN:
        return (n==4 || n==6) && cf4_pitch_page(p[1]) && p[2]<128 &&
            (n==4?p[3]<128:(cf4_grid_track(p[1])!=1 && p[3]<12 && p[4]>=1 && p[4]<8 && p[5]<19));
    case CF4C_DRUM_LANE: return n==3 && (p[1]==CF4_GRID_A || p[1]==CF4_GRID_B) && p[2]<CF4_LANES;
    case CF4C_DRUM_HIT: return n==6 && (p[1]==CF4_GRID_A || p[1]==CF4_GRID_B) && p[2]<CF4_LANES &&
        p[3]<CF4_BARS && p[4]<16 && p[5]<=1;
    case CF4C_DRUM_SET:
        return n==7 && (p[1]==CF4_GRID_A || p[1]==CF4_GRID_B) && p[2]<CF4_LANES &&
            p[3]<CF4_BARS && tc_u16(p+4) && p[6]<=1;
    case CF4C_NOTE_SET: {
        if (n!=19 || !cf4_pitch_page(p[1]) || p[2]>=CF4_BARS) return 0;
        unsigned count=0;
        for (unsigned i=3;i<n;i++) if (p[i]!=255) {
            if (p[i]>127) return 0;
            count++;
        }
        return count!=0;
    }
    case CF4C_PATTERN_PLAYING: return n==2 && p[1]<CF4_PATTERNS;
    case CF4C_SONG_ORDER:
        if (n>1+CF4_SLOTS) return 0;
        for (unsigned i=1;i<n;i++) if (p[i]>1) return 0;
        return 1;
    case CF4C_SONG_PLAYING: return n==2 && p[1]>=1 && p[1]<=CF4_SLOTS;
    case CF4C_RHYTHM_PLAYING: return n==2 && p[1]<CF4_RHYTHMS;
    case CF4C_PAGE: return n==2 && p[1]<CF4_PAGES;
    case CF4C_DIAL: return cf4_dial_operand_ok(p+1,n-1);
    default: return 0;
    }
}
#endif
