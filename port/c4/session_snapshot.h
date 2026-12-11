/* SPDX-License-Identifier: GPL-3.0-only
 * TATER bounded practice snapshot, included after native CoralFlower definitions.
 * The player owns the session, inhibits persistence
 * and editing, drains pending events, and stops playback before restore.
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
    cf4_live_sound sound[3];
    int16_t drum_params[P_COUNT];
    int16_t drum_knobs[DV_NLANE][9];
    uint8_t drum_att[DV_NLANE];
    /* Zero inherits the original. Other values are one-based sound numbers. */
    uint8_t preview[SQ_NPAT+1][2], sel_btn, valid;
} cf4_session_snapshot;
_Static_assert(sizeof(cf4_session_snapshot)<=2048, "TATER practice snapshot must fit its 2 KB budget");

#ifdef TATER_C4_SESSION_EXPERIMENTAL
/* The lifecycle controller owns this pointer; no flash writes or allocation.
 * It must clear the pointer before releasing the session's capture/save guards. */
static cf4_session_snapshot *cf4_session_active;
_Static_assert(CF_LIST_MAX<=255,"sound numbers must fit preview slots");
static unsigned tcf_preview_owner(unsigned pat,unsigned part)
{
    return pat<SQ_NPAT && cfps.r[pat][part].own?pat+1u:0u;
}
static int tcf_session_preview(unsigned pat,unsigned part,uint32_t *engine,uint32_t *pos)
{
    if (!cf4_session_active || !cf4_session_active->valid || part>=2) return 0;
    unsigned number=cf4_session_active->preview[tcf_preview_owner(pat,part)][part];
    if (!number) return 0;
    cf_snd_at(part,number-1u,engine,pos);
    return 1;
}
static int tcf_preview_turn(unsigned part,int delta)
{
    if (!cf4_session_active || !cf4_session_active->valid || part>=2 || !delta) return 0;
    int count=(int)cf_snd_count(part);
    if (!count) return 0;
    /* Read the same desired sound as the sequencer, even if a bar transition
     * has not published its new metadata yet. Never call ui_snd_heard here:
     * it changes pattern assignments and can discard a saved tweak. */
    unsigned pat=sq_cur_pat(),owner=tcf_preview_owner(pat,part);
    uint32_t engine,pos;
    sq_snd_want(pat,part,&engine,&pos);
    int index=wrapi((int)cf_snd_index(part,engine,pos)+delta,count);
    cf4_session_active->preview[owner][part]=(uint8_t)(index+1);
    /* sq_snd_poll handles immediate and next-bar loads, edits and linked envelopes. */
    cf_pop(part==CF_PART_BASS?POP_SOUND_BASS:POP_SOUND_CHORD,1200);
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
    if (!cf4_session_active || !cf4_session_active->valid || part>=3 ||
        cf4_session_active->sound[part].owner!=owner) return 0;
    cf_snd_t meta; cf_snd_meta(engine,pos,&meta);
    return cf4_session_sound(owner,part,&meta)!=0;
}
static void tcf_session_stage(unsigned owner,unsigned part,void *opaque)
{
    cf_stage_t *stage=opaque;
    const cf4_live_sound *s=cf4_session_sound(owner,part,&stage->meta);
    if (!s || s->blen!=stage->blen) return;
    for (unsigned i=0;i<P_COUNT;i++) if (!param_kept(i)) stage->p[i]=s->p[i];
    memcpy(stage->blob,s->blob,s->blen); stage->tw=1;
}
static int tcf_session_take(unsigned part,unsigned owner)
{
    if (part>=3) return 0;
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

static int cf4_session_idle(void)
{
    return !cfm.running && !sqp.on && !dmp.on && sqp.rec==255 && !sqk.on &&
        !cu.keys && cf_evq_r==cf_evq_w && !st_async_busy();
}
static int cf4_session_capture(cf4_session_snapshot *s)
{
    s->valid=0;
    fm1_irq_off();
    if (!cf4_session_idle()) { fm1_irq_on(); return 0; }
    for (unsigned part=0;part<3;part++) {
        const track_t *t=&trk[part];
        if (t->eng_req!=t->engine || t->xf_on || cf_stage[part].ready || cf_stage[part].taken) {
            fm1_irq_on(); return 0;
        }
        if (ENGINES[eng_idx(t->eng_req)]->deep && !cfk_deep(t)) {
            fm1_irq_on(); return 0; /* Never silently omit an unsupported patch format. */
        }
    }
    memset(s->preview,0,sizeof s->preview); s->sel_btn=cu.sel_btn;
    s->settings=cs;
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
    s->valid=1; fm1_irq_on(); return 1;
}
static int cf4_session_restore(cf4_session_snapshot *s)
{
    if (!s->valid) return 0;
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
    cs=s->settings; cf_click_sound=cs.click; cu.sel_btn=s->sel_btn;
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
