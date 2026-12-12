/* SPDX-License-Identifier: GPL-3.0-only
 * Guided Song edits only. Native add/remove would change the user's undo
 * history. External notes still go through the protected native key path. */
static const uint8_t *tcf_song_goal(void)
{
    if (tcf.view!=TCF_STEP || tcf.engine.phase!=CF4_ACTION || cu.scr!=SCR_SQ ||
        squ.pat!=SQ_SONGPG || cu.pop || !tcf_session.valid || !tcf_session.backing) return 0;
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
    return n>=2 && p[1]==CF4C_SONG_ORDER && n==p[0]+1u?p:0;
}
static int tcf_song_stop_hint(void)
{
    return tcf_song_goal() && (cf_sn.running || cf_sn.sq_on || cf_sn.dm_on);
}
static int tcf_song_matches(const sq_song_t *g,const uint8_t *goal)
{
    return g->n+1u==goal[0] && !memcmp(g->pat,goal+2,g->n);
}
/* Return the signed travel to the first matching order. Preview only. */
static int tcf_song_move(sq_song_t *g,const uint8_t *goal,int dir)
{
    int slot=squ.slot;
    if (slot>=g->n) return 0;
    int block=g->pat[slot];
    while (!tcf_song_matches(g,goal)) {
        int next=slot+dir;
        if (next<0 || next>=g->n) return 0;
        g->pat[slot]=g->pat[next]; g->pat[next]=block;
        slot=next;
    }
    return slot-squ.slot;
}
/* Try the edit on a copy first. A wrong slot, wrong direction or fast
 * turn cannot strand a learner with an unreachable target. */
static int tcf_song_edit(unsigned kind,unsigned id,int delta)
{
    const uint8_t *goal=tcf_song_goal();
    if (!goal || !tcf_playable() || tcf_song_stop_hint() || sqp.on || cf_evq_r!=cf_evq_w) return 0;
    unsigned n;
    const uint8_t *a=cf4_field(&tcf.engine,CF4_DO,&n);
    if (n!=3 || a[0]!=kind || a[1]!=id || (kind==6 && (delta<0)!=(a[2]==255))) return 0;
    sq_song_t g=sq_st.song;
    int slot=squ.slot,turn=0;
    if (tcf_song_matches(&g,goal)) {
        /* The menu can re-arm a completed step. A fresh matching gesture
         * confirms its result without appending or removing a second time. */
        tcf.observer.song_confirmed=1;
        return 1;
    }
    if (kind==3) {
        if (g.n>=SQ_SONG || (id!=1 && id!=3)) return 0;
        slot=g.n;
        g.pat[g.n++]=id==3;
    } else if (slot>=g.n) return 0;
    else if (kind==1) {
        for (int i=slot;i+1<g.n;i++) g.pat[i]=g.pat[i+1];
        g.n--;
        if (slot && slot==g.n) slot--;
    } else {
        int dir=delta>0?1:-1;
        if (id==2) {
            int pat=g.pat[slot]+dir;
            if (pat<0 || pat>1) return 0;
            g.pat[slot]=pat;
            turn=dir;
        } else {
            int distance=tcf_song_move(&g,goal,dir);
            if (!distance) return 0;
            turn=dir>0?clampi(delta,1,distance):clampi(delta,distance,-1);
        }
    }
    if (!tcf_song_matches(&g,goal)) return 0;
    for (unsigned i=0;i<g.n;i++)
        if (g.pat[i]>1 || !tcf_session.backing[13+g.pat[i]]) return 0;
    if (kind==6) {
        /* Native turns already bypass sq_touch in practice. Limit travel
         * to the first matching order, including across repeated blocks. */
        sq_knob_turn(id-2,turn);
    } else {
        sq_st.song=g;
        squ.slot=slot;
    }
    sqk.song=sq_st.song.n!=0;
    if (!sqk.song) sqk.last=0;
    dm_chosen(0);
    tcf.observer.song_confirmed=1;
    return 1;
}
