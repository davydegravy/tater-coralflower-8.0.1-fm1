/* SPDX-License-Identifier: GPL-3.0-only
 * Offline validation probe, not a firmware build or instrument protocol. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "schema.h"
#if defined(CF4_BINDINGS) || defined(CF4_UI_BINDINGS)
#include "bindings.h"
#define FIT_SUPPORTS cf4_binding_ok
#else
#define FIT_SUPPORTS 0
#endif
#ifdef CF4_UI_BINDINGS
#include "ui_schema.h"
/* Diagnostic pass on rejection only, using the same device step checks. */
static unsigned record;
static int locate_bad_step(const uint8_t *p,unsigned n,unsigned count,tc4_supports_fn supports)
{
    record++;
    if (tcf_ui_step_ok(p,n,count,supports)) return 1;
    fprintf(stderr,"bad step %u\n",record);
    return 0;
}
#endif
int main(int argc,char **argv)
{
    (void)argc; (void)argv;
    uint8_t length[4];
    while (fread(length,1,4,stdin)==4) {
        unsigned n=tc_u32(length);
        if (n>65536) return 2;
        uint8_t *p=malloc(n?n:1); if (!p) return 3;
        if (fread(p,1,n,stdin)!=n) { free(p); return 4; }
        /* Unknown fit instructions fail closed until a real binding validator is connected. */
#ifdef CF4_UI_BINDINGS
        int ok=argc==2 ? cf4_ui_image_ok(p,n,atoi(argv[1])) : cf4_ui_course_ok(p,n);
        if (!ok) {
            record=0;
            tc4_stream_ok(p,n,locate_bad_step,cf4_ui_supports);
        }
        putchar(ok?1:0);
#else
        putchar(cf4_course_ok(p,n,FIT_SUPPORTS)?1:0);
#endif
        free(p);
    }
    return ferror(stdin)?5:0;
}
