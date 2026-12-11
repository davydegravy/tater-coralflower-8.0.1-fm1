/* SPDX-License-Identifier: GPL-3.0-only
 * Native C4 guidance. CoralFlower rebuilds its LED buffer before each tick. */
static unsigned tcf_show_button(void)
{
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_DO,&n);
    return n==3 && p[0]==1?p[1]:255;
}
static void tcf_guide_keys(void)
{
    cf4_engine *e=&tcf.engine;
    if (e->phase==CF4_SHOW) {
        unsigned id=tcf_show_button();
        if (id<14) cf_led(fm1_led,panel.btn[tcf_button_map[id]],1);
        return;
    }
    if (e->phase!=CF4_ACTION && e->phase!=CF4_CHOOSE && e->phase!=CF4_DELAY) return;
    if (!cf4_page_ready(e)) return;
    unsigned n;
    const uint8_t *p=cf4_field(e,CF4_LIGHTS,&n);
    for (unsigned i=0;i<n;i++) cf_led(fm1_led,14+p[i],1);
    p=cf4_field(e,CF4_FOLLOW,&n);
    if (n && ((fm1_ms/350u)&1u)) {
        /* beats_done is one-based. Follow the current bar of the transport,
         * even if the learner entered the step partway through a bar. */
        unsigned beats=tcf_music.metre;
        unsigned bar=cf_sn.running && cf_sn.beats_done && beats ?
            (cf_sn.beats_done-1u)/beats:0;
        cf_led(fm1_led,14+p[bar%n],1);
    }
}
/* Classify before applying. A mixed or mismatched request gets no partial
 * changes. Run only the same native handlers available in ordinary practice. */
static int tcf_show_target(int apply)
{
    cf4_engine *e=&tcf.engine;
    unsigned n,m;
    const uint8_t *p=cf4_field(e,CF4_UNTIL,&n), *a=cf4_field(e,CF4_DO,&m);
    if (e->phase!=CF4_HELP || !tcf.prepared || !tcf_session.valid ||
        !n || n!=1u+p[0] || m!=3 || !cf4_page_ready(e) || cu.pop ||
        cf4_current_page()==CF4_PAGES || cf_sn.sq_rec!=255) return 0;
    p++;
    if (*p==CF4C_DIAL) {
        /* GLIDE is an edit to a live sound with nonuniform detents. Leave it
         * under the learner's control. */
        if (!p[1] && (p[2]==5 || p[2]==0 || p[2]==6)) return 0;
        if (a[0]!=6 || a[1]!=p[2] || a[2]) return 0;
        cf4_dial d=cf4_native_dial(p[1],p[2]);
        int target=(int16_t)tc_u16(p+4);
        if (!cf4_dial_valid(d,target)) return 0;
        int delta=cf4_dial_distance(d,d.value,target,0);
        if (p[1]==1 && p[2]==2) {
            if (delta%5) return 0;
            delta/=5;
        }
        if (p[1]==CF4_BASS && p[2]==3 && delta) {
            /* LEVEL moves by two raw units. Only offer a single native turn
             * when it lands on the displayed percentage from here. */
            int dir=delta<0?-1:1;
            delta=0;
            do {
                delta+=dir;
                int raw=clampi(cs.bass_level+2*delta,0,127);
                if (raw*100/127==target) break;
                if (raw==0 || raw==127 || (raw*100/127-target)*dir>0) return 0;
            } while (1);
        }
        if (apply && delta) {
            if (p[2]==0) ui_select(delta); /* METRONOME destination only */
            else if (p[2]==1) ui_algo(delta);
            else ui_knob_turn(p[2]-2,delta);
        }
        return 1;
    }
    if (a[0]!=1) return 0;
    if (*p==CF4C_PAGE) {
        if (a[1]!=cf4_page_button(p[1])) return 0;
    } else if (*p==CF4C_PLAYING || *p==CF4C_STOPPED) {
        if (a[1]!=12 || cf_evq_w!=cf_evq_r) return 0;
    } else return 0;
    if (apply && !cf4_conditions(e)) ui_button(tcf_button_map[a[1]]);
    return 1;
}
