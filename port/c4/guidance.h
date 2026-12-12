/* SPDX-License-Identifier: GPL-3.0-only
 * Native C4 guidance. CoralFlower rebuilds its LED buffer before each tick. */
static unsigned tcf_show_button(void)
{
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_DO,&n);
    return n==3 && p[0]==1?p[1]:255;
}
static void tcf_grid_lights(void)
{
    if (cu.scr!=SCR_SQED || !tcf_grid_backed()) return;
    if (squ.trk==SQ_DRUMS) {
        const uint8_t *p=tcf_grid_hit();
        if (!p || *p!=CF4C_DRUM_SET || squ.bar!=p[3] || squ.lane!=p[2]) return;
        unsigned missing=cf4_drum_missing(p), step=0;
        for (unsigned key=0;key<CF_NKEYS;key++) if (!cf_key_is_upper(key)) {
            unsigned bit=1u<<step++, id=14+key;
            /* Native hits and the playhead normally use full brightness.
             * Keep them visible but reserve bright lower keys for targets. */
            uint8_t q=cu_led_pos[id];
            if (missing&bit) cf_led(fm1_led,id,1);
            else if (q!=255 && (fm1_led[q>>3]&(1u<<(q&7)))) {
                fm1_led[q>>3]&=~(1u<<(q&7));
                cf_led(fm1_led_dim,id,1);
            }
        }
    } else {
        unsigned n;
        const uint8_t *p=tcf_pitch_target(&n);
        if (!p || *p!=CF4C_NOTE_SET || squ.bar!=p[2] || squ.step>=16 ||
            !(cf4_note_missing(p)&(1u<<squ.step))) return;
        for (unsigned key=0;key<CF_NKEYS;key++)
            if (cf_key_root_note(&cs.chord,key)==p[3+squ.step]) cf_led(fm1_led,14+key,1);
    }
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
    if (e->phase==CF4_ACTION) tcf_grid_lights();
    unsigned n;
    const uint8_t *p=cf4_field(e,CF4_LIGHTS,&n);
    for (unsigned i=0;i<n;i++) cf_led(fm1_led,14+p[i],1);
    p=cf4_field(e,CF4_FOLLOW,&n);
    if (n && ((fm1_ms/350u)&1u)) {
        unsigned bar=tcf_clock().bar;
        cf_led(fm1_led,14+p[bar?(bar-1)%n:0],1);
    }
}
/* Show me can complete an additive set in a stopped lesson grid. Check
 * every destination again on confirmation. Never replace or shorten a
 * note, erase a hit, supply a live take or choose notes for a free goal. */
static int tcf_show_grid(const uint8_t *p,int apply)
{
    if (!tcf_grid_backed() || !cf4_on_page(p[1]) || !cf4_session_idle() ||
        sqk.on || squ.bar>=sq_cur()->bars) return 0;
    sq_pat_t *pat=sq_cur();
    if (*p==CF4C_DRUM_SET) {
        if (!p[6] || squ.lane!=p[2] || squ.bar!=p[3]) return 0;
        unsigned missing=cf4_drum_missing(p);
        if (apply) pat->hit[p[2]][p[3]]|=missing;
        return missing!=0;
    }
    if (*p!=CF4C_NOTE_SET || squ.bar!=p[2] || sq_steps(pat,squ.trk,squ.bar)!=16) return 0;
    unsigned missing=cf4_note_missing(p), count=pat->nev;
    for (unsigned i=0;i<16;i++) if (missing&(1u<<i)) {
        /* sq_at also rejects notes sustaining into an otherwise empty cell. */
        if (++count>SQ_NEV || sq_at(pat,squ.trk,squ.bar,i)>=0) return 0;
    }
    if (apply) for (unsigned i=0;i<16;i++) if (missing&(1u<<i)) {
        /* Same one-step encoding as a single note in a backing row. */
        uint8_t note=p[3+i];
        sq_ev_t ev={.trk=squ.trk,.bar=squ.bar,.pos=6*i,.len=6,.n=1,
                    .note={note},.root=note%12,.rootkey=255,.mask=1};
        sq_put(pat,&ev);
    }
    return missing!=0;
}
/* Only press PLAY when its native source is the requested lesson music.
 * Do not change the selected pattern, jump the cursor or stop another loop. */
static int tcf_show_backing(const uint8_t *p)
{
    if (!tcf_session.backing || !cf4_session_idle() || cf_sn.running || cf_sn.dm_on ||
        cf_sn.sq_on || cu.scr==SCR_DRUM || dm_holding()) return 0;
    int grid=sq_screen(cu.scr);
    if (!grid && dmr.last) return 0;
    int song=grid?(cu.scr==SCR_SQ && squ.pat==SQ_SONGPG):sqk.song;
    if (*p==CF4C_SONG_PLAYING)
        return song && squ.slot<sq_st.song.n && squ.slot+1==p[1];
    return !song && p[1]<2 && tcf_session.backing[1+12+p[1]] &&
        (grid?squ.pat:sqk.last)==p[1] && sq_has(p[1]);
}
/* Classify before applying. A mixed or mismatched request gets no partial
 * changes. */
static int tcf_show_target(int apply)
{
    cf4_engine *e=&tcf.engine;
    unsigned n,m;
    const uint8_t *p=cf4_field(e,CF4_UNTIL,&n), *a=cf4_field(e,CF4_DO,&m);
    if (e->phase!=CF4_HELP || !tcf.prepared || !tcf_session.valid ||
        !n || n!=1u+p[0] || !cf4_page_ready(e) || cu.pop ||
        cf4_current_page()==CF4_PAGES || cf_sn.sq_rec!=255) return 0;
    p++;
    if (!m && (*p==CF4C_DRUM_SET || *p==CF4C_NOTE_SET)) return tcf_show_grid(p,apply);
    if (m!=3) return 0;
    if (*p==CF4C_DIAL) {
        /* Show a page turn, but keep deep patch changes manual. */
        /* Browsing during playback can queue a new pattern. Leave sequencer
         * changes and mix decisions to the player. */
        if (cf4_seq_page(p[1]) || cf4_grid_page(p[1])) return 0;
        if (p[1]==CF4_EDIT_LAYER || (cf4_edit_section(p[1]) && p[2])) return 0;
        /* GLIDE is an edit to a live sound with nonuniform detents. Leave it
         * under the learner's control. */
        /* ENV knob steps depend on the current engine and patch. Selecting
         * Linked also copies the chord envelope to bass. Leave both manual. */
        if (cf4_env_page(p[1]) || (p[1]==CF4_ENV && (!p[4] || !cf4_env_ready(p[4])))) return 0;
        if (!p[1] && (p[2]==5 || p[2]==0 || p[2]==6)) return 0;
        if (a[0]!=6 || a[1]!=p[2] || a[2]) return 0;
        cf4_dial d=cf4_native_dial(p[1],p[2]);
        int target=cf4_dial_goal(p+1,d);
        if (!cf4_dial_valid(d,target)) return 0;
        int delta=cf4_dial_distance(d,d.value,target,0);
        if (p[1]==CF4_PATTERN && p[2]==5 && target>=CF4_STRUM_BASE && d.value>=CF4_STRUM_BASE+40) {
            if (delta%5) return 0;
            delta/=5;
        }
        if ((p[1]==CF4_METRO && p[2]==2) || (p[1]==CF4_FEEL && p[2]==3) ||
            (p[1]==CF4_RHYTHM && p[2]==5)) {
            if (delta%5) return 0;
            delta/=5;
        }
        if ((p[1]==CF4_BASS || p[1]==CF4_RHYTHM) && p[2]==3 && delta) {
            /* LEVEL moves by two raw units. Only offer a single native turn
             * when it lands on the displayed percentage from here. */
            int dir=delta<0?-1:1;
            delta=0;
            do {
                delta+=dir;
                int raw=clampi((p[1]==CF4_BASS?cs.bass_level:cs.level_drums)+2*delta,0,127);
                cf4_dial next=d;
                next.value=raw*100/127;
                if (cf4_dial_goal(p+1,next)==next.value) break;
                if (raw==0 || raw==127 || (raw*100/127-target)*dir>0) return 0;
            } while (1);
        }
        if (apply && delta) {
            if (p[1]>=CF4_FX_FILTER && p[1]<=CF4_FX_PHASER && (p[2]==1 || (p[2]==3 && p[1]<=CF4_FX_REVERB))) {
                /* Chain moves and type changes take one step per native call. */
                int dir=delta<0?-1:1;
                for (;delta;delta-=dir) {
                    if (p[2]==1) ui_algo(dir);
                    else tcf_knob(1,dir);
                }
            }
            else if (p[2]==0) ui_select(delta);
            else if (p[2]==1) ui_algo(delta);
            else tcf_knob(p[2]-2,delta);
        }
        return 1;
    }
    if (a[0]!=1 || !tcf_button_allowed(a[1])) return 0;
    if (*p==CF4C_PAGE) {
        if (a[1]!=cf4_page_button(p[1]) || cf4_grid_page(p[1])) return 0;
        if (p[1]>CF4_EDIT && p[1]<CF4_EDIT_END) return 0;
        if (cf4_seq_page(p[1]) && (p[1]!=CF4_SEQ || cu.scr!=SCR_SEQ || dm_seq_to)) return 0;
        if (p[1]==CF4_RHYTHM && (cu.scr!=SCR_SEQ || dm_seq_to!=1)) return 0;
        if (p[1]==CF4_METRO && (cu.scr==SCR_DRUM || sq_screen(cu.scr))) return 0;
        if (cf4_env_page(p[1]) && p[1]!=CF4_ENV_LINKED+cu.env_tgt) return 0;
        if (p[1]>=CF4_FX && p[1]<=CF4_FX_PHASER && (cu.scr==SCR_FX ||
            (p[1]!=CF4_FX && p[1]!=CF4_FX_FILTER+cfx_sel()))) return 0;
        if ((p[1]==CF4_PATTERN || p[1]==CF4_FEEL) && cu.page[SCR_ARP]!=(p[1]==CF4_FEEL)) return 0;
    } else if (*p==CF4C_SONG_PLAYING || *p==CF4C_PATTERN_PLAYING) {
        if (a[1]!=12 || !tcf_show_backing(p)) return 0;
    } else if (*p==CF4C_RHYTHM_PLAYING) {
        /* Never use PLAY to stop unrelated music or launch a stored song. */
        if (a[1]!=12 || cu.scr!=SCR_DRUM || cf_evq_w!=cf_evq_r || dm_cur()!=p[1] ||
            cf_sn.running || cf_sn.sq_on || cf_sn.dm_on) return 0;
    } else if (*p==CF4C_PLAYING || *p==CF4C_STOPPED) {
        if (a[1]!=12 || cf_evq_w!=cf_evq_r) return 0;
    } else return 0;
    if (apply && !cf4_conditions(e)) tcf_press(a[1]);
    return 1;
}
