/* SPDX-License-Identifier: GPL-3.0-only
 * Temporary, lesson-backed sequencer grids. The manual writer requires a physical root. */
static int tcf_grid_free_play(void)
{
    if (cu.scr!=SCR_SQED) return 0;
    unsigned n;
    if (tcf.engine.phase==CF4_ACTION) {
        const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
        return n==5 && p[1]==CF4C_COUNT && cf4_pitch_page(p[2]) && cf4_on_page(p[2]);
    }
    if (tcf.engine.phase!=CF4_DELAY) return 0;
    const uint8_t *page=cf4_field(&tcf.engine,CF4_PAGE,&n);
    return page && cf4_grid_page(*page) && cf4_on_page(*page) &&
        cf4_has(&tcf.engine,CF4_WAIT_FIELD) && !cf4_has(&tcf.engine,CF4_UNTIL);
}
static const uint8_t *tcf_pitch_target(unsigned *length)
{
    if (tcf.view!=TCF_STEP || tcf.engine.phase!=CF4_ACTION || cu.scr!=SCR_SQED) return 0;
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
    while (n) {
        unsigned size=*p++;
        if ((*p==CF4C_WRITTEN || *p==CF4C_NOTE_SET || (*p==CF4C_DIAL && p[2]==2)) &&
            cf4_pitch_page(p[1]) && cf4_on_page(p[1])) {
            *length=size;
            return p;
        }
        p+=size; n-=size+1;
    }
    return 0;
}
static int tcf_pitch_target_pos(void)
{
    unsigned n;
    const uint8_t *p=tcf_pitch_target(&n);
    if (!p) return -1;
    if (*p!=CF4C_NOTE_SET) return *p==CF4C_WRITTEN?p[2]:p[5];
    unsigned missing=cf4_note_missing(p);
    if (squ.bar==p[2] && (!missing || (missing&(1u<<squ.step)))) return -1;
    for (unsigned i=0;i<16;i++) if (missing&(1u<<i)) return p[2]*16+i;
    return p[2]*16; /* Right notes already present, wrong bar open. */
}
static int tcf_pitch_length_allowed(void)
{
    unsigned n;
    const uint8_t *p=tcf_pitch_target(&n);
    return cf4_pitch_event() && (tcf_grid_free_play() ||
        (p && *p==CF4C_DIAL && p[5]==cf4_pitch_pos()));
}
static void tcf_pitch_write(const sq_ev_t *e)
{
    cf4_chord_observer *o=&tcf.observer;
    unsigned key=o->pending_key;
    if (!tcf_grid_backed() || !tcf_playable() || cu.pop || cu.xkeys || cu.xroots ||
        key>=CF_NKEYS || e->rootkey!=key || !(cu.pkeys&(1u<<key)) ||
        cf_sn.out.serial==o->strike_serial || e->trk==SQ_DRUMS) return;
    if (!tcf_grid_free_play()) {
        unsigned n,m;
        const uint8_t *p=tcf_pitch_target(&n);
        if (!p) return;
        if (*p==CF4C_NOTE_SET) {
            if (squ.step>=16 || e->bar!=p[2] || e->pos!=6*squ.step || e->n!=1 ||
                e->note[0]!=p[3+squ.step] || !(cf4_note_missing(p)&(1u<<squ.step))) return;
        } else {
            const uint8_t *a=cf4_field(&tcf.engine,CF4_DO,&m);
            if (*p!=CF4C_WRITTEN || m!=3 || a[0]!=3 || a[1]!=key || !cf4_pitch_matches(e,p,n)) return;
        }
        if (n==6) {
            /* The stored mask is twelve bits. Verify extensions against the
             * full resolved form before CoralFlower reduces it for storage. */
            cf_form_t form={p[4],CF_ADDS[p[5]],0,0};
            if (cf_sn.out.single || cf_sn.out.mask!=cf_form_mask(&form)) return;
        }
    }
    sq_pat_t *pat=sq_cur();
    /* sq_put can shorten an earlier note before discovering a full pattern. */
    if (pat->nev>=SQ_NEV && !cf4_pitch_event()) { cf_message("Pattern full"); return; }
    fm1_irq_off();
    int index=sq_put(pat,e);
    fm1_irq_on();
    if (index>=0) o->pitch_written=1;
}
