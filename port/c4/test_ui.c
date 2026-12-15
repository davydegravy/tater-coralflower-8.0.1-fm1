/* SPDX-License-Identifier: GPL-3.0-only
 * C4 through actual native firmware hooks: controls, painted gates, rendering,
 * temporary settings and navigation. No direct engine events for playthrough. */
#define TATER_C4_EXPERIMENTAL 1
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
#include <stdlib.h>
static uint8_t course[53248];
#include "walk_audio.h"
static void button(unsigned role)
{ web_buttons(1u<<role); walk_step(80); web_buttons(0); walk_step(140);     for (unsigned i=0;i<300 && (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE);i++) walk_step(10);
}
static void key(unsigned k)
{ web_keys(1u<<k); walk_step(100); web_keys(0); walk_step(150); }
static void turn(unsigned k,int delta)
{ web_enc(k,delta); walk_step(180); }
#include "test_shot.h"
static void step(unsigned n)
{
    if (tcf.view!=TCF_STEP || tcf.engine.step!=n)
        fprintf(stderr,"expected step %u; view %u step %u phase %u\n",n,tcf.view,tcf.engine.step,tcf.engine.phase);
    assert(tcf.view==TCF_STEP && tcf.engine.step==n && tcf.painted);
}
static void outside(void)
{
    assert(tcf_strip());
    for (unsigned y=0;y<240;y++) for (unsigned x=0;x<240;x++) {
        if (x<tcf.overlay_width && y>=tcf.overlay_top && y<tcf.overlay_end) continue;
        assert(web_fb()[y*240+x]==fb_lut[fb[y*240+x]&63]);
    }
}
#include "walk_native.h"
#include "author_music.h"
int main(int argc,char **argv)
{
    if (argc==2 && !strcmp(argv[1],"--author-read")) return author_read(NULL,0,NULL);
    if (argc==5 && !strcmp(argv[1],"--author-reference")) return author_read(argv[2],atoi(argv[3]),argv[4]);
    if (argc==2 && !strcmp(argv[1],"--sounds")) return walk_list_sounds(0);
    if (argc==2 && !strcmp(argv[1],"--factory")) return walk_list_sounds(1);
    if (argc>=3 && argc<=5 && !strcmp(argv[1],"--walk")) {
        int status=walk_native(argv[2],argc>=4?(unsigned)strtoul(argv[3],0,10):1,argc==5?argv[4]:NULL);
        if (walk_pcm && fclose(walk_pcm)) return 7;
        return status;
    }
    assert(argc==2); FILE *f=fopen(argv[1],"rb"); assert(f);
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000);
    unsigned n; uint8_t *moves=(uint8_t *)tc4_field(cf4_record(course+tc_u16(course+10),1),CF4_DO,0,&n);
    uint8_t old_kind=moves[0],old_id=moves[1];
    moves[0]=1; moves[1]=0; assert(!tcf_mount_c4(course,size)); /* OCT- is navigation, not a Do binding yet */
    moves[0]=old_kind; moves[1]=old_id;
    assert(tcf_mount_c4(course,size)); web_step(300);
    shot("c4-welcome"); button(B_OCTUP); assert(tcf.view==TCF_LIST); shot("c4-list");
    cs.chord.tonic=5; cf_chord_cfg_t saved=cs.chord;
    int glide=trk[CF_PART_CHORD].p[P_GLIDE];
    unsigned edited=cu.edited[CF_PART_CHORD],kept=cfk_on[CF_PART_CHORD],gen=cfk_gen[CF_PART_CHORD];
    button(B_OCTUP); step(0); button(B_OCTUP); step(1);
    key(19); step(1); web_keys(1u<<20); web_step(100); shot("c4-held-key");
    web_keys(0); web_step(180); step(2); outside(); shot("c4-top-strip");
    key(9); step(2); key(7); step(3);
    turn(EMU_E_K4,1); step(3);
    turn(EMU_E_K2,1); step(3); assert(tcf_control_fill(TC_DIAL_FRAME+3)==127); shot("c4-knob-half");
    turn(EMU_E_K2,2); step(3); assert(tcf_control_fill(TC_DIAL_FRAME+3)==-127); shot("c4-knob-reverse");
    turn(EMU_E_K2,-1); step(4); button(B_OCTUP); step(5); button(B_OCTUP);
    assert(tcf.view==TCF_DONE && !memcmp(&saved,&cs.chord,sizeof saved)); shot("c4-done");
    assert(trk[CF_PART_CHORD].p[P_GLIDE]==glide && cu.edited[CF_PART_CHORD]==edited &&
        cfk_on[CF_PART_CHORD]==kept && cfk_gen[CF_PART_CHORD]==gen);
    button(B_OCTDN); step(0); button(B_OCTDN); assert(tcf.view==TCF_MENU);
    turn(EMU_E_SELECT,2); button(B_OCTUP); step(1); /* explicit Next step */
    button(B_OCTDN); turn(EMU_E_SELECT,1); button(B_OCTUP); step(0); /* previous */
    button(B_OCTDN); turn(EMU_E_SELECT,4); button(B_OCTUP); assert(tcf.view==TCF_LIST && !tcf.prepared);
    turn(EMU_E_SELECT,1); assert(tcf.lesson==2); button(B_OCTUP); step(0);
    assert(tcf.overlay_width<240); outside(); shot("c4-corner");
    web_buttons(1u<<B_OCTUP); web_step(100);
    web_step(25101); assert(tcf.engine.hint==1); shot("c4-hint");
    web_step(45101); assert(tcf.engine.phase==CF4_HELP);
    web_buttons(0); web_step(100); assert(tcf.engine.phase==CF4_HELP); /* old down cannot choose Continue */
    shot("c4-help"); button(B_OCTDN); step(0); assert(tcf.engine.phase==CF4_ACTION);
    key(7); step(1); assert(!tcf_strip() && !tcf.overlay_width); shot("c4-big");
    button(B_OCTUP); step(2); outside(); assert(tcf.overlay_top>0); shot("c4-bottom-strip");
    turn(EMU_E_K2,2); step(3); assert(tcf.engine.phase==CF4_DELAY); shot("c4-reply");
    web_step(1500); assert(tcf.view==TCF_DONE); button(B_OCTDN); step(0);
    web_step(25101); web_step(45101);
    assert(tcf.engine.phase==CF4_HELP); button(B_OCTUP); step(1);
    button(B_OCTDN); shot("c4-menu"); turn(EMU_E_SELECT,5); button(B_OCTUP);
    assert(tcf.view==TCF_CLOSED && !tcf.prepared && !memcmp(&saved,&cs.chord,sizeof saved));
    web_buttons((1u<<B_OCTDN)|(1u<<B_OCTUP)); web_step(100);
    web_buttons(0); web_step(180); assert(tcf.view==TCF_WELCOME);
    button(B_OCTUP); assert(tcf.view==TCF_LIST && tcf.lesson==2);
    /* No previous key release may be interpreted as a choice in the reopened menu. */
    assert(tcf.painted && !tcf.input.captured && !tcf.input.forwarded);
    printf("PASS C4 UI: complete native lesson, scene pixels, value fill, menu/retry/previous/next, two lessons, restore and reopen; state=%zu bytes\n",sizeof tcf);
}
