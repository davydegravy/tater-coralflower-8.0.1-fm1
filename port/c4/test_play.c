/* SPDX-License-Identifier: GPL-3.0-only
 * Native lifecycle and PLAY regression; no physical device or target execution. */
#define TATER_C4_EXPERIMENTAL 1
#define TATER_C4_SESSION_EXPERIMENTAL 1
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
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
int main(int argc,char **argv)
{
    assert(argc==2); FILE *f=fopen(argv[1],"rb"); assert(f);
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
    puts("PASS C4 PLAY lifecycle: song/rhythm/bare beat, recording blocked, restart, held-key exit, timeout/retry, restored music and no practice flash writes");
}
