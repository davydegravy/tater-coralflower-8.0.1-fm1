/* SPDX-License-Identifier: GPL-3.0-only
 * Native lifecycle and PLAY regression; no physical device or target execution. */
#define TATER_C4_EXPERIMENTAL 1
#define TATER_C4_SESSION_EXPERIMENTAL 1
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
#include <strings.h>
#include "session_snapshot.h"
static cf4_session_snapshot saved;
static uint8_t course[49152];
static sq_store_t project;
static uint8_t flash_before[WEB_FLASH_SIZE];
static void play_frames(unsigned ms)
{
    for (unsigned t=0;t<ms;t+=10) { web_step(10); sq_snd_poll(); }
}
static void stopped(void)
{
    cf_post(CFE_PANIC,0,0,0); cf_post(CFE_TRANSPORT,0,0,0); web_step(40);
}
static void same_sound(void)
{
    assert(!memcmp(&cs,&saved.settings,sizeof cs));
    for (unsigned p=0;p<3;p++) {
        const cf4_live_sound *s=&saved.sound[p]; uint8_t blob[ENG_BLOB_MAX];
        assert(!memcmp(trk[p].p,s->p,sizeof s->p));
        assert(trk[p].engine==s->engine && trk[p].eng_req==s->engine);
        assert(trk[p].preset==s->preset && trk[p].user==s->user && trk[p].trim==s->trim);
        assert(!memcmp(&cf_snd[p],&s->meta,sizeof s->meta));
        assert(cf_snd_gen[p]==s->generation && cu.edited[p]==s->edited);
        assert(cfk_own[p]==s->owner && cfk_on[p]==s->on && cfk_gen[p]==s->gen);
        assert(cfk_full[p]==s->full); /* Normal autosave observation resumes after exit. */
        if (s->blen) { cfk_deep(&trk[p])->blob_get(&trk[p],blob); assert(!memcmp(blob,s->blob,s->blen)); }
    }
    assert(!memcmp(drum_lane_knobs[0],saved.drum_knobs,sizeof saved.drum_knobs));
    assert(!memcmp(drum_lane_att[0],saved.drum_att,sizeof saved.drum_att));
    assert(!memcmp(&sq_st.song,&project.song,sizeof project.song));
    assert(!memcmp(sq_st.pat,project.pat,sizeof project.pat)); /* Autosave may refresh the checksum header after exit. */

}

static void button(unsigned role)
{ web_buttons(1u<<role); web_step(50); web_buttons(0); web_step(100); }
static void settle(void)
{ for (unsigned i=0;i<400 && (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE);i++) web_step(10); }
static void rhythm_step(unsigned step)
{
    if (tcf.view!=TCF_STEP || tcf.engine.step!=step)
        fprintf(stderr,"expected %u, got step %u view %u page %u rhythm %u playing %u pending %u beats %u\n",
            step,tcf.engine.step,tcf.view,cu.scr,dm_cur(),cf_sn.dm_r,cf_sn.dm_next,cs.beats);
    assert(tcf.view==TCF_STEP && tcf.engine.step==step);
}
static void rotate(unsigned role,int delta) { web_enc(role,delta); web_step(100); }
static void rhythm_checks(unsigned size)
{
    cs.beats=4; cs.bpm=170; cs.level_drums=96;
    dmr.last=0; dmr.pos[4]=DM_RHY[0].id; dm_view=0xff;
    dmr.kit[dm_uid(4)]=10; dmr.swing[dm_uid(4)]=0;
    dmr.swing[dm_uid(21)]=0;
    cf_send_metro(); cf_send_config(); web_step(100);
    assert(tcf_mount_c4(course,size)); web_step(100);
    button(B_OCTUP); button(B_OCTUP); settle(); rhythm_step(0);
    saved=tcf_session; project=sq_st;
    memcpy(flash_before,web_flash(),sizeof flash_before);
    button(B_SEQ); rhythm_step(1); button(B_SEQ); rhythm_step(1); assert(cu.scr==SCR_SEQ);
    rotate(EMU_E_SELECT,1); rhythm_step(2);
    rotate(EMU_E_SELECT,-1); button(B_SEQ); rhythm_step(2);
    assert(cu.scr==SCR_SEQ && !dmr.last);
    assert(tcf_select_redirect()==CF4_RHYTHM && !tcf_visible_scene());
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(100);
    assert(tcf.engine.phase==CF4_HELP && !tcf.show_offer);
    button(B_OCTDN); rhythm_step(2);
    rotate(EMU_E_SELECT,1); button(B_SEQ); rhythm_step(3); assert(cu.scr==SCR_DRUM && dmr.last);
    button(B_EDIT); button(B_REC); button(B_SCL); button(B_ARP);
    assert(!sqk.on && cf_sn.sq_rec==255 && cu.scr==SCR_DRUM && !cf_sn.running);
    rotate(EMU_E_SELECT,2); rhythm_step(3); assert(tcf_control_fill(TC_DIAL_FRAME)==127);
    rotate(EMU_E_SELECT,2); rhythm_step(4); assert(dm_cur()==4 && !cf_sn.dm_on);
    const uint8_t house[]={CF4C_RHYTHM_PLAYING,4};
    assert(!cf4_chord_condition(&tcf.observer,house,sizeof house));
    rotate(EMU_E_K1,12); rhythm_step(5); assert(dm_kit(4)==DMK_HAND);
    rotate(EMU_E_K2,-1); rhythm_step(6); assert(cs.level_drums==94);
    rotate(EMU_E_K3,-46); rhythm_step(7);
    rotate(EMU_E_K4,3); rhythm_step(7); assert(dm_swing(4)==15);
    rotate(EMU_E_K4,1); rhythm_step(8); assert(dm_swing(4)==20);
    button(B_PLAY); rhythm_step(9);
    assert(dm_plays(4) && dmp.kit==DMK_HAND && dmp.swing==20 && dmp.nh);
    web_keys(1u<<20); web_step(80); web_keys(0); web_step(80);
    web_keys(1u<<7); web_step(80);
    assert(dm_plays(4) && cf_sn.out.sounding && !cf_sn.out.single);
    web_keys(0); web_step(100);
    rotate(EMU_E_SELECT,17); rhythm_step(9);
    assert(dm_cur()==21 && dm_plays(4) && cf_sn.dm_next==21 && cs.beats==4);
    rotate(EMU_E_K4,2); rhythm_step(9); assert(dmp.swing==20 && dmp.nswing==10);
    web_step(2020); assert(dm_plays(21) && dmp.swing==10 && cs.beats==5 && cfm.beats==5);
    web_step(1800); rhythm_step(10);
    button(B_HOME); rhythm_step(11); button(B_PLAY); rhythm_step(12);
    button(B_PLAY); rhythm_step(13); assert(dm_plays(21));
    assert(!memcmp(web_flash(),flash_before,sizeof flash_before));
    button(B_OCTUP); settle(); assert(tcf.view==TCF_DONE && !cf_sn.dm_on);
    assert(!memcmp(&dmr,&saved.rhythms,sizeof dmr) && dm_view==saved.rhythm_view);
    assert(!memcmp(&cs,&saved.settings,sizeof cs) && !memcmp(&sq_st,&project,sizeof project));
    /* Early exit with a rhythm change queued, before the next downbeat. */
    button(B_OCTDN); settle(); rhythm_step(0);
    button(B_SEQ); rotate(EMU_E_SELECT,1); button(B_SEQ);
    rotate(EMU_E_SELECT,4); rotate(EMU_E_K1,12); rotate(EMU_E_K2,-1);
    rotate(EMU_E_K3,-46); rotate(EMU_E_K4,4); rhythm_step(8);
    rotate(EMU_E_SELECT,-1); /* Show me must not play the wrong rhythm. */
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(100);
    assert(tcf.engine.phase==CF4_HELP && !tcf.show_offer && !cf_sn.running);
    button(B_OCTDN); rotate(EMU_E_SELECT,1);
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(100);
    assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    button(B_OCTUP); web_step(960); rhythm_step(9); assert(dm_plays(4));
    rotate(EMU_E_SELECT,18);
    assert(dm_plays(4) && cf_sn.dm_next==22);
    button(B_OCTDN); rotate(EMU_E_SELECT,5); button(B_OCTUP); settle();
    assert(tcf.view==TCF_CLOSED && !cf_sn.dm_on && !dmp.on && dmp.next==0xff);
    assert(!memcmp(&dmr,&saved.rhythms,sizeof dmr) && dm_view==saved.rhythm_view);
    assert(!memcmp(&cs,&saved.settings,sizeof cs) && !memcmp(&sq_st,&project,sizeof project));
    puts("PASS C4 rhythms: 23 names, 14 kits, protected navigation, live drums, queued swing, 4/4 to 5/4, HOME PLAY, finish and queued exit");
}
static void seq_restored(void)
{
    same_sound();
    assert(squ.pat==saved.pat && squ.trk==saved.track && squ.slot==saved.slot && squ.lane==saved.lane);
    assert(squ.len==saved.len);
    assert(squ.bar==saved.bar && squ.step==saved.step && squ.otrk==saved.otrk && squ.nofr==saved.nofr);
    assert(!memcmp(squ.tbar,saved.tbar,sizeof squ.tbar) && !memcmp(squ.tstep,saved.tstep,sizeof squ.tstep));
    assert(sqk.last==saved.last && sqk.song==saved.song && cu_ctx==saved.ctx && cu_env_prev==saved.env_prev);
    assert(!cf_sn.running && !cf_sn.sq_on && !sqp.on);
}
static void seq_checks(unsigned size)
{
    squ.pat=1; squ.trk=SQ_CHORDS; squ.slot=0; squ.lane=3;
    cs.level_drums=96; sq_st.pat[0].mute=1u<<SQ_BASS;
    project=sq_st;
    /* The fixture populated the sound references directly. Complete its
     * checksum before comparing the whole record across native autosave. */
    cfps.check=cfps_check();
    cfps_rec_t assignments=cfps;
    uint32_t changed=sq_changed_ms;
    assert(tcf_mount_c4(course,size)); web_step(100);
    button(B_OCTUP); button(B_OCTUP); settle(); rhythm_step(0);
    saved=tcf_session; memcpy(flash_before,web_flash(),sizeof flash_before);
    button(B_SEQ); rhythm_step(1);
    rotate(EMU_E_SELECT,1); button(B_SEQ); rhythm_step(1);
    assert(cu.scr==SCR_SEQ && tcf_select_redirect()==CF4_SEQ);
    rotate(EMU_E_SELECT,-1); button(B_SEQ); rhythm_step(2);
    assert(cu.scr==SCR_SQ && squ.pat==1);
    rotate(EMU_E_SELECT,-1); rhythm_step(3);
    rotate(EMU_E_ALGO,1); rhythm_step(3);
    rotate(EMU_E_ALGO,2); rhythm_step(4);
    rotate(EMU_E_ALGO,-1); assert(tcf_select_redirect()==CF4_TRACK_DRUMS && !tcf_visible_scene());
    rotate(EMU_E_K1,-40); rotate(EMU_E_K4,1); rhythm_step(4);
    assert(cs.level_layer==saved.settings.level_layer && sq_cur()->mute==(1u<<SQ_BASS));
    rotate(EMU_E_ALGO,1);
    button(B_EDIT); button(B_SCL); button(B_REC); button(B_SAVE);
    rotate(EMU_E_K2,1); rotate(EMU_E_K3,2); rotate(EMU_E_PRESETS,1);
    assert(cu.scr==SCR_SQ && !squ.sel_down && !cu.rec_hold && !memcmp(&sq_st,&project,sizeof project));
    web_keys(1u<<1); web_step(60); web_keys(0); web_step(60); assert(!sq_eaten && squ.lane==0);
    rotate(EMU_E_K1,-10); rhythm_step(4);
    rotate(EMU_E_K1,-10); rhythm_step(5); assert(cs.level_drums==56);
    rotate(EMU_E_K4,1); rhythm_step(6); assert(sq_cur()->mute==((1u<<SQ_BASS)|(1u<<SQ_DRUMS)));
    rotate(EMU_E_K4,-1); rhythm_step(7);
    button(B_PLAY); rhythm_step(8); assert(cf_sn.sq_on && !cf_sn.sq_song && !cf_sn.sq_pat);
    rotate(EMU_E_SELECT,1); rhythm_step(8);
    assert(squ.pat==1 && cf_sn.sq_pat==0 && cf_sn.sq_next==1);
    web_step(350); rhythm_step(9); assert(cf_sn.sq_pat==1 && cf_sn.sq_next==255);
    button(B_PLAY); rhythm_step(10);
    rotate(EMU_E_SELECT,9); rhythm_step(11); assert(squ.pat==SQ_SONGPG);
    /* A song key would append a block, even via the external note path. */
    web_keys(1u<<1); web_step(60); web_keys(0); web_step(60);
    ui_note_key_aged(3,1,0); ui_note_key_aged(3,0,0);
    button(B_SCL); button(B_EDIT); rotate(EMU_E_K1,1); rotate(EMU_E_K2,1);
    assert(!sq_eaten && !memcmp(&sq_st,&project,sizeof project));
    rotate(EMU_E_ALGO,1); rhythm_step(12); assert(squ.slot==1);
    assert(!cf4_chord_condition(&tcf.observer,(uint8_t[]){CF4C_SONG_PLAYING,2},2));
    button(B_PLAY); rhythm_step(13); assert(cf_sn.sq_song && cf_sn.sq_slot==1);
    assert(!cf4_chord_condition(&tcf.observer,(uint8_t[]){CF4C_PATTERN_PLAYING,1},2));
    button(B_PLAY); rhythm_step(14); button(B_HOME); rhythm_step(15);
    button(B_PLAY); rhythm_step(16); assert(cf_sn.sq_song && cf_sn.sq_slot==1);
    assert(!memcmp(web_flash(),flash_before,sizeof flash_before));
    assert(!memcmp(&cfps,&assignments,sizeof cfps) && sq_changed_ms==changed);
    button(B_OCTUP); settle(); assert(tcf.view==TCF_DONE); seq_restored();
    /* Replay, leave a mute and a queued pattern switch in flight. */
    button(B_OCTDN); settle(); rhythm_step(0);
    button(B_SEQ); button(B_SEQ); rotate(EMU_E_SELECT,-1); rotate(EMU_E_ALGO,3);
    rotate(EMU_E_K1,-20); rotate(EMU_E_K4,1); rhythm_step(6);
    button(B_PLAY); rotate(EMU_E_SELECT,1); assert(cf_sn.sq_next==1);
    button(B_OCTDN); rotate(EMU_E_SELECT,5); button(B_OCTUP); settle();
    assert(tcf.view==TCF_CLOSED); seq_restored();
    assert(!memcmp(cfps.r,assignments.r,sizeof cfps.r));
    assert(!memcmp(&cfps,&assignments,sizeof cfps));
    puts("PASS C4 tracks: protected mix, queued pattern, song slot playback, HOME, finish and early exit");
}
static void grid_tap(unsigned key)
{
    web_keys(1u<<key); web_step(65); web_keys(0); web_step(75);
    assert(!sq_eaten);
}
static void take_checks(const char *file,int leave)
{
    FILE *f=fopen(file,"rb"); assert(f);
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2100); st_async_drain();
    sq_fresh(&sq_st.pat[0],4); sq_st.pat[0].hit[1][2]=0x124;
    project=sq_st;
    assert(tcf_mount_c4(course,size)); web_step(120);
    button(B_OCTUP); button(B_OCTUP); settle(); web_step(600); rhythm_step(1);
    saved=tcf_session;
    unsigned dirty=sq_dirty, changed=sq_changed_ms;
    static uint8_t undo[sizeof sqh]; memcpy(undo,&sqh,sizeof sqh);
    memcpy(flash_before,web_flash(),sizeof flash_before);
    button(B_REC); assert(!tcf.take && sqp.rec==255);
    button(B_PLAY); web_step(4200); rhythm_step(3);
    button(B_SEQ); button(B_SEQ); rhythm_step(5);
    rotate(EMU_E_ALGO,2); rhythm_step(6);
    rotate(EMU_E_ALGO,-1); button(B_REC); assert(!tcf.take && sqp.rec==255);
    rotate(EMU_E_ALGO,1);
    unsigned before=sq_cur()->nev;
    if (!leave) button(B_PLAY);
    button(B_REC);
    assert(tcf.take && sqp.rec==SQ_LAYER && !tcf_take_count());
    assert(!tcf_take_accept(1,SQ_LAYER,1,0) && !tcf_take_accept(0,SQ_BASS,1,0));
    if (!leave) {
        assert(cf_sn.sq_cin); web_step(2100);
        assert(!cf_sn.sq_cin && !tcf_take_count());
    }
    rotate(EMU_E_SELECT,1); rotate(EMU_E_ALGO,-1); button(B_HOME);
    assert(!squ.pat && squ.trk==SQ_LAYER && cu.scr==SCR_SQ);
    if (leave) {
        web_keys(1u<<9); web_step(300);
        assert(tcf_take_count()==1 && squ.ropen);
        button(B_OCTDN); assert(tcf.view==TCF_MENU && sqp.rec==255);
        web_keys(0); web_step(160);
    } else {
        grid_tap(3); assert(!tcf_take_count()); /* A chord modifier alone is silent. */
        grid_tap(9); assert(tcf_take_count()==1);
        web_step(1860); grid_tap(16); /* Same cell on the second lap. */
        assert(tcf_take_count()==1); rhythm_step(6);
        button(B_REC); assert(!tcf.take && sqp.on && sqp.rec==255); rhythm_step(6);
        button(B_REC); assert(tcf.take && !cf_sn.sq_cin);
        grid_tap(7); assert(tcf_take_count()==2); rhythm_step(6);
        web_step(220); web_keys(1u<<14); web_step(350); rhythm_step(6);
        assert(squ.ropen && tcf_take_count()==3);
        web_keys(0); web_step(200); rhythm_step(7);
        assert(!tcf.take && sqp.on && sqp.rec==255 && sq_cur()->nev==before+3);
        for (unsigned i=before;i<sq_cur()->nev;i++) {
            const sq_ev_t *e=&sq_cur()->ev[i];
            assert(e->trk==SQ_LAYER && e->n && !e->bar && e->pos%6==0 && e->len>=6);
        }
        button(B_OCTDN); assert(tcf.view==TCF_MENU);
    }
    assert(!squ.ropen && squ.rr==sqp_rw && !tcf.take);
    assert(dirty==sq_dirty && changed==sq_changed_ms && !memcmp(&sqh,undo,sizeof sqh));
    assert(!memcmp(flash_before,web_flash(),sizeof flash_before));
    rotate(EMU_E_SELECT,4); button(B_OCTUP); settle(); web_step(200);
    assert(tcf.view==TCF_LIST && sqp.rec==255 && !squ.ropen && squ.rr==sqp_rw);
    seq_restored();
    puts(leave?"PASS take: menu on a held note, no queue leak":"PASS take: count-in, repeated step, resume, release, restore");
}
static void drum_take_checks(const char *file)
{
    FILE *f=fopen(file,"rb"); assert(f);
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2100); st_async_drain();
    sq_fresh(&sq_st.pat[0],4); sq_st.pat[0].hit[8][3]=0x121;
    project=sq_st;
    assert(tcf_mount_c4(course,size)); web_step(120);
    button(B_OCTUP); button(B_OCTUP); settle(); web_step(600); rhythm_step(1);
    saved=tcf_session;
    unsigned dirty=sq_dirty, changed=sq_changed_ms;
    static uint8_t undo[sizeof sqh]; memcpy(undo,&sqh,sizeof sqh);
    memcpy(flash_before,web_flash(),sizeof flash_before);
    button(B_PLAY); web_step(4200); rhythm_step(3);
    button(B_SEQ); button(B_SEQ); rotate(EMU_E_ALGO,3); rhythm_step(6);
    sq_pat_t *pat=sq_cur();
    unsigned kick=pat->hit[0][0], hat=pat->hit[3][0];
    button(B_REC);
    assert(tcf.take && sqp.rec==SQ_DRUMS && tcf.take_lane==8 && web_leds()[20]==2);
    assert(!tcf_take_accept(0,SQ_DRUMS,3,0) && !tcf_take_accept(0,SQ_DRUMS,1,8));
    grid_tap(1); grid_tap(7); assert(!tcf_take_count() && pat->hit[0][0]==kick);
    grid_tap(20); assert(tcf_take_count()==1);
    web_step(1860); grid_tap(20); assert(tcf_take_count()==1);
    web_step(250); grid_tap(20); assert(tcf_take_count()==2);
    web_step(250); web_keys(1u<<20); web_step(100); rhythm_step(6);
    assert(tcf_take_count()==3 && tcf.take);
    web_keys(0); web_step(160); rhythm_step(7);
    assert(!tcf.take && sqp.on && sqp.rec==255 && squ.rr==sqp_rw);
    unsigned rim=pat->hit[8][0];
    web_step(4200); rhythm_step(8);
    button(B_EDIT); rhythm_step(9);
    grid_tap(1); grid_tap(0); assert(pat->hit[0][0]==kick && tcf_grid_hint()==23);
    grid_tap(22); grid_tap(0); grid_tap(0); grid_tap(2);
    assert(pat->hit[9][0]==2); rhythm_step(9);
    grid_tap(4); rhythm_step(10);
    assert(pat->hit[8][0]==rim && pat->hit[3][0]==hat);
    button(B_SAVE); rotate(EMU_E_ALGO,-2); button(B_EDIT); rhythm_step(13);
    assert(cf4_event_count(0,SQ_BASS,255)==3);
    rotate(EMU_E_SELECT,5); grid_tap(9); grid_tap(7); rhythm_step(13);
    assert(cf4_event_count(0,SQ_BASS,255)==4);
    rotate(EMU_E_SELECT,9); grid_tap(7); rhythm_step(14);
    assert(cf4_event_count(0,SQ_BASS,255)==5);
    assert(dirty==sq_dirty && changed==sq_changed_ms && !memcmp(&sqh,undo,sizeof sqh));
    assert(!memcmp(flash_before,web_flash(),sizeof flash_before));
    button(B_OCTDN); rotate(EMU_E_SELECT,4); button(B_OCTUP); settle(); web_step(200);
    assert(tcf.view==TCF_LIST && !sq_eaten); seq_restored();
    puts("PASS drums: live lane, repeated hits, wrong keys, grid totals and restoration");
}
static void grid_checks(int finish)
{
    uint32_t changed=sq_changed_ms;
    unsigned busy=sqh.busy, pending=sqh.pend;
    button(B_SEQ); rhythm_step(5); button(B_SEQ); rhythm_step(6);
    rotate(EMU_E_SELECT,-9); rhythm_step(7);
    rotate(EMU_E_ALGO,3); rhythm_step(8);
    rotate(EMU_E_SELECT,1); button(B_EDIT); rhythm_step(8);
    assert(cu.scr==SCR_SQ && tcf_select_redirect()==CF4_GRID_B);
    rotate(EMU_E_SELECT,-1); rotate(EMU_E_ALGO,-1); button(B_EDIT);
    assert(cu.scr==SCR_SQ && tcf_select_redirect()==CF4_TRACK_DRUMS);
    rotate(EMU_E_ALGO,1); button(B_EDIT); rhythm_step(9);
    assert(cu.scr==SCR_SQED && squ.trk==SQ_DRUMS && squ.bar==0);
    button(B_PLAY); rhythm_step(10);
    assert(cf_sn.sq_on && !cf_sn.sq_song && cf_sn.sq_pat==1);
    grid_tap(3); rhythm_step(10); assert(squ.lane==1);
    grid_tap(1); rhythm_step(11); assert(squ.lane==0);
    rotate(EMU_E_SELECT,1); rhythm_step(12);
    sq_pat_t *p=sq_cur();
    uint32_t snare=p->hit[1][1];
    rotate(EMU_E_SELECT,1); grid_tap(11); rhythm_step(12);
    assert(!p->hit[0][0] && tcf_grid_hint()==28 && !tcf_visible_scene());
    rotate(EMU_E_SELECT,1); grid_tap(3); grid_tap(11); rhythm_step(12);
    assert(tcf_grid_hint()==2 && p->hit[1][1]==snare && !tcf.observer.drum_changed);
    grid_tap(1); grid_tap(9); rhythm_step(12); assert(!p->hit[0][1]);
    ui_note_key_aged(11,1,0); ui_note_key_aged(11,0,0);
    assert(!p->hit[0][1] && !tcf.observer.drum_changed);
    uint32_t before=sqp.lane_t[0];
    grid_tap(11); rhythm_step(13); assert(p->hit[0][1]==64 && tcf.engine.phase==CF4_DELAY);
    if (!finish) return;
    /* No other kick on B. Confirm the exact step before adding a free hit. */
    for (unsigned i=0;i<390 && sqp.lane_t[0]==before;i++) web_step(10);
    assert(sqp.lane_t[0]!=before && sqp.sb[SQ_DRUMS]==1 && sqp.lit[SQ_DRUMS]==6*6);
    grid_tap(9); assert(p->hit[0][1]==96); /* free play */
    button(B_SCL); button(B_REC); button(B_EDIT); rotate(EMU_E_K3,1);
    assert(p->bars==2 && !squ.sel_down && !squ.edit_down && !cu.rec_hold);
    web_step(4100); rhythm_step(14);
    grid_tap(11); rhythm_step(15); assert(p->hit[0][1]==32);
    button(B_SAVE); rhythm_step(16);
    assert(cu.scr==SCR_SQ && !cu.save_hold && sq_changed_ms==changed && sqh.busy==busy && sqh.pend==pending);
}
static void pitch_checks(void)
{
    uint32_t changed=sq_changed_ms;
    button(B_PLAY); rhythm_step(17);
    rotate(EMU_E_ALGO,-2); rhythm_step(18);
    button(B_EDIT); rhythm_step(19);
    assert(squ.trk==SQ_BASS && squ.len==1 && !squ.step && !squ.bar);
    sq_pat_t *p=sq_cur();
    unsigned original=p->nev;
    rotate(EMU_E_SELECT,6); rhythm_step(20);
    rotate(EMU_E_SELECT,-6); grid_tap(9); rhythm_step(20);
    assert(p->nev==original && p->ev[0].note[0]==31 && tcf_grid_hint()==35);
    rotate(EMU_E_SELECT,6); grid_tap(11); rhythm_step(20);
    assert(p->nev==original && !cf4_pitch_event());
    grid_tap(9); rhythm_step(21);
    assert(p->nev==original+1 && cf4_pitch_event()->note[0]==50);
    rotate(EMU_E_SELECT,-6); rotate(EMU_E_K1,3); rhythm_step(21);
    assert(p->ev[0].len==24); /* the earlier note stays intact */
    rotate(EMU_E_SELECT,6); rotate(EMU_E_K1,1); rhythm_step(21);
    rotate(EMU_E_K1,1); rhythm_step(22); assert(cf4_pitch_event()->len==18);
    button(B_SAVE); rhythm_step(23); rotate(EMU_E_ALGO,1); rhythm_step(24);
    button(B_EDIT); rhythm_step(25); rotate(EMU_E_SELECT,6); rhythm_step(26);
    grid_tap(11); rhythm_step(27);
    assert(cf4_pitch_event()->trk==SQ_LAYER && cf4_pitch_event()->note[0]==52);
    button(B_SAVE); rhythm_step(28); rotate(EMU_E_ALGO,-2); rhythm_step(29);
    button(B_EDIT); rhythm_step(30); grid_tap(15); rhythm_step(31);
    rotate(EMU_E_SELECT,6); rhythm_step(32);
    grid_tap(20); grid_tap(9); rhythm_step(32); /* correct root but major */
    assert(!cf4_pitch_event());
    grid_tap(15); grid_tap(9); rhythm_step(33);
    const sq_ev_t *chord=cf4_pitch_event();
    assert(chord && chord->n==4 && chord->mask==0x489 && chord->root==2);
    button(B_PLAY); rhythm_step(34); web_step(655);
    assert(sqp.n==4 && sqp.nb==1 && sqp.bass[0]==50 && sqp.ln==1 && sqp.lnote[0]==52);
    assert(!memcmp(sqp.note,chord->note,4) && p->nev==original+3 && sq_changed_ms==changed);
    rhythm_step(34); assert(tcf_grid_free_play());
    rotate(EMU_E_K1,4); assert(chord->len==30);
    rotate(EMU_E_SELECT,3); grid_tap(9); /* write while the loop runs */
    const sq_ev_t *extra=cf4_pitch_event();
    assert(extra && extra->len==30 && extra->mask==0x489 && chord->len==18);
    assert(p->nev==original+4 && cf_sn.sq_on);
    rotate(EMU_E_SELECT,1);
    assert(!cf4_pitch_event()); /* a sustained note does not start here */
    unsigned count=p->nev;
    for (unsigned i=count;i<SQ_NEV;i++) p->ev[i].pos=255;
    p->nev=SQ_NEV;
    grid_tap(11);
    assert(!strcmp(cu.msg,"Pattern full") && extra->len==30 && p->nev==SQ_NEV);
    p->nev=count;
    web_step(4100); rhythm_step(35);
    assert(sq_changed_ms==changed);
    puts("PASS C4 pitch grids: bass length, layer, Dm7, wrong cell and quality, live playback, free edit, full pattern");
}
static void arrangement_checks(void)
{
    uint32_t changed=sq_changed_ms;
    unsigned busy=sqh.busy, pending=sqh.pend;
    button(B_PLAY); rhythm_step(36);
    button(B_SAVE); rhythm_step(37);
    rotate(EMU_E_SELECT,9); rhythm_step(38);
    sq_song_t initial=sq_st.song;
    button(B_PLAY); assert(tcf_song_stop_hint() && !tcf_visible_scene());
    grid_tap(3); rhythm_step(38);
    button(B_PLAY); assert(!tcf_song_stop_hint());
    grid_tap(1); grid_tap(6); button(B_SCL);
    ui_note_key_aged(3,1,0); ui_note_key_aged(3,0,0);
    assert(!memcmp(&sq_st.song,&initial,sizeof initial));
    grid_tap(3); rhythm_step(39);
    assert(squ.slot==3 && sq_st.song.n==4 && sq_st.song.pat[3]==1);
    /* Back one step. Require a new gesture but never add a duplicate. */
    button(B_OCTDN); rotate(EMU_E_SELECT,1); button(B_OCTUP); rhythm_step(38);
    grid_tap(1); rhythm_step(38);
    grid_tap(3); rhythm_step(39);
    assert(squ.slot==3 && sq_st.song.n==4);
    rotate(EMU_E_K2,1); rotate(EMU_E_K1,-1);
    rotate(EMU_E_ALGO,-1); rotate(EMU_E_K2,-1); rhythm_step(39);
    assert(squ.slot==2 && !memcmp(sq_st.song.pat,"\0\1\0\1",4));
    rotate(EMU_E_ALGO,1);
    assert(tcf_control_fill(TC_DIAL_FRAME+3)==0);
    rotate(EMU_E_K2,-1); rhythm_step(39);
    assert(squ.slot==2 && tcf_control_fill(TC_DIAL_FRAME+3)==-85);
    rotate(EMU_E_K2,-7); rhythm_step(40);
    assert(!squ.slot && !memcmp(sq_st.song.pat,"\1\0\1\0",4));
    rotate(EMU_E_ALGO,1); button(B_SCL); rhythm_step(40);
    assert(sq_st.song.n==4 && squ.slot==1);
    rotate(EMU_E_ALGO,-1); button(B_SCL); rhythm_step(41);
    assert(!squ.slot && sq_st.song.n==3 && !memcmp(sq_st.song.pat,initial.pat,3));
    rotate(EMU_E_ALGO,2); rhythm_step(42);
    rotate(EMU_E_K1,-1); rhythm_step(42);
    rotate(EMU_E_K1,5); rhythm_step(43);
    assert(squ.slot==2 && !memcmp(sq_st.song.pat,"\0\1\1",3));
    rotate(EMU_E_ALGO,-2); rhythm_step(44);
    button(B_PLAY); rhythm_step(45);
    assert(cf_sn.sq_song && !cf_sn.sq_slot && !cf_sn.sq_pat);
    web_step(2000); rhythm_step(45); assert(cf_sn.sq_slot==1 && cf_sn.sq_pat==1);
    web_step(4000); rhythm_step(46); assert(cf_sn.sq_slot==2 && cf_sn.sq_pat==1);
    assert(sq_changed_ms==changed && sqh.busy==busy && sqh.pend==pending);
    puts("PASS C4 song: append, partial move, remove, replace, wrong slot, live lock, playback A B B");
}
static void backing_checks(unsigned size)
{
    /* Exercise bytes well beyond the notes the new pattern will play. */
    sq_st.pat[0].ev[93].mask=0x512;
    sq_st.pat[1].ev[95].len=77;
    sq_st.pat[1].dlev[10]=43;
    project=sq_st;
    cfps_rec_t assignments=cfps;
    assert(tcf_mount_c4(course,size)); web_step(100);
    button(B_OCTUP); button(B_OCTUP); settle(); web_step(600); rhythm_step(1);
    saved=tcf_session;
    memcpy(flash_before,web_flash(),sizeof flash_before);
    assert(saved.backing && !cf_sn.running && sq_st.song.n==3 && sqk.song);
    /* Loaded project is in 2/4 with live edits. SAVE must fail closed. */
    button(B_OCTDN); rotate(EMU_E_SELECT,6); button(B_OCTUP);
    assert(tcf.view==TCF_KEEP && tcf_keep_block(&tcf_session));
    button(B_SAVE); assert(tcf.view==TCF_KEEP && !tcf_session.keep_requested);
    button(B_OCTDN); button(B_OCTDN); rhythm_step(1);
    assert(cs.bpm==120 && cs.beats==4 && sq_beats==4 && cfm.beats==4);
    assert(sq_st.pat[0].nev==7 && sq_st.pat[1].bars==2 && sq_st.pat[1].nev==2);
    assert(sq_st.pat[0].dkit[0]==SQ_KIT_ORDER[7] && sq_st.pat[0].swing==20);
    assert(sq_st.pat[0].hit[0][0]==0x141 && sq_st.pat[0].dlev[3]==43);
    assert(sq_st.pat[0].ev[6].note[0]==70 && sq_st.pat[0].ev[6].pos==72);
    assert(cf_snd_pos(0)==3 && cf_snd_pos(1)==2 && cf_snd_pos(2)==1);
    button(B_PLAY); rhythm_step(2);
    assert(sqp.n==4 && sqp.note[0]==50 && sqp.note[3]==60);
    assert(sqp.nb==1 && sqp.bass[0]==38 && sqp.ln==1 && sqp.lnote[0]==76 && sqp.lane_t[0]);
    web_step(2000); rhythm_step(3);
    assert(cf_sn.sq_slot==1 && cf_sn.sq_pat==1 && sqp.nb==1 && sqp.bass[0]==31);
    web_step(2000); assert(sqp.nb==1 && sqp.bass[0]==35);
    button(B_PLAY); rhythm_step(4);
    grid_checks(1);
    pitch_checks();
    arrangement_checks();
    assert(!memcmp(web_flash(),flash_before,sizeof flash_before));
    button(B_OCTUP); settle(); assert(tcf.view==TCF_DONE); seq_restored();
    assert(!memcmp(cfps.r,assignments.r,sizeof cfps.r));
    button(B_OCTDN); settle(); web_step(600); rhythm_step(1);
    button(B_PLAY); rhythm_step(2);
    web_step(2000); rhythm_step(3); button(B_PLAY); rhythm_step(4);
    grid_checks(0);
    button(B_OCTDN); rotate(EMU_E_SELECT,5); button(B_OCTUP); settle();
    assert(tcf.view==TCF_CLOSED && !tcf_session.backing); seq_restored();
    puts("PASS C4 backing: A/B, drum grid, wrong bar/lane, live hit, free play, finish and live exit");
}
static void keep_menu(void)
{
    button(B_OCTDN); assert(tcf.view==TCF_MENU);
    rotate(EMU_E_SELECT,6); assert(tcf.menu==6);
    button(B_OCTUP); assert(tcf.view==TCF_KEEP && tcf.painted);
}
static void kept_tweak(unsigned pat,int glide)
{
    uint32_t e,pos;
    cf_snd_t meta;
    assert(cfps_where(pat,0,&e,&pos));
    cf_snd_meta(e,pos,&meta);
    int st=cfk_find(pat+1,0);
    assert(st>=3 && cfk_read(st,0,&meta));
    assert(cfk_rec.p[P_GLIDE]==glide && cfk_rec.blen>0);
}
static void kept_project(int occupied)
{
    unsigned a=occupied?1:0, b=occupied?4:1;
    kept_tweak(a,127);
    if (!occupied) kept_tweak(b,8);
    else {
        assert(cfk_find(4,0)==3); /* The project's existing D edit stayed in its own slot. */
        kept_tweak(3,47);
    }
    assert(sq_st.pat[a].bars==1 && sq_st.pat[a].nev==7 && sq_st.pat[b].bars==2);
    for (unsigned part=0;part<3;part++) for (unsigned i=0;i<2;i++) {
        uint32_t e,pos;
        const unsigned bridge[3]={24,6,48};
        assert(cfps_where(i?b:a,part,&e,&pos) && cf_snd_index(part,e,pos)+1==(i?bridge[part]:4-part));
        assert(sq_st.pat[a].mute==(1u<<SQ_LAYER) && !sq_st.pat[b].mute);
    }
    if (occupied) {
        assert(cs.bpm==96 && cs.level_chord==73 && sq_st.song.n==2);
        assert(sq_st.song.pat[0]==0 && sq_st.song.pat[1]==2);
        assert(sq_st.pat[0].hit[0][0]==0x240 && !sq_st.pat[2].bars && sq_st.pat[3].bars==4);
    } else {
        assert(cs.bpm==120 && cs.beats==4 && cs.level_chord==(62*127+99)/100);
        assert(sq_st.song.n==3 && !memcmp(sq_st.song.pat,"\0\1\1",3));
        assert(sq_st.pat[b].nev==6 && sq_st.pat[b].hit[0][1]==32);
        assert(sqk.song && !squ.slot && !dmr.last);
    }
}
static void keep_checks(const char *mode,const char *file,const char *image)
{
    int occupied=strstr(mode,"loops")!=NULL;
    if (!strncmp(mode,"reload",6)) {
        FILE *f=fopen(image,"rb"); assert(f);
        assert(fread(web_flash_stage(),1,web_flash_size(),f)==web_flash_size()); fclose(f);
        web_flash_stage_len(web_flash_size()); web_boot(); web_step(2000);
        kept_project(occupied);
        button(B_OCTDN); assert(tcf.view==TCF_CLOSED);
        button(B_PLAY); assert(cf_sn.sq_on && cf_sn.sq_song && !cf_sn.sq_pat);
        if (!occupied) {
            assert(cfk_edited(0) && trk[0].p[P_GLIDE]==127 && fm6_patch[0][FP_FB]==7);
            web_step(2000); assert(cf_sn.sq_slot==1 && cf_sn.sq_pat==1);
            assert(cfk_edited(0) && trk[0].p[P_GLIDE]==8);
            web_step(4000); assert(cf_sn.sq_slot==2 && cf_sn.sq_pat==1);
        }
        puts(occupied?"PASS loops: fresh boot preserves original song and new slots":"PASS keep: fresh boot and edited A B B playback");
        return;
    }
    FILE *f=fopen(file,"rb"); assert(f);
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2100); st_async_drain();
    if (occupied) {
        cs.bpm=96; cs.beats=4; cs.level_chord=73;
        sq_fresh(&sq_st.pat[0],4); sq_st.pat[0].hit[0][0]=0x240;
        sq_fresh(&sq_st.pat[3],4);
        /* Existing saved patch on D, same preset as the lesson. */
        cf_snd_load_index(0,3); cfps_set(3,0,&cf_snd[0]);
        cfk_own[0]=4; trk[0].p[P_GLIDE]=47; cf_edited(0);
        cfk_build(0,&cfk_rec);
        assert(cfk_write(3,&cfk_rec,0)==0);
        sq_snd_force=1; sq_snd_poll();
        sq_st.song.n=2; sq_st.song.pat[0]=0; sq_st.song.pat[1]=2;
        sqk.song=1; sqk.last=0; dmr.last=0; sq_home_poll();
        cf_send_config(); cf_send_metro(); web_step(120);
    }
    assert(tcf_mount_c4(course,size)); web_step(100);
    button(B_OCTUP); button(B_OCTUP); settle(); web_step(600); rhythm_step(1);
    assert(tcf_session.keep_blank==!occupied);
    assert(tcf_session.keep_to[0]==(occupied?1:0) && tcf_session.keep_to[1]==(occupied?4:1));
    memcpy(flash_before,web_flash(),sizeof flash_before);
    if (occupied) {
        rotate(EMU_E_K4,20); assert(tcf_edit_count()==1);
        rotate(EMU_E_PRESETS,1); assert(!tcf_edit_count());
        rotate(EMU_E_PRESETS,-1); web_step(1300);
        assert(!cfk_edited(0) && cf_snd_pos(0)==3);
    }
    rotate(EMU_E_K4,30);
    assert(tcf_edit_count()==1 && trk[0].p[P_GLIDE]==127);
    if (!occupied) {
        /* Select the FM6 algorithm page in the fixture and use its actual encoder. */
        button(B_EDIT); cu.edit_part=0; cu.edit_sec=7; cu.page[SCR_EDIT]=0;
        rotate(EMU_E_K2,7); assert(fm6_patch[0][FP_FB]==7); button(B_HOME);
        button(B_PLAY); rhythm_step(2); web_step(2000); rhythm_step(3);
        rotate(EMU_E_K4,-30); rotate(EMU_E_K4,1);
        assert(tcf_edit_count()==2 && trk[0].p[P_GLIDE]==8);
        button(B_PLAY); rhythm_step(4);
        grid_checks(1); pitch_checks(); arrangement_checks();
    }
    keep_menu();
    assert(!tcf_keep_block(&tcf_session));
    /* A full edit bank or a pending deletion must never be reclaimed. */
    uint8_t stores[sizeof cfk_st]; memcpy(stores,cfk_st,sizeof stores);
    for (unsigned st=3;st<CFK_NST-1;st++) cfk_st[st].edited=1;
    cfk_st[CFK_NST-1].drop=1;
    assert(!strcmp(tcf_keep_block(&tcf_session),"Too few edit slots"));
    button(B_SAVE); assert(tcf.view==TCF_KEEP && !tcf_session.keep_requested);
    memcpy(cfk_st,stores,sizeof stores);
    unsigned slot=tcf_session.keep_to[1];
    tcf_session.keep_to[1]=SQ_NPAT;
    button(B_SAVE); assert(tcf.view==TCF_KEEP && !tcf_session.keep_requested);
    tcf_session.keep_to[1]=slot;
    button(B_OCTUP); assert(tcf.view==TCF_KEEP && !tcf_session.keep_requested);
    button(B_OCTDN); assert(tcf.view==TCF_MENU);
    button(B_OCTUP); assert(tcf.view==TCF_KEEP);
    assert(!memcmp(flash_before,web_flash(),sizeof flash_before));
    web_buttons(1u<<B_SAVE); web_step(100);
    assert(tcf.view==TCF_RESTORE && tcf_session.keep_requested && !sq_dirty);
    web_buttons(0); settle(); assert(tcf.view==TCF_SAVING && !tcf.prepared && sq_dirty);
    button(B_PLAY); assert(!cf_sn.running && tcf.view==TCF_SAVING);
    /* Wait for native quiet-time autosave, including FX tails and the
     * separate pattern-sound and global settings records. No forced flush. */
    unsigned ms=150;
    do {
        web_step(1); ms++;
    } while (ms<30000 && tcf.view==TCF_SAVING);
    if (ms>=30000 || sq_dirty || cfps_saved!=cfps_check() || cfs_saved!=cfs_fnv(&cs,sizeof cs) || st_async_busy())
        fprintf(stderr,"save status dirty=%u refs=%d settings=%d busy=%d age=%u silence=%u metro=%u running=%u fx=%u retries=%u/%u safe=%u lock=%u view=%u\n",
            sq_dirty,cfps_saved==cfps_check(),cfs_saved==cfs_fnv(&cs,sizeof cs),st_async_busy(),
            (unsigned)(cu.now-sq_changed_ms),(unsigned)(cu.now-cfs_sound_ms),cf_sn.metro_on,
            cf_sn.running,(unsigned)cfx_quiet,(unsigned)sq_retry_ms,(unsigned)cfps_retry_ms,cr_safe,cfs_restore_lock,tcf.view);
    assert(tcf.view==TCF_CLOSED && !strcmp(cu.msg,"Music saved"));
    assert(!sq_dirty && cfps_saved==cfps_check() && cfs_saved==cfs_fnv(&cs,sizeof cs) && !st_async_busy());
    assert(!tcf_edit_count());
    printf("PASS %s: autosave with edits at %u ms, practice cache %zu bytes\n",mode,ms,sizeof tcf_patches);
    kept_project(occupied);
    f=fopen(image,"wb"); assert(f);
    assert(fwrite(web_flash(),1,web_flash_size(),f)==web_flash_size()); fclose(f);
}
static void bank_checks(const char *path,int shadow)
{
    FILE *f=fopen(path,"rb"); assert(f);
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2100); st_async_drain();
    /* Native save, in emulated flash only. New FM6 patches move VA entries. */
    if (shadow) {
        cf_snd_load_index(0,23);
        assert(!strcmp(cf_snd[0].name,"WARM PAD") && !cf_snd_save(0,0,"WARM PAD"));
        assert(cf_snd[0].kind==PK_USER);
    } else {
        cf_snd_load_index(0,1); assert(!cf_snd_save(0,1,"CLAVINET"));
        cf_snd_load_index(1,1); assert(!cf_snd_save(1,1,"PUNCH BASS"));
        assert(cf_snd_count(0)==52 && cf_snd_count(1)==14);
    }
    web_step(2600); st_async_drain();
    assert(tcf_mount_c4(course,size)); web_step(100);
    project=sq_st; cfps_rec_t original=cfps;
    memcpy(flash_before,web_flash(),sizeof flash_before);
    button(B_OCTUP); button(B_OCTUP); settle(); web_step(600);
    saved=tcf_session;
    if (shadow) {
        assert(tcf.engine.phase==CF4_ERROR && tcf.missing_sound==129 && !tcf_session.backing);
        assert(!memcmp(&sq_st,&project,sizeof project) && !memcmp(&original,&cfps,sizeof cfps));
    } else {
        rhythm_step(2); button(B_PLAY); rhythm_step(3);
        assert(!strcmp(cf_snd[0].name,"CLAVINET") && cf_snd[0].kind==PK_FACTORY);
        assert(cf_snd_pos(1)==7 && !strcmp(cf_snd[1].name,"PUNCH BASS"));
        web_step(4410); rhythm_step(5);
        assert(cf_snd_pos(0)==24 && !strcmp(cf_snd[0].name,"WARM PAD"));
        assert(cf_snd_pos(1)==6 && !strcmp(cf_snd[1].name,"DEEP SUB"));
        assert(cf_snd_pos(2)==48 && !strcmp(cf_snd[2].name,"DREAM BELLS"));
        web_step(4270); rhythm_step(7);
        assert(cf_snd_pos(0)==9 && cf_snd_pos(1)==7 && cf_snd_pos(2)==3);
    }
    button(B_OCTDN); rotate(EMU_E_SELECT,4); button(B_OCTUP); settle();
    assert(tcf.view==TCF_LIST && !memcmp(&cfps,&original,sizeof cfps)); seq_restored();
    assert(!memcmp(flash_before,web_flash(),sizeof flash_before));
    puts(shadow?"PASS bank: same-name replacement blocked before A":"PASS bank: factory A-B-A after two user saves");
}
static void breakdown_checks(const char *path)
{
    FILE *f=fopen(path,"rb"); assert(f);
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2100); st_async_drain();
    cs.fx=CFX_DEFAULT; cs.fx.on=1u<<CFX_DELAY; cu.fx_pos=4;
    cf_fx_apply(&cs.fx);
    project=sq_st; cfps_rec_t original=cfps;
    assert(tcf_mount_c4(course,size)); web_step(100);
    button(B_OCTUP); button(B_OCTUP); settle(); web_step(600); rhythm_step(2);
    saved=tcf_session;
    memcpy(flash_before,web_flash(),sizeof flash_before);
    assert(sq_st.pat[1].mute==((1u<<SQ_BASS)|(1u<<SQ_DRUMS)) && !sq_st.pat[0].mute);
    button(B_PLAY); rhythm_step(3);
    assert(cf_sn.sq_pat==0 && sqp.nb && sqp.lane_t[0]);
    rotate(EMU_E_K4,30); assert(tcf_edit_count()==1);
    assert(cf_snd_pos(0)==9 && cf_snd_pos(1)==6 && cf_snd_pos(2)==3);
    assert(cfx_set.on==(1u<<CFX_REVERB) && cfx_set.v[CFX_REVERB][2]==8);
    web_step(4310); rhythm_step(5);
    assert(!cfk_edited(0));
    assert(cf_sn.sq_pat==1 && !sqp.nb && sqp.n && sqp.ln);
    assert(cf_snd_pos(0)==23 && cf_snd_pos(1)==5 && cf_snd_pos(2)==47);
    assert(cfx_set.on==3 && cfx_set.order[0]==CFX_FILTER && cfx_set.order[1]==CFX_REVERB);
    assert(cfx_set.v[CFX_FILTER][1]==66 && cfx_set.v[CFX_REVERB][2]==24);
    web_step(4270); rhythm_step(7);
    assert(cfk_edited(0) && trk[0].p[P_GLIDE]==127);
    assert(cf_sn.sq_pat==0 && sqp.nb && cf_snd_pos(0)==9 && cf_snd_pos(1)==6 && cf_snd_pos(2)==3);
    assert(cfx_set.on==(1u<<CFX_REVERB) && cfx_set.v[CFX_REVERB][2]==8);
    web_step(4300); rhythm_step(8);
    button(B_PLAY); rhythm_step(9);
    assert(!memcmp(flash_before,web_flash(),sizeof flash_before));
    button(B_OCTUP); settle(); assert(tcf.view==TCF_DONE); seq_restored();
    assert(!memcmp(&cfx_set,&saved.settings.fx,sizeof cfx_set) && cu.fx_pos==saved.fx_pos);
    button(B_OCTDN); settle(); web_step(600); rhythm_step(2);
    assert(!tcf_edit_count() && !cfk_edited(0));
    button(B_PLAY); web_step(4410); rhythm_step(5);
    rotate(EMU_E_PRESETS,1);
    assert(tcf_session.preview[2][0]==25 && tcf_session.preview[1][0]==10);
    button(B_OCTDN); rotate(EMU_E_SELECT,4); button(B_OCTUP); settle();
    assert(tcf.view==TCF_LIST && !memcmp(&cfps,&original,sizeof cfps));
    assert(!memcmp(&cfx_set,&saved.settings.fx,sizeof cfx_set)); seq_restored();
    puts("PASS breakdown: native A-B-A sounds, mutes, effects, independent edit, live exit and restore");
}
static void offer_help(int offered)
{
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(100);
    assert(tcf.engine.phase==CF4_HELP && !!tcf.show_offer==offered);
}
static void accept_help(void)
{
    button(B_OCTUP); assert(tcf.engine.phase==CF4_SHOW); web_step(930);
}
static void grid_set_checks(const char *path,int assisted)
{
    FILE *f=fopen(path,"rb"); assert(f);
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000); project=sq_st;
    assert(tcf_mount_c4(course,size)); web_step(100);
    button(B_OCTUP); button(B_OCTUP); settle(); web_step(600); rhythm_step(1);
    if (assisted) {
        offer_help(1); assert(!cf_sn.sq_on);
        squ.slot=1; assert(!tcf_show_target(1) && !cf_sn.sq_on); squ.slot=0;
        button(B_OCTUP); web_step(150); rhythm_step(2);
        assert(cf_sn.sq_song && !cf_sn.sq_slot);
        if (cs.bpm==300) {
            web_step(750); rhythm_step(2); assert(cf_sn.sq_slot==1);
            button(B_OCTDN); rotate(EMU_E_SELECT,5); button(B_OCTUP); settle();
            assert(tcf.view==TCF_CLOSED && !cf_sn.sq_on);
            assert(!memcmp(sq_st.pat,project.pat,sizeof project.pat));
            puts("PASS Show me: 300 BPM first slot observed before second bar");
            return;
        }
    } else button(B_PLAY);
    rhythm_step(2); assert(tcf_clock().bar==1);
    web_step(2100); rhythm_step(2); assert(tcf_clock().bar==2 && cf_sn.sq_slot==1);
    button(B_PLAY); web_step(2100); rhythm_step(2); assert(!tcf_clock().bar);
    button(B_PLAY); assert(tcf_clock().bar==1);
    web_step(3500); rhythm_step(2); assert(tcf_clock().bar==2);
    web_step(550); rhythm_step(3); assert(tcf_clock().bar==3 && cf_sn.sq_slot==0);
    /* Return to the cue after its downbeat. No extra three bars. */
    button(B_OCTDN); rotate(EMU_E_SELECT,1); button(B_OCTUP); web_step(150); rhythm_step(3);
    button(B_PLAY); rhythm_step(4);
    button(B_SEQ); rhythm_step(5); button(B_SEQ); rhythm_step(6);
    rotate(EMU_E_SELECT,-10); rhythm_step(7);
    rotate(EMU_E_ALGO,3); rhythm_step(8);
    rotate(EMU_E_SELECT,1); button(B_EDIT); rhythm_step(8);
    assert(cu.scr==SCR_SQ && tcf_select_redirect()==CF4_GRID_A);
    rotate(EMU_E_SELECT,-1); button(B_EDIT); rhythm_step(9);
    grid_tap(1); rhythm_step(10);
    sq_pat_t *pat=sq_cur();
    assert(web_leds()[0]!=2 && web_leds()[11]==2 && web_leds()[21]==2);
    grid_tap(3); grid_tap(11); rhythm_step(10);
    assert(tcf_grid_hint()==2 && !pat->hit[1][0]);
    if (assisted) {
        offer_help(0); button(B_OCTDN); rhythm_step(10); /* Wrong lane. */
        grid_tap(1); grid_tap(21); offer_help(1);
        assert(pat->hit[0][0]==0x1001);
        button(B_OCTDN); rhythm_step(10); assert(pat->hit[0][0]==0x1001);
        offer_help(1); accept_help(); rhythm_step(11);
        assert(pat->hit[0][0]==0x1041 && !pat->hit[1][0] && pat->nev==1);
        button(B_SAVE); rhythm_step(12); rotate(EMU_E_ALGO,-2); rhythm_step(13);
        button(B_EDIT); rhythm_step(14); offer_help(1);
        sq_ev_t first=pat->ev[0];
        pat->nev=SQ_NEV-1; /* Two missing, only one available. */
        assert(!tcf_show_target(1) && pat->nev==SQ_NEV-1); pat->nev=1;
        pat->ev[0].len=48; /* Recheck a stale offer, do not cut a sustain. */
        assert(!tcf_show_target(1) && pat->nev==1 && pat->ev[0].len==48);
        pat->ev[0]=first;
        accept_help(); rhythm_step(15);
        assert(pat->nev==3 && !memcmp(&first,pat->ev,sizeof first));
        assert(pat->ev[1].pos==36 && pat->ev[1].note[0]==50 && pat->ev[1].len==6);
        assert(pat->ev[2].pos==72 && pat->ev[2].note[0]==52 && pat->ev[2].len==6);
        offer_help(1); assert(!cf_sn.sq_on);
        accept_help(); rhythm_step(16);
        assert(cf_sn.sq_on && !cf_sn.sq_song && cf_sn.sq_pat==0);
        button(B_OCTUP); settle(); assert(tcf.view==TCF_DONE && !tcf.prepared);
        assert(!memcmp(sq_st.pat,project.pat,sizeof project.pat));
        assert(!memcmp(&sq_st.song,&project.song,sizeof project.song));
        puts("PASS Show me: selected song and pattern, missing hits and notes, wrong lane, retry, capacity, sustain, restore");
        return;
    }
    grid_tap(1); grid_tap(0); grid_tap(9); rhythm_step(10);
    assert(pat->hit[0][0]==1);
    grid_tap(21); grid_tap(21); rhythm_step(10);
    assert(web_leds()[21]!=2 && web_leds()[11]==2 && pat->hit[0][0]==0x1001);
    web_keys(1u<<11); web_step(90); rhythm_step(10);
    web_keys(0); web_step(120); rhythm_step(11); assert(pat->hit[0][0]==0x1041);
    button(B_SAVE); rhythm_step(12); rotate(EMU_E_ALGO,-2); rhythm_step(13);
    button(B_EDIT); rhythm_step(14); assert(tcf_grid_hint()==35);
    grid_tap(11); assert(pat->nev==1 && pat->ev[0].len==48);
    rotate(EMU_E_SELECT,12); assert(!tcf_grid_hint() && web_leds()[11]==2);
    grid_tap(9); rhythm_step(14); assert(pat->nev==1);
    grid_tap(11); rhythm_step(14); assert(pat->nev==2 && tcf_grid_hint()==35);
    rotate(EMU_E_SELECT,-6); assert(!tcf_grid_hint() && web_leds()[9]==2);
    grid_tap(11); rhythm_step(14); assert(pat->nev==2 && !cf4_pitch_event());
    grid_tap(9); rhythm_step(15); assert(pat->nev==3 && cf4_pitch_event()->note[0]==50);
    button(B_PLAY); rhythm_step(16); assert(cf_sn.sq_on);
    button(B_OCTUP); settle(); assert(tcf.view==TCF_DONE && !tcf.prepared);
    assert(!memcmp(sq_st.pat,project.pat,sizeof project.pat));
    puts("PASS bar cues across loop, stop/restart, late entry, grid lights, wrong and reversed edits, playback and restore");
}
static void route_checks(const char *path)
{
    FILE *f=fopen(path,"rb"); assert(f);
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2100); st_async_drain();
    assert(tcf_mount_c4(course,size)); web_step(100);
    button(B_OCTUP); button(B_OCTUP); settle(); rhythm_step(0);
    button(B_FX); rhythm_step(0); assert(cu.scr==SCR_FX);
    button(B_SEQ); rhythm_step(1); button(B_SEQ); rhythm_step(2);
    assert(cu.scr==SCR_SQ);
    web_buttons(1u<<B_SEQ); web_step(100); rhythm_step(2);
    assert(cu.scr==SCR_HOME); /* Alternative route, still held. */
    web_buttons(0); web_step(350); rhythm_step(4); /* Already home on step 4. */
    assert(cu.scr==SCR_HOME); /* A Do without Until still requires HOME. */
    button(B_FX); rhythm_step(4);
    button(B_HOME); rhythm_step(5);
    web_buttons(1u<<B_PLAY); web_step(100); rhythm_step(5);
    web_buttons(0); web_step(350); rhythm_step(7); assert(cf_sn.running || cf_sn.sq_on || cf_sn.dm_on);
    unsigned before=tcf.engine.revision;
    button(B_OCTDN); assert(tcf.view==TCF_MENU);
    rotate(EMU_E_SELECT,1); assert(tcf.menu==1); /* Previous, already playing. */
    button(B_OCTUP); web_step(350); rhythm_step(7);
    assert(tcf.engine.revision==before+2 && (cf_sn.running || cf_sn.sq_on || cf_sn.dm_on));
    button(B_PLAY); web_step(350); rhythm_step(9);
    assert(!cf_sn.running && !cf_sn.sq_on && !cf_sn.dm_on);
    button(B_OCTUP); settle(); assert(tcf.view==TCF_DONE);
    puts("PASS routes: wrong page, alternate HOME, release, strict button, Previous during playback, already stopped");
}
int main(int argc,char **argv)
{
    if (argc==3 && !strcmp(argv[1],"routes")) { route_checks(argv[2]); return 0; }
    if (argc==3 && (!strcmp(argv[1],"shifted") || !strcmp(argv[1],"shadow"))) {
        bank_checks(argv[2],!strcmp(argv[1],"shadow")); return 0;
    }
    if (argc==3 && (!strcmp(argv[1],"take") || !strcmp(argv[1],"leave-take"))) {
        take_checks(argv[2],!strcmp(argv[1],"leave-take")); return 0;
    }
    if (argc==3 && !strcmp(argv[1],"breakdown")) { breakdown_checks(argv[2]); return 0; }
    if (argc==3 && !strcmp(argv[1],"drum-take")) { drum_take_checks(argv[2]); return 0; }
    if (argc==3 && (!strcmp(argv[1],"sets") || !strcmp(argv[1],"assist"))) {
        grid_set_checks(argv[2],!strcmp(argv[1],"assist")); return 0;
    }
    if (argc==4) { keep_checks(argv[1],argv[2],argv[3]); return 0; }
    assert(argc==5+DM_N+SQ_NKIT);
    for (unsigned i=0;i<DM_N;i++) {
        char label[32];
        if (!strcmp(DM_RHY[i].name,"MathRock"))
            snprintf(label,sizeof label,"%s %u/4",DM_RHY[i].name,DM_RHY[i].beats);
        else snprintf(label,sizeof label,"%s",DM_RHY[i].name);
        assert(!strcasecmp(label,argv[5+i]));
    }
    for (unsigned i=0;i<SQ_NKIT;i++) assert(!strcasecmp(SQ_KITS[SQ_KIT_ORDER[i]].name,argv[5+DM_N+i]));
    FILE *f=fopen(argv[1],"rb"); assert(f);
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000); st_async_drain();
    /* The existing practice guard inhibits saving; the proof explicitly calls
     * only sound housekeeping, never recording/editing/autosave polling. */
    tcf.prepared=1; cu.scr=SCR_HOME; cs.env_link=0; cs.bpm=300; cs.beats=2;
    cf_send_config(); cf_send_metro(); web_step(40);
    for (unsigned pat=0;pat<2;pat++) {
        sq_fresh(&sq_st.pat[pat],2); sq_st.pat[pat].bars=1;
        for (unsigned tr=0;tr<SQ_NTRK;tr++) sq_st.pat[pat].tb[tr]=1;
        sq_st.pat[pat].hit[0][0]=1; /* real drum playback changes per-lane kit controls */
        for (unsigned part=0;part<3;part++) {
            cf_snd_t meta; cf_snd_meta((pat==(part==1))?ENGI_FM6:ENGI_VA,1,&meta);
            cfps_set(pat,part,&meta);
        }
    }
    sq_st.song.n=2; sq_st.song.pat[0]=0; sq_st.song.pat[1]=1;
    sqk.song=1; sqk.last=0; squ.slot=0; sq_dirty=1;
    sq_home_poll(); /* Publish the fixture selection to native resume settings before capture. */
    sq_snd_poll(); web_step(60); sq_snd_poll();
    /* These unsaved patches belong to the actual selected pattern. A snapshot
     * with an inconsistent owner would get overwritten by the next normal poll. */
    for (unsigned p=0;p<3;p++) {
        if (p==1) va_patch[p][0]=va_patch[p][0]?0:1;
        else fm6_patch[p][0]=fm6_patch[p][0]?0:1;
        trk[p].p[P_GLIDE]=17+p; cu.edited[p]=cfk_on[p]=1;
        cfk_gen[p]=cf_snd_gen[p]; assert(cfk_own[p]==1);
    }
    web_step(40);
    project=sq_st; memcpy(flash_before,web_flash(),sizeof flash_before);

    assert(cf4_session_capture(&saved));
    tcf.prepared=0;
    assert(tcf_mount_c4(course,size)); web_step(100); button(B_OCTUP);
    button(B_OCTUP); settle(); assert(tcf.view==TCF_STEP && tcf.engine.step==0 && tcf_session.valid);
    saved=tcf_session; memcpy(flash_before,web_flash(),sizeof flash_before);
    button(B_REC); assert(!sqk.on && cf_sn.sq_rec==255); /* no recording route */
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(80);
    assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    button(B_OCTUP); assert(cf_sn.sq_on && tcf.engine.phase==CF4_SHOW);
    button(B_PLAY); assert(cf_sn.sq_on); /* No second toggle during help. */
    web_step(850); assert(tcf.engine.step==1);
    web_step(1500); assert(tcf.engine.step==2 && cf_sn.sq_on);
    assert(!memcmp(web_flash(),flash_before,sizeof flash_before));
    assert(!memcmp(&sq_st.song,&project.song,sizeof project.song));
    assert(!memcmp(sq_st.pat,project.pat,sizeof project.pat)); /* Autosave may refresh the checksum header after exit. */
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(80);
    assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    button(B_OCTUP); web_step(950); assert(!cf_sn.running && tcf.engine.step==3);
    button(B_OCTUP); settle(); assert(tcf.view==TCF_DONE && !tcf.prepared);
    same_sound();
    /* Restart during playback must restore before starting a new session. */
    button(B_OCTDN); settle(); button(B_PLAY); button(B_OCTDN);
    assert(tcf.view==TCF_MENU); web_enc(EMU_E_SELECT,3); web_step(80); button(B_OCTUP); settle();
    assert(tcf.view==TCF_STEP && tcf.engine.step==0 && !cf_sn.running);
    /* Held keys cannot leak out through exit; timeout retains the snapshot. */
    cfps_rec_t before=cfps;
    button(B_PLAY);
    web_enc(EMU_E_PRESETS,1); web_enc(EMU_E_SELECT,1); web_step(140);
    assert(tcf_session.preview[1][0] && tcf_session.preview[1][1]);
    web_step(900); /* A full two-pattern cycle at 300 BPM. */
    assert(!memcmp(&cfps,&before,sizeof before));
    button(B_OCTDN); web_enc(EMU_E_SELECT,5); web_step(80);
    web_keys(1u<<7); web_step(40); button(B_OCTUP); web_step(5200);
    assert(tcf.view==TCF_FAULT && tcf.prepared && tcf_session.valid && tcf_busy());
    assert(!cf_sn.running && !cf_sn.out.sounding);
    web_keys(0); web_step(60); button(B_OCTUP); settle();
    assert(tcf.view==TCF_CLOSED && !tcf.prepared && !tcf_session.valid && !cf4_session_active);
    same_sound();
    assert(!memcmp(&cfps,&before,sizeof before));
    f=fopen(argv[3],"rb"); assert(f);
    unsigned seq_size=fread(course,1,sizeof course,f); fclose(f);
    seq_checks(seq_size);
    f=fopen(argv[4],"rb"); assert(f);
    size=fread(course,1,sizeof course,f); fclose(f);
    backing_checks(size);
    f=fopen(argv[1],"rb"); assert(f);
    size=fread(course,1,sizeof course,f); fclose(f);
    /* The same lesson must also use HOME's rhythm and empty-project beat paths. */
    for (unsigned mode=0;mode<2;mode++) {
        dmr.last=mode==0;
        if (mode) {
            for (unsigned i=0;i<SQ_NPAT;i++) sq_st.pat[i].bars=0;
            sq_st.song.n=0; sqk.song=0; sqk.last=255;
        }
        sq_home_poll(); project=sq_st;
        assert(tcf_mount_c4(course,size)); web_step(100); button(B_OCTUP); button(B_OCTUP); settle();
        assert(tcf.view==TCF_STEP); saved=tcf_session;
        memcpy(flash_before,web_flash(),sizeof flash_before);
        button(B_PLAY);
        assert(cf_sn.running && (mode?!cf_sn.dm_on:cf_sn.dm_on));
        for (unsigned i=0;i<400 && tcf.engine.step!=2;i++) web_step(10);
        assert(tcf.engine.step==2 && !memcmp(web_flash(),flash_before,sizeof flash_before));
        button(B_PLAY); assert(tcf.engine.step==3 && !cf_sn.running);
        button(B_OCTUP); settle(); assert(tcf.view==TCF_DONE); same_sound();
    }
    f=fopen(argv[2],"rb"); assert(f);
    size=fread(course,1,sizeof course,f); fclose(f);
    rhythm_checks(size);
    puts("PASS C4 PLAY lifecycle: song/rhythm/bare beat, recording blocked, restart, held-key exit, timeout/retry, restored music and no practice flash writes");
}
