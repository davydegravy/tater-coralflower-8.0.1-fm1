/* SPDX-License-Identifier: GPL-3.0-only
 * TATER C4 integration behind TATER_C4_EXPERIMENTAL. Uses native foreground
 * input and display hooks, no second framebuffer and no parallel interpreter.
 * Transfer/persistence and the full musical vocabulary are not enabled yet. */
#include "engine.h"
#include "input.h"
#include "chord_observer.h"
enum { TCF_CLOSED, TCF_WELCOME, TCF_LIST, TCF_STEP, TCF_MENU, TCF_DONE };
static struct {
    const uint8_t *course, *last_scene;
    cf4_engine engine;
    cf4_input input;
    cf4_chord_observer observer;
    cf4_dial_progress dial;
    cf_chord_cfg_t saved;
    uint32_t buttons, revision, left_ms, right_ms, completed_low, completed_high;
    int16_t glide;
    uint8_t view, lesson, menu, painted, menu_down, prepared, error;
    uint8_t page, arp, edited, kept, kept_gen, left_down;
    uint8_t overlay_top, overlay_end, overlay_width;
} tcf __attribute__((section(".pool"), aligned(4)));
static const uint8_t tcf_button_map[14]={B_OCTDN,B_OCTUP,B_FX,B_SCL,B_ENV,B_LFO,B_EDIT,B_GLO,B_HOME,B_SAVE,B_ARP,B_SEQ,B_PLAY,B_REC};
static cf4_clock tcf_clock(void) { return (cf4_clock){fm1_ms,0,0}; }
static int tcf_busy(void) { return tcf.prepared; }
static void tcf_view(unsigned view)
{
    tcf.view=view; tcf.painted=0; tcf.menu_down=tcf.left_down=0;
    tcf.overlay_top=tcf.overlay_end=tcf.overlay_width=0;
    cf4_input_reset_queue(&tcf.input); fb_full=1;
    if (view!=TCF_STEP) cf4_stop_note(&tcf.engine);
}
static void tcf_restore(void)
{
    if (!tcf.prepared) return;
    cf_post(CFE_PANIC,0,0,0); cs.chord=tcf.saved; cu.arp_on=tcf.arp; cu.scr=tcf.page;
    fm1_irq_off(); trk[CF_PART_CHORD].p[P_GLIDE]=tcf.glide; fm1_irq_on();
    cu.edited[CF_PART_CHORD]=tcf.edited;
    cfk_on[CF_PART_CHORD]=tcf.kept; cfk_gen[CF_PART_CHORD]=tcf.kept_gen;
    cu_spell_update(); cf_send_config(); tcf.prepared=0;
}
static void tcf_exit(void)
{
    cf4_close(&tcf.engine); tcf_restore(); tcf_view(TCF_CLOSED);
    cf_palette_build();
}
static void tcf_present(unsigned step)
{
    cf4_present(&tcf.engine,tcf.lesson,step,tcf_clock());
    tcf.dial=(cf4_dial_progress){0}; tcf.last_scene=0;
    tcf.revision=tcf.engine.revision; tcf_view(TCF_STEP);
}
static void tcf_start(void)
{
    if (!tcf.course || cr_safe || cfs_restore_lock || cu.keys || cf_sn.running || cf_sn.sq_on ||
        cf_sn.dm_on || cf_sn.sq_rec!=255 || cf_sn.out.sounding) { tcf.error=1; return; }
    if (!tcf.prepared) {
        st_async_drain(); tcf.saved=cs.chord; tcf.page=cu.scr; tcf.arp=cu.arp_on;
        tcf.glide=trk[CF_PART_CHORD].p[P_GLIDE]; tcf.edited=cu.edited[CF_PART_CHORD];
        tcf.kept=cfk_on[CF_PART_CHORD]; tcf.kept_gen=cfk_gen[CF_PART_CHORD]; tcf.prepared=1;
    }
    tcf.error=0; cf_chord_defaults(&cs.chord); cu.arp_on=0; cu.scr=SCR_HOME; cu.pop=0;
    cf_post(CFE_PANIC,0,0,0); cf_send_config(); tcf_present(0);
}
static void tcf_init(void) { memset(&tcf,0,sizeof tcf); tcf.lesson=1; tcf.view=TCF_WELCOME; tcf.engine.demo_key=255; }
#ifdef CF_EMU
/* Emulator-only mounting. No claim of USB delivery or persistent navigation. */
static int tcf_ui_step_ok(const uint8_t *r,unsigned size,unsigned count,tc4_supports_fn supports)
{
    if (!cf4_step_ok(r,size,count,supports)) return 0;
    unsigned n;
    /* The shared engine knows more than this adapter currently connects. */
    if (tc4_field(r,CF4_PLAY_FIELD,0,&n) || tc4_field(r,CF4_ROBOT,0,&n) ||
        tc4_field(r,CF4_SETUP_FIELD,0,&n) || tc4_field(r,CF4_DIAL,0,&n) ||
        tc4_field(r,CF4_FOLLOW,0,&n) || tc4_field(r,CF4_LIGHTS,0,&n)) return 0;
    const uint8_t *wait=tc4_field(r,CF4_WAIT_FIELD,0,&n);
    if (wait && wait[0]!=0 && wait[0]!=3) return 0;
    const uint8_t *moves=tc4_field(r,CF4_DO,0,&n);
    for (unsigned i=0;moves && i<n;i+=3) {
        if ((moves[i]==1 || moves[i]==2 || moves[i]==11) && moves[i+1]!=1) return 0;
        if (moves[i]==6 && (moves[i+1]<2 || moves[i+1]>5)) return 0;
    }
    return 1;
}
static int tcf_mount_c4(const uint8_t *course,unsigned size)
{
    if (tcf.prepared) return 0;
    if (!tc4_stream_ok(course,size,tcf_ui_step_ok,cf4_chord_supports)) return 0;
    cf4_io io={&tcf.observer,cf4_chord_begin,cf4_chord_condition,cf4_chord_page,0,0};
    if (!cf4_mount(&tcf.engine,course,size,cf4_chord_supports,io)) return 0;
    tcf.course=course; tcf.lesson=1; tcf_view(TCF_WELCOME); return 1;
}
#endif
static int tcf_queue(void)
{
    return tcf.view==TCF_STEP && tcf.painted && tcf.engine.phase!=CF4_PAINT;
}
static int tcf_playable(void)
{
    return tcf_queue() && (tcf.engine.phase==CF4_ACTION || tcf.engine.phase==CF4_LISTEN ||
        tcf.engine.phase==CF4_DELAY || tcf.engine.record[2]==CF4_CORNER);
}
static int tcf_key(unsigned key,int down)
{
    int capture=tcf.view && (!tcf_playable() || cf4_has(&tcf.engine,CF4_SILENT));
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
        case 4: tcf_restore(); cf4_close(&tcf.engine); tcf_view(TCF_LIST); break;
        case 5: tcf_exit(); break;
        }
    }
}
static int tcf_controls(uint32_t pr,uint32_t rel)
{
    rel|=(tcf.buttons&~fm1_in.buttons)|(pr&~fm1_in.buttons); tcf.buttons=fm1_in.buttons;
    uint32_t minus=1u<<panel.btn[B_OCTDN], plus=1u<<panel.btn[B_OCTUP];
    if (!tcf.view) {
        if ((fm1_in.buttons&(minus|plus))!=(minus|plus) || !tcf.course) return 0;
        cf4_input_feed(&tcf.input,0,1,1,0,0,fm1_ms);
        cf4_input_feed(&tcf.input,1,1,1,0,0,fm1_ms);
        tcf_view(TCF_WELCOME); return 1;
    }
    /* Menu input is armed only after its first paint and all previous downs end. */
    for (unsigned id=0;id<14;id++) {
        uint32_t mask=1u<<panel.btn[tcf_button_map[id]];
        if (pr&mask) {
            cf4_input_feed(&tcf.input,id,1,1,tcf_queue() && id!=0,tcf.engine.revision,fm1_ms);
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
                if ((int32_t)(tcf.right_ms-tcf.engine.gate_ms)>=0) cf4_help(&tcf.engine,0,tcf_clock());
                fb_full=1;
            }
            if (id==1 && tcf.menu_down) { tcf.menu_down=0; tcf_menu_answer(1); }
        }
    }
    int select=panel_enc(EN_SELECT);
    if (tcf.painted && (tcf.view==TCF_LIST || tcf.view==TCF_MENU) && select) {
        if (tcf.view==TCF_LIST) tcf.lesson=clampi((int)tcf.lesson+select,1,tcf.course[6]);
        else tcf.menu=clampi((int)tcf.menu+select,0,5);
        fb_full=1;
    }
    if (tcf_playable() && cu.scr==SCR_HOME) for (unsigned k=0;k<4;k++) {
        int delta=panel_enc(EN_K1+k);
        if (delta) { ui_knob_turn(k,delta); cu.idle_ms=0;
            cf4_input_feed(&tcf.input,43+k,delta,0,1,tcf.engine.revision,fm1_ms); }
    }
    return 1;
}
static void tcf_tick(void)
{
    if (tcf.view!=TCF_STEP) return;
    if (tcf.input.overflow) { tcf_present(tcf.engine.step); return; }
    cf4_chord_observe(&tcf.observer);
    cf4_input_event event;
    while (cf4_input_pop(&tcf.input,&event))
        cf4_event(&tcf.engine,event.revision,event.ms,event.id,event.delta,0,tcf_clock());
    cf4_tick(&tcf.engine,tcf_clock());
    if (tcf.engine.phase==CF4_FINISHED) {
        unsigned bit=(tcf.lesson-1)&31;
        if (tcf.lesson<=32) tcf.completed_low|=1u<<bit; else tcf.completed_high|=1u<<bit;
        tcf_restore(); tcf_view(TCF_DONE); return;
    }
    if (tcf.engine.revision!=tcf.revision) {
        tcf.revision=tcf.engine.revision; tcf.dial=(cf4_dial_progress){0};
        cf4_input_reset_queue(&tcf.input); tcf.painted=0; tcf.menu_down=tcf.left_down=0; fb_full=1;
    }
    if (tcf.engine.scene!=tcf.last_scene) { tcf.last_scene=tcf.engine.scene; fb_full=1; }
    if ((fm1_ms/350u)&1u) {
        unsigned n; const uint8_t *p=cf4_field(&tcf.engine,CF4_DO,&n);
        if (tcf.engine.phase==CF4_ACTION && p && tcf.engine.action<n/3) {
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
/* The old transfer must never erase anything while this development player is selected. */
static int tcf_wire(const uint8_t *f,uint32_t n)
{
    if (n<4 || f[0]!=0x7d || f[1]!=0x46 || f[2]!=0x4c || f[3]!=90) return 0;
    crb_n=5; crb_b(n>=9?f[8]:127); crb_b(1); crb_send(90,5); return 1;
}
#include "display.h"
