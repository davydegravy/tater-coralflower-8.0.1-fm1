/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower fit boundary around the universal TATER C4 stream.
 * Kind/field/action numbers follow Teachie Beachie and the SLOOP reference.
 * Musical opcodes are deliberately supplied by this fit, not inherited from SLOOP.
 * Include after <string.h>. No allocations or mutable global state. */
#ifndef TATER_CF4_SCHEMA_H
#define TATER_CF4_SCHEMA_H
#include "../../player/course.h"
#include "../../player/course4_stream.h"
#include "../../player/scene.h"

enum { CF4_SETUP, CF4_CARD, CF4_BIG, CF4_STRIP, CF4_TOP, CF4_CORNER,
       CF4_REPLY, CF4_WAIT, CF4_PLAY, CF4_ECHO };
enum { CF4_TEXT=1, CF4_LEFT, CF4_RIGHT, CF4_DO, CF4_UNTIL, CF4_HINT,
       CF4_PLAY_FIELD, CF4_ECHO_FIELD, CF4_WAIT_FIELD, CF4_SILENT, CF4_PAGE,
       CF4_FOLLOW, CF4_SETUP_FIELD, CF4_RIGHT_TEXT, CF4_WRONG_TEXT,
       CF4_LIGHTS, CF4_ROBOT, CF4_DIAL };

static int cf4_moves_ok(const uint8_t *p,unsigned n)
{
    if (!n || n%3) return 0;
    for (;n;n-=3,p+=3) {
        switch (p[0]) {
        case 1: case 2: if (p[1]>=14 || p[2]) return 0; break; /* press/hold */
        case 3: case 4: case 5: if (p[1]>=27 || p[2]) return 0; break; /* tap/long/key hold */
        case 6: if (p[1]>=7 || p[2]==128) return 0; break; /* signed turn; zero means a state-led dial */
        case 7: if ((p[1]>=27 && p[1]!=255) || p[2]) return 0; break; /* any key */
        case 8: case 10: if (p[1] || p[2]) return 0; break; /* release/idle */
        case 9: if (!tc_u16(p+1)) return 0; break; /* centisecond pause */
        case 11: if (p[1]>1 || p[2]) return 0; break; /* answer side */
        default: return 0;
        }
    }
    return 1;
}

/* Binding fields are required to pass a fit validator. A null callback rejects them.
 * PAGE and DIAL are opaque bounded fields; SETUP/UNTIL are length-prefixed operations. */
static int cf4_ops_ok(unsigned tag,const uint8_t *p,unsigned n,tc4_supports_fn supports)
{
    unsigned count=0;
    if (!n || !supports) return 0;
    while (n) {
        unsigned size=*p++; n--;
        if (!size || size>n || !supports(tag,p,size)) return 0;
        if (tag==CF4_UNTIL && ++count>8) return 0;
        p+=size; n-=size;
    }
    return 1;
}
static int cf4_answer_ok(const uint8_t *p,unsigned n,unsigned steps,tc4_supports_fn supports)
{
    unsigned label=0;
    while (label<n && p[label]) label++;
    if (label==n || !tc4_text(p,p+label)) return 0;
    p+=label+1; n-=label+1;
    while (n) {
        unsigned size=*p++; n--;
        if (!size || size>n) return 0;
        switch (p[0]) {
        case 1: if (size!=2 || p[1]>=steps) return 0; break; /* zero-based step jump */
        case 2: case 3: if (size!=1) return 0; break; /* scored response */
        case 4:
            if (!cf4_ops_ok(CF4_SETUP_FIELD,p+1,size-1,supports)) return 0;
            break;
        default: return 0;
        }
        p+=size; n-=size;
    }
    return 1;
}
static int cf4_step_ok(const uint8_t *r,unsigned size,unsigned count,tc4_supports_fn supports)
{
    if (size<4 || tc_u16(r)!=size || r[2]>CF4_ECHO || r[3]>3) return 0;
    const uint8_t *p=r+4,*end=r+size;
    uint32_t seen=0;
    int value_turn=0;
    while (p<end) {
        if (end-p<3) return 0;
        unsigned tag=*p,n=tc_u16(p+1); p+=3;
        if (!tag || tag>CF4_DIAL || n>(unsigned)(end-p) ||
            (tag!=CF4_HINT && (seen&(1u<<tag)))) return 0;
        seen|=1u<<tag;
        switch (tag) {
        case CF4_TEXT: case CF4_HINT: case CF4_RIGHT_TEXT: case CF4_WRONG_TEXT:
            if (!n || !tater_scene_version_ok(p,n,4)) return 0;
            break;
        case CF4_LEFT: case CF4_RIGHT:
            if (!cf4_answer_ok(p,n,count,supports)) return 0;
            break;
        case CF4_DO: case CF4_ROBOT:
            if (!cf4_moves_ok(p,n)) return 0;
            if (tag==CF4_DO) for (unsigned i=0;i<n;i+=3)
                if (p[i]==6 && !p[i+2]) value_turn=1;
            break;
        case CF4_UNTIL: case CF4_SETUP_FIELD:
            if (!cf4_ops_ok(tag,p,n,supports)) return 0;
            break;
        case CF4_PLAY_FIELD:
            if (n<2 || !p[0] || n>256) return 0;
            for (unsigned i=1;i<n;i++) if (p[i]>=27) return 0;
            break;
        case CF4_ECHO_FIELD: case CF4_FOLLOW: case CF4_LIGHTS:
            if (!n || n>255) return 0;
            for (unsigned i=0;i<n;i++) if (p[i]>=27) return 0;
            break;
        case CF4_WAIT_FIELD:
            /* Seconds, bars, beats, condition, song end, absolute bar,
             * eighths of a bar and eighths of a beat. Only 3/4 omit duration. */
            if (n!=3 || p[0]>7 || ((p[0]==3 || p[0]==4) != (tc_u16(p+1)==0))) return 0;
            break;
        case CF4_SILENT: if (n) return 0; break;
        case CF4_PAGE: case CF4_DIAL:
            if (!n || !supports || !supports(tag,p,n)) return 0;
            break;
        default: return 0;
        }
        p+=n;
    }
    unsigned required=r[2]==CF4_SETUP?CF4_SETUP_FIELD:r[2]==CF4_WAIT?CF4_WAIT_FIELD:
        r[2]==CF4_PLAY?CF4_PLAY_FIELD:r[2]==CF4_ECHO?CF4_ECHO_FIELD:CF4_TEXT;
    if (!(seen&(1u<<required))) return 0;
    if (value_turn && (!(seen&(1u<<CF4_PAGE)) || !(seen&(1u<<CF4_UNTIL)))) return 0;
    /* A conditional wait must actually have a condition. */
    unsigned n; const uint8_t *wait=tc4_field(r,CF4_WAIT_FIELD,0,&n);
    if (wait && wait[0]==3 && !(seen&(1u<<CF4_UNTIL))) return 0;
    return 1;
}
static int cf4_course_ok(const uint8_t *p,unsigned size,tc4_supports_fn supports)
{
    if (size>53248u-64u || !tc4_stream_ok(p,size,cf4_step_ok,supports)) return 0;
    /* Resources require their own future typed schema; don't silently accept trailing bytes. */
    return tc_u16(p+4)+tc_u16(p+8)==size;
}
#endif
