/* SPDX-License-Identifier: GPL-3.0-only
 * TATER bounded practice snapshot, included after native CoralFlower definitions.
 * The player owns the session, inhibits persistence
 * and project editing, drains pending events, and stops playback before restore.
 * This saves sound definitions, not sounding voices or an entire project. */
#ifndef TATER_CF4_SESSION_SNAPSHOT_H
#define TATER_CF4_SESSION_SNAPSHOT_H
typedef struct {
    int16_t p[P_COUNT];
    uint8_t blob[ENG_BLOB_MAX];
    cf_snd_t meta;
    uint32_t seen, changed;
    uint8_t engine, preset, user, blen;
    int8_t trim;
    uint8_t generation, edited, on, gen, owner, full;
} cf4_live_sound;
typedef struct {
    cf_set_t settings;
    dm_rec_t rhythms; /* kit/swing overrides, per-metre positions and HOME PLAY source */
    uint8_t rhythm_view;
    uint8_t pat, track, slot, lane, last, song, ctx, env_prev, mute[SQ_NPAT];
    uint8_t bar, step, otrk, nofr, len, tbar[SQ_NTRK], tstep[SQ_NTRK];
    const uint8_t *backing;
    sq_song_t original_song;
    uint8_t keep_to[2], keep_blank, keep_requested, keep_unsaved;
    cf4_live_sound sound[3];
    int16_t drum_params[P_COUNT];
    int16_t drum_knobs[DV_NLANE][9];
    uint8_t drum_att[DV_NLANE];
    /* Zero inherits the original. Other values are one-based sound numbers. */
    uint8_t preview[SQ_NPAT+1][3], sel_btn, fx_pos, env_tgt, edit_part, edit_sec, edit_page, valid;
} cf4_session_snapshot;
_Static_assert(sizeof(cf4_session_snapshot)<=2048, "TATER practice snapshot must fit its 2 KB budget");

/* sq_from_loop finishes before tcf_init. The remaining pattern bytes
 * borrow the inactive USB restore staging area. tcf_start refuses a live
 * PUT. crb_handle blocks PUT from entry through the last restore frame.
 * Neither storage scratch, audio, undo nor the live save path uses cfb_raw. */
_Static_assert(sizeof sq_loop_buf<sizeof(sq_pat_t),"review boot buffer");
enum { TCF_PATTERN_TAIL_BYTES=2*sizeof(sq_pat_t)-sizeof sq_loop_buf };
_Static_assert(TCF_PATTERN_TAIL_BYTES<=sizeof cfb_raw,"pattern backup exceeds idle restore staging");
static uint8_t *const tcf_pattern_tail=cfb_raw;
static void tcf_pattern_copy(int restore)
{
    uint8_t *patterns=(uint8_t *)&sq_st.pat;
    if (restore) {
        memcpy(patterns,&sq_loop_buf,sizeof sq_loop_buf);
        memcpy(patterns+sizeof sq_loop_buf,tcf_pattern_tail,TCF_PATTERN_TAIL_BYTES);
    } else {
        memcpy(&sq_loop_buf,patterns,sizeof sq_loop_buf);
        memcpy(tcf_pattern_tail,patterns+sizeof sq_loop_buf,TCF_PATTERN_TAIL_BYTES);
    }
}

#ifdef TATER_C4_SESSION_EXPERIMENTAL
/* The lifecycle controller owns this pointer; no flash writes or allocation.
 * It must clear the pointer before releasing the session's capture/save guards. */
static cf4_session_snapshot *cf4_session_active;
_Static_assert(CF_LIST_MAX<=255,"sound numbers must fit preview slots");
static int tcf_lesson_pattern(unsigned pat)
{
    const cf4_session_snapshot *s=cf4_session_active;
    return s && s->valid && s->backing && pat<2 && s->backing[13+pat];
}
#include "practice_edits.h"
static unsigned tcf_preview_owner(unsigned pat,unsigned part)
{
    /* A and B need distinct temporary sounds even on a blank unit where
     * both patterns would normally share HOME. */
    if (tcf_lesson_pattern(pat)) return pat+1;
    return pat<SQ_NPAT && cfps.r[pat][part].own?pat+1u:0u;
}
static int tcf_session_preview(unsigned pat,unsigned part,uint32_t *engine,uint32_t *pos)
{
    if (!cf4_session_active || !cf4_session_active->valid || part>=3) return 0;
    unsigned number=cf4_session_active->preview[tcf_preview_owner(pat,part)][part];
    if (!number) return 0;
    cf_snd_at(part,number-1u,engine,pos);
    return 1;
}
static int tcf_preview_turn(unsigned part,int delta)
{
    if (!cf4_session_active || !cf4_session_active->valid || part>=3 || !delta) return 0;
    int count=(int)cf_snd_count(part);
    if (!count) return 0;
    /* Read the same desired sound as the sequencer, even if a bar transition
     * has not published its new metadata yet. Never call ui_snd_heard here:
     * it changes pattern assignments and can discard a saved tweak. */
    unsigned pat=sq_cur_pat(),owner=tcf_preview_owner(pat,part);
    uint32_t engine,pos;
    sq_snd_want(pat,part,&engine,&pos);
    int index=wrapi((int)cf_snd_index(part,engine,pos)+delta,count);
    if (tcf_lesson_pattern(pat) && index+1!=cf4_session_active->preview[owner][part])
        tcf_patches[pat][part].edited=0; /* Selecting another preset replaces this part's edit. */
    cf4_session_active->preview[owner][part]=(uint8_t)(index+1);
    /* sq_snd_poll handles immediate and next-bar loads, edits and linked envelopes. */
    cf_pop(part==CF_PART_LAYER?POP_SOUND_LAYER:part==CF_PART_BASS?POP_SOUND_BASS:POP_SOUND_CHORD,1200);
    return 1;
}
static const cf4_live_sound *cf4_session_sound(unsigned owner,unsigned part,const cf_snd_t *meta)
{
    if (!cf4_session_active || !cf4_session_active->valid || part>=3) return 0;
    const cf4_live_sound *s=&cf4_session_active->sound[part];
    if (!s->on || s->gen!=s->generation || s->owner!=owner ||
        s->meta.engine!=meta->engine || s->meta.pos!=meta->pos || s->meta.kind!=meta->kind ||
        s->meta.fk!=meta->fk || s->meta.slot!=meta->slot || !cfk_name_eq(s->meta.name,meta->name)) return 0;
    return s;
}
static int tcf_session_has(unsigned owner,unsigned part,unsigned engine,unsigned pos)
{
    if (owner && part<3 && tcf_lesson_pattern(owner-1))
        return tcf_patch_matches(&tcf_patches[owner-1][part],engine,pos);
    if (!cf4_session_active || !cf4_session_active->valid || part>=3 ||
        cf4_session_active->sound[part].owner!=owner) return 0;
    cf_snd_t meta; cf_snd_meta(engine,pos,&meta);
    return cf4_session_sound(owner,part,&meta)!=0;
}
static void tcf_session_stage(unsigned owner,unsigned part,void *opaque)
{
    cf_stage_t *stage=opaque;
    if (owner && part<3 && tcf_lesson_pattern(owner-1)) {
        const tcf_patch *patch=&tcf_patches[owner-1][part];
        if (tcf_patch_matches(patch,stage->meta.engine,stage->meta.pos) && patch->blen==stage->blen) {
            tcf_patch_params(patch,stage->p);
            memcpy(stage->blob,patch->blob,patch->blen); stage->tw=1;
        }
        return;
    }
    const cf4_live_sound *s=cf4_session_sound(owner,part,&stage->meta);
    if (!s || s->blen!=stage->blen) return;
    for (unsigned i=0;i<P_COUNT;i++) if (!param_kept(i)) stage->p[i]=s->p[i];
    memcpy(stage->blob,s->blob,s->blen); stage->tw=1;
}
static int tcf_session_take(unsigned part,unsigned owner)
{
    if (part>=3) return 0;
    unsigned pat=sq_cur_pat();
    if (tcf_lesson_pattern(pat)) {
        /* A lesson preset must not pick up the saved or unsaved edit of
         * the same sound in the project it temporarily covers. */
        cfk_own[part]=owner; cfk_on[part]=0; cfk_gen[part]=cf_snd_gen[part];
        cfk_full[part]=0; cu.edited[part]=0;
        const tcf_patch *patch=&tcf_patches[pat][part];
        track_t *track=&trk[part];
        const eng_deep_t *deep=cfk_deep(track);
        if (tcf_patch_matches(patch,cf_snd[part].engine,cf_snd[part].pos) &&
            patch->blen==(deep?deep->blob_size:0)) {
            fm1_irq_off();
            tcf_patch_params(patch,track->p);
            if (deep) deep->blob_set(track,patch->blob);
            fm1_irq_on();
            cfk_on[part]=cu.edited[part]=1;
        }
        return 1;
    }
    const cf4_live_sound *s=cf4_session_sound(owner,part,&cf_snd[part]);
    if (!s) return 0;
    track_t *t=&trk[part]; const eng_deep_t *deep=cfk_deep(t);
    if (s->blen!=(deep?deep->blob_size:0)) return 0;
    fm1_irq_off();
    for (unsigned i=0;i<P_COUNT;i++) if (!param_kept(i)) t->p[i]=s->p[i];
    if (deep) deep->blob_set(t,s->blob);
    fm1_irq_on();
    cfk_own[part]=owner; cfk_on[part]=1; cfk_gen[part]=cf_snd_gen[part];
    cfk_full[part]=0; cu.edited[part]=1;
    /* No cfk_seen update: a session patch has not become a saved flash record. */
    return 1;
}
#endif

#include "keep.h"
static int cf4_session_idle(void)
{
    return !cfm.running && !sqp.on && !dmp.on && sqp.rec==255 && !sqk.on &&
        !cu.keys && cf_evq_r==cf_evq_w && !st_async_busy();
}
static int cf4_session_capture(cf4_session_snapshot *s)
{
    s->valid=0; s->backing=0;
    unsigned params=0;
    for (unsigned i=0;i<P_COUNT;i++) params+=!param_kept(i);
    if (params>NELEM(tcf_patches[0][0].p)) return 0;
    memset(tcf_patches,0,sizeof tcf_patches);
    fm1_irq_off();
    if (!cf4_session_idle() || cfa_k.latched) { fm1_irq_on(); return 0; }
    for (unsigned part=0;part<3;part++) {
        const track_t *t=&trk[part];
        if (t->eng_req!=t->engine || t->xf_on || cf_stage[part].ready || cf_stage[part].taken) {
            fm1_irq_on(); return 0;
        }
        if (ENGINES[eng_idx(t->eng_req)]->deep && !cfk_deep(t)) {
            fm1_irq_on(); return 0; /* Never silently omit an unsupported patch format. */
        }
    }
    memset(s->preview,0,sizeof s->preview); s->sel_btn=cu.sel_btn; s->fx_pos=cu.fx_pos; s->env_tgt=cu.env_tgt;
    s->edit_part=cu.edit_part; s->edit_sec=cu.edit_sec; s->edit_page=cu.page[SCR_EDIT];
    s->bar=squ.bar; s->step=squ.step; s->otrk=squ.otrk; s->nofr=squ.nofr; s->len=squ.len;
    memcpy(s->tbar,squ.tbar,sizeof s->tbar); memcpy(s->tstep,squ.tstep,sizeof s->tstep);
    s->pat=squ.pat; s->track=squ.trk; s->slot=squ.slot; s->lane=squ.lane;
    s->last=sqk.last; s->song=sqk.song; s->ctx=cu_ctx; s->env_prev=cu_env_prev;
    for (unsigned i=0;i<SQ_NPAT;i++) s->mute[i]=sq_st.pat[i].mute;
    s->settings=cs; s->rhythms=dmr; s->rhythm_view=dm_view;
    for (unsigned part=0;part<3;part++) {
        const track_t *t=&trk[part]; cf4_live_sound *d=&s->sound[part];
        const eng_deep_t *deep=cfk_deep(t);
        memcpy(d->p,t->p,sizeof d->p);
        d->engine=t->eng_req; d->preset=t->preset; d->user=t->user; d->trim=t->trim;
        d->blen=deep?deep->blob_size:0;
        if (deep) deep->blob_get(t,d->blob);
        d->meta=cf_snd[part]; d->generation=cf_snd_gen[part]; d->edited=cu.edited[part];
        d->on=cfk_on[part]; d->gen=cfk_gen[part]; d->owner=cfk_own[part]; d->full=cfk_full[part];
        d->seen=cfk_seen[part]; d->changed=cfk_changed_ms[part];
    }
    memcpy(s->drum_params,trk[CF_PART_DRUM].p,sizeof s->drum_params);
    memcpy(s->drum_knobs,drum_lane_knobs[0],sizeof s->drum_knobs);
    memcpy(s->drum_att,drum_lane_att[0],sizeof s->drum_att);
    s->valid=1; fm1_irq_on();
    tcf_keep_plan(s);
    return 1;
}
static int cf4_session_restore(cf4_session_snapshot *s)
{
    if (!s->valid) return 0;
    if (s->backing) {
        /* The player has drained transport and blocks restart and saves.
         * Keep the 5 KB copy outside the interrupt-disabled sound restore. */
        if (!cf4_session_idle()) return 0;
        if (s->keep_requested) {
            if (tcf_keep_block(s)) return 0;
            tcf_keep_apply(s);
        }
        tcf_pattern_copy(1);
        sq_st.song=s->original_song;
        s->backing=0;
    }
    fm1_irq_off();
    if (!cf4_session_idle()) { fm1_irq_on(); return 0; }
    /* No old voice may render through a restored engine/patch. Oscillator phase
     * and release tails are transient playback, not part of the saved sound. */
    for (unsigned part=0;part<4;part++) {
        track_t *t=&trk[part];
        trk_all_off(t);
        for (unsigned i=0;i<NVOICE;i++) {
            t->v[i].active=t->v[i].gate=0; t->v[i].stage=0;
            t->v[i].env=t->v[i].env_out=0;
        }
        t->xf_on=t->xf=t->xp_n=t->nmono=t->mono_note=0;
        eng_state_clear(part);
    }
    squ.bar=s->bar; squ.step=s->step; squ.otrk=s->otrk; squ.nofr=s->nofr; squ.len=s->len;
    memcpy(squ.tbar,s->tbar,sizeof s->tbar); memcpy(squ.tstep,s->tstep,sizeof s->tstep);
    squ.pat=s->pat; squ.trk=s->track; squ.slot=s->slot; squ.lane=s->lane;
    sqk.last=s->last; sqk.song=s->song; cu_ctx=s->ctx; cu_env_prev=s->env_prev;
    for (unsigned i=0;i<SQ_NPAT;i++) sq_st.pat[i].mute=s->mute[i];
    dmr=s->rhythms; dm_view=s->rhythm_view;
    cu.edit_part=s->edit_part; cu.edit_sec=s->edit_sec; cu.page[SCR_EDIT]=s->edit_page;
    cs=s->settings; cf_click_sound=cs.click; cu.sel_btn=s->sel_btn; cu.fx_pos=s->fx_pos; cu.env_tgt=s->env_tgt;
    for (unsigned part=0;part<3;part++) {
        track_t *t=&trk[part]; const cf4_live_sound *d=&s->sound[part];
        cf_stage[part].ready=cf_stage[part].taken=0;
        t->engine=t->eng_req=d->engine; t->preset=d->preset; t->user=d->user; t->trim=d->trim;
        memcpy(t->p,d->p,sizeof d->p);
        const eng_deep_t *deep=cfk_deep(t);
        if (deep && d->blen==deep->blob_size) deep->blob_set(t,d->blob);
        memcpy(t->p,d->p,sizeof d->p); /* A blob setter may also publish macro parameters. */
        cf_snd[part]=d->meta; cf_snd_gen[part]=d->generation; cu.edited[part]=d->edited;
        cfk_on[part]=d->on; cfk_gen[part]=d->gen; cfk_own[part]=d->owner; cfk_full[part]=d->full;
        cfk_seen[part]=d->seen; cfk_changed_ms[part]=d->changed;
    }
    memcpy(trk[CF_PART_DRUM].p,s->drum_params,sizeof s->drum_params);
    memcpy(drum_lane_knobs[0],s->drum_knobs,sizeof s->drum_knobs);
    memcpy(drum_lane_att[0],s->drum_att,sizeof s->drum_att);
    fm1_irq_on(); cf_send_config(); cf_send_metro();
    s->valid=0; return 1;
}
#endif
