/* SPDX-License-Identifier: GPL-3.0-only
 * Allocation-free C4 execution. Firmware supplies observations, setup and notes.
 * Development runner: not wired into the installable firmware yet.
 * Course memory stays immutable and alive until close. All calls are foreground.
 */
#ifndef TATER_CF4_ENGINE_H
#define TATER_CF4_ENGINE_H
#ifndef TATER_CF4_FIRMWARE
#include <string.h>
#endif /* The bare-metal translation unit supplies memcpy/memset/memcmp. */
#include "schema.h"

enum cf4_phase {
    CF4_IDLE, CF4_PAINT, CF4_DEMO, CF4_LISTEN, CF4_ACTION, CF4_CHOOSE,
    CF4_DELAY, CF4_MESSAGE, CF4_READY, CF4_FINISHED, CF4_HELP, CF4_APPLY, CF4_ERROR, CF4_SHOW
};
typedef struct { uint32_t ms, music_q8, song_ends, bars_q8, bar; } cf4_clock;
typedef struct {
    void *ctx;
    /* begin snapshots fresh-event counters after painting, not on course load. */
    void (*begin)(void *ctx);
    int (*condition)(void *ctx, const uint8_t *op, unsigned size);
    int (*page)(void *ctx, const uint8_t *op, unsigned size);
    int (*setup)(void *ctx, const uint8_t *op, unsigned size); /* -1 fail, 0 pending, 1 done */
    void (*note)(void *ctx, unsigned key, int down); /* separate synthetic ownership */
} cf4_io;
typedef struct {
    const uint8_t *course, *record, *scene, *operations;
    cf4_io io;
    cf4_clock since;
    uint64_t down, held;
    uint32_t revision, gate_ms, action_ms, hint_ms, demo_ms;
    uint16_t scene_size, operations_size, action;
    int16_t turns;
    uint8_t phase, lesson, step, next, host, beginners, echo, hint;
    uint8_t candidate, answer, reply, demo_key, demo_index, demo_gap, after_setup;
} cf4_engine;

static const uint8_t *cf4_lesson(const cf4_engine *e, unsigned lesson)
{
    return e->course+tc_u16(e->course+10+2*(lesson-1));
}
static const uint8_t *cf4_record(const uint8_t *lesson, unsigned step)
{
    const uint8_t *p=lesson+2;
    while (*p++) {}
    while (step--) p+=tc_u16(p);
    return p;
}
static const uint8_t *cf4_field(const cf4_engine *e, unsigned tag, unsigned *n)
{
    if (!e->record) { *n=0; return 0; }
    return tc4_field(e->record,tag,0,n);
}
static int cf4_has(const cf4_engine *e, unsigned tag)
{
    unsigned n;
    return cf4_field(e,tag,&n)!=0;
}
static void cf4_primary(cf4_engine *e)
{
    unsigned n;
    const uint8_t *p=cf4_field(e,CF4_TEXT,&n);
    if (p) { e->scene=p; e->scene_size=n; }
}
static void cf4_phase_set(cf4_engine *e, unsigned phase, cf4_clock clock)
{
    e->phase=phase; e->since=clock; e->answer=0; e->candidate=255;
    e->action_ms=clock.ms; e->gate_ms=clock.ms;
}
static void cf4_stop_note(cf4_engine *e)
{
    if (e->demo_key<27 && e->io.note) e->io.note(e->io.ctx,e->demo_key,0);
    e->demo_key=255;
}
static void cf4_close(cf4_engine *e)
{
    cf4_stop_note(e);
    e->record=e->scene=e->operations=0;
    e->scene_size=e->operations_size=0; e->phase=CF4_IDLE; e->revision++;
    e->down=e->held=0;
}
static int cf4_mount(cf4_engine *e, const uint8_t *course, unsigned size,
                     tc4_supports_fn supports, cf4_io io)
{
    /* Call close before remount if an earlier session may own a synthetic note. */
    if (!cf4_course_ok(course,size,supports)) return 0;
    memset(e,0,sizeof *e); e->course=course; e->io=io; e->demo_key=255;
    e->beginners=1;
    return 1;
}
static int cf4_present(cf4_engine *e, unsigned lesson, unsigned step, cf4_clock clock)
{
    if (!e->course || !lesson || lesson>e->course[6]) return 0;
    const uint8_t *l=cf4_lesson(e,lesson);
    if (step>l[1]) return 0;
    cf4_stop_note(e); e->lesson=lesson; e->step=step;
    e->revision++; e->down=e->held=0; e->action=e->turns=e->hint=e->echo=0;
    e->reply=0; e->operations=0; e->operations_size=0;
    /* Do not retain a hint/strip from a different lesson. */
    e->scene=0; e->scene_size=0;
    while (step<l[1]) {
        const uint8_t *r=cf4_record(l,step);
        if (!((r[3]&1) && !e->beginners) && !((r[3]&2) && !e->host)) break;
        step++;
    }
    e->step=step; e->next=step+1;
    e->record=step<l[1]?cf4_record(l,step):0;
    cf4_phase_set(e,e->record?CF4_PAINT:CF4_FINISHED,clock);
    /* Nonvisual steps keep the last primary scene in this lesson. Reconstruct
     * it on navigation too, so a hint or another lesson cannot leak through. */
    for (unsigned i=0;e->record && i<step;i++) {
        const uint8_t *r=cf4_record(l,i);
        if (((r[3]&1) && !e->beginners) || ((r[3]&2) && !e->host)) continue;
        unsigned n; const uint8_t *s=tc4_field(r,CF4_TEXT,0,&n);
        if (s) { e->scene=s; e->scene_size=n; }
    }
    cf4_primary(e);
    return 1;
}
static int cf4_host_next(cf4_engine *e, uint32_t revision, cf4_clock clock)
{
    if (!e->host || e->phase!=CF4_READY || revision!=e->revision) return 0;
    return cf4_present(e,e->lesson,e->next,clock);
}
static int cf4_conditions(cf4_engine *e)
{
    unsigned n;
    const uint8_t *p=cf4_field(e,CF4_UNTIL,&n);
    while (n) {
        unsigned size=*p++;
        if (!e->io.condition || !e->io.condition(e->io.ctx,p,size)) return 0;
        p+=size; n-=size+1;
    }
    return 1;
}
static int cf4_page_ready(cf4_engine *e)
{
    unsigned n;
    const uint8_t *p=cf4_field(e,CF4_PAGE,&n);
    return !p || (e->io.page && e->io.page(e->io.ctx,p,n));
}
static void cf4_wait_phase(cf4_engine *e, cf4_clock clock)
{
    cf4_phase_set(e,cf4_has(e,CF4_WAIT_FIELD) || e->record[2]==CF4_REPLY?CF4_DELAY:CF4_READY,clock);
}
static void cf4_after_echo(cf4_engine *e, cf4_clock clock)
{
    if (cf4_has(e,CF4_LEFT) || cf4_has(e,CF4_RIGHT)) cf4_phase_set(e,CF4_CHOOSE,clock);
    else if (cf4_has(e,CF4_DO) || cf4_has(e,CF4_UNTIL)) cf4_phase_set(e,CF4_ACTION,clock);
    else cf4_wait_phase(e,clock);
}
static void cf4_after_demo(cf4_engine *e, cf4_clock clock)
{
    if (e->phase==CF4_DEMO && e->io.begin) e->io.begin(e->io.ctx); /* Fresh evidence after synthetic notes. */
    if (cf4_has(e,CF4_ECHO_FIELD)) cf4_phase_set(e,CF4_LISTEN,clock);
    else cf4_after_echo(e,clock);
}
static void cf4_begin_content(cf4_engine *e, cf4_clock clock)
{
    if (cf4_has(e,CF4_PLAY_FIELD)) {
        if (!e->io.note) { e->phase=CF4_ERROR; return; }
        cf4_phase_set(e,CF4_DEMO,clock);
        e->demo_index=0; e->demo_gap=0; e->demo_ms=clock.ms;
    } else cf4_after_demo(e,clock);
}
static int cf4_painted(cf4_engine *e, uint32_t revision, cf4_clock clock, int all_up)
{
    if (e->phase!=CF4_PAINT || revision!=e->revision || !all_up) return 0;
    e->hint_ms=clock.ms; e->down=e->held=0;
    if (e->io.begin) e->io.begin(e->io.ctx);
    unsigned n;
    e->operations=cf4_field(e,CF4_SETUP_FIELD,&n); e->operations_size=n;
    if (n) { e->after_setup=0; cf4_phase_set(e,CF4_APPLY,clock); }
    else cf4_begin_content(e,clock);
    return 1;
}
static void cf4_finish_answer(cf4_engine *e, cf4_clock clock)
{
    unsigned n;
    if (e->reply) {
        const uint8_t *p=cf4_field(e,e->reply==1?CF4_RIGHT_TEXT:CF4_WRONG_TEXT,&n);
        if (p) { e->scene=p; e->scene_size=n; }
        cf4_phase_set(e,CF4_MESSAGE,clock);
    } else cf4_wait_phase(e,clock);
}
static void cf4_answer_choice(cf4_engine *e, unsigned side, cf4_clock clock)
{
    unsigned n;
    const uint8_t *p=cf4_field(e,CF4_LEFT+side,&n);
    if (!p || !cf4_conditions(e)) return;
    const uint8_t *end=p+n;
    while (*p++) {}
    /* Effects are validated. Run setup clauses separately so async setup can wait. */
    e->operations=p; e->operations_size=(unsigned)(end-p); e->after_setup=1;
    cf4_phase_set(e,CF4_APPLY,clock);
}
static void cf4_action_advance(cf4_engine *e, cf4_clock clock)
{
    e->action++; e->turns=0; e->candidate=255; e->action_ms=clock.ms;
}
/* Events carry original observation time/revision/source. Delayed delivery cannot
 * turn pre-paint or demonstration input into an answer. Synthetic input is ignored.
 * Routing and release ownership are deliberately outside this matcher. */
static void cf4_event(cf4_engine *e, uint32_t revision, uint32_t observed_ms,
                      unsigned id, int delta, int synthetic, cf4_clock clock)
{
    if (synthetic || revision!=e->revision || (int32_t)(observed_ms-e->gate_ms)<0 ||
        !delta || id>=48 || e->phase==CF4_PAINT || e->phase==CF4_IDLE) return;
    uint64_t bit=id<41?UINT64_C(1)<<id:0;
    int fresh=delta>0 && bit && !(e->down&bit);
    int release=delta<0 && bit && (e->down&bit);
    if (bit) { if (delta>0) e->down|=bit; else e->down&=~bit; }
    unsigned n;
    if (e->phase==CF4_LISTEN && fresh && id>=14) {
        const uint8_t *p=cf4_field(e,CF4_ECHO_FIELD,&n);
        if (e->echo<n && id==14u+p[e->echo] && ++e->echo==n) cf4_after_echo(e,clock);
        return;
    }
    if (e->phase==CF4_CHOOSE && id<2) {
        if (fresh && cf4_has(e,CF4_LEFT+id)) e->answer|=1u<<id;
        if (release && (e->answer&(1u<<id))) {
            e->answer=0; cf4_answer_choice(e,id,clock);
        }
        return;
    }
    if (e->phase!=CF4_ACTION) return;
    const uint8_t *p=cf4_field(e,CF4_DO,&n);
    if (!p || e->action>=n/3) return;
    /* For a held turn the value must be right at release. Never let an
     * early release (even behind a popup) qualify a later unheld turn. */
    int held_turn=n==9 && (p[0]==2 || p[0]==5) && p[3]==6 && p[6]==8;
    p+=3*e->action;
    int ready=cf4_page_ready(e);
    if (release && (e->held&bit) && (!ready || p[0]!=8 ||
        (held_turn && !cf4_conditions(e)))) {
        e->held=0; e->action=0; e->turns=0; e->candidate=255;
        e->action_ms=clock.ms; return;
    }
    if (!ready) return;
    unsigned target=(p[0]>=3 && p[0]<=5)?14u+p[1]:p[1];
    int hit=0;
    switch (p[0]) {
    case 1: case 3: case 4: /* press/tap/long require their own fresh down and up */
        if (id==target && fresh) { e->candidate=id; e->action_ms=observed_ms; }
        if (id==target && release && e->candidate==id) {
            hit=p[0]!=4 || observed_ms-e->action_ms>=500;
            e->candidate=255;
        }
        break;
    case 2: case 5:
        if (fresh && id==target) { e->held|=bit; hit=1; }
        break;
    case 6:
        if (id==41u+p[1] && p[2]) {
            int goal=(int8_t)p[2], sign=goal<0?-1:1;
            int value=e->turns+sign*delta;
            e->turns=value<0?0:value>32767?32767:value;
            hit=e->turns>=sign*goal;
        }
        break;
    case 7: if (fresh && id>=14 && id<41) { e->candidate=id; }
        if (release && id==e->candidate) hit=1;
        break;
    case 8: if (release && !(e->down&e->held)) { e->held=0; hit=1; } break;
    case 11:
        if (id==p[1] && fresh) e->candidate=id;
        if (id==p[1] && release && e->candidate==id) hit=1;
        break;
    }
    if (hit) cf4_action_advance(e,clock);
}
static void cf4_tick(cf4_engine *e, cf4_clock clock)
{
    unsigned n;
    const uint8_t *p;
    switch (e->phase) {
    case CF4_APPLY:
        if (e->operations_size) {
            unsigned size=e->operations[0]; p=e->operations+1;
            if (e->after_setup) {
                if (p[0]==1) e->next=p[1];
                else if (p[0]==2 || p[0]==3) e->reply=p[0]-1;
                /* Nested choice setup is not enabled by this development engine. */
                else { e->phase=CF4_ERROR; break; }
            } else {
                int result=e->io.setup?e->io.setup(e->io.ctx,p,size):-1;
                if (result<0) { e->phase=CF4_ERROR; break; }
                if (!result) break;
            }
            e->operations+=size+1; e->operations_size-=size+1;
        } else if (e->after_setup) cf4_finish_answer(e,clock);
        else cf4_begin_content(e,clock);
        break;
    case CF4_DEMO:
        p=cf4_field(e,CF4_PLAY_FIELD,&n);
        if ((int32_t)(clock.ms-e->demo_ms)<0) break;
        if (e->demo_key<27) {
            cf4_stop_note(e); e->demo_gap=1; e->demo_ms=clock.ms+3u*p[0];
        } else if (e->demo_index<n-1) {
            e->demo_key=p[1+e->demo_index++]; e->demo_gap=0;
            e->io.note(e->io.ctx,e->demo_key,1); e->demo_ms=clock.ms+7u*p[0];
        } else cf4_after_demo(e,clock);
        break;
    case CF4_ACTION:
        p=cf4_field(e,CF4_DO,&n);
        if (cf4_page_ready(e) && p && e->action<n/3) {
            const uint8_t *a=p+3*e->action;
            if ((a[0]==6 && !a[2]) || (a[0]==9 && clock.ms-e->action_ms>=10u*tc_u16(a+1)) ||
                (a[0]==10 && !e->down) || (a[0]==8 && !e->down && !e->held))
                cf4_action_advance(e,clock);
        }
        if (e->action==n/3 && cf4_page_ready(e) && cf4_conditions(e)) { cf4_wait_phase(e,clock); break; }
        if (clock.ms-e->hint_ms>=25000u) {
            p=tc4_field(e->record,CF4_HINT,e->hint,&n);
            if (p) { e->scene=p; e->scene_size=n; e->hint++; e->hint_ms=clock.ms; }
            else if (clock.ms-e->hint_ms>=45000u) cf4_phase_set(e,CF4_HELP,clock);
        }
        break;
    case CF4_SHOW:
        /* Only an observed result can finish assisted playback. Never repost
         * a transport toggle while waiting for the audio thread. */
        if (clock.ms-e->since.ms>=900u && cf4_page_ready(e) && cf4_conditions(e))
            cf4_wait_phase(e,clock);
        else if (clock.ms-e->since.ms>=3000u) cf4_phase_set(e,CF4_HELP,clock);
        break;
    case CF4_DELAY:
        p=cf4_field(e,CF4_WAIT_FIELD,&n);
        if ((!p && clock.ms-e->since.ms>=1200u) || (p && (
            (p[0]==0 && clock.ms-e->since.ms>=10u*tc_u16(p+1)) ||
            (p[0]==1 && clock.bars_q8-e->since.bars_q8>=256u*tc_u16(p+1)) ||
            (p[0]==2 && clock.music_q8-e->since.music_q8>=256u*tc_u16(p+1)) ||
            (p[0]==3 && cf4_conditions(e)) ||
            (p[0]==4 && clock.song_ends!=e->since.song_ends) ||
            (p[0]==5 && clock.bar>=tc_u16(p+1)) ||
            (p[0]==6 && clock.bars_q8-e->since.bars_q8>=32u*tc_u16(p+1)) ||
            (p[0]==7 && clock.music_q8-e->since.music_q8>=32u*tc_u16(p+1))))) cf4_phase_set(e,CF4_READY,clock);
        break;
    case CF4_MESSAGE:
        if (clock.ms-e->since.ms>=(e->reply==1?1400u:3000u)) { cf4_primary(e); cf4_wait_phase(e,clock); }
        break;
    case CF4_READY:
        if (!e->host) cf4_present(e,e->lesson,e->next,clock);
        break;
    default: break;
    }
}
/* Retry and skip are explicit. The native adapter validates Show me separately. */
static int cf4_help(cf4_engine *e, int retry, cf4_clock clock)
{
    if (e->phase!=CF4_HELP) return 0;
    if (retry) return cf4_present(e,e->lesson,e->step,clock);
    cf4_stop_note(e); cf4_primary(e); cf4_wait_phase(e,clock); return 1;
}
#endif
