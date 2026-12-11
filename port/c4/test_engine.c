/* SPDX-License-Identifier: GPL-3.0-only
 * Isolated engine behavior, using real authored C4 scenes/directories.
 * Does not stand in for CoralFlower adapter or USB/device tests. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "engine.h"
#include "bindings.h"

static cf4_engine e;
static cf4_clock clock_now;
static unsigned conditions, native_page, notes_on, note_downs, note_ups, begins;
static void begin(void *ctx) { (void)ctx; begins++; }
static int condition(void *ctx,const uint8_t *p,unsigned n)
{ (void)ctx; (void)n; return (conditions&(1u<<p[0]))!=0; }
static int page(void *ctx,const uint8_t *p,unsigned n)
{ (void)ctx; (void)n; return native_page==p[0]; }
static void note(void *ctx,unsigned key,int down)
{
    (void)ctx;
    if (down) { assert(!(notes_on&(1u<<key))); notes_on|=1u<<key; note_downs++; }
    else { assert(notes_on&(1u<<key)); notes_on&=~(1u<<key); note_ups++; }
}
static void tick(unsigned ms)
{ clock_now.ms+=ms; cf4_tick(&e,clock_now); }
static void event(unsigned id,int edge)
{ cf4_event(&e,e.revision,clock_now.ms,id,edge,0,clock_now); }
static void tap(unsigned id) { event(id,1); tick(20); event(id,-1); }
static void arm(void)
{
    assert(e.phase==CF4_PAINT);
    assert(cf4_painted(&e,e.revision,clock_now,1));
}
static void present(unsigned lesson,unsigned step)
{ assert(cf4_present(&e,lesson,step,clock_now)); arm(); }
static void ready(void)
{
    for (unsigned i=0;i<6 && e.phase!=CF4_READY;i++) tick(1);
    assert(e.phase==CF4_READY);
}
static void next(void)
{
    ready(); unsigned revision=e.revision;
    if (e.host) {
        tick(100); assert(e.phase==CF4_READY);
        assert(!cf4_host_next(&e,revision-1,clock_now));
        assert(cf4_host_next(&e,revision,clock_now));
    } else tick(1);
}
static void chord_lesson(int host)
{
    e.host=host; conditions=0; native_page=0; present(1,0);
    tap(1); next(); arm(); assert(e.step==1);
    tap(33); tick(1); assert(e.phase==CF4_ACTION);
    conditions=1u<<CF4C_MAJOR_SELECTED; tap(34); next(); arm(); assert(e.step==2);
    tap(20); tick(1); assert(e.phase==CF4_ACTION);
    conditions|=1u<<CF4C_MAJOR_PLAYED; tap(21); next(); arm(); assert(e.step==3);
    event(44,2); tick(1); assert(e.phase==CF4_ACTION); /* clicks alone are insufficient */
    conditions|=1u<<CF4C_DIAL; native_page=1; tick(1); assert(e.phase==CF4_ACTION);
    native_page=0; next(); arm(); assert(e.step==4); /* target, not clicks, completes */
    tap(1); next(); arm(); tap(1); next(); assert(e.phase==CF4_FINISHED);
}
int main(int argc,char **argv)
{
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb"); assert(f);
    uint8_t course[53248]; unsigned size=fread(course,1,sizeof course,f); fclose(f);
    cf4_io io={0,begin,condition,page,0,note};
    assert(cf4_mount(&e,course,size,cf4_binding_ok,io));
    chord_lesson(0); chord_lesson(1);
    assert(!cf4_present(&e,3,0,clock_now));
    assert(!cf4_present(&e,1,127,clock_now));

    /* A painted prompt requires all controls released; stale/synthetic/early events fail. */
    assert(cf4_present(&e,1,0,clock_now));
    uint32_t revision=e.revision;
    tap(1); assert(e.phase==CF4_PAINT);
    assert(!cf4_painted(&e,revision,clock_now,0));
    assert(!cf4_painted(&e,revision-1,clock_now,1));
    arm();
    for (unsigned i=0;i<2;i++) {
        cf4_event(&e,revision-1,clock_now.ms,1,i?-1:1,0,clock_now);
        cf4_event(&e,revision,clock_now.ms-1,1,i?-1:1,0,clock_now);
        cf4_event(&e,revision,clock_now.ms,1,i?-1:1,1,clock_now);
    }
    event(1,-1); assert(e.phase==CF4_CHOOSE);
    tap(1); next(); arm();

    /* Wrong reply preserves its jump; both modes use the same effect interpreter. */
    present(2,0); tap(0);
    for (unsigned i=0;i<4 && e.phase!=CF4_MESSAGE;i++) tick(1);
    assert(e.phase==CF4_MESSAGE && e.reply==2);
    tick(2999); assert(e.phase==CF4_MESSAGE); tick(1); next(); arm(); assert(e.step==0);
    tap(1); for (unsigned i=0;i<3 && e.phase!=CF4_MESSAGE;i++) tick(1);
    assert(e.phase==CF4_MESSAGE && e.reply==1); tick(1400); next(); arm(); assert(e.step==1);
    assert(e.scene[0]==TC_CORNER);
    event(11,1); event(43,1); event(11,-1); /* premature hold release resets the action */
    assert(e.action==0);
    event(43,2); tick(1); assert(e.phase==CF4_ACTION);
    event(11,1); event(43,1); event(43,-1); event(43,2);
    assert(e.action==2); event(11,-1); next(); arm(); assert(e.step==2);

    /* Demo notes go through the callback; learner input during the demo is early. */
    tick(1); assert(notes_on==(1u<<7)); tap(21);
    for (unsigned i=0;i<20 && e.phase==CF4_DEMO;i++) tick(80);
    assert(e.phase==CF4_LISTEN && !notes_on && note_downs==3 && note_ups==3);
    cf4_event(&e,e.revision,e.gate_ms-1,21,1,0,clock_now); assert(e.echo==0);
    tap(22); assert(e.echo==0); tap(21); tap(25); tap(28);
    next(); arm(); assert(e.step==3 && e.phase==CF4_DELAY && e.scene);
    tick(100000); assert(e.phase==CF4_DELAY); /* stopped transport adds no played beats */
    clock_now.music_q8+=511; tick(1); assert(e.phase==CF4_DELAY);
    clock_now.music_q8++; next(); arm(); assert(e.step==4);
    tick(1199); assert(e.phase==CF4_DELAY); tick(1); next(); arm();
    assert(cf4_has(&e,CF4_SILENT)); tap(21); next(); arm();
    tap(21); tick(1); assert(e.phase==CF4_ACTION);
    event(21,1); tick(499); event(21,-1); tick(1); assert(e.phase==CF4_ACTION);
    event(21,1); tick(500); event(21,-1); next(); arm();
    assert(e.step==7); tick(5000); assert(e.phase==CF4_DELAY);
    clock_now.song_ends++; next(); arm(); tap(1); next(); assert(e.phase==CF4_FINISHED);

    present(2,1); const uint8_t *primary=e.scene;
    tick(25000); assert(e.scene!=primary && e.hint==1);
    tick(45000); assert(e.phase==CF4_HELP);
    assert(cf4_help(&e,1,clock_now)); arm(); assert(e.phase==CF4_ACTION && !e.action);
    tick(25000); tick(45000); assert(cf4_help(&e,0,clock_now)); ready();
    present(2,2); tick(1); assert(notes_on);
    cf4_close(&e); assert(!notes_on && e.phase==CF4_IDLE && note_downs==note_ups);
    assert(sizeof e<=2048);
    printf("PASS C4 runner: both chord paths, branches, held turns, demo/echo, waits, hints, stale input and cleanup; state=%zu bytes\n",sizeof e);
    return 0;
}
