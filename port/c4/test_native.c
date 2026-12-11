/* SPDX-License-Identifier: GPL-3.0-only
 * Exercise the new runner with real CoralFlower key/knob handlers and sound
 * observations. Pack transport and rendering still belong to the old player.
 * No physical device, writes to it, or target machine code are involved. */
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
#include "engine.h"
#include "chord_observer.h"
static cf4_engine engine;
static cf4_chord_observer observer;
static cf4_clock now(void) { return (cf4_clock){fm1_ms,0,0}; }
static void run(unsigned ms)
{
    for (unsigned i=0;i<ms;i+=10) {
        web_step(10); cf4_chord_observe(&observer); cf4_tick(&engine,now());
    }
}
static void input(unsigned key,int down)
{
    web_keys(down?1u<<key:0); run(50);
    cf4_event(&engine,engine.revision,fm1_ms,14+key,down?1:-1,0,now());
    run(20); /* Recognition reaches READY; standalone presentation is the next tick. */
}
static void key(unsigned k) { input(k,1); input(k,0); }
static void answer(void)
{
    cf4_event(&engine,engine.revision,fm1_ms,1,1,0,now()); run(20);
    cf4_event(&engine,engine.revision,fm1_ms,1,-1,0,now()); run(50);
}
static void arm(unsigned step)
{
    if (engine.step!=step || engine.phase!=CF4_PAINT)
        fprintf(stderr,"arm expected step %u, got step %u phase %u\n",step,engine.step,engine.phase);
    assert(engine.step==step && engine.phase==CF4_PAINT);
    assert(cf4_painted(&engine,engine.revision,now(),!cu.keys));
}
static void knobs(unsigned knob,int delta)
{ web_enc(EMU_E_K1+knob,delta); run(120); }
int main(int argc,char **argv)
{
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb"); assert(f);
    uint8_t course[53248]; unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000); tcf_exit();
    /* Same bounded practice preparation as the existing first lesson. */
    cf_chord_cfg_t saved=cs.chord;
    cf_chord_defaults(&cs.chord); cu.arp_on=0; cu.scr=SCR_HOME;
    cf_post(CFE_PANIC,0,0,0); cf_send_config(); web_step(100);
    cf4_io io={&observer,cf4_chord_begin,cf4_chord_condition,cf4_chord_page,0,0};
    assert(cf4_mount(&engine,course,size,cf4_chord_supports,io));
    assert(cf4_present(&engine,1,0,now())); arm(0); answer(); arm(1);
    key(19); assert(engine.phase==CF4_ACTION); /* adjacent black key is not M */
    key(20); arm(2); key(9); assert(engine.phase==CF4_ACTION); /* wrong root */
    key(7); arm(3);
    cf4_dial_progress progress={0};
    assert(cf4_dial_fill(&progress,cf4_chord_key(),2)==0);
    knobs(1,1); assert(cs.chord.tonic==1 && engine.phase==CF4_ACTION);
    assert(cf4_dial_fill(&progress,cf4_chord_key(),2)==127);
    knobs(1,2); assert(cs.chord.tonic==3 && engine.phase==CF4_ACTION);
    assert(cf4_dial_fill(&progress,cf4_chord_key(),2)==-127);
    knobs(1,-1); arm(4); /* no click events sent to runner: actual value alone is enough */
    assert(cf4_dial_fill(&progress,cf4_chord_key(),2)==255);
    answer(); arm(5); answer(); assert(engine.phase==CF4_FINISHED);

    /* A preexisting target completes; unavailable/hidden values cannot. */
    cs.chord.quantize=CF_Q_OFF; cf_send_config(); web_step(50);
    assert(cf4_present(&engine,1,3,now())); arm(3); run(50);
    assert(engine.phase==CF4_ACTION && !cf4_chord_key().available);
    knobs(1,1); assert(cs.chord.tonic==2 && engine.phase==CF4_ACTION);
    cs.chord.quantize=CF_Q_BASIC; cf_send_config(); web_step(50);
    cu.scr=SCR_FX; run(50); assert(engine.phase==CF4_ACTION);
    cu.scr=SCR_HOME; run(50);
    assert(engine.phase==CF4_ACTION && cu.pop); /* native QUANTIZE Off message still covers the dial */
    cu.pop=0; run(50); assert(engine.step==4);
    cf4_close(&engine); cf_post(CFE_PANIC,0,0,0); cs.chord=saved; cf_send_config(); web_step(100);
    assert(!cf_sn.out.sounding);
    puts("PASS C4 native chord: wrong key/root rejected; major chord observed; KEY value, overshoot, disabled and hidden control; complete lesson");
}
