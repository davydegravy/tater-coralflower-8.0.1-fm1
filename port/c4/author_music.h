/* SPDX-License-Identifier: GPL-3.0-only
 * Native simulator only. Inspect copies in a fresh process. No MIDI, restore,
 * firmware hooks or writes to an archive. Use this revision's actual types,
 * sound pools, chord resolver and track clocks instead of guessing offsets. */
static int author_error(const char *why)
{
    fprintf(stderr,"CoralFlower backup: %s\n",why);
    return 2;
}

static int author_read(const char *order,unsigned seconds,const char *pcm)
{
    static uint8_t data[69][SQ_CHUNK];
    static uint16_t n[69];
    static uint8_t edits[SQ_NPAT+1][3];
    web_boot(); web_step(2000);
    if (pcm) { button(B_OCTDN); web_step(CF_SPLASH_MS+1000); }
    for (unsigned i=0;i<CRB_N;i++) {
        unsigned k=CRB_IDS[i];
        if (k>=69 || fread(n+k,2,1,stdin)!=1 || n[k]>SQ_CHUNK ||
            fread(data[k],1,n[k],stdin)!=n[k]) return author_error("invalid object length");
    }
    if (getchar()!=EOF) return author_error("extra data");
    if (n[30]!=sizeof cf_rec) return author_error("need current settings (30)");
    memcpy(&cf_rec,data[30],sizeof cf_rec);
    if (cf_rec.magic!=CF_SET_MAGIC || cf_rec.version!=CF_SET_VERSION || cf_rec.size!=sizeof cs ||
        cf_rec.check!=cfs_fnv(&cf_rec.s,sizeof cs)) return author_error("invalid CFS1 settings");
    cs=cf_rec.s;
    cfs_sanitize(&cs);
    if (memcmp(&cs,&cf_rec.s,sizeof cs)) return author_error("unexpected settings need firmware migration");
    for (unsigned i=0;i<SQ_NCHUNK;i++) {
        unsigned k=i==6?68:50+i;
        if (n[k]!=sq_chunk_len(i)) return author_error("need all seven current sequencer chunks (50-55,68)");
        memcpy((uint8_t *)&sq_st+i*SQ_CHUNK,data[k],n[k]);
    }
    if (sq_st.magic!=SQ_MAGIC || sq_st.size!=sizeof sq_st || sq_st.song.n>SQ_SONG ||
        sq_st.check!=cfs_fnv(&sq_st.song,sizeof sq_st-__builtin_offsetof(sq_store_t,song)))
        return author_error("invalid CFQ6 sequencer checksum or layout");
    memset(&cfps,0,sizeof cfps);
    if (n[59]) {
        if (n[59]!=sizeof cfps) return author_error("unsupported pattern sound table");
        memcpy(&cfps,data[59],sizeof cfps);
        if (!cfps_valid(&cfps)) return author_error("invalid CFR1 pattern sounds");
    }
    for (unsigned i=6;i<=7;i++) {
        up_bank_t *b=&up_bank[i-6];
        memset(b,0,sizeof *b);
        if (!n[i]) continue;
        if (n[i]!=sizeof *b) return author_error("unsupported user bank");
        memcpy(b,data[i],sizeof *b);
        if (b->magic!=UP_BANK_MAGIC || b->rsize!=sizeof(up_rec_t) || b->nslot!=UP_PER_BANK)
            return author_error("invalid user bank");
        for (unsigned k=0;k<UP_PER_BANK;k++)
            if (b->r[k].used==UP_USED && !up_valid(&b->r[k])) return author_error("invalid user sound");
    }
    cf_lst.ok=0;
    for (unsigned k=56;k<=67;k++) if (k!=59 && n[k]) {
        cfk_rec_t r;
        if (n[k]!=sizeof r) return author_error("unsupported sound edit");
        memcpy(&r,data[k],sizeof r);
        if (r.part>=3 || r.pat1>SQ_NPAT || !cfk_valid(&r,r.part)) return author_error("bad CFK1 sound edit");
        if (k<59 ? (r.pat1!=0 || r.part!=k-56) : !r.pat1)
            return author_error("invalid edit owner");
        if (r.edited) edits[r.pat1][r.part]=k;
    }
    sq_beats=cs.beats;
    cfp_cfg.bass_on=cs.bass_on; cfp_cfg.bass_oct=cs.bass_oct; cfp_cfg.octaver=cs.octaver;
    printf("\nCF4 {\"tempo\":%u,\"beats\":%u,\"velocity\":%u,\"external\":%u,\"bass_on\":%u,"
           "\"levels\":[%u,%u,%u,%u],\"key\":%u,\"scale\":%u,\"fx\":[",
           cs.bpm,cs.beats,cs.vel,cs.clock_in,cs.bass_on,cs.level_chord,cs.bass_level,
           cs.level_layer,cs.level_drums,cs.chord.tonic,cs.chord.scale);
    for (unsigned i=0,j=0;i<CFX_N;i++) {
        unsigned e=cs.fx.order[i];
        if (e>=CFX_N) return author_error("bad effect");
        if (cs.fx.on&(1u<<e)) {
            uint8_t *v=cs.fx.v[e];
            printf("%s[%u,%u,%u,%u]",j++?",":"",e,v[0],v[1],v[2]);
        }
    }
    printf("],\"song\":\"");
    for (unsigned i=0;i<sq_st.song.n;i++) {
        if (sq_st.song.pat[i]>=SQ_NPAT) return author_error("bad song order");
        putchar('A'+sq_st.song.pat[i]);
    }
    printf("\",\"patterns\":{");
    for (unsigned a=0,total=0;a<SQ_NPAT;a++) {
        sq_pat_t *p=sq_st.pat+a;
        if (!p->bars) continue;
        if (p->bars>SQ_BARS || p->nev>SQ_NEV || p->swing>100 || p->kit>=NELEM(SQ_KITS) ||
            p->mute>15 || p->follow>1) return author_error("invalid pattern header");
        unsigned mute=(sq_st.song.mute&SQ_MUTE_OWN)?p->mute:sq_st.song.mute;
        if (mute>15) return author_error("bad song mute mask");
        printf("%s\"%c\":{\"bars\":%u,\"swing\":%u,\"kit\":%u,\"mute\":%u,\"follow\":%u,"
               "\"arp\":%u,\"sounds\":[",total++?",":"",'A'+a,sq_len(p),p->swing,p->kit,mute,p->follow,p->arp);
        for (unsigned t=0;t<3;t++) {
            const cf_sref_t *r=&cfps.r[a][t];
            unsigned e=0,pos=0,key=255,slot=255;
            int ok=r->own?((r->engine==ENGI_VA || r->engine==ENGI_FM6) &&
                (r->kind!=PK_FACTORY || r->fk<ENGINES[r->engine]->npresets) &&
                cfps_ref_where(r,&e,&pos)):0;
            if (!r->own) {
                unsigned idx=t==2?cs.snd_layer:cs.snd[t];
                ok=idx<cf_snd_count(t);
                if (ok) cf_snd_at(t,idx,&e,&pos);
            }
            if (ok) {
                pool_ent_t ent=pool_entry(e,pos);
                if (ent.kind==PK_USER) slot=ent.slot;
                else if (ent.kind==PK_FACTORY && (e==ENGI_FM6 || e==ENGI_VA) &&
                         (!r->own || (r->kind==PK_FACTORY && r->fk==ent.fk)))
                    key=ent.fk+(e==ENGI_VA?128:0);
            } else if (r->own && r->kind==PK_USER) slot=r->slot;
            printf("%s[%u,%u,%u,%u,%d]",t?",":"",key,slot,edits[r->own?a+1:0][t],r->own,ok);
        }
        printf("],\"windows\":[");
        for (unsigned t=0;t<4;t++) {
            if (p->ts[t]!=sq_ts(p,t) || p->tb[t]!=sq_tbars(p,t)) return author_error("invalid track window");
            printf("%s[%u,%u]",t?",":"",p->ts[t],p->tb[t]);
        }
        printf("],\"drums\":[");
        for (unsigned l=0;l<SQ_NLANE;l++) {
            if (p->dlev[l]>100 || p->dkit[l]>=NELEM(SQ_KITS)) return author_error("invalid lane");
            printf("%s[%u,%u",l?",":"",p->dkit[l],p->dlev[l]);
            for (unsigned b=0;b<SQ_BARS;b++) printf(",%u",p->hit[l][b]);
            printf("]");
        }
        printf("],\"events\":[");
        cf_chord_t cm={0};
        for (unsigned i=0;i<p->nev;i++) {
            sq_ev_t *raw=p->ev+i, resolved, *ev=raw;
            if (raw->trk>=3 || raw->bar>=SQ_BARS || !raw->len || !raw->n || raw->n>6 || raw->nb>2)
                return author_error("invalid note record");
            for (unsigned j=0;j<raw->n;j++) if (raw->note[j]>127) return author_error("bad note");
            for (unsigned j=0;j<raw->nb;j++) if (raw->bass[j]>127) return author_error("bad bass");
            if (p->follow && sq_resolve(&cm,raw,&cs.chord,&resolved)) ev=&resolved;
            printf("%s[%u,%u,%u,%u,[",i?",":"",ev->trk,ev->bar,ev->pos,ev->len);
            for (unsigned j=0;j<ev->n;j++) printf("%s%u",j?",":"",ev->note[j]);
            printf("],[");
            for (unsigned j=0;j<ev->nb;j++) printf("%s%u",j?",":"",ev->bass[j]);
            printf("],%u,%u,%u,%u]",raw->rootkey,raw->btns,raw->algo_oct,ev!=raw);
        }
        printf("]}");
    }
    puts("}}");
    if (!pcm) return 0;
    /* Render original patterns and original audio settings, bypassing C4.
     * The inspector permits only a representable, factory-only selection. */
    size_t length=strlen(order);
    if (!length || length>SQ_SONG || !seconds || seconds>60 || cs.beats!=4)
        return author_error("invalid reference range");
    for (unsigned j=0;j<length;j++) {
        unsigned a=order[j]-'A';
        if (a>=SQ_NPAT || !sq_st.pat[a].bars) return author_error("invalid reference pattern");
        sq_st.song.pat[j]=a;
        if (!(sq_st.song.mute&SQ_MUTE_OWN)) sq_st.pat[a].mute=sq_st.song.mute;
    }
    sq_st.song.n=length; sq_st.song.mute=SQ_MUTE_OWN;
    cu.scr=SCR_HOME; dm_chosen(0); sqk.last=sq_st.song.pat[0]; sqk.song=1;
    squ.slot=0; squ.pat=SQ_SONGPG; sq_snd_force=1;
    cf_send_config(); cf_send_metro(); cf_fx_apply(&cs.fx); web_step(500);
    while (web_avail()) web_render(web_avail()>512?512:web_avail());
    walk_pcm=fopen(pcm,"wbx");
    if (!walk_pcm) return author_error("choose a new reference path");
    sq_home_play(); walk_step(1000*seconds);
    if (fclose(walk_pcm) || !cf_sn.sq_on) return author_error("reference did not play");
    return 0;
}
