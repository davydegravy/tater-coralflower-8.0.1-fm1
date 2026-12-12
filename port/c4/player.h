/* SPDX-License-Identifier: GPL-3.0-only
 * TATER C4 integration behind TATER_C4_EXPERIMENTAL. Uses native foreground
 * input and display hooks, no second framebuffer and no parallel interpreter.
 * Standalone and computer-led sessions share the same installed records. */
#define TATER_CF4_FIRMWARE 1
#include "engine.h"
#undef TATER_CF4_FIRMWARE
#include "input.h"
#include "ui_schema.h"
#include "../../player/collection_menu.h"
_Static_assert(sizeof(tc_menu)<=256,"Browser must fit the transfer buffer");
#include "chord_observer.h"
#include "session_snapshot.h"
static cf4_session_snapshot tcf_session __attribute__((section(".pool"),aligned(4)));
enum { TCF_CLOSED, TCF_WELCOME, TCF_LIST, TCF_STEP, TCF_MENU, TCF_DONE, TCF_ENTER, TCF_RESTORE, TCF_FAULT, TCF_KEEP, TCF_SAVING };
static struct {
    const uint8_t *course, *bank, *last_scene;
    cf4_engine engine;
    cf4_input input;
    cf4_chord_observer observer;
    cf4_dial_progress dial;
    uint32_t buttons, revision, left_ms, right_ms, completed_low, completed_high;
    uint32_t pack_crc, pack_length, progress_seq, saved_low, saved_high;
    uint32_t length, pos, pending_ms, selection_ms, demo_owned;
    uint16_t progress_at;
    uint8_t mounted, transfer, progress_bank, saved_lesson, storage_error;
    uint8_t header[64];
    /* Only DATA during an active transfer uses chunk. BEGIN first unmounts
     * the bank and blocks all panel input. A new mount resets the browser. */
    union { uint8_t chunk[256]; tc_menu browse; };
    uint8_t view, lesson, menu, painted, menu_down, prepared, error, missing_sound;
    uint8_t page, arp, left_down, metro_destination;
    uint8_t arp_page;
    uint8_t take, take_pat, take_track, take_lane, take_goal, take_wrote, take_cin;
    uint8_t clock_owned, leave_to, restore_phase, show_offer;
    uint32_t session_ms, host_ms, host_epoch, host_token;
    uint8_t overlay_top, overlay_end, overlay_width;
} tcf __attribute__((section(".pool"), aligned(4)));
static const uint8_t tcf_button_map[14]={B_OCTDN,B_OCTUP,B_FX,B_SCL,B_ENV,B_LFO,B_EDIT,B_GLO,B_HOME,B_SAVE,B_ARP,B_SEQ,B_PLAY,B_REC};
static cf4_clock tcf_clock(void)
{
    cf4_clock clock={.ms=fm1_ms};
    /* The same one-based transport as Follow. Pattern loops do not
     * restart it. A stopped transport has no current bar. */
    unsigned beats=tcf_music.metre;
    if (cf_sn.running && cf_sn.beats_done && beats)
        clock.bar=1+(cf_sn.beats_done-1u)/beats;
    fm1_irq_off(); clock.music_q8=tcf_music.beats_q8; clock.bars_q8=tcf_music.bars_q8; fm1_irq_on();
    return clock;
}
static void tcf_demo_note(void *ctx,unsigned key,int down)
{
    (void)ctx;
    uint32_t bit=1u<<key;
    if (down) {
        /* On EDIT the upper keys would otherwise navigate instead of playing. */
        if ((cu.scr!=SCR_HOME && cu.scr!=SCR_SEQ && cu.scr!=SCR_SQ && cu.scr!=SCR_SQED && cu.scr!=SCR_BASS && cu.scr!=SCR_ARP && cu.scr!=SCR_SEL && cu.scr!=SCR_ENV && cu.scr!=SCR_EDIT && cu.scr!=SCR_FX && cu.scr!=SCR_DRUM) || cf_sn.sq_rec!=255) { tcf.engine.phase=CF4_ERROR; return; }
        tcf.demo_owned|=bit;
        if (cu.scr==SCR_EDIT || sq_screen(cu.scr)) cf_post(CFE_KEY,key,0,1);
        else ui_note_key_aged(key,1,0);
    } else if (tcf.demo_owned&bit) {
        /* Release the owned chord-model key, even if the page changed meanwhile. */
        cf_post(CFE_KEY,key,0,0); tcf.demo_owned&=~bit;
    }
}
static void tcf4_mount(void);
#include "backing.h"
static int tcf_setup(void *ctx,const uint8_t *p,unsigned size)
{
    (void)ctx;
    if (!tcf.prepared) return -1;
    if (*p==CF4S_COLLECTION && tcf.bank && size==1) {
        unsigned length;
        const uint8_t *ops=tc_bank_item(tcf.bank,tcf.course[6],tcf.engine.lesson,&length);
        return length>1?tcf_apply_backing(ops,length,ops+1):-1;
    }
    if (!cf4_binding_ok(CF4_SETUP_FIELD,p,size)) return -1;
    if (*p==CF4S_FX) {
        if (!tcf_session.valid) return -1;
        /* One publication to the audio thread, even during playback. */
        cf_fx_t chain=CFX_DEFAULT;
        unsigned at=0;
        chain.on=0;
        for (unsigned i=1;i<size;i+=4) {
            unsigned id=p[i];
            chain.order[at++]=id; chain.on|=1u<<id;
            memcpy(chain.v[id],p+i+1,3);
        }
        for (unsigned i=0;i<CFX_N;i++) {
            unsigned id=CFX_DEFAULT.order[i];
            if (!(chain.on&(1u<<id))) chain.order[at++]=id;
        }
        cs.fx=chain; cu.fx_pos=0; cf_fx_apply(&cs.fx);
        return 1;
    }
    if (*p>=CF4S_BACKING) return tcf_backing_setup(p);
    if (cf_sn.sq_on || cf_sn.dm_on || cf_sn.sq_rec!=255) return -1;
    switch (p[0]) {
    case CF4S_BEAT:
        cs.clock_in=0; cf_send_config(); cf_post(CFE_TRANSPORT,0,0,p[1]);
        tcf.clock_owned=p[1]; break;
    case CF4S_TEMPO:
        cs.bpm=tc_u16(p+1); cf_send_config(); cf_post(CFE_TEMPO,0,0,cs.bpm); break;
    case CF4S_METRE:
        dm_view=0xff; cs.beats=p[1]; cf_post(CFE_SIG,0,0,cs.beats); break;
    }
    return 1;
}
static void tcf4_save_progress(void);
static void tcf4_abort(void);
static int tcf_busy(void) { return tcf.prepared || tcf.transfer; }
/* Keep the highlighted card separate from the last lesson begun. */
static unsigned tcf_selection(void)
{
    return tcf.bank?tc_menu_lesson(&tcf.browse,tcf.lesson):tcf.lesson;
}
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
    /* Panel and computer starts pass this gate before saving selection.
     * Both this and the native USB dispatcher run on the foreground loop. */
    if (crb_put_active()) { tcf.error=2; return; }
    if (!tcf.course || cr_safe || cfs_restore_lock || cu.keys || cf_sn.running ||
        cf_sn.sq_on || cf_sn.dm_on || cf_sn.sq_rec!=255 || cf_sn.out.sounding || cf_sn.arp_latched ||
        cu.rec_hold || cu.save_hold || squ.edit_down || squ.sel_down || squ.oct_down || sqk.on || squ.ropen || squ.rr!=sqp_rw ||
        dmc.down || dm_holding() || dm_restore_lock) {
        tcf.error=1; return;
    }
    tcf4_save_progress(); tcf.page=cu.scr; tcf.arp=cu.arp_on; tcf.metro_destination=dm_seq_to;
    tcf.arp_page=cu.page[SCR_ARP];
    tcf.prepared=1; tcf.error=0; tcf.missing_sound=0; tcf.restore_phase=0; tcf.leave_to=TCF_LIST; tcf.session_ms=fm1_ms; tcf_view(TCF_ENTER);
}
static void tcf_session_tick(void)
{
    if (fm1_ms-tcf.session_ms>5000u) { tcf_view(TCF_FAULT); return; }
    st_async_poll();
    if (tcf.view==TCF_ENTER) {
        /* A queued key-up can latch between Start and the capture barrier. */
        if (cf_sn.arp_latched) {
            tcf.engine.host=0; tcf.prepared=0; tcf_view(TCF_LIST); tcf.error=1;
            return;
        }
        if (fm1_in.notes || fm1_in.buttons || !cf4_session_idle()) return;
        sq_snd_poll();
        if (!cf4_session_capture(&tcf_session)) return;
        tcf.input.captured=tcf.input.forwarded=0; /* Every physical control is up. */
        cf4_session_active=&tcf_session;
        cu.page[SCR_ARP]=0; cs.arp.latch=0;
        cf_chord_defaults(&cs.chord); cu.sel_btn=sel_first(); cs.clock_in=0; cu.arp_on=0; cu.scr=SCR_HOME; cu.pop=0;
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
        if (tcf.take) return; /* Drain the final note before restoring either pattern. */
        cu.page[SCR_ARP]=tcf.arp_page;
        cu.scr=tcf.page; cu.arp_on=tcf.arp; cu.pop=0; dm_seq_to=tcf.metro_destination;
        if (tcf_session.valid && !cf4_session_restore(&tcf_session)) return;
        cf4_session_active=0; tcf.restore_phase=2; return;
    }
    /* Native editor sees no old chord as a newly authored event after exit. */
    squ.serial=cf_sn.out.serial; squ.writing=0;
    tcf.prepared=0; tcf.clock_owned=0; cu_spell_update();
    tcf.input.captured=tcf.input.forwarded=0; /* Releases during the transition are consumed. */
    unsigned next=tcf.leave_to; tcf_view(next==TCF_ENTER?TCF_LIST:next);
    if (next==TCF_SAVING) tcf.selection_ms=tcf.session_ms=fm1_ms;
    if (next==TCF_ENTER) tcf_start();
}
static void tcf_init(void) { memset(&tcf,0,sizeof tcf); tcf.lesson=1; tcf.view=TCF_WELCOME; tcf.engine.demo_key=255; tcf4_mount(); }
/* The same validation applies to emulator mounting and committed flash. */
static int tcf_mount_c4(const uint8_t *course,unsigned size)
{
    if (tcf.prepared) return 0;
    if (!cf4_ui_course_ok(course,size)) return 0;
    unsigned body=cf4_body_size(course);
    cf4_io io={&tcf.observer,cf4_chord_begin,cf4_chord_condition,cf4_chord_page,tcf_setup,tcf_demo_note};
    if (!cf4_mount(&tcf.engine,course,body,body<size?cf4_collection_supports:cf4_chord_supports,io)) return 0;
    tcf.bank=body<size?course+body:0;
    tc_menu_init(&tcf.browse);
    tcf.course=course; tcf.lesson=1; tcf_view(TCF_WELCOME); return 1;
}
#include "storage.h"
#include "take.h"
/* SEQ twice enters the sequencer only when that navigation is authored.
 * Keep older metronome steps protected against an extra press. */
static unsigned tcf_seq_target(void)
{
    if (tcf.view!=TCF_STEP || (tcf.engine.phase!=CF4_ACTION && tcf.engine.phase!=CF4_HELP)) return 0;
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_PAGE,&n);
    if (p && (cf4_seq_page(*p) || cf4_grid_page(*p))) return *p;
    p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
    return n==3 && p[1]==CF4C_PAGE && (cf4_seq_page(p[2]) || cf4_grid_page(p[2]))?p[2]:0;
}
/* Redirect a missed subpage or destination to [SELECT]. */
static unsigned tcf_select_redirect(void)
{
    if (tcf.view!=TCF_STEP || tcf.engine.phase!=CF4_ACTION || cu.pop ||
        (cu.scr!=SCR_ARP && cu.scr!=SCR_SEQ && cu.scr!=SCR_FX && cu.scr!=SCR_ENV && cu.scr!=SCR_SQ)) return 0;
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_PAGE,&n);
    if (cu.scr==SCR_ENV)
        return p && cf4_env_page(*p) && !cf4_on_page(*p)?*p:0;
    if (cu.scr==SCR_FX)
        return p && *p>=CF4_FX_FILTER && *p<=CF4_FX_PHASER && !cf4_on_page(*p)?*p:0;
    if (cu.scr==SCR_ARP)
        return p && (*p==CF4_PATTERN || *p==CF4_FEEL) && !cf4_on_page(*p)?*p:0;
    unsigned target=tcf_seq_target();
    if (cu.scr==SCR_SQ) {
        const uint8_t *take=tcf_take_goal();
        if (take && squ.pat!=take[1]) return CF4_GRID_A+take[1];
        if (!target || cf4_on_page(target)) return 0;
        if (cf4_grid_page(target)) {
            if (squ.pat!=cf4_grid_pat(target)) return target;
            unsigned track=cf4_grid_track(target);
            return squ.trk==track?0:CF4_TRACK_CHORDS+track;
        }
        if (squ.pat==SQ_SONGPG) return CF4_TRACKS;
        return target;
    }
    if (dm_seq_to) return target?CF4_SEQ:0;
    if (p && *p==CF4_RHYTHM) return CF4_RHYTHM;
    p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
    return n==3 && p[1]==CF4C_PAGE && p[2]==CF4_RHYTHM?CF4_RHYTHM:0;
}
/* A SEL knob edits one specific physical key. Keep other forms intact
 * while the learner finds it. Return key+1 so F3 can be distinguished. */
static unsigned tcf_sel_redirect(void)
{
    if (tcf.view!=TCF_STEP || tcf.engine.phase!=CF4_ACTION || cu.scr!=SCR_SEL) return 0;
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
    while (n) {
        unsigned size=*p++;
        if (size==6 && p[0]==CF4C_DIAL && p[1]==CF4_SEL) {
            int index=cf4_sel_index(p[5]);
            if (index<0 || (p[2] && index!=cu.sel_btn)) return p[5]+1;
        }
        p+=size; n-=size+1;
    }
    return 0;
}
/* EDIT uses the upper keys for navigation. A wrong part, engine, section
 * or page cannot receive a guided knob change. Values 1..27 light a key. */
enum { TCF_EDIT_LEFT=28, TCF_EDIT_RIGHT, TCF_EDIT_FM6, TCF_EDIT_VA,
       TCF_EDIT_BASIC, TCF_EDIT_MORPH, TCF_EDIT_NOISE, TCF_EDIT_WHITE, TCF_EDIT_BROWN, TCF_EDIT_VINYL };
/* Guide a prerequisite mode or noise-type turn before asking for an
 * oscillator value. Switching modes can change both the name and range. */
static unsigned tcf_osc_hint(unsigned slot,unsigned encoder)
{
    unsigned part=cu.edit_part,pg=cu.page[SCR_EDIT],base=2*cu.edit_sec;
    const eng_deep_t *dp=cfe_deep(part);
    if (!dp || !cf4_sound_ready(part)) return 0;
    unsigned mode=slot<2?0:slot<CF4_OS_NOISE?1:2;
    if (dp->get(&trk[part],base+1,0)!=(int)mode)
        return pg?TCF_EDIT_BASIC+mode:TCF_EDIT_RIGHT;
    if (slot>=CF4_OS_COLOR) {
        unsigned type=slot==CF4_OS_COLOR?1:slot==CF4_OS_DENS?2:0;
        if (dp->get(&trk[part],base,0)!=(int)type)
            return pg?TCF_EDIT_LEFT:TCF_EDIT_WHITE+type;
    }
    return pg==encoder-2?0:pg?TCF_EDIT_LEFT:TCF_EDIT_RIGHT;
}
static int tcf_layer_target(void)
{
    if (tcf.engine.phase!=CF4_ACTION) return 0;
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
    while (n) {
        unsigned size=*p++;
        if (size==6 && p[0]==CF4C_DIAL && p[1]==CF4_EDIT_LAYER && p[2]==6) return 1;
        p+=size; n-=size+1;
    }
    return 0;
}
static unsigned tcf_edit_hint(void)
{
    if (tcf.view!=TCF_STEP || tcf.engine.phase!=CF4_ACTION || cu.scr!=SCR_EDIT) return 0;
    if (tcf_layer_target() && cu.edit_part!=CF_PART_LAYER) return 26; /* F#5 */
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
    while (n) {
        unsigned size=*p++;
        if (size==6 && p[0]==CF4C_DIAL && cf4_edit_section(p[1])) {
            static const uint8_t keys[]={1,3,5,8,10,13,15,17,22,20,25};
            unsigned section=p[1]-CF4_EDIT_FIRST, part=section/16, sec=section%8;
            if (part!=cu.edit_part) return keys[8+part]+1;
            if ((section&8)?!cfe_va(part):!cfe_fm6(part)) return (section&8)?TCF_EDIT_VA:TCF_EDIT_FM6;
            if (sec!=cu.edit_sec) return keys[sec]+1;
            if (!p[2]) return 0;
            unsigned pg=cf4_edit_slot(p[1],tc_u16(p+4));
            if (cf4_osc(p[1]) && (pg>=2 || p[2]==pg+2)) return tcf_osc_hint(pg,p[2]);
            if (cu.page[SCR_EDIT]!=pg) return pg<cu.page[SCR_EDIT]?TCF_EDIT_LEFT:TCF_EDIT_RIGHT;
            return 0;
        }
        p+=size; n-=size+1;
    }
    return 0;
}
static int tcf_queue(void)
{
    return !tcf.transfer && tcf.view==TCF_STEP && tcf.painted && tcf.engine.phase!=CF4_PAINT;
}
static int tcf_playable(void)
{
    return tcf_queue() && (tcf.engine.phase==CF4_ACTION || tcf.engine.phase==CF4_LISTEN ||
        tcf.engine.phase==CF4_DELAY || (tcf.engine.phase==CF4_CHOOSE && tcf.engine.record[2]==CF4_CORNER));
}
/* Only A and optional B installed by this lesson can enter the grid.
 * The backing header starts after its length byte. */
static int tcf_grid_backed(void)
{
    return tcf_session.valid && tcf_session.backing && squ.pat<2 &&
        tcf_session.backing[1+12+squ.pat] && sq_beats==4 && !sq_empty(sq_cur());
}
static const uint8_t *tcf_grid_hit(void)
{
    if (cu.scr!=SCR_SQED || tcf.view!=TCF_STEP || tcf.engine.phase!=CF4_ACTION) return 0;
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
    while (n) {
        unsigned size=*p++;
        if ((*p==CF4C_DRUM_HIT || *p==CF4C_DRUM_SET || (*p==CF4C_COUNT && !cf4_pitch_page(p[1]))) &&
            cf4_on_page(p[1])) return p;
        p+=size; n-=size+1;
    }
    return 0;
}
#include "pitch_grid.h"
/* One-based key cue. Zero means no key. */
static unsigned tcf_drum_key(unsigned lane)
{
    for (unsigned key=0;key<CF_NKEYS;key++)
        if (cf_key_is_upper(key) && lane--==0) return key+1;
    return 0;
}
/* A missed bar or cell needs SELECT, a missed lane needs the upper key. */
static unsigned tcf_grid_hint(void)
{
    if (cu.scr==SCR_SQED && squ.trk!=SQ_DRUMS) {
        int position=tcf_pitch_target_pos();
        return position>=0 && (unsigned)position!=cf4_pitch_pos()?29u+position:0;
    }
    const uint8_t *p=tcf_grid_hit();
    if (!p) return 0;
    if (*p!=CF4C_COUNT && squ.bar!=p[3]) return 28;
    if (squ.lane!=p[2]) return tcf_drum_key(p[2]);
    return 0;
}
static int tcf_drum_toggle(unsigned key,unsigned step)
{
    /* Only a physical panel down passes through tcf_key. External notes,
     * demos and menu presses cannot count as physical drum taps. */
    if (!tcf_playable() || !tcf_grid_backed() || cu.pop || (cu.xkeys&(1u<<key)) ||
        !(tcf.input.forwarded&(UINT64_C(1)<<(14+key)))) return 0;
    if (tcf.engine.phase==CF4_DELAY) return tcf_grid_free_play();
    const uint8_t *p=tcf_grid_hit();
    if (!p || squ.lane!=p[2] || step>=16) return 0;
    if (*p==CF4C_COUNT) return 1;
    if (squ.bar!=p[3]) return 0;
    if (*p==CF4C_DRUM_SET) return !!(cf4_drum_missing(p)&(1u<<step));
    if (step!=p[4]) return 0;
    tcf.observer.drum_changed=1;
    return 1;
}
#include "song_edit.h"
static int tcf_key(unsigned key,int down)
{
    int guided=tcf_queue() && tcf.engine.phase==CF4_CHOOSE &&
        (cf4_has(&tcf.engine,CF4_FOLLOW) || cf4_has(&tcf.engine,CF4_LIGHTS));
    int capture=tcf.transfer || (tcf.view && ((!tcf_playable() && !guided) || cf4_has(&tcf.engine,CF4_SILENT)));
    /* An editor selection owns its release even after leaving EDIT. A
     * musical key pressed before entry still needs its chord-model up. */
    if (down && tcf.take && tcf.take_track==SQ_DRUMS &&
        key+1!=tcf_drum_key(tcf.take_lane)) capture=1;
    int upper=tcf.view && cu.scr==SCR_EDIT && cf_key_is_upper(key);
    int select=upper && down && tcf.engine.phase!=CF4_LISTEN;
    int queue=tcf_queue();
    if (down && cu.scr==SCR_SQED && !cf_key_is_upper(key) && tcf_grid_hint()) queue=0;
    int taken=cf4_input_feed(&tcf.input,14+key,down?1:-1,capture || select,queue,tcf.engine.revision,fm1_ms);
    if (down && !taken && cu.scr==SCR_SQ && squ.pat==SQ_SONGPG) {
        if (!(cu.xkeys&(1u<<key))) tcf_song_edit(3,key,0);
        return 0; /* sq_key owns the release. */
    }
    if (select && !capture) ui_note_key_aged(key,1,0);
    if (upper && !taken) { cf_post(CFE_KEY,key,0,down); return 1; }
    if (down && !taken && tcf.view==TCF_STEP && (tcf.engine.phase==CF4_ACTION || tcf_grid_free_play()) &&
        (cu.scr!=SCR_SQED || (squ.trk!=SQ_DRUMS && !tcf_grid_hint())))
        cf4_chord_strike(&tcf.observer,key);
    return taken;
}
static int tcf_can_offer_keep(void)
{
    return tcf.prepared && tcf_session.valid && tcf_session.backing && !tcf.engine.host;
}
static void tcf_menu_answer(unsigned side)
{
    if (tcf.view==TCF_WELCOME) {
        if (!side) tcf_exit();
        else if (tcf.course) { tc_menu_init(&tcf.browse); tcf_view(TCF_LIST); }
    } else if (tcf.view==TCF_LIST) {
        tcf.error=0;
        if (tcf.bank && !tc_menu_press(&tcf.browse,tcf.bank,tcf.course[6],tcf.lesson,!side)) {
            tcf_view(TCF_LIST); /* Flush the input queue and require a fresh paint. */
        } else if (!side) tcf_view(TCF_WELCOME);
        else {
            unsigned previous=tcf.lesson;
            tcf.lesson=tcf_selection();
            tcf_start();
            if (!tcf.prepared) tcf.lesson=previous;
        }
    } else if (tcf.view==TCF_DONE) {
        if (!side) tcf_start();
        else {
            if (tcf.bank) tc_menu_turn(&tcf.browse,1);
            else if (tcf.lesson<tcf.course[6]) tcf.lesson++;
            tcf_view(TCF_LIST);
        }
    } else if (tcf.view==TCF_MENU) {
        if (!side) { tcf_present(tcf.engine.step); return; } /* resume safely by re-arming current prompt */
        switch (tcf.menu) {
        case 0: tcf_present(tcf.engine.step); break;
        case 1: tcf_present(tcf.engine.step?tcf.engine.step-1:0); break;
        case 2: tcf_present(tcf.engine.step+1); break;
        case 3: tcf_start(); break;
        case 4: tcf_leave(TCF_LIST); break;
        case 5: tcf_exit(); break;
        case 6: if (tcf_can_offer_keep()) tcf_view(TCF_KEEP); break;
        }
    }
}
/* REC belongs exclusively to a validated lesson take. */
static int tcf_button_allowed(unsigned id)
{
    if (tcf.take) return tcf.take==1 && (id==12 || id==13);
    if (id==13) return tcf_take_ready();
    if (id==12 || id==8) return 1;
    if (id==11) return cu.scr!=SCR_SEQ || (dm_seq_to?!tcf_seq_target():!!tcf_seq_target());
    if (cu.scr==SCR_SQED) return id==9 && tcf_grid_backed();
    if (id==6 && cf4_grid_page(tcf_seq_target()))
        return cu.scr==SCR_SQ && tcf_grid_backed() && cf4_grid_pat(tcf_seq_target())==squ.pat &&
            cf4_grid_track(tcf_seq_target())==squ.trk;
    if (cu.scr==SCR_SQ) return id==3 && tcf_song_goal() && !tcf_song_stop_hint();
    return cu.scr!=SCR_DRUM && ((id>=2 && id<=6) || id==10);
}
/* Mirror the native HOME playback choice without polling recording,
 * resume persistence or undo while a lesson owns the controls. */
static void tcf_seq_source(void)
{
    if (squ.pat<SQ_NPAT && sq_has(squ.pat)) {
        sqk.last=squ.pat; sqk.song=0; dm_chosen(0);
    } else if (squ.pat==SQ_SONGPG && sq_st.song.n) {
        sqk.song=1; dm_chosen(0);
    }
}
static void tcf_press(unsigned id)
{
    if (!tcf_button_allowed(id)) return;
    if (id==13) {
        if (tcf.take) tcf_take_stop(); else tcf_take_start();
        return;
    }
    if (id==3 && cu.scr==SCR_SQ) { tcf_song_edit(1,id,0); return; }
    if (id==6 && cu.scr==SCR_SQ) {
        /* Open the same track without consuming CoralFlower's first-use tip.
         * Lesson bars start at one regardless of the user's editor cursor. */
        if (sq_open()) { squ.bar=0; squ.step=0; squ.len=1; squ.nofr=0; ui_open(SCR_SQED); }
        return;
    }
    ui_button(tcf_button_map[id]);
    if (cu.scr==SCR_DRUM) dm_chosen(1);
    if (cu.scr==SCR_SQ) tcf_seq_source();
}
static void tcf_knob(unsigned k,int delta)
{
    unsigned beats=cs.beats;
    ui_knob_turn(k,delta);
    if (cs.beats!=beats) dm_view=0xff;
    /* Update pending kit/swing too, so the first downbeat matches the screen. */
    if (cu.scr==SCR_DRUM && (k==0 || k==3) && cf_sn.dm_on && !dm_plays(dm_cur()))
        dm_play(dm_cur());
}
static void tcf_rhythm_poll(void)
{
    /* dm_poll also polls copy/record holds and autosaves. Practice needs only
     * the meter change the audio player publishes on the new bar. */
    if (cf_sn.dm_on && cf_sn.dm_r<DM_N && cs.beats!=DM_RHY[cf_sn.dm_r].beats) {
        dm_sig_for(cf_sn.dm_r);
        dm_view=0xff;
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
    if (tcf.view==TCF_SAVING) {
        /* Practice has ended. Allow native persistence while keeping the
         * transport quiet. settings_poll runs normally after the frame. */
        sq_home_poll(); sq_snd_poll(); sq_save_poll(); st_async_poll();
        /* settings_poll runs later this frame and may enqueue the next
         * record or tidy job. Don't announce the gap between two jobs. */
        if (sq_dirty || st_async_busy() || cfps_saved!=cfps_check() ||
            cfs_saved!=cfs_fnv(&cs,sizeof cs) ||
            !tcf_keep_edits_poll(&tcf_session)) tcf.selection_ms=fm1_ms;
        int done=fm1_ms-tcf.selection_ms>=250;
        if (!fm1_in.notes && !fm1_in.buttons &&
            (done || (tcf.painted && fm1_ms-tcf.session_ms>=20000 && (rel&minus)))) {
            tcf.input.captured=tcf.input.forwarded=0;
            tcf_view(TCF_CLOSED); cf_palette_build();
            cf_message(done?"Music saved":tcf_edit_count()?"Edits not confirmed":"Save still pending");
        }
        return 1;
    }
    if (tcf.view==TCF_KEEP) {
        /* Only a new panel SAVE, never an authored gesture, host command,
         * repeated OCT+ or a button held while choosing the menu item. */
        uint32_t save=1u<<panel.btn[B_SAVE];
        if (tcf.painted && (pr&minus)) tcf_view(TCF_MENU);
        else if (tcf.painted && pr==save && fm1_in.buttons==save && !fm1_in.notes &&
                 tcf_can_offer_keep() && !tcf_keep_block(&tcf_session)) {
            tcf_session.keep_requested=1;
            tcf_leave(TCF_SAVING); tcf4_save_progress();
        }
        return 1;
    }
    /* A chord of answer buttons must never open or start a lesson. */
    if (tcf.view==TCF_LIST && tcf.bank && (fm1_in.buttons&(minus|plus))==(minus|plus))
        tcf.painted=tcf.left_down=tcf.menu_down=0;
    /* Menu input is armed only after its first paint and all previous downs end. */
    for (unsigned id=0;id<14;id++) {
        uint32_t mask=1u<<panel.btn[tcf_button_map[id]];
        if (pr&mask) {
            int play=tcf_button_allowed(id) &&
                tcf.prepared && tcf_session.valid && cf4_current_page()<CF4_PAGES &&
                tcf_playable() && !(fm1_in.buttons&~mask) &&
                !((tcf.input.captured|tcf.input.forwarded)&(UINT64_C(1)<<id));
            /* A blocked page press cannot begin a held turn or answer a prompt. */
            int queue=tcf_queue() && (id==1 || play);
            cf4_input_feed(&tcf.input,id,1,!play,queue,tcf.engine.revision,fm1_ms);
            if (play) tcf_press(id);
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
    if (tcf.painted && tcf.view==TCF_LIST && tcf.bank) {
        tc_menu *m=&tcf.browse;
        if (!fm1_in.buttons && !fm1_in.notes) {
            if (select) tc_menu_turn(m,select);
            else if (m->page==TC_MENU_LESSONS && !m->tab && (turns[2] || turns[3])) {
                unsigned group=turns[2]?0:1;
                m->index=tc_bank_jump(tcf.bank,tcf.course[6],tcf_selection(),group,turns[2+group])-1;
            } else return 1;
            tcf.error=0; tcf_view(TCF_LIST);
        }
    } else if (tcf.painted && (tcf.view==TCF_LIST || tcf.view==TCF_MENU) && select) {
        if (tcf.view==TCF_LIST) tcf.lesson=clampi((int)tcf.lesson+select,1,tcf.course[6]);
        else tcf.menu=clampi((int)tcf.menu+select,0,tcf_can_offer_keep()?6:5);
        tcf.selection_ms=fm1_ms; fb_full=1;
    }
    if (!tcf.take && playable && tcf_playable() && cf4_current_page()<CF4_PAGES) {
        for (unsigned id=0;id<7;id++) {
            int delta=turns[id];
            if (!delta) continue;
            if (cu.scr==SCR_SQED) {
                if (!tcf_grid_backed() || cu.pop) continue;
                if (!id) sq_select(delta);
                else if (id==2 && squ.trk!=SQ_DRUMS && tcf_pitch_length_allowed()) sq_knob_turn(0,delta);
                else continue;
            }
            else if (cu.scr==SCR_SQ) {
                /* Never dispatch the native song editor or pattern setters.
                 * Volume is a session setting. Mute is one saved byte per
                 * pattern and must not call sq_touch or enter undo history. */
                if (id==0) { ui_select(delta); tcf_seq_source(); }
                else if (id==1) ui_algo(delta);
                else if (squ.pat==SQ_SONGPG) {
                    if (!tcf_song_edit(6,id,delta)) continue;
                }
                else if (tcf_select_redirect() || cu.pop) continue;
                else if (id==2) sq_level_set(squ.trk,(int)sq_level(squ.trk)+2*delta);
                else if (id==5) sq_cur()->mute^=(uint8_t)(1u<<squ.trk);
                else continue;
            }
            else if (!id && cu.scr==SCR_ENV) {
                /* Selecting linked can immediately copy all four values. */
                if (cu.pop || !cf4_env_ready(wrapi(cu.env_tgt+delta,4))) continue;
                ui_select(delta);
            }
            else if (!id && cu.scr==SCR_EDIT) {
                if (cu.pop || !cf4_sound_ready(cu.edit_part)) continue;
                ui_select(delta);
            }
            else if (!id && (cu.scr==SCR_SEQ || cu.scr==SCR_ARP || cu.scr==SCR_SEL || cu.scr==SCR_FX || cu.scr==SCR_DRUM)) ui_select(delta);
            else if (id==1) ui_algo(delta);
            else if (id>=2 && id<=5) {
                /* Native Feel dims Gate and Swing during strumming, but its
                 * handler still mutates the hidden values. Capture those turns. */
                if (cf4_current_page()==CF4_FEEL && (id==3 || id==4) && CF_ARP_STRUMMING(cs.arp.mode)) continue;
                if (cu.scr==SCR_EDIT) {
                    unsigned page=cf4_current_page();
                    unsigned hint=tcf_edit_hint();
                    int prerequisite=hint>=TCF_EDIT_BASIC && hint<=TCF_EDIT_VINYL && id==2;
                    if (cu.pop || (hint && !prerequisite) || !cf4_edit_section(page) ||
                        !cf4_edit_dial(page,id).available) continue;
                }
                if (cu.scr==SCR_ENV && (cu.pop || tcf_select_redirect() || !cf4_env_ready(cu.env_tgt))) continue;
                if (cu.scr==SCR_SEL && (cf_is_off(&cs.chord,cu.sel_btn) || tcf_sel_redirect())) continue;
                if (cu.scr==SCR_FX && id>2 && !cfx_is_on(cfx_sel())) continue;
                tcf_knob(id-2,delta);
            }
            else if (id==6 && tcf_layer_target()) {
                /* Practice-only Layer Sound popup. Native sq_presets would
                 * write a pattern assignment. Leave ordinary PRESETS alone. */
                if (!cf4_on_page(CF4_EDIT_LAYER) || !tcf_preview_turn(CF_PART_LAYER,delta)) continue;
            }
            else if (!tcf_preview_turn(id?CF_PART_CHORD:CF_PART_BASS,delta)) continue;
            cu.idle_ms=0;
            cf4_input_feed(&tcf.input,41+id,delta,0,1,tcf.engine.revision,fm1_ms);
        }
    }
    return 1;
}
/* For one navigation or transport request, Do suggests the route. A retry
 * may already be there. Never synthesize a press or toggle a running player.
 * All other gestures, including edits and holds, keep the engine's matcher. */
static void tcf_result_route(void)
{
    cf4_engine *e=&tcf.engine;
    unsigned n;
    if (e->phase==CF4_SHOW) {
        /* A one-bar song slot at 300 BPM lasts 800 ms. Observe its start
         * before the normal 900 ms visual hold can miss the entire slot. */
        const uint8_t *p=cf4_field(e,CF4_UNTIL,&n);
        if (n==3 && p[1]==CF4C_SONG_PLAYING && cf4_page_ready(e) && cf4_conditions(e))
            cf4_wait_phase(e,tcf_clock());
        return;
    }
    if (e->phase!=CF4_ACTION || !tcf.painted) return;
    const uint8_t *a=cf4_field(e,CF4_DO,&n);
    if (n!=3 || a[0]!=1) return;
    const uint8_t *p=cf4_field(e,CF4_UNTIL,&n);
    if (!n || n!=1u+p[0]) return;
    if (p[1]==CF4C_PAGE) {
        if (a[1]!=cf4_page_button(p[2]) && !(a[1]==9 && p[2]==CF4_SEQ)) return;
    } else if (a[1]!=12 || (p[1]!=CF4C_PLAYING && p[1]!=CF4C_STOPPED &&
               p[1]!=CF4C_PATTERN_PLAYING && p[1]!=CF4C_SONG_PLAYING &&
               p[1]!=CF4C_RHYTHM_PLAYING)) return;

    /* Keep the cue active after a detour. Wait for release and the audio
     * queue, then let the normal engine check Page, Until and any Wait. */
    e->action=!e->down && !fm1_in.buttons && !fm1_in.notes && cf_evq_w==cf_evq_r &&
        cf4_page_ready(e) && cf4_conditions(e);
}
static void tcf_tick(void)
{
    tcf_host_expire();
    tcf_take_poll();
    if (tcf.transfer) {
        if (fm1_ms-tcf.pending_ms>15000u) tcf4_abort();
        return;
    }
    if (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE) { tcf_session_tick(); return; }
    if (tcf.prepared && tcf_session.valid && (tcf.view==TCF_STEP || tcf.view==TCF_MENU || tcf.view==TCF_KEEP)) {
        tcf_rhythm_poll(); sq_snd_poll();
        /* Changing engines can shrink the section under the cursor. */
        if (cu.scr==SCR_EDIT && cf4_sound_ready(cu.edit_part)) {
            unsigned count=cfe_npages(cu.edit_part,cu.edit_sec);
            if (cu.page[SCR_EDIT]>=count) cu.page[SCR_EDIT]=count-1;
        }
    }
    if (tcf.view==TCF_LIST && !tcf.bank && fm1_ms-tcf.selection_ms>=500u) tcf4_save_progress();
    if (tcf.view!=TCF_STEP) return;
    if (tcf.input.overflow) { tcf_present(tcf.engine.step); return; }
    /* Resolve a fresh root through the native frame writer before its
     * observation is consumed. Demos and incoming notes never arm a write. */
    if (cu.scr==SCR_SQED && squ.trk!=SQ_DRUMS && tcf.observer.pending_key<CF_NKEYS &&
        tcf_grid_backed() && tcf_playable() && cf_evq_w==cf_evq_r) sq_write_poll();
    if (tcf.engine.phase!=CF4_DEMO && !tcf.demo_owned) cf4_chord_observe(&tcf.observer);
    cf4_input_event event;
    while (cf4_input_pop(&tcf.input,&event))
        cf4_event(&tcf.engine,event.revision,event.ms,event.id,event.delta,0,tcf_clock());
    tcf_result_route();
    unsigned previous_phase=tcf.engine.phase;
    cf4_tick(&tcf.engine,tcf_clock());
    if (tcf.take && tcf.engine.phase!=CF4_ACTION) tcf_take_stop();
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
    unsigned grid=tcf_grid_hint();
    if (grid && grid<=27) cf_led(fm1_led,14+grid-1,1);
    unsigned edit=tcf_edit_hint();
    if (edit && edit<=27) cf_led(fm1_led,14+edit-1,1);
    unsigned sel=tcf_sel_redirect();
    if (sel && !cu.pop && cf4_sel_index(sel-1)>=0) cf_led(fm1_led,14+sel-1,1);
    if (tcf.take && tcf.take_track==SQ_DRUMS)
        cf_led(fm1_led,13+tcf_drum_key(tcf.take_lane),1);
    if (tcf.take && (!cf_sn.sq_cin || (fm1_ms/175u)&1u)) cf_led(fm1_led,panel.btn[B_REC],1);
    if (((fm1_ms/350u)&1u) && !tcf_select_redirect() && !sel && !edit && !grid) {
        unsigned n; const uint8_t *p=cf4_field(&tcf.engine,CF4_DO,&n);
        if (tcf_take_stop_hint() || tcf_song_stop_hint()) cf_led(fm1_led,panel.btn[B_PLAY],1);
        else if (tcf.engine.phase==CF4_ACTION && cf4_grid_page(tcf_seq_target()) &&
            !cf4_on_page(tcf_seq_target()) && cu.scr!=SCR_SQ) {
            /* Recover after leaving a guided edit. SAVE backs out of the other
             * grid. SEQ goes via the metronome from the normal playing pages. */
            unsigned id=cu.scr==SCR_SQED?9:cu.scr==SCR_DRUM?8:11;
            cf_led(fm1_led,panel.btn[tcf_button_map[id]],1);
        } else if (tcf.engine.phase==CF4_ACTION && !cf4_page_ready(&tcf.engine)) {
            p=cf4_field(&tcf.engine,CF4_PAGE,&n);
            if (p && !cu.pop) {
                unsigned id=cf4_page_button(*p);
                cf_led(fm1_led,panel.btn[tcf_button_map[tcf_button_allowed(id)?id:8]],1);
            }
        } else if (tcf.engine.phase==CF4_ACTION && p && tcf.engine.action<n/3) {
            p+=3*tcf.engine.action;
            if (p[0]==1 || p[0]==2) {
                unsigned id=p[1];
                if (!tcf_button_allowed(id) && id>1) id=8;
                cf_led(fm1_led,panel.btn[tcf_button_map[id]],1);
            }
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
