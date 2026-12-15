/* SPDX-License-Identifier: GPL-3.0-only
 * Synthetic performance made in an empty native CoralFlower simulator. Make
 * the backup through the real LIST snapshot, before TATER ever sees a score.
 * The direct render is independent of the importer, lesson and packer. */
#define TATER_C4_EXPERIMENTAL 1
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
#include "walk_audio.h"
#include "test_shot.h"

static void phrase(unsigned i,unsigned root)
{
    sq_pat_t *p=sq_st.pat+i;
    sq_fresh(p,4);
    p->bars=1; p->follow=0; p->kit=3; p->swing=15;
    memset(p->tb,1,sizeof p->tb);
    memset(p->dkit,3,sizeof p->dkit);
    memset(p->steps,4,sizeof p->steps);
    p->hit[0][0]=0x1041; p->dlev[0]=94;
    p->hit[3][0]=0x4444; p->dlev[3]=42;
    p->ev[0]=(sq_ev_t){.trk=0,.pos=12,.len=12,.n=3,.note={root,root+3,root+7},.rootkey=255};
    p->ev[1]=(sq_ev_t){.trk=1,.pos=0,.len=18,.n=1,.note={root-24},.rootkey=255};
    p->ev[2]=(sq_ev_t){.trk=1,.pos=36,.len=12,.n=1,.note={root-17},.rootkey=255};
    p->ev[3]=(sq_ev_t){.trk=2,.pos=60,.len=6,.n=1,.note={root+12},.rootkey=255};
    p->nev=4;
    cf_snd_t m;
    cf_snd_meta(ENGI_FM6,pool_pos_factory(ENGI_FM6,i==3?13:5),&m);
    cfps_set(i,0,&m);
}

int main(int argc,char **argv)
{
    assert(argc==4);
    web_boot(); web_step(2000); st_async_drain();
    web_buttons(1u<<B_OCTDN); web_step(80); web_buttons(0); web_step(200);
    assert(!tcf.view); web_step(CF_SPLASH_MS+1000); assert(!cf_intro_on);
    cs.bpm=120; cs.level_chord=83; cs.level_layer=97; cs.bass_level=87; cs.level_drums=89;
    cs.fx.v[CFX_REVERB][2]=13;
    cs.snd[1]=6; cs.snd_layer=3;
    sq_defaults(); phrase(3,62); phrase(5,67); phrase(9,65);
    /* The layer in D follows the saved key. J is unrelated private work
     * referring to a missing user sound. Neither issue is a numeric preset. */
    sq_st.pat[3].follow=1;
    sq_st.pat[3].ev[3].rootkey=21;
    sq_st.pat[3].ev[3].algo_oct=((cs.chord.octave+3)<<2)|cs.chord.algo;
    cfps.r[9][2]=(cf_sref_t){.own=1,.engine=ENGI_VA,.kind=PK_USER,.slot=4};
    sq_st.song=(sq_song_t){.n=3,.pat={3,5,3},.mute=SQ_MUTE_OWN};
    /* Start with two kicks. Play the seventh white key in the real drum grid. */
    sq_st.pat[3].hit[0][0]=0x1001;
    squ.pat=3; squ.trk=SQ_DRUMS; squ.lane=0;
    assert(sq_open()); ui_open(SCR_SQED); web_step(400); shot_file(argv[2]);
    web_keys(1u<<11); web_step(100); web_keys(0); web_step(350);
    assert(sq_st.pat[3].hit[0][0]==0x1041);
    shot_file(argv[3]);
    ui_open(SCR_HOME); web_step(400);
    sq_dirty=1; crb_list();
    for (unsigned i=0;i<CRB_N;i++) {
        uint8_t buf[SQ_CHUNK];
        assert(crb.size[i]<=sizeof buf);
        if (crb.size[i]) assert(!st_read(crb.at[i],buf,crb.size[i]));
        printf("OBJECT %u ",CRB_IDS[i]);
        for (unsigned j=0;j<crb.size[i];j++) printf("%02x",buf[j]);
        putchar('\n');
    }
    cu.scr=SCR_HOME; dm_chosen(0); sqk.last=3; sqk.song=1; squ.slot=0; squ.pat=SQ_SONGPG; sq_snd_force=1;
    cf_send_config(); cf_send_metro(); cf_fx_apply(&cs.fx); web_step(500);
    while (web_avail()) web_render(web_avail()>512?512:web_avail());
    walk_pcm=fopen(argv[1],"wbx"); assert(walk_pcm);
    sq_home_play(); walk_step(8000);
    assert(cf_sn.sq_on && !fclose(walk_pcm));
    return 0;
}
