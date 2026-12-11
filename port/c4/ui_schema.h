/* SPDX-License-Identifier: GPL-3.0-only
 * Pure schema for the currently connected native adapter, shared with pack validation. */
#ifndef TATER_CF4_UI_SCHEMA_H
#define TATER_CF4_UI_SCHEMA_H
#include "bindings.h"
static int cf4_ui_supports(unsigned tag,const uint8_t *p,unsigned size)
{
    if (tag==CF4_UNTIL && size && (p[0]==CF4C_PLAYING || p[0]==CF4C_STOPPED)) return 0;
    return cf4_binding_ok(tag,p,size);
}
static int tcf_ui_step_ok(const uint8_t *r,unsigned size,unsigned count,tc4_supports_fn supports)
{
    if (!cf4_step_ok(r,size,count,supports)) return 0;
    unsigned n;
    /* The shared engine knows more than this adapter currently connects. */
    if (tc4_field(r,CF4_ROBOT,0,&n) ||
        tc4_field(r,CF4_DIAL,0,&n) ||
        tc4_field(r,CF4_FOLLOW,0,&n) || tc4_field(r,CF4_LIGHTS,0,&n)) return 0;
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
        if ((moves[i]==1 || moves[i]==2 || moves[i]==11) && moves[i+1]!=1) return 0;
        if (moves[i]==6 && (moves[i+1]<2 || moves[i+1]>5)) return 0;
    }
    return 1;
}
static int cf4_ui_course_ok(const uint8_t *p,unsigned size)
{
    return cf4_course_ok(p,size,cf4_ui_supports) &&
        tc4_stream_ok(p,size,tcf_ui_step_ok,cf4_ui_supports);
}
#endif
