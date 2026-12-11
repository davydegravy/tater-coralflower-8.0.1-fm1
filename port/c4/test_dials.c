/* SPDX-License-Identifier: GPL-3.0-only */
#define TATER_C4_EXPERIMENTAL 1
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
#include <strings.h>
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
    assert(argc==5+CF_NSCALES+CF_NCLICKS);
    for (unsigned i=0;i<CF_NSCALES;i++) assert(!strcasecmp(argv[3+i],CF_SCALES[i].name));
    for (unsigned i=0;i<CF_NCLICKS;i++) assert(!strcasecmp(argv[3+CF_NSCALES+i],CF_CLICKS[i].name));
    FILE *f=fopen(argv[1],"rb"); assert(f);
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
    /* Run the same course through help. Stale or simultaneous input must
     * never apply a target. Only the requested control may change. */
    button(B_OCTDN); step(0); web_step(45100);
    assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    web_keys(1u<<7); button(B_OCTUP); assert(cu.scr==SCR_HOME && tcf.engine.phase==CF4_HELP);
    web_keys(0); web_step(80); button(B_OCTUP);
    assert(cu.scr==SCR_SEQ && tcf.engine.phase==CF4_SHOW);
    assert(tcf_control_fill(TC_CONTROL_FRAME+11)==255);
    web_step(1000); step(1);
    button(B_HOME); web_step(45100);
    assert(tcf.engine.phase==CF4_HELP && !tcf.show_offer && cs.bpm==110);
    button(B_OCTDN); button(B_SEQ); step(1);
    web_step(45100); assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    button(B_OCTUP); assert(cs.bpm==120 && tcf.engine.phase==CF4_SHOW);
    turn(EMU_E_K3,-5); assert(cs.bpm==120);
    /* A changed native result must time out instead of advancing or
     * submitting a second turn. */
    cs.bpm=119; web_step(3100);
    assert(tcf.engine.phase==CF4_HELP && cs.bpm==119 && tcf.show_offer);
    button(B_OCTUP); web_step(1000); step(2);
    button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP);
    assert(tcf.view==TCF_CLOSED && !memcmp(&cs,&original,sizeof cs));
    f=fopen(argv[2],"rb"); assert(f);
    n=fread(course,1,sizeof course,f); fclose(f);
    assert(n>64 && !memcmp(course,"TCF4",4) && tcf_mount_c4(course+64,n-64));
    web_step(100); int original_glide=trk[CF_PART_CHORD].p[P_GLIDE];
    button(B_OCTUP); button(B_OCTUP); step(0);
    turn(EMU_E_K1,-2); assert(!cf4_native_dial(0,4).available);
    turn(EMU_E_K1,1); turn(EMU_E_K3,2); step(0);
    assert(tcf_control_fill(TC_DIAL_FRAME+4)==127);
    turn(EMU_E_K3,2); step(1); assert(!strcmp(CF_SCALES[cs.chord.scale].shrt,"DOR"));
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(80);
    assert(tcf.engine.phase==CF4_HELP && !tcf.show_offer);
    button(B_OCTDN); turn(EMU_E_K4,-30); step(1);
    /* Every offered glide target must be reachable with the real knob. */
    for (unsigned i=0;i<23;i++) {
        cf4_dial d=cf4_native_dial(0,5);
        uint8_t op[]={0,5,2,d.value&255,d.value>>8};
        assert(cf4_dial_operand_ok(op,sizeof op));
        if (i<22) ui_knob_turn(3,1);
    }
    assert(cf4_native_dial(0,5).value==1463);
    turn(EMU_E_K4,-19); step(2);
    button(B_SEQ); step(3);
    turn(EMU_E_K2,1-(int)cs.click); step(4); assert(cf_click_sound==1);
    button(B_HOME); web_step(150); step(6);
    assert(cf_sn.running && tcf_music.metre==3);
    /* Sample the real LED matrix in the bright part of each blink cycle. */
    unsigned roots[]={7,11,14,7}, checked=0;
    for (unsigned i=0;i<600 && checked<4;i++) {
        web_step(10);
        unsigned bar=(cf_sn.beats_done-1)/3;
        if (bar!=checked || fm1_ms%700<420 || fm1_ms%700>620) continue;
        assert(web_leds()[roots[checked]]==2);
        assert(web_leds()[roots[(checked+1)%3]]!=2);
        checked++;
    }
    assert(checked==4);
    web_keys(1u<<7); web_step(100); assert(cf_sn.out.sounding);
    web_keys(0); web_step(100); button(B_OCTUP); web_step(200); step(8);
    assert(!cf_sn.running);
    for (unsigned i=0;i<3;i++) assert(web_leds()[roots[i]]==2);
    web_keys(1u<<11); web_step(80); web_keys(0); web_step(80);
    assert(tcf.engine.action==0);
    for (unsigned i=0;i<3;i++) {
        web_keys(1u<<roots[i]); web_step(80); web_keys(0); web_step(80);
    }
    step(9); assert(web_leds()[11]!=2);
    button(B_OCTUP); assert(tcf.view==TCF_DONE && !memcmp(&cs,&original,sizeof cs));
    assert(trk[CF_PART_CHORD].p[P_GLIDE]==original_glide && cf_click_sound==original_click);
    button(B_OCTDN); step(0); button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP);
    assert(tcf.view==TCF_CLOSED && !memcmp(&cs,&original,sizeof cs));
    f=fopen(argv[argc-2],"rb"); assert(f);
    n=fread(course,1,sizeof course,f); fclose(f);
    assert(n>64 && tcf_mount_c4(course+64,n-64));
    web_step(120); st_async_drain();
    cs.snd[0]=cs.snd[1]=1; cu.sel_btn=3; dm_seq_to=0;
    sq_snd_poll(); web_step(200); sq_snd_poll();
    assert(cf_snd_pos(0)==1 && cf_snd_pos(1)==1);
    original=cs;
    button(B_OCTUP); button(B_OCTUP); step(0);
    turn(EMU_E_ALGO,1); step(0); assert(cu.pop==POP_ALGO);
    assert(tcf_control_fill(TC_DIAL_FRAME+1)==127 && !cf4_chord_key().available);
    turn(EMU_E_ALGO,1); web_step(1500); step(1);
    assert(cs.chord.algo==CF_ALG_SIDE_LOCK);
    turn(EMU_E_ALGO,-2); web_step(1500); step(2);
    assert(cs.chord.algo==CF_ALG_TOP_LOCK);
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(80);
    assert(tcf.engine.phase==CF4_HELP && !tcf.show_offer);
    for (unsigned role=EMU_E_SELECT;role<=EMU_E_K4;role++) web_enc(role,1);
    web_step(100); assert(cf_snd_pos(0)==1);
    cf_set_t before_retry=cs; int glide=trk[0].p[P_GLIDE];
    button(B_OCTDN); step(2);
    assert(!cu.pop && cf_snd_pos(0)==1 && cf_snd_pos(1)==1);
    assert(!memcmp(&cs,&before_retry,sizeof cs) && trk[0].p[P_GLIDE]==glide);
    turn(EMU_E_SELECT,2); web_step(1300); step(2); /* wrong part */
    turn(EMU_E_PRESETS,1); step(2);
    assert(cu.pop==POP_SOUND_CHORD && tcf_control_fill(TC_DIAL_FRAME+6)==127);
    turn(EMU_E_PRESETS,2); step(2); assert(tcf_control_fill(TC_DIAL_FRAME+6)==-127);
    turn(EMU_E_PRESETS,-1); web_step(1300); step(3);
    assert(cf_snd_pos(0)==3 && cf_snd_pos(1)==3);
    turn(EMU_E_SELECT,-1); assert(cu.pop==POP_SOUND_BASS);
    assert(tcf_control_fill(TC_DIAL_FRAME)==-255);
    web_step(1300); step(4);
    assert(cf_snd_pos(1)==2 && cs.snd[0]==1 && cs.snd[1]==1);
    web_keys(1u<<20); web_step(100); web_keys(0); web_step(150); step(5);
    web_keys(1u<<7); web_step(100); assert(cf_sn.out.sounding);
    web_keys(0); web_step(120); step(6);
    button(B_SEQ); step(7);
    turn(EMU_E_SELECT,1); step(8); assert(dm_seq_to==1 && cf_snd_pos(1)==2);
    button(B_OCTUP); web_step(200);
    assert(tcf.view==TCF_DONE && !memcmp(&cs,&original,sizeof cs));
    assert(cu.sel_btn==3 && !dm_seq_to && cf_snd_pos(0)==1 && cf_snd_pos(1)==1);
    button(B_OCTDN); step(0); turn(EMU_E_PRESETS,-2);
    assert(cf_snd_pos(0)+1==cf_snd_count(0)); /* wrap to final sound */
    button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP); web_step(200);
    assert(tcf.view==TCF_CLOSED && cf_snd_pos(0)==1 && cf_snd_pos(1)==1);
    f=fopen(argv[argc-1],"rb"); assert(f);
    n=fread(course,1,sizeof course,f); fclose(f);
    assert(n>64 && tcf_mount_c4(course+64,n-64));
    web_step(120); st_async_drain();
    cs.bass_on=1; cs.bass_oct=1; cs.bass_level=91; cs.octaver=0;
    cf_send_config(); web_step(100); original=cs;
    button(B_OCTUP); button(B_OCTUP); step(0);
    assert(!cf4_native_dial(CF4_BASS,2).available);
    button(B_LFO); step(0); assert(cu.scr==SCR_BASS);
    turn(EMU_E_K1,-1); step(0); assert(!cs.bass_on); /* release too early */
    button(B_HOME); web_buttons(1u<<B_LFO); web_step(100);
    assert(tcf_control_fill(TC_CONTROL_FRAME+5)==255 && cu.scr==SCR_BASS);
    turn(EMU_E_K1,1); step(0); /* wrong direction */
    turn(EMU_E_K1,-1); step(0); assert(!cs.bass_on);
    web_buttons(0); web_step(150); step(1);
    web_keys(1u<<20); web_step(100); web_keys(0); web_step(150); step(2);
    web_keys(1u<<7); web_step(100);
    assert(cf_sn.out.sounding && !cf_sn.out.single && cf_sn.nb==0 && tcf.observer.no_bass);
    web_keys(0); web_step(150); step(3);
    turn(EMU_E_K1,1); step(4); assert(cs.bass_on);
    assert(cf4_native_dial(CF4_BASS,3).value==71);
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(100);
    assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    button(B_OCTUP); web_step(1050); step(5); assert(cs.bass_level==95);
    turn(EMU_E_K3,-1); step(6);
    web_keys(1u<<7); web_step(100); assert(cf_sn.out.sounding);
    turn(EMU_E_K3,-2); step(6); /* overshoot at release */
    web_keys(0); web_step(150); step(6);
    turn(EMU_E_K3,1); step(6); /* reaching -1 without the key cannot pass */
    turn(EMU_E_K3,1); step(6);
    web_keys(1u<<7); web_step(100); turn(EMU_E_K3,-1); step(6);
    assert(cs.bass_oct==-1 && tcf_control_fill(TC_DIAL_FRAME+4)==-255);
    web_keys(0); web_step(150); step(7);
    turn(EMU_E_K4,1); step(8); assert(cs.octaver);
    web_keys(1u<<7); web_step(100);
    fprintf(stderr,"Octaver check: chord=%u bass notes=%u [%u,%u]\n",!cf_sn.out.single,cf_sn.nb,cf_sn.bass[0],cf_sn.bass[1]);
    assert(tcf.observer.octave_bass && cf_sn.out.sounding && cf_sn.nb==2 && cf_sn.bass[1]==cf_sn.bass[0]+12);
    web_keys(0); web_step(150); step(9);
    button(B_HOME); step(10); button(B_OCTUP);
    assert(tcf.view==TCF_DONE && !memcmp(&cs,&original,sizeof cs));
    assert(trk[CF_PART_BASS].p[P_LEVEL]==91);
    button(B_OCTDN); step(0); button(B_LFO); turn(EMU_E_K2,6);
    button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP); web_step(200);
    assert(tcf.view==TCF_CLOSED && !memcmp(&cs,&original,sizeof cs));
    assert(cu.scr==SCR_HOME && trk[CF_PART_BASS].p[P_LEVEL]==91);
    puts("PASS C4 bass: held LFO and key, early release, wrong direction, signed octave, zero vs two bass notes, level help, restore and exit");
    puts("PASS C4 encoders: algorithm order, preview fill/reversal, wrong part, wrap, metronome destination, replay, restore");
    puts("PASS C4 guides: native scale, glide and click, steady keys, three-beat bar lights, wrap, ordered roots, replay and exit");
    puts("PASS C4 Show me: page, tempo, unavailable page help, held key, captured turns, exit");
    puts("PASS C4 dials: native HOME/metronome navigation, tempo fill/reversal, level/meter/quantize targets, unavailable controls, complete restoration");
}
