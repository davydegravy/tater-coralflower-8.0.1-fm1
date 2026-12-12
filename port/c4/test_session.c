/* SPDX-License-Identifier: GPL-3.0-only
 * Bounded architecture proof, not enabled lesson PLAY or hardware delivery. */
#define TATER_C4_EXPERIMENTAL 1
#define TATER_C4_SESSION_EXPERIMENTAL 1
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
#include "session_snapshot.h"
static cf4_session_snapshot saved;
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
        assert(cfk_seen[p]==s->seen && cfk_changed_ms[p]==s->changed && cfk_full[p]==s->full);
        if (s->blen) { cfk_deep(&trk[p])->blob_get(&trk[p],blob); assert(!memcmp(blob,s->blob,s->blen)); }
    }
    assert(!memcmp(drum_lane_knobs[0],saved.drum_knobs,sizeof saved.drum_knobs));
    assert(!memcmp(drum_lane_att[0],saved.drum_att,sizeof saved.drum_att));
    assert(!memcmp(&sq_st,&project,sizeof project));
    assert(!memcmp(web_flash(),flash_before,sizeof flash_before));
}
int main(void)
{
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
    assert(saved.keep_unsaved && !saved.keep_blank);
    assert(saved.keep_to[0]==2 && saved.keep_to[1]==3);
    cf4_session_active=&saved;
    sq_home_play(); play_frames(250);
    assert(cf_sn.sq_on && sqp.song);
    assert(!cf4_session_restore(&saved)); /* never restore while audio is running */
    unsigned seen=1u<<cf_sn.sq_pat, returned_with_edit=0;
    for (unsigned i=0;i<140;i++) {
        play_frames(10); seen|=1u<<cf_sn.sq_pat;
        if (seen==3 && cf_sn.sq_pat==0 && trk[0].engine==saved.sound[0].engine &&
            !trk[0].xf_on) {
            uint8_t blob[ENG_BLOB_MAX]; cfk_deep(&trk[0])->blob_get(&trk[0],blob);
            assert(!memcmp(blob,saved.sound[0].blob,saved.sound[0].blen));
            returned_with_edit=1;
        }
    }
    assert(returned_with_edit && seen==3);
    assert(!memcmp(&sq_st,&project,sizeof project) && sq_dirty);
    stopped(); assert(cf4_session_restore(&saved)); cf4_session_active=0; play_frames(60); same_sound();
    assert(!cf4_session_restore(&saved)); /* one restoration only */
    /* Preview switches the desired sound without touching the song or tweak
     * headers. The native bar scheduler must bring it back only for its owner. */
    cfps_rec_t refs=cfps;
    uint8_t stores[sizeof cfk_st]; memcpy(stores,cfk_st,sizeof stores);
    assert(cf4_session_capture(&saved)); cf4_session_active=&saved;
    assert(!tcf_preview_turn(3,1));
    assert(tcf_preview_turn(0,1) && tcf_preview_turn(1,1) && tcf_preview_turn(2,1));
    play_frames(100);
    unsigned preset[3]={cf_snd_pos(0),cf_snd_pos(1),cf_snd_pos(2)};
    for (unsigned p=0;p<3;p++)
        assert(preset[p]+1==saved.preview[1][p] && !saved.preview[2][p]);
    sq_home_play(); play_frames(100);
    int heard_other=0,heard_return=0;
    for (unsigned i=0;i<125;i++) {
        play_frames(10);
        if (cf_sn.sq_pat==1 && cfk_own[0]==2 && !heard_other) {
            assert(cf_snd[0].engine==refs.r[1][0].engine);
            assert(cf_snd[2].engine==refs.r[1][2].engine);
            assert(tcf_preview_turn(0,2) && tcf_preview_turn(2,2)); heard_other=1;
        }
        if (heard_other && !cf_sn.sq_pat && cfk_own[0]==1) {
            for (unsigned p=0;p<3;p++) assert(cf_snd_pos(p)==preset[p]);
            heard_return=1;
        }
    }
    assert(heard_other && heard_return && saved.preview[2][0] && saved.preview[2][2]);
    assert(!memcmp(&refs,&cfps,sizeof refs) && !memcmp(stores,cfk_st,sizeof stores));
    stopped(); assert(cf4_session_restore(&saved)); cf4_session_active=0;
    play_frames(100); same_sound();
    assert(!tcf_preview_turn(0,1));
    assert(!memcmp(&refs,&cfps,sizeof refs) && !memcmp(stores,cfk_st,sizeof stores));
    puts("PASS C4 preview: live pattern transitions, owner isolation, restored edits, unchanged assignments and flash");
    /* Same preset, different owners: the fast path must not skip the saved
     * edit on the return to pattern 0. The other owner's patch stays unedited. */
    for (unsigned part=0;part<3;part++) cfps.r[1][part]=cfps.r[0][part];
    assert(cf4_session_capture(&saved)); cf4_session_active=&saved;
    sq_home_play(); play_frames(250); seen=1; returned_with_edit=0;
    unsigned other_owner_unedited=0;
    for (unsigned i=0;i<140;i++) {
        play_frames(10); seen|=1u<<cf_sn.sq_pat;
        uint8_t blob[ENG_BLOB_MAX]; cfk_deep(&trk[0])->blob_get(&trk[0],blob);
        int equal=!memcmp(blob,saved.sound[0].blob,saved.sound[0].blen);
        if (cf_sn.sq_pat==1 && cfk_own[0]==2) other_owner_unedited|=!equal;
        if (seen==3 && cf_sn.sq_pat==0 && cfk_own[0]==1) {
            assert(equal); returned_with_edit=1;
        }
    }
    assert(returned_with_edit && other_owner_unedited);
    stopped(); assert(cf4_session_restore(&saved)); cf4_session_active=0; play_frames(60); same_sound();
    /* Immediate loading uses the same owner/identity policy, not just staging. */
    assert(cf4_session_capture(&saved)); cf4_session_active=&saved;
    cf_pool_load(0,saved.sound[0].meta.engine,saved.sound[0].meta.pos);
    cfk_take(0,2); web_step(40);
    uint8_t immediate[ENG_BLOB_MAX]; cfk_deep(&trk[0])->blob_get(&trk[0],immediate);
    assert(memcmp(immediate,saved.sound[0].blob,saved.sound[0].blen));
    cfk_take(0,1); web_step(40);
    cfk_deep(&trk[0])->blob_get(&trk[0],immediate);
    assert(!memcmp(immediate,saved.sound[0].blob,saved.sound[0].blen));
    cf_snd_t identity=cf_snd[0]; cf_snd[0].name[0]^=1;
    assert(!tcf_session_take(0,1)); cf_snd[0]=identity;
    assert(!tcf_session_take(3,1));
    stopped(); assert(cf4_session_restore(&saved)); cf4_session_active=0; play_frames(60); same_sound();
    assert(!tcf_session_take(0,1)); /* disabled outside a valid owned session */
    /* The drum machine has another playback route; it must preserve the same
     * unsaved sounds and project, including when its time signature changes. */
    dmr.last=1;
    assert(cf4_session_capture(&saved));
    ui_button(B_PLAY); play_frames(500); assert(cf_sn.dm_on);
    stopped(); assert(cf4_session_restore(&saved)); play_frames(60); same_sound();
    dmr.last=0;
    /* A staged engine handoff must settle before the capture is allowed. */
    cf_stage[0].ready=1; assert(!cf4_session_capture(&saved)); cf_stage[0].ready=0;
    assert(!saved.valid);
    printf("PASS C4 session proof: two-pattern song and rhythm, FM6/VA unsaved patches, drum controls, dirty project and flash preserved; snapshot=%zu bytes\n",sizeof saved);
    puts("PASS C4 session overlay: immediate/staged loads, shared preset/different owners, identity guards, no flash writes");
}
