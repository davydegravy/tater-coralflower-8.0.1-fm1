/* SPDX-License-Identifier: GPL-3.0-only
 * Optional local handoff to CoralFlower. Plan from the real project before
 * the lesson replaces A/B. Only the confirmed save uses native persistence. */
static int tcf_slot_reserved(const sq_song_t *song,unsigned pat)
{
    for (unsigned i=0;i<song->n;i++) if (song->pat[i]==pat) return 1;
    return 0;
}
static void tcf_keep_plan(cf4_session_snapshot *s)
{
    s->keep_requested=s->keep_unsaved=0;
    s->keep_to[0]=s->keep_to[1]=SQ_NPAT;
    s->keep_blank=!sq_st.song.n && !sqh.has && !sqh.pend;
    /* A new playback owner could displace a patch before normal autosave.
     * Compare the native record to its last successful write, not its age. */
    for (unsigned part=0;part<3;part++) if (cfk_edited(part)) {
        int st=cfk_find(cfk_own[part],part);
        cfk_build(part,&cfk_rec);
        if (st<0 || cfk_st[st].saved!=cfk_rec.check) s->keep_unsaved=1;
    }
    unsigned count=0;
    for (unsigned pat=0;pat<SQ_NPAT;pat++) {
        const sq_pat_t *p=&sq_st.pat[pat];
        int used=!sq_empty(p) || p->nev || sq_drums(p) || tcf_slot_reserved(&sq_st.song,pat) ||
            (sqh.has && (sqh.pat==pat || tcf_slot_reserved(&sqh.sundo,pat))) ||
            (sqh.pend && (sqh.prepat==pat || tcf_slot_reserved(&sqh.spre,pat)));
        for (unsigned part=0;part<3;part++)
            if (cfps.r[pat][part].own || cfk_find(pat+1,part)>=0) used=1;
        if (used) s->keep_blank=0;
        else if (count<2) s->keep_to[count++]=pat;
    }
}
static unsigned tcf_keep_count(const cf4_session_snapshot *s)
{
    return s->backing && s->backing[14]?2:1;
}
/* Never reuse HOME, a pending deletion, or an existing record, even one
 * whose original preset is currently missing. */
static unsigned tcf_free_edits(unsigned *first)
{
    unsigned free=0;
    for (unsigned st=3;st<CFK_NST;st++) if (!cfk_st[st].edited && !cfk_st[st].drop) {
        if (first && !free) *first=st;
        free++;
    }
    return free;
}
static const char *tcf_keep_block(const cf4_session_snapshot *s)
{
    if (!s->valid || !s->backing || cr_safe || cfs_restore_lock) return "Project unavailable";
    if (s->keep_unsaved) return "Unsaved sound edits";
    if (cs.beats!=4 || (!s->keep_blank && s->settings.beats!=4)) return "Needs 4/4";
    unsigned count=tcf_keep_count(s);
    if (s->keep_to[count-1]>=SQ_NPAT) return "No free slots";
    if (!sq_has(0) && (count==1 || !sq_has(1))) return "No notes or hits";
    if (tcf_edit_count()>tcf_free_edits(0)) return "Too few edit slots";
    for (unsigned i=0;i<count;i++) for (unsigned part=0;part<3;part++) {
        const tcf_patch *patch=&tcf_patches[i][part];
        if (!patch->edited) continue;
        uint32_t engine,pos;
        sq_snd_want(i,part,&engine,&pos);
        if (!tcf_patch_matches(patch,engine,pos)) return "Check preset";
    }
    for (unsigned i=0;i<sq_st.song.n;i++)
        if (sq_st.song.pat[i]>=count) return "Check song order";
    return 0;
}
/* A/B are about to come back from the two-part snapshot. Put a copy
 * destined for either of them into that snapshot, leaving both live
 * sources intact until the last pattern and sound have been copied. */
static void tcf_keep_pattern(unsigned dest,const sq_pat_t *source)
{
    if (dest>=2) { sq_st.pat[dest]=*source; return; }
    const uint8_t *data=(const uint8_t *)source;
    if (!dest) {
        memcpy(&sq_loop_buf,data,sizeof sq_loop_buf);
        memcpy(tcf_pattern_tail,data+sizeof sq_loop_buf,sizeof *source-sizeof sq_loop_buf);
    } else memcpy(tcf_pattern_tail+sizeof *source-sizeof sq_loop_buf,data,sizeof *source);
}
static void tcf_keep_apply(cf4_session_snapshot *s)
{
    /* Called once, after transport drains and before ordinary restoration.
     * Native settings_poll and sq_save_poll resume only after leaving TATER. */
    /* Sorted free slots mean dest>=source. Resolve B's patch before A
     * can take over an originally free B slot and change its ownership. */
    for (unsigned i=tcf_keep_count(s);i--;) {
        unsigned dest=s->keep_to[i];
        tcf_keep_pattern(dest,&sq_st.pat[i]);
        s->mute[dest]=sq_st.pat[i].mute;
        for (unsigned part=0;part<3;part++) {
            uint32_t engine,pos;
            cf_snd_t meta;
            sq_snd_want(i,part,&engine,&pos);
            cf_snd_meta(engine,pos,&meta);
            cfps_set(dest,part,&meta);
        }
    }
    if (s->keep_blank) {
        s->original_song=sq_st.song;
        s->slot=0; s->song=sq_st.song.n!=0;
        s->last=sq_has(0)?0:1;
        s->pat=s->song?SQ_SONGPG:s->last;
        s->rhythms.last=0;
        s->settings.beats=4; s->settings.bpm=cs.bpm;
        s->settings.level_chord=cs.level_chord; s->settings.bass_level=cs.bass_level;
        s->settings.level_layer=cs.level_layer; s->settings.level_drums=cs.level_drums;
    }
    sq_dirty=1; sq_changed_ms=cu.now;
    s->keep_requested=0;
}

/* Only TCF_SAVING calls this, after the new patterns and preset assignments
 * are durable. Reuse the native log writer and completion checksum. */
static int tcf_keep_edits_poll(const cf4_session_snapshot *s)
{
    for (unsigned i=0;i<2;i++) for (unsigned part=0;part<3;part++) {
        tcf_patch *patch=&tcf_patches[i][part];
        if (!patch->edited) continue;
        unsigned dest=s->keep_to[i], st;
        uint32_t engine,pos;
        if (dest>=SQ_NPAT || !cfps_where(dest,part,&engine,&pos) ||
            !tcf_patch_matches(patch,engine,pos)) return 0;
        cf_snd_t m;
        cf_snd_meta(engine,pos,&m);
        cfk_rec_t *r=&cfk_rec;
        memset(r,0,sizeof *r);
        r->magic=CFK_MAGIC; r->edited=1; r->pat1=dest+1; r->part=part;
        r->engine=m.engine; r->kind=m.kind; r->fk=m.fk; r->slot=m.slot;
        memcpy(r->name,m.name,sizeof r->name);
        r->np=P_COUNT; tcf_patch_params(patch,r->p);
        r->blen=patch->blen; memcpy(r->blob,patch->blob,r->blen);
        r->check=cfs_fnv(r,__builtin_offsetof(cfk_rec_t,check));
        int existing=cfk_find(dest+1,part);
        if (existing>=0) {
            if (cfk_st[existing].saved!=r->check) return 0;
            patch->edited=0;
            if (dest==sq_cur_pat()) sq_snd_force=1;
            continue;
        }
        if (cfk_retry_ms || cr_safe || cfs_restore_lock || !tcf_free_edits(&st)) return 0;
        if (cfk_background_write(st,r,0u)!=0) cfk_retry_ms=cu.now+1000u;
        return 0;
    }
    return 1;
}
