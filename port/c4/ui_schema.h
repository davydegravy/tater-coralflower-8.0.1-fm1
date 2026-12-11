/* SPDX-License-Identifier: GPL-3.0-only
 * Pure schema for the currently connected native adapter, shared with pack validation. */
#ifndef TATER_CF4_UI_SCHEMA_H
#define TATER_CF4_UI_SCHEMA_H
#include "bindings.h"
static int cf4_ui_supports(unsigned tag,const uint8_t *p,unsigned size)
{
    return cf4_binding_ok(tag,p,size);
}
static int tcf_ui_step_ok(const uint8_t *r,unsigned size,unsigned count,tc4_supports_fn supports)
{
    if (!cf4_step_ok(r,size,count,supports)) return 0;
    unsigned n;
    /* The shared engine knows more than this adapter currently connects. */
    if (tc4_field(r,CF4_ROBOT,0,&n) ||
        tc4_field(r,CF4_DIAL,0,&n)) return 0;
    const uint8_t *wait=tc4_field(r,CF4_WAIT_FIELD,0,&n);
    if (wait && wait[0]==4) return 0; /* CoralFlower songs loop; there is no natural stop to observe. */
    for (unsigned side=CF4_LEFT;side<=CF4_RIGHT;side++) {
        const uint8_t *p=tc4_field(r,side,0,&n);
        if (!p) continue;
        while (n && *p) { p++; n--; }
        p++; n--; /* Validated label terminator. */
        while (n) {
            unsigned size=*p++; n--;
            if (*p==4) return 0; /* Nested choice setup is not executed by the current engine. */
            p+=size; n-=size;
        }
    }
    const uint8_t *moves=tc4_field(r,CF4_DO,0,&n);
    for (unsigned i=0;moves && i<n;i+=3) {
        unsigned kind=moves[i],id=moves[i+1];
        if (kind==1 && id!=1 && id!=12 && id!=11 && id!=8 && id!=5) return 0;
        if (kind==11 && id!=1) return 0;
        if (kind==2 && id!=1) {
            /* Only page buttons can be held through a knob gesture. */
            unsigned len;
            const uint8_t *page=tc4_field(r,CF4_PAGE,0,&len);
            if (i || n!=9 || !page || id!=cf4_page_button(*page) ||
                moves[3]!=6 || moves[4]<2 || moves[4]>5 || !moves[5] || moves[6]!=8) return 0;
        }
        if (moves[i]==6 && (moves[i+1]<2 || moves[i+1]>5)) {
            /* The three left-hand encoders always have a readable target.
             * A bare count would also miss turns while a popup is visible. */
            unsigned len;
            const uint8_t *page=tc4_field(r,CF4_PAGE,0,&len);
            const uint8_t *op=tc4_field(r,CF4_UNTIL,0,&len);
            if (!page || n!=3 || moves[i+2]) return 0;
            int match=0;
            while (len) {
                unsigned k=*op++;
                if (op[0]==CF4C_DIAL && op[1]==*page && op[2]==moves[i+1]) match=1;
                op+=k; len-=k+1;
            }
            if (!match) return 0;
        }
    }
    return 1;
}
static int cf4_ui_course_ok(const uint8_t *p,unsigned size)
{
    return cf4_course_ok(p,size,cf4_ui_supports) &&
        tc4_stream_ok(p,size,tcf_ui_step_ok,cf4_ui_supports);
}
#endif
