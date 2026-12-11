/* SPDX-License-Identifier: GPL-3.0-only
 * Physical input ownership outlives a prompt. Matching ups follow their downs,
 * even if the user exits, the host disconnects, or another card is presented.
 * Call in foreground; the firmware must serialize its interrupt input first. */
#ifndef TATER_CF4_INPUT_H
#define TATER_CF4_INPUT_H
#include <stdint.h>
#include <string.h>
typedef struct {
    uint32_t revision, ms;
    uint8_t id;
    int8_t delta;
} cf4_input_event;
typedef struct {
    uint64_t captured, forwarded;
    cf4_input_event events[32];
    uint8_t read, write, overflow;
} cf4_input;
static void cf4_input_reset_queue(cf4_input *q)
{
    q->read=q->write=q->overflow=0;
    /* Ownership is deliberately preserved, including on exit and overflow. */
}
/* Returns true when the tutorial captures this event (do not forward it). queue=0
 * still tracks ownership, but does not offer the event to lesson matching. */
static int cf4_input_feed(cf4_input *q, unsigned id, int delta, int capture,
                           int queue, uint32_t revision, uint32_t ms)
{
    if (id>=48 || !delta) return 1;
    int take=capture;
    if (id<41) {
        uint64_t bit=UINT64_C(1)<<id;
        if (delta>0 && !((q->captured|q->forwarded)&bit)) {
            if (capture) q->captured|=bit;
            else q->forwarded|=bit;
        }
        /* Orphan ups are swallowed. A previous down owns a repeated down too. */
        take=(q->captured&bit)!=0 || !(q->forwarded&bit);
        if (delta<0) { q->captured&=~bit; q->forwarded&=~bit; }
    }
    while (queue && delta && !q->overflow) {
        if ((uint8_t)(q->write-q->read)>=32) { q->overflow=1; break; }
        int part=delta>127?127:delta<-127?-127:delta;
        cf4_input_event *event=&q->events[q->write++&31u];
        event->revision=revision; event->ms=ms; event->id=id; event->delta=part;
        delta-=part;
    }
    return take;
}
static int cf4_input_pop(cf4_input *q, cf4_input_event *event)
{
    if (q->overflow || q->read==q->write) return 0;
    *event=q->events[q->read++&31u]; return 1;
}
#endif
