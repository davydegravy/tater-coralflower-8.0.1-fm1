/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "input.h"
#include "dial.h"
int main(void)
{
    cf4_input q={0}; cf4_input_event event;
    assert(cf4_input_feed(&q,21,1,1,1,1,100));
    cf4_input_reset_queue(&q);
    assert(cf4_input_feed(&q,21,-1,0,1,2,110)); /* captured down, captured up after exit */
    assert(!q.captured && !q.forwarded);
    assert(!cf4_input_feed(&q,22,1,0,1,2,120));
    assert(!cf4_input_feed(&q,22,-1,1,1,3,130)); /* forwarded down, forwarded up after card */
    assert(cf4_input_feed(&q,23,-1,0,1,3,140)); /* no orphan note-off forwarded */
    cf4_input_reset_queue(&q);
    assert(!cf4_input_feed(&q,44,300,0,1,8,1234));
    int total=0;
    while (cf4_input_pop(&q,&event)) { total+=event.delta; assert(event.revision==8 && event.ms==1234); }
    assert(total==300);
    assert(cf4_input_feed(&q,1,1,1,0,8,1235));
    for (int i=0;i<33;i++) cf4_input_feed(&q,44,1,0,1,8,1240+i);
    assert(q.overflow && !cf4_input_pop(&q,&event));
    cf4_input_reset_queue(&q); assert(q.captured==2);
    assert(cf4_input_feed(&q,1,-1,0,0,9,1300)); assert(!q.captured);

    cf4_dial d={125,0,255,1,0}; cf4_dial_progress p={0};
    assert(cf4_dial_fill(&p,d,127)==0);
    d.value=126; assert(cf4_dial_fill(&p,d,127)==127);
    d.value=127; assert(cf4_dial_fill(&p,d,127)==255); /* no unavailable sentinel */
    d.value=128; assert(cf4_dial_fill(&p,d,127)==-127); /* overshoot reverses */
    d.available=0; assert(cf4_dial_fill(&p,d,127)==0);
    p=(cf4_dial_progress){0}; d=(cf4_dial){11,0,11,1,1};
    assert(cf4_dial_fill(&p,d,1)==0);
    d.value=0; assert(cf4_dial_fill(&p,d,1)==127);
    d.value=1; assert(cf4_dial_fill(&p,d,1)==255);
    d.value=2; assert(cf4_dial_fill(&p,d,1)==-127);
    p=(cf4_dial_progress){0}; d.value=1; assert(cf4_dial_fill(&p,d,1)==255);
    d.value=0; assert(cf4_dial_distance(d,0,6,-1)==-6);
    assert(cf4_dial_distance(d,0,6,1)==6);
    d.available=0; p=(cf4_dial_progress){0};
    assert(!cf4_dial_fill(&p,d,1) && !p.started);
    assert(sizeof q<=512);
    printf("PASS C4 controls: ownership across transitions, queue overflow, 127, unavailable, overshoot and wrapping; queue=%zu bytes\n",sizeof q);
}
