/* SPDX-License-Identifier: GPL-3.0-only
 * TATER C4 integration behind TATER_C4_EXPERIMENTAL. Uses native foreground
 * input and display hooks, no second framebuffer and no parallel interpreter.
 * Standalone and computer-led sessions share the same installed records. */
#define TATER_CF4_FIRMWARE 1
#include "engine.h"
#undef TATER_CF4_FIRMWARE
#include "input.h"
#include "ui_schema.h"
#include "chord_observer.h"
#include "session_snapshot.h"
static cf4_session_snapshot tcf_session __attribute__((section(".pool"),aligned(4)));
enum { TCF_CLOSED, TCF_WELCOME, TCF_LIST, TCF_STEP, TCF_MENU, TCF_DONE, TCF_ENTER, TCF_RESTORE, TCF_FAULT };
static struct {
    const uint8_t *course, *last_scene;
    cf4_engine engine;
    cf4_input input;
    cf4_chord_observer observer;
    cf4_dial_progress dial;
    uint32_t buttons, revision, left_ms, right_ms, completed_low, completed_high;
    uint32_t pack_crc, pack_length, progress_seq, saved_low, saved_high;
    uint32_t length, pos, pending_ms, selection_ms, demo_owned;
    uint16_t progress_at;
    uint8_t mounted, transfer, progress_bank, saved_lesson, storage_error;
    uint8_t header[64], chunk[256];
    uint8_t view, lesson, menu, painted, menu_down, prepared, error;
    uint8_t page, arp, left_down, metro_destination;
    uint8_t clock_owned, leave_to, restore_phase, show_offer;
    uint32_t session_ms, host_ms, host_epoch, host_token;
    uint8_t overlay_top, overlay_end, overlay_width;
} tcf __attribute__((section(".pool"), aligned(4)));
static const uint8_t tcf_button_map[14]={B_OCTDN,B_OCTUP,B_FX,B_SCL,B_ENV,B_LFO,B_EDIT,B_GLO,B_HOME,B_SAVE,B_ARP,B_SEQ,B_PLAY,B_REC};
static cf4_clock tcf_clock(void)
{
    cf4_clock clock={fm1_ms,0,0,0};
    fm1_irq_off(); clock.music_q8=tcf_music.beats_q8; clock.bars_q8=tcf_music.bars_q8; fm1_irq_on();
    return clock;
}
static void tcf_demo_note(void *ctx,unsigned key,int down)
{
    (void)ctx;
    uint32_t bit=1u<<key;
    if (down) {
        /* Only these pages send keys directly to the chord model. */
        if ((cu.scr!=SCR_HOME && cu.scr!=SCR_SEQ && cu.scr!=SCR_BASS) || cf_sn.sq_rec!=255) { tcf.engine.phase=CF4_ERROR; return; }
        tcf.demo_owned|=bit;
        ui_note_key_aged(key,1,0);
    } else if (tcf.demo_owned&bit) {
        /* Release the owned chord-model key, even if the page changed meanwhile. */
        cf_post(CFE_KEY,key,0,0); tcf.demo_owned&=~bit;
    }
}
static void tcf4_mount(void);
static int tcf_setup(void *ctx,const uint8_t *p,unsigned size)
{
    (void)ctx;
    if (!cf4_binding_ok(CF4_SETUP_FIELD,p,size) || !tcf.prepared ||
        cf_sn.sq_on || cf_sn.dm_on || cf_sn.sq_rec!=255) return -1;
    /* Bare internal beat only: never select a stored pattern, song or sound. */
    switch (p[0]) {
    case CF4S_BEAT:
        cs.clock_in=0; cf_send_config(); cf_post(CFE_TRANSPORT,0,0,p[1]);
        tcf.clock_owned=p[1]; break;
    case CF4S_TEMPO:
        cs.bpm=tc_u16(p+1); cf_send_config(); cf_post(CFE_TEMPO,0,0,cs.bpm); break;
    case CF4S_METRE:
        cs.beats=p[1]; cf_post(CFE_SIG,0,0,cs.beats); break;
    }
    return 1;
}
static void tcf4_save_progress(void);
static void tcf4_abort(void);
static int tcf_busy(void) { return tcf.prepared || tcf.transfer; }
static void tcf_view(unsigned view)
{
    tcf.view=view; tcf.painted=0; tcf.menu_down=tcf.left_down=0;
    tcf.overlay_top=tcf.overlay_end=tcf.overlay_width=0;
    cf4_input_reset_queue(&tcf.input); fb_full=1;
    if (view!=TCF_STEP) cf4_stop_note(&tcf.engine);
}
static void tcf_leave(unsigned destination)
{
    tcf.engine.host=0;
    cf4_close(&tcf.engine);
    if (!tcf.prepared) { tcf_view(destination); return; }
    tcf.leave_to=destination; tcf.restore_phase=0; tcf.session_ms=fm1_ms;
    tcf_view(TCF_RESTORE);
}
static void tcf_exit(void)
{
    tcf_leave(TCF_CLOSED); tcf4_save_progress(); cf_palette_build();
}
static void tcf_reset_prompt(void)
{
    tcf.dial=(cf4_dial_progress){0}; tcf.last_scene=0;
    tcf.revision=tcf.engine.revision; tcf_view(TCF_STEP);
}
static void tcf_present(unsigned step)
{
    cf4_present(&tcf.engine,tcf.lesson,step,tcf_clock());
    tcf_reset_prompt();
}
static void tcf_start(void)
{
    if (tcf.prepared) { tcf_leave(TCF_ENTER); return; }
    if (!tcf.course || cr_safe || cfs_restore_lock || cu.keys || cf_sn.running ||
        cf_sn.sq_on || cf_sn.dm_on || cf_sn.sq_rec!=255 || cf_sn.out.sounding ||
        cu.rec_hold || cu.save_hold || squ.edit_down || squ.sel_down || squ.oct_down || sqk.on) {
        tcf.error=1; return;
    }
    tcf4_save_progress(); tcf.page=cu.scr; tcf.arp=cu.arp_on; tcf.metro_destination=dm_seq_to;
    tcf.prepared=1; tcf.error=0; tcf.restore_phase=0; tcf.leave_to=TCF_LIST; tcf.session_ms=fm1_ms; tcf_view(TCF_ENTER);
}
static void tcf_session_tick(void)
{
    if (fm1_ms-tcf.session_ms>5000u) { tcf_view(TCF_FAULT); return; }
    st_async_poll();
    if (tcf.view==TCF_ENTER) {
        if (fm1_in.notes || fm1_in.buttons || !cf4_session_idle()) return;
        sq_snd_poll();
        if (!cf4_session_capture(&tcf_session)) return;
        tcf.input.captured=tcf.input.forwarded=0; /* Every physical control is up. */
        cf4_session_active=&tcf_session;
        cf_chord_defaults(&cs.chord); cs.clock_in=0; cu.arp_on=0; cu.scr=SCR_HOME; cu.pop=0;
        cf_send_config(); tcf_present(0); return;
    }
    if (!tcf.restore_phase) {
        /* Wait for room: never lose stop requests behind a full event queue. */
        if (cf_evq_w!=cf_evq_r) return;
        cf_post(CFE_PANIC,0,0,0); cf_post(CFE_TRANSPORT,0,0,0);
        tcf.restore_phase=1; return;
    }
    if (fm1_in.notes || fm1_in.buttons || !cf4_session_idle()) return;
    if (tcf.restore_phase==1) {
        cu.scr=tcf.page; cu.arp_on=tcf.arp; cu.pop=0; dm_seq_to=tcf.metro_destination;
        if (tcf_session.valid && !cf4_session_restore(&tcf_session)) return;
        cf4_session_active=0; tcf.restore_phase=2; return;
    }
    /* Native editor sees no old chord as a newly authored event after exit. */
    squ.serial=cf_sn.out.serial; squ.writing=0;
    tcf.prepared=0; tcf.clock_owned=0; cu_spell_update();
    tcf.input.captured=tcf.input.forwarded=0; /* Releases during the transition are consumed. */
    unsigned next=tcf.leave_to; tcf_view(next==TCF_ENTER?TCF_LIST:next);
    if (next==TCF_ENTER) tcf_start();
}
static void tcf_init(void) { memset(&tcf,0,sizeof tcf); tcf.lesson=1; tcf.view=TCF_WELCOME; tcf.engine.demo_key=255; tcf4_mount(); }
/* The same validation applies to emulator mounting and committed flash. */
static int tcf_mount_c4(const uint8_t *course,unsigned size)
{
    if (tcf.prepared) return 0;
    if (!tc4_stream_ok(course,size,tcf_ui_step_ok,cf4_chord_supports)) return 0;
    cf4_io io={&tcf.observer,cf4_chord_begin,cf4_chord_condition,cf4_chord_page,tcf_setup,tcf_demo_note};
    if (!cf4_mount(&tcf.engine,course,size,cf4_chord_supports,io)) return 0;
    tcf.course=course; tcf.lesson=1; tcf_view(TCF_WELCOME); return 1;
}
#include "storage.h"
static int tcf_queue(void)
{
    return !tcf.transfer && tcf.view==TCF_STEP && tcf.painted && tcf.engine.phase!=CF4_PAINT;
}
static int tcf_playable(void)
{
    return tcf_queue() && (tcf.engine.phase==CF4_ACTION || tcf.engine.phase==CF4_LISTEN ||
        tcf.engine.phase==CF4_DELAY || (tcf.engine.phase==CF4_CHOOSE && tcf.engine.record[2]==CF4_CORNER));
}
static int tcf_key(unsigned key,int down)
{
    int guided=tcf_queue() && tcf.engine.phase==CF4_CHOOSE &&
        (cf4_has(&tcf.engine,CF4_FOLLOW) || cf4_has(&tcf.engine,CF4_LIGHTS));
    int capture=tcf.transfer || (tcf.view && ((!tcf_playable() && !guided) || cf4_has(&tcf.engine,CF4_SILENT)));
    return cf4_input_feed(&tcf.input,14+key,down?1:-1,capture,tcf_queue(),tcf.engine.revision,fm1_ms);
}
static void tcf_menu_answer(unsigned side)
{
    if (tcf.view==TCF_WELCOME) { if (!side) tcf_exit(); else if (tcf.course) tcf_view(TCF_LIST); }
    else if (tcf.view==TCF_LIST) { if (!side) tcf_view(TCF_WELCOME); else tcf_start(); }
    else if (tcf.view==TCF_DONE) {
        if (!side) tcf_start();
        else { if (tcf.lesson<tcf.course[6]) tcf.lesson++; tcf_view(TCF_LIST); }
    } else if (tcf.view==TCF_MENU) {
        if (!side) { tcf_present(tcf.engine.step); return; } /* resume safely by re-arming current prompt */
        switch (tcf.menu) {
        case 0: tcf_present(tcf.engine.step); break;
        case 1: tcf_present(tcf.engine.step?tcf.engine.step-1:0); break;
        case 2: tcf_present(tcf.engine.step+1); break;
        case 3: tcf_start(); break;
        case 4: tcf_leave(TCF_LIST); break;
        case 5: tcf_exit(); break;
        }
    }
}
#include "guidance.h"
static int tcf_controls(uint32_t pr,uint32_t rel)
{
    rel|=(tcf.buttons&~fm1_in.buttons)|(pr&~fm1_in.buttons); tcf.buttons=fm1_in.buttons;
    uint32_t minus=1u<<panel.btn[B_OCTDN], plus=1u<<panel.btn[B_OCTUP];
    if (!tcf.transfer && !tcf.view &&
        ((fm1_in.buttons&(minus|plus))!=(minus|plus) || !tcf.course)) return 0;
    /* panel_enc consumes accumulated turns. Drain all seven while TATER owns
     * input, including help, demo, upload, menu and restoration frames. */
    static const uint8_t roles[]={EN_SELECT,EN_ALGO,EN_K1,EN_K1+1,EN_K1+2,EN_K1+3,EN_PRESET};
    int turns[7];
    for (unsigned id=0;id<7;id++) turns[id]=panel_enc(roles[id]);
    int playable=tcf_playable();
    if (tcf.transfer) return 1;
    if (!tcf.view) {
        cf4_input_feed(&tcf.input,0,1,1,0,0,fm1_ms);
        cf4_input_feed(&tcf.input,1,1,1,0,0,fm1_ms);
        tcf_view(TCF_WELCOME); return 1;
    }
    if (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE || tcf.view==TCF_FAULT) {
        if (tcf.view==TCF_FAULT && !tcf_session.valid && !tcf.restore_phase && (pr&minus)) {
            tcf.engine.host=0; tcf.prepared=0; tcf_view(TCF_LIST); return 1; /* No practice mutation took place. */
        }
        if (tcf.view==TCF_FAULT && (pr&plus) && !(fm1_in.notes)) {
            tcf.session_ms=fm1_ms;
            if (tcf_session.valid || tcf.restore_phase) { tcf.restore_phase=0; tcf_view(TCF_RESTORE); }
            else tcf_view(TCF_ENTER);
        }
        return 1;
    }
    /* Menu input is armed only after its first paint and all previous downs end. */
    for (unsigned id=0;id<14;id++) {
        uint32_t mask=1u<<panel.btn[tcf_button_map[id]];
        if (pr&mask) {
            int play=(id==12 || id==8 || id==5 || (id==11 && cu.scr!=SCR_SEQ)) &&
                tcf.prepared && tcf_session.valid && cf4_current_page()<CF4_PAGES &&
                tcf_playable() && !(fm1_in.buttons&~mask) &&
                !((tcf.input.captured|tcf.input.forwarded)&(UINT64_C(1)<<id));
            /* A blocked page press cannot begin a held turn or answer a prompt. */
            int queue=tcf_queue() && (id==1 || play);
            cf4_input_feed(&tcf.input,id,1,!play,queue,tcf.engine.revision,fm1_ms);
            if (play) ui_button(tcf_button_map[id]);
            if (id==0 && tcf.painted) { tcf.left_down=1; tcf.left_ms=fm1_ms; }
            if (id==1 && tcf.painted && (tcf.view!=TCF_STEP || tcf.engine.phase==CF4_HELP)) {
                tcf.menu_down=1; tcf.right_ms=fm1_ms;
            }
        }
        if (rel&mask) {
            cf4_input_feed(&tcf.input,id,-1,1,tcf_queue() && id!=0,tcf.engine.revision,fm1_ms);
            if (!id && tcf.left_down) {
                tcf.left_down=0;
                if (tcf.view==TCF_STEP) {
                    if (tcf.engine.phase==CF4_HELP) {
                        if ((int32_t)(tcf.left_ms-tcf.engine.gate_ms)>=0) {
                            cf4_help(&tcf.engine,1,tcf_clock()); tcf.painted=0; fb_full=1;
                        }
                    }
                    else if (fm1_ms-tcf.left_ms>=800 || !cf4_has(&tcf.engine,CF4_LEFT)) {
                        tcf.menu=0; tcf_view(TCF_MENU);
                    } else {
                        cf4_input_feed(&tcf.input,0,1,1,1,tcf.engine.revision,fm1_ms);
                        cf4_input_feed(&tcf.input,0,-1,1,1,tcf.engine.revision,fm1_ms);
                    }
                } else tcf_menu_answer(0);
            }
            if (id==1 && tcf.view==TCF_STEP && tcf.engine.phase==CF4_HELP && tcf.painted && tcf.menu_down) {
                tcf.menu_down=0;
                if ((int32_t)(tcf.right_ms-tcf.engine.gate_ms)>=0) {
                    if (!tcf.show_offer) cf4_help(&tcf.engine,0,tcf_clock());
                    else if (!fm1_in.buttons && !fm1_in.notes && tcf_show_target(1)) {
                        cf4_primary(&tcf.engine);
                        cf4_phase_set(&tcf.engine,CF4_SHOW,tcf_clock());
                    } else if (!fm1_in.buttons && !fm1_in.notes) {
                        /* An offer can expire while the learner is reading.
                         * Refresh the label without turning this release into a skip. */
                        tcf.show_offer=0;
                    }
                }
                fb_full=1;
            }
            if (id==1 && tcf.menu_down) { tcf.menu_down=0; tcf_menu_answer(1); }
        }
    }
    int select=turns[0];
    if (tcf.painted && (tcf.view==TCF_LIST || tcf.view==TCF_MENU) && select) {
        if (tcf.view==TCF_LIST) tcf.lesson=clampi((int)tcf.lesson+select,1,tcf.course[6]);
        else tcf.menu=clampi((int)tcf.menu+select,0,5);
        tcf.selection_ms=fm1_ms; fb_full=1;
    }
    if (playable && tcf_playable() && cf4_current_page()<CF4_PAGES) {
        for (unsigned id=0;id<7;id++) {
            int delta=turns[id];
            if (!delta) continue;
            if (!id && cu.scr==SCR_SEQ) ui_select(delta);
            else if (id==1) ui_algo(delta);
            else if (id>=2 && id<=5) ui_knob_turn(id-2,delta);
            else if (!tcf_preview_turn(id?CF_PART_CHORD:CF_PART_BASS,delta)) continue;
            cu.idle_ms=0;
            cf4_input_feed(&tcf.input,41+id,delta,0,1,tcf.engine.revision,fm1_ms);
        }
    }
    return 1;
}
static void tcf_tick(void)
{
    tcf_host_expire();
    if (tcf.transfer) {
        if (fm1_ms-tcf.pending_ms>15000u) tcf4_abort();
        return;
    }
    if (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE) { tcf_session_tick(); return; }
    if (tcf.prepared && tcf_session.valid && (tcf.view==TCF_STEP || tcf.view==TCF_MENU)) sq_snd_poll();
    if (tcf.view==TCF_LIST && fm1_ms-tcf.selection_ms>=500u) tcf4_save_progress();
    if (tcf.view!=TCF_STEP) return;
    if (tcf.input.overflow) { tcf_present(tcf.engine.step); return; }
    if (tcf.engine.phase!=CF4_DEMO && !tcf.demo_owned) cf4_chord_observe(&tcf.observer);
    cf4_input_event event;
    while (cf4_input_pop(&tcf.input,&event))
        cf4_event(&tcf.engine,event.revision,event.ms,event.id,event.delta,0,tcf_clock());
    unsigned previous_phase=tcf.engine.phase;
    cf4_tick(&tcf.engine,tcf_clock());
    if (tcf.engine.phase==CF4_HELP && previous_phase!=CF4_HELP) {
        tcf.show_offer=tcf_show_target(0);
        tcf.menu_down=tcf.left_down=tcf.painted=0; fb_full=1;
    }
    if (tcf.engine.phase==CF4_FINISHED) {
        unsigned bit=(tcf.lesson-1)&31;
        if (tcf.lesson<=32) tcf.completed_low|=1u<<bit; else tcf.completed_high|=1u<<bit;
        tcf_leave(TCF_DONE); tcf4_save_progress(); return;
    }
    if (tcf.engine.revision!=tcf.revision) {
        tcf.revision=tcf.engine.revision; tcf.dial=(cf4_dial_progress){0};
        cf4_input_reset_queue(&tcf.input); tcf.painted=0; tcf.menu_down=tcf.left_down=0; fb_full=1;
    }
    if (tcf.engine.scene!=tcf.last_scene) { tcf.last_scene=tcf.engine.scene; fb_full=1; }
    tcf_guide_keys();
    if (tcf.engine.phase==CF4_DEMO && tcf.engine.demo_key<27) cf_led(fm1_led,14+tcf.engine.demo_key,1);
    if ((fm1_ms/350u)&1u) {
        unsigned n; const uint8_t *p=cf4_field(&tcf.engine,CF4_DO,&n);
        if (tcf.engine.phase==CF4_ACTION && !cf4_page_ready(&tcf.engine)) {
            p=cf4_field(&tcf.engine,CF4_PAGE,&n);
            if (p && !cu.pop) cf_led(fm1_led,panel.btn[tcf_button_map[cf4_page_button(*p)]],1);
        } else if (tcf.engine.phase==CF4_ACTION && p && tcf.engine.action<n/3) {
            p+=3*tcf.engine.action;
            if (p[0]==1 || p[0]==2) cf_led(fm1_led,panel.btn[tcf_button_map[p[1]]],1);
            else if ((p[0]>=3 && p[0]<=5) || (p[0]==7 && p[1]<27)) cf_led(fm1_led,14+p[1],1);
        }
        if (tcf.engine.phase==CF4_LISTEN) {
            p=cf4_field(&tcf.engine,CF4_ECHO_FIELD,&n);
            if (p && tcf.engine.echo<n) cf_led(fm1_led,14+p[tcf.engine.echo],1);
        }
        if (tcf.engine.phase==CF4_CHOOSE || tcf.engine.phase==CF4_HELP)
            for (unsigned side=0;side<2;side++)
                if (tcf.engine.phase==CF4_HELP || cf4_has(&tcf.engine,CF4_LEFT+side))
                    cf_led(fm1_led,panel.btn[tcf_button_map[side]],1);
    }
}
static void tcf_painted(void)
{
    if (tcf.view==TCF_STEP) {
        tcf.painted=1;
        cf4_painted(&tcf.engine,tcf.engine.revision,tcf_clock(),!fm1_in.notes && !fm1_in.buttons);
    } else if (!fm1_in.notes && !fm1_in.buttons) tcf.painted=1;
}
#include "display.h"
