/* SPDX-License-Identifier: GPL-3.0-only
 * Real native key/display/audio hooks; direct native transport events are test
 * setup only. General lesson PLAY routing still needs sound restoration. */
#define TATER_C4_EXPERIMENTAL 1
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
static uint8_t course[49152];
static void button(unsigned role)
{ web_buttons(1u<<role); web_step(40); web_buttons(0); web_step(40);     for (unsigned i=0;i<300 && (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE);i++) web_step(10);
}
static void key(unsigned k)
{ web_keys(1u<<k); web_step(60); web_keys(0); web_step(60); }
static void await_note(void)
{
    /* The UI posts the note; the next audio block publishes its observation. */
    for (unsigned i=0;i<100 && (!tcf.demo_owned || !cf_sn.out.sounding);i++) web_step(10);
    assert(tcf.demo_owned && tcf.engine.phase==CF4_DEMO);
    assert(cf_sn.out.sounding);
    assert(tcf_control_fill(TC_CONTROL_FRAME+14+tcf.engine.demo_key)==255);
}
int main(int argc,char **argv)
{
    assert(argc==2); FILE *f=fopen(argv[1],"rb"); assert(f);
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000); assert(tcf_mount_c4(course,size)); web_step(100);
    unsigned saved_bpm=cs.bpm, saved_beats=cs.beats, saved_clock=cs.clock_in;
    button(B_OCTUP); button(B_OCTUP); await_note();
    /* Even a corner reminder captures physical keys throughout its demo. */
    web_keys(1u<<7); web_step(20);
    assert(tcf.input.captured&(UINT64_C(1)<<21));
    assert(!tcf.input.forwarded);
    web_step(1500); assert(tcf.engine.phase==CF4_LISTEN && !tcf.demo_owned);
    assert(!tcf.engine.echo && !cf_sn.out.sounding);
    web_keys(0); web_step(60); assert(!tcf.engine.echo);
    key(8); assert(!tcf.engine.echo); /* wrong key */
    key(7); assert(tcf.engine.echo==1);
    key(11); assert(tcf.engine.echo==2); /* E4: white key 7, chromatic index 11 */
    key(14); assert(tcf.engine.step==1 && tcf.engine.phase==CF4_DELAY); /* G4 */
    web_step(2000); assert(tcf.engine.step==1); /* wall time is not played beats */
    cf_post(CFE_TEMPO,0,0,120); cf_post(CFE_SIG,0,0,3);
    cf_post(CFE_TRANSPORT,0,0,1); web_step(300);
    assert(tcf.engine.step==1);
    cf_post(CFE_TRANSPORT,0,0,0); web_step(40);
    uint32_t stopped=tcf_clock().music_q8;
    web_step(1200); assert(tcf_clock().music_q8==stopped && tcf.engine.step==1);
    cf_post(CFE_TRANSPORT,0,0,1); web_step(500); assert(tcf.engine.step==1);
    web_step(250); assert(tcf.engine.step==2);
    /* One bar uses the real three-beat time signature, not four assumed beats. */
    web_step(1100); assert(tcf.engine.step==2);
    web_step(450);
    for (unsigned i=0;i<50 && tcf.engine.step!=4;i++) web_step(10);
    if (tcf.engine.step!=4) fprintf(stderr,"setup: step=%u phase=%u bpm=%u beats=%u\n",
        tcf.engine.step,tcf.engine.phase,cs.bpm,cs.beats);
    assert(tcf.engine.step==4 && cs.bpm==180 && cs.beats==7);
    web_step(2000); assert(tcf.engine.step==4);
    for (unsigned i=0;i<60 && tcf.engine.step==4;i++) web_step(10);
    assert(tcf.engine.step==5 && tcf.engine.phase==CF4_DELAY);
    /* At 180 BPM half a 7/4 bar is 1167 ms, then 3/4 of a beat is 250 ms. */
    web_step(1050); assert(tcf.engine.step==5);
    web_step(180); assert(tcf.engine.step==6);
    web_step(100); assert(tcf.engine.step==6);
    web_step(200); assert(tcf.engine.step==8 && !cf_sn.running);
    button(B_OCTUP); web_step(100);
    assert(tcf.view==TCF_DONE && !cf_sn.running && !tcf.demo_owned);
    assert(cs.bpm==saved_bpm && cs.beats==saved_beats && cs.clock_in==saved_clock);
    assert(cfm.bpm==saved_bpm && cfm.beats==saved_beats);
    /* Replay, interrupt a sounding demo, then retry and exit during a note. */
    button(B_OCTDN); await_note(); button(B_OCTDN); web_step(100);
    assert(tcf.view==TCF_MENU && !tcf.demo_owned && !cf_sn.out.sounding);
    button(B_OCTUP); await_note(); button(B_OCTDN);
    cf_post(CFE_TRANSPORT,0,0,1); web_step(50); assert(cf_sn.running);
    web_enc(EMU_E_SELECT,5); web_step(50); button(B_OCTUP); web_step(100);
    assert(tcf.view==TCF_CLOSED && !tcf.prepared && !tcf.demo_owned && !cf_sn.out.sounding);
    assert(!cf_sn.running);
    printf("PASS C4 native performance: demo/echo, early/wrong input, pause/restart, 3/7-beat bars, fractional cues, clock setup/restore, note cleanup; state=%zu bytes\n",sizeof tcf);
}
