/* SPDX-License-Identifier: GPL-3.0-only */
#define TATER_C4_EXPERIMENTAL 1
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
static uint8_t course[49152];
static void button(unsigned role)
{
    web_buttons(1u<<role); web_step(60); web_buttons(0); web_step(100);
    for (unsigned i=0;i<400 && (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE);i++) web_step(10);
}
static void turn(unsigned role,int delta) { web_enc(role,delta); web_step(120); }
static void step(unsigned n) { assert(tcf.view==TCF_STEP && tcf.engine.step==n); }
int main(int argc,char **argv)
{
    assert(argc==2); FILE *f=fopen(argv[1],"rb"); assert(f);
    unsigned n=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000); st_async_drain();
    cs.bpm=110; cs.metro_level=40; cs.beats=4; dm_seq_to=1;
    cf_send_config(); cf_send_metro(); web_step(100);
    cf_set_t original=cs; unsigned original_click=cf_click_sound;
    assert(tcf_mount_c4(course,n)); web_step(100); button(B_OCTUP); button(B_OCTUP); step(0);
    assert(!cf4_native_dial(1,4).available);
    button(B_SEQ); step(1); assert(cu.scr==SCR_SEQ);
    button(B_SEQ); step(1); assert(cu.scr==SCR_SEQ); /* never enter a pattern editor */
    assert(!cf4_chord_key().available);
    turn(EMU_E_K2,1); step(1); assert(cf_click_sound!=original_click);
    turn(EMU_E_K3,5); step(1); assert(cs.bpm==115 && tcf_control_fill(TC_DIAL_FRAME+4)==127);
    turn(EMU_E_K3,7); step(1); assert(cs.bpm==122 && tcf_control_fill(TC_DIAL_FRAME+4)<0);
    turn(EMU_E_K3,-2); step(2);
    turn(EMU_E_K1,2); step(3); assert(cs.metro_level==50);
    unsigned ext=cf_sn.ext_clock,dm=cf_sn.dm_on;
    cf_sn.ext_clock=1; assert(!cf4_native_dial(1,4).available); cf_sn.ext_clock=ext;
    cf_sn.dm_on=1; assert(!cf4_native_dial(1,5).available); cf_sn.dm_on=dm;
    turn(EMU_E_K4,-1); step(4); assert(cs.beats==3);
    button(B_HOME); step(5); assert(cu.scr==SCR_HOME);
    turn(EMU_E_K1,2); step(6); assert(cs.chord.quantize==2);
    button(B_OCTUP); assert(tcf.view==TCF_DONE && !tcf.prepared);
    assert(!memcmp(&cs,&original,sizeof cs) && cf_click_sound==original_click && dm_seq_to==1);
    puts("PASS C4 dials: native HOME/metronome navigation, tempo fill/reversal, level/meter/quantize targets, unavailable controls, complete restoration");
}
