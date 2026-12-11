/* SPDX-License-Identifier: GPL-3.0-only
 * TATER restoration prototype, included after native CoralFlower definitions.
 * Not yet wired to the player. Caller owns the session, inhibits persistence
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
    uint8_t valid;
} cf4_session_snapshot;
_Static_assert(sizeof(cf4_session_snapshot)<=2048, "TATER practice snapshot must fit its 2 KB budget");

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
    cs=s->settings;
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
