/* SPDX-License-Identifier: GPL-3.0-only
 * Guided live recording. The native audio clock, queue and quantizer write
 * only the requested temporary pattern. Never start the HOME recorder. */
static const uint8_t *tcf_take_goal(void)
{
    if (tcf.view!=TCF_STEP || tcf.engine.phase!=CF4_ACTION) return 0;
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
    return (n==5 || n==6) && n==1u+p[0] && p[1]==CF4C_TAKE?p+1:0;
}
static unsigned tcf_take_count(void)
{
    return cf4_event_count(tcf.take_pat,tcf.take_track,tcf.take_lane);
}
static int tcf_take_stop_hint(void)
{
    const uint8_t *goal=tcf_take_goal();
    return goal && !tcf.take && cu.scr==SCR_SQ &&
        (cf_sn.dm_on || (sqp.on && (sqp.song || sqp.pat!=goal[1] || sqp.next!=255)));
}
static int tcf_take_ready(void)
{
    const uint8_t *goal=tcf_take_goal();
    return goal && !tcf.take && tcf.prepared && tcf_session.valid &&
        cu.scr==SCR_SQ && !cu.pop && squ.pat==goal[1] && squ.trk==goal[2] &&
        tcf_lesson_pattern(squ.pat) && sq_beats==4 && cs.beats==4 &&
        !cu.keys && !cu.xkeys && !fm1_in.notes && !cf_sn.out.sounding && !cf_sn.arp_latched &&
        !sqk.on && !dmp.on && !cf_sn.dm_on && !cf_sn.dm_rin &&
        sqp.rec==255 && cf_sn.sq_rec==255 && cf_evq_w==cf_evq_r &&
        !tcf_take_stop_hint();
}
static void tcf_take_start(void)
{
    const uint8_t *goal=tcf_take_goal();
    if (!goal || !tcf_take_ready()) return;
    tcf.take_pat=squ.pat; tcf.take_track=squ.trk;
    tcf.take_goal=goal[3]; tcf.take_wrote=0;
    tcf.take_lane=squ.trk==SQ_DRUMS?goal[4]:255;
    sq_pat_t *pat=sq_cur();
    if (tcf.take_goal>16u*pat->bars ||
        (squ.trk!=SQ_DRUMS && pat->nev+tcf.take_goal>SQ_NEV+tcf_take_count())) {
        tcf.engine.phase=CF4_ERROR; return;
    }
    squ.rtrk=squ.trk; squ.ropen=0; squ.rr=sqp_rw;
    cf_post(CFE_SEQ,8,0,0); /* Native fresh REC timestamp, including count-in pickups. */
    tcf.take=cf_post(CFE_SEQ,4,squ.pat,squ.trk);
    cf_send_config();
    fb_full=1;
}
/* Called by sq_rec_poll before it can touch any event, including a release. */
static int tcf_take_accept(unsigned pat,unsigned trk,unsigned kind,unsigned lane)
{
    return tcf.take && pat==tcf.take_pat && trk==tcf.take_track &&
        tcf_lesson_pattern(pat) && (trk==SQ_DRUMS ?
            kind==3 && lane==tcf.take_lane : kind==1 || kind==2);
}
static void tcf_take_written(void) { tcf.take_wrote=1; }
static void tcf_take_stop(void)
{
    if (tcf.take==1 && cf_post(CFE_SEQ,5,0,0)) tcf.take=2;
}
static void tcf_take_poll(void)
{
    if (!tcf.take) return;
    const uint8_t *goal=tcf_take_goal();
    int same=goal && goal[1]==tcf.take_pat && goal[2]==tcf.take_track &&
        goal[3]==tcf.take_goal && (goal[2]!=SQ_DRUMS || goal[4]==tcf.take_lane) &&
        tcf_lesson_pattern(tcf.take_pat);
    if (tcf.take_cin!=!!cf_sn.sq_cin) {
        tcf.take_cin=!!cf_sn.sq_cin; fb_full=1;
    }
    if (squ.rr!=sqp_rw) {
        sq_rec_poll();
        fb_full=1;
    }
    int enough=tcf.take_wrote && tcf_take_count()>=tcf.take_goal;
    if (!same || (enough && !squ.ropen && !cu.keys && !cu.xkeys))
        tcf_take_stop();
    if (cf_evq_w!=cf_evq_r || sqp.rec!=255 || cf_sn.sq_rec!=255 || squ.rr!=sqp_rw) return;
    tcf.take=0; squ.ropen=0; fb_full=1;
    if (same && enough) tcf.observer.take_done=1;
}
