/* SPDX-License-Identifier: GPL-3.0-only
 * Focused integration check in CoralFlower's existing native emulator.
 * Calls the real SysEx command handler, with real modeled NOR and instrument input.
 * Does not claim to test physical USB, flash timing, or the target machine code. */
#include "../firmware/tools/emu/web/emu_web.c"
#include <assert.h>

static void button(unsigned b) { web_buttons(1u<<b); web_step(80); web_buttons(0); web_step(100); }
static void key(unsigned k) { web_keys(1u<<k); web_step(100); web_keys(0); web_step(100); }
static void turn(unsigned k,int d) { web_enc(EMU_E_K1+k,d); web_step(120); }
static void shot(const char *name)
{
    char p[256]; snprintf(p,sizeof p,"build/lesson-test/%s.ppm",name);
    FILE *f=fopen(p,"wb"); assert(f); fprintf(f,"P6\n240 240\n255\n");
    const uint16_t *pix=web_fb();
    for (unsigned i=0;i<240*240;i++) {
        uint16_t v=(uint16_t)((pix[i]>>8)|(pix[i]<<8)); /* Same byte swap as upstream cf_headless.c. */
        uint8_t rgb[]={ (uint8_t)((v>>11)*255/31), (uint8_t)(((v>>5)&63)*255/63), (uint8_t)((v&31)*255/31) };
        fwrite(rgb,1,3,f);
    }
    fclose(f);
}
static uint8_t pack[TCF_SIZE], outside[0x100000];
static unsigned packlen;
static uint32_t test_send(unsigned op,const uint8_t *raw,unsigned len,unsigned pos)
{
    uint8_t frame[400]={0x7d,0x46,0x4c,TCF_CMD,'T','C','F','1',0}; unsigned n=9;
    frame[8]=(uint8_t)op;
    if (op==2) for (unsigned i=0;i<5;i++) frame[n++]=(pos>>(i*7))&127;
    for (unsigned a=0;a<len;) {
        unsigned k=len-a<7?len-a:7, m=n++;
        frame[m]=0;
        for (unsigned i=0;i<k;i++) { frame[m]|=(raw[a+i]>>7)<<i; frame[n++]=raw[a+i]&127; }
        a+=k;
    }
    assert(crb_handle(frame,n)==1);
    assert(CRB_OUT[4]==TCF_CMD && CRB_OUT[5]==op);
    return CRB_OUT[6];
}
static void load_pack(void)
{
    assert(test_send(1,pack,64,0)==0);
    for (unsigned off=64;off<packlen;off+=256) {
        unsigned n=packlen-off<256?packlen-off:256;
        assert(test_send(2,pack+off,n,off)==0);
    }
    assert(test_send(3,0,0,0)==0 && tcf.mounted);
}
static void save_flash(const char *path)
{ FILE *f=fopen(path,"wb"); assert(f); assert(fwrite(web_flash(),1,web_flash_size(),f)==web_flash_size()); fclose(f); }
static uint32_t check_strip(void)
{
    assert(tcf_strip() && tcf.overlay_end>tcf.overlay_top && tcf.overlay_end-tcf.overlay_top<=81);
    uint16_t palette[64]; memcpy(palette,fb_lut,sizeof palette);
    cf_palette_build(); assert(!memcmp(palette,fb_lut,sizeof palette));
    uint32_t hash=2166136261u;
    for (unsigned y=0;y<240;y++) for (unsigned x=0;x<240;x++) {
        unsigned at=y*240+x;
        if (y>=tcf.overlay_top && y<tcf.overlay_end) continue;
        /* The live panel outside the strip must match CoralFlower's own framebuffer and palette exactly. */
        assert(web_fb()[at]==fb_lut[fb[at]&63]);
        hash=(hash^web_fb()[at])*16777619u;
    }
    return hash;
}
int main(int argc,char **argv)
{
    assert(argc==4);
    FILE *f=fopen(argv[1],"rb"); assert(f); packlen=(unsigned)fread(pack,1,sizeof pack,f); fclose(f);
    if (!strcmp(argv[3],"resume")) {
        f=fopen(argv[2],"rb"); assert(f);
        assert(fread(web_flash_stage(),1,web_flash_size(),f)==web_flash_size()); fclose(f);
        web_flash_stage_len(web_flash_size()); web_boot(); web_step(2000);
        assert(tcf.mounted && tcf.progress_at==1 && tcf.view==TCF_WELCOME);
        shot("06-reboot"); button(12); assert(tcf.view==TCF_CLOSED);
        key(7); assert(!cfc.out.sounding);
        puts("PASS reboot: pack and completion persist; Just play releases notes"); return 0;
    }
    web_boot(); web_step(2000); assert(!tcf.mounted); shot("00-no-pack");
    memcpy(outside,web_flash(),sizeof outside);
    unsigned writes=web_flash_dirty();
    uint8_t old=pack[8]; pack[8]='X'; assert(test_send(1,pack,64,0)==1); pack[8]=old;
    assert(web_flash_dirty()==writes);
    assert(test_send(1,pack,64,0)==0);
    assert(test_send(2,pack+64,128,65)==1); /* out of order */
    assert(test_send(2,pack+64,128,64)==0);
    assert(test_send(3,0,0,0)==1); /* incomplete commit */
    assert(test_send(4,0,0,0)==0 && !tcf.mounted);
    pack[100]^=1; /* Valid transfer with a damaged payload must never commit its header. */
    assert(test_send(1,pack,64,0)==0);
    for (unsigned off=64;off<packlen;off+=256) assert(test_send(2,pack+off,packlen-off<256?packlen-off:256,off)==0);
    assert(test_send(3,0,0,0)==4 && !tcf.mounted && memcmp(tcf_flash(TCF_BASE),"TCF1",4));
    assert(test_send(4,0,0,0)==0); pack[100]^=1;
    load_pack();
    assert(!memcmp(outside,web_flash(),TCF_BASE));
    assert(!memcmp(outside+TCF_PROGRESS+4096,web_flash()+TCF_PROGRESS+4096,sizeof outside-TCF_PROGRESS-4096));
    web_step(150); shot("01-welcome");
    /* Deliberately non-default settings prove restoration, rather than comparing defaults with defaults. */
    cs.chord.algo=CF_ALG_SIDE; cs.chord.tonic=7; cs.chord.quantize=CF_Q_FULL;
    cs.chord.top[8].type=CF_T_MIN; cu.arp_on=cs.arp_keep=1; cf_send_config(); settings_save(); web_step(100);
    cf_chord_cfg_t before=cs.chord;
    int glide=trk[CF_PART_CHORD].p[P_GLIDE];
    uint8_t edited=cu.edited[CF_PART_CHORD],kept=cfk_on[CF_PART_CHORD],kept_gen=cfk_gen[CF_PART_CHORD];
    turn(1,2); assert(!memcmp(&before,&cs.chord,sizeof before)); /* Welcome turns cannot leak into a step. */
    uint32_t music=st_crc32(&sq_st,sizeof sq_st);
    button(13); assert(tcf.view==TCF_STEP && tcf.step==1);
    assert(test_send(1,pack,64,0)==2); assert(test_send(4,0,0,0)==0);
    assert(tcf.view==TCF_STEP && tcf.prepared); /* A refused upload/abort cannot discard the saved settings. */
    button(13); assert(tcf.step==2); shot("02-choose-major");
    key(22); assert(tcf.step==2); /* wrong chord */
    key(20); assert(tcf.step==3); shot("03-play-root");
    uint32_t live_before=check_strip();
    button(13); assert(tcf.step==3); /* Next cannot answer music */
    key(9); assert(tcf.step==3); /* wrong root */
    key(22); key(7); assert(tcf.step==3); /* correct root with minor is wrong */
    key(20);
    web_keys(1u<<7); web_step(150); assert(tcf.step==3 && tcf.evidence && cf_sn.out.n>=3);
    assert(check_strip()!=live_before); /* Instrument display continues to react while the strip stays open. */
    shot("03-root-held");
    web_keys(0); web_step(150); assert(tcf.step==4); shot("04-recognized");
    check_strip();
    turn(0,-1); assert(cs.chord.quantize==CF_Q_OFF);
    turn(1,2); assert(tcf.step==4 && tcf.gesture.turns==2 && cs.chord.tonic==0); /* Turns alone cannot satisfy KEY D. */
    turn(1,-2); turn(0,1); assert(tcf.gesture.turns==0 && cs.chord.quantize==CF_Q_BASIC);
    unsigned scale=cs.chord.scale; turn(2,1); assert(cs.chord.scale==scale+1 && tcf.gesture.turns==0); turn(2,-1);
    turn(3,1); assert(trk[CF_PART_CHORD].p[P_GLIDE]!=glide && tcf.step==4); /* Wrong knob still performs its real HOME action. */
    turn(1,1); assert(cs.chord.tonic==1 && tcf_control_fill(TC_DIAL_FRAME+3)==127 && tcf.step==4);
    shot("04-knob-half");
    turn(1,-1); assert(cs.chord.tonic==0 && tcf_control_fill(TC_DIAL_FRAME+3)==0 && tcf.step==4);
    turn(1,1); web_keys(1u<<7); web_step(100); assert(cfc.out.sounding && tcf.step==4);
    turn(1,1); assert(cs.chord.tonic==2 && tcf.step==5);
    web_keys(0); web_step(100); assert(!cfc.out.sounding); shot("04-knob-recognized");
    assert(!tcf_strip() && tcf.overlay_end==0); /* Back to a full card, without stale strip ownership. */
    button(13); assert(tcf.step==6); button(13); assert(tcf.view==TCF_DONE); shot("05-complete");
    assert(tcf.progress_at==1); button(12);
    assert(tcf.view==TCF_CLOSED && !tcf.prepared && !memcmp(&before,&cs.chord,sizeof before));
    assert(cu.arp_on==1);
    assert(trk[CF_PART_CHORD].p[P_GLIDE]==glide && cu.edited[CF_PART_CHORD]==edited &&
        cfk_on[CF_PART_CHORD]==kept && cfk_gen[CF_PART_CHORD]==kept_gen);
    cf_rec_t saved; assert(st_load(CF_SET_OBJ,&saved,sizeof saved)==sizeof saved);
    assert(!memcmp(&before,&saved.s.chord,sizeof before));
    assert(st_crc32(&sq_st,sizeof sq_st)==music);
    assert(!cfc.out.sounding); save_flash(argv[2]);
    /* Leaving the lesson restores CoralFlower's palette as well as its musical settings. */
    uint16_t original_palette[64]; memcpy(original_palette,fb_lut,sizeof original_palette);
    cf_palette_build(); assert(!memcmp(original_palette,fb_lut,sizeof original_palette));
    f=fopen("build/lesson-test/controls.scene","rb"); assert(f);
    uint8_t scene[1024]; unsigned scene_len=(unsigned)fread(scene,1,sizeof scene,f); fclose(f);
    assert(tater_scene_version_ok(scene,scene_len,3));
    tcf_palette(); fb_unclip(); fb_fill(0); tcf_scene(scene,scene_len); cf_present(); shot("07-control-icons");
    cf_palette_build();
    puts("PASS transfer: wrong fit, incomplete/out-of-order writes, abort, bounds and commit");
    puts("PASS lesson: wrong chord/root rejected; major chord recognized; settings/music restored");
    puts("PASS knobs: real HOME actions, target-state check, wrong knob/direction, half-fill and GLIDE restoration");
    return 0;
}
