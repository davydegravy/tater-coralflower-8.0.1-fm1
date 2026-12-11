/* SPDX-License-Identifier: GPL-3.0-only
 * Typed value progress, with no reserved numeric sentinel (127 is valid).
 * The adapter supplies the value that the native page actually displays. */
#ifndef TATER_CF4_DIAL_H
#define TATER_CF4_DIAL_H
#include <stdint.h>
typedef struct { int16_t value, minimum, maximum; uint8_t available, wraps; } cf4_dial;
typedef struct { int16_t start; uint8_t started; int8_t suggestion; } cf4_dial_progress;
static int cf4_dial_valid(cf4_dial d,int target)
{
    return d.available && d.minimum<=d.maximum && d.value>=d.minimum &&
           d.value<=d.maximum && target>=d.minimum && target<=d.maximum;
}
static int cf4_dial_distance(cf4_dial d,int from,int target,int suggestion)
{
    int distance=target-from;
    if (d.wraps) {
        int domain=(int)d.maximum-d.minimum+1;
        int right=(distance%domain+domain)%domain;
        int left=right?right-domain:0;
        distance=right<-left?right:right>-left?left:suggestion<0?left:right;
    }
    return distance;
}
static int cf4_dial_fill(cf4_dial_progress *p,cf4_dial d,int target)
{
    if (!cf4_dial_valid(d,target)) return 0;
    if (!p->started) { p->start=d.value; p->started=1; }
    int original=cf4_dial_distance(d,p->start,target,p->suggestion);
    int distance=cf4_dial_distance(d,d.value,target,p->suggestion);
    unsigned span=original<0?-original:original, left=distance<0?-distance:distance;
    unsigned fill=!left?255:left>=span?0:255u*(span-left)/span;
    return (distance<0 || (!distance && original<0))?-(int)fill:(int)fill;
}
#endif
