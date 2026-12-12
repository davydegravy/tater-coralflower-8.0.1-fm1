/* SPDX-License-Identifier: GPL-3.0-only
 * Native temporary A/B backing. Included by the C4 player after snapshot.h. */
_Static_assert(SQ_NEV==CF4_EVENTS && SQ_NLANE==CF4_LANES && SQ_BARS==CF4_BARS &&
               SQ_UB==24 && sizeof(((sq_ev_t *)0)->note)==6,"review sequencer layout");
static void tcf_backing_row(const uint8_t *p,unsigned n)
{
    sq_pat_t *pat=&sq_st.pat[p[1]];
    if (*p==CF4S_PATTERN || *p==CF4S_FACTORY) {
        pat->mute=p[2];
        return;
    }
    if (*p==CF4S_DRUMS) {
        pat->dlev[p[2]]=p[3];
        for (unsigned b=0;b<pat->bars;b++) pat->hit[p[2]][b]=tc_u16(p+4+2*b);
        return;
    }
    for (unsigned i=4;i<n;i+=3+p[i+2]) {
        sq_ev_t *e=&pat->ev[pat->nev++];
        e->trk=p[2]; e->bar=p[3]; e->pos=p[i]*6; e->len=p[i+1]*6;
        e->n=p[i+2]; memcpy(e->note,p+i+3,e->n);
        e->root=e->note[0]%12; e->rootkey=255;
        for (unsigned j=0;j<e->n;j++) e->mask|=1u<<((e->note[j]+12-e->root)%12);
    }
}
/* Resolve to the same one-based live list index used by preview and Keep.
 * A user patch can occupy the exact factory position, even with the same name. */
static unsigned tcf_factory_number(unsigned part,unsigned key)
{
    uint32_t engine=key&128?ENGI_VA:ENGI_FM6, fk=key&127;
    uint32_t pos=pool_pos_factory(engine,fk);
    pool_ent_t entry=pool_entry(engine,pos);
    if (entry.kind!=PK_FACTORY || entry.fk!=fk) return 0;
    uint32_t i=cf_snd_index(part,engine,pos), e,p;
    if (i>=cf_snd_count(part)) return 0;
    cf_snd_at(part,i,&e,&p);
    return e==engine && p==pos?i+1:0;
}
static int tcf_apply_backing(const uint8_t *ops,unsigned n,const uint8_t *p)
{
    cf4_session_snapshot *s=cf4_session_active;
    if (!s || !s->valid || !ops || tcf.engine.step) return -1;
    /* Apply the validated group together on its first operation. Re-entering
     * the step, or consuming its row records, must never recapture the song. */
    if (s->backing) return s->backing==ops?1:-1;
    if (p!=ops+1 || *p!=CF4S_BACKING || !cf4_backing_group(ops,n) ||
        cf_sn.running || cf_sn.sq_on || cf_sn.dm_on || cf_sn.sq_rec!=255) return -1;
    if (!cf4_session_idle()) return 0;
    /* Check the whole arrangement before borrowing either project slot. */
    uint8_t sounds[2][3];
    for (unsigned t=0;t<3;t++) {
        if (p[5+t]>cf_snd_count(t)) return -1;
        sounds[0][t]=sounds[1][t]=p[5+t];
    }
    for (unsigned at=1+ops[0];at<n;at+=1+ops[at]) {
        const uint8_t *row=ops+at+1;
        if (*row!=CF4S_PATTERN && *row!=CF4S_FACTORY) continue;
        for (unsigned t=0;t<3;t++) {
            unsigned number=row[3+t];
            if (*row==CF4S_FACTORY) {
                number=tcf_factory_number(t,number);
                if (!number) { tcf.missing_sound=row[3+t]; return -1; }
            } else if (number>cf_snd_count(t)) return -1;
            sounds[row[1]][t]=number;
        }
    }

    tcf_pattern_copy(0); s->original_song=sq_st.song; s->backing=ops;
    cs.bpm=tc_u16(p+1); cs.beats=4; cs.clock_in=0; dm_view=0xff;
    cs.level_chord=(p[8]*127+99)/100; cs.bass_level=(p[9]*127+99)/100;
    cs.level_layer=(p[10]*127+99)/100; cs.level_drums=(p[11]*127+99)/100;
    unsigned kit=SQ_KIT_ORDER[p[3]];
    for (unsigned j=0;j<2;j++) {
        if (!p[12+j]) continue;
        sq_pat_t *pat=&sq_st.pat[j];
        memset(pat,0,sizeof *pat);
        pat->bars=p[12+j]; pat->kit=kit; pat->swing=p[4];
        memset(pat->tb,pat->bars,sizeof pat->tb);
        memset(pat->steps,4,sizeof pat->steps);
        memset(pat->dkit,kit,sizeof pat->dkit);
        memset(pat->dlev,100,sizeof pat->dlev);
        memcpy(s->preview[1+j],sounds[j],3);
    }
    for (unsigned at=1+ops[0];at<n;at+=1+ops[at]) tcf_backing_row(ops+at+1,ops[at]);
    sq_st.song=(sq_song_t){.n=ops[0]-CF4_ORDER,.mute=SQ_MUTE_OWN};
    memcpy(sq_st.song.pat,p+CF4_ORDER,sq_st.song.n);
    squ.slot=0; squ.trk=SQ_CHORDS;
    sqk.song=sq_st.song.n!=0; sqk.last=0; squ.pat=sqk.song?SQ_SONGPG:0;
    sq_snd_force=1; /* Recheck even a matching preset with a project tweak. */
    dm_chosen(0);
    cf_send_config(); cf_send_metro();
    return 1;
}
static int tcf_backing_setup(const uint8_t *p)
{
    unsigned n;
    const uint8_t *ops=cf4_field(&tcf.engine,CF4_SETUP_FIELD,&n);
    return tcf_apply_backing(ops,n,p);
}
