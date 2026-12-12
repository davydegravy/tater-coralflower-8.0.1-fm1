/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef TATER_CF_H
#define TATER_CF_H
static int tcf_busy(void);
static int tcf_key(unsigned key, int down);
static int tcf_controls(uint32_t presses, uint32_t releases);
static void tcf_init(void);
static void tcf_tick(void);
static int tcf_draw(void);
static int tcf_strip(void);
static void tcf_overlay(void);
static uint16_t tcf_pixel(unsigned x, unsigned y, unsigned color);
static void tcf_painted(void);
static int tcf_wire(const uint8_t *f, uint32_t n);
#ifdef TATER_C4_EXPERIMENTAL
static int tcf_drum_toggle(unsigned key, unsigned step);
static int tcf_take_accept(unsigned pat,unsigned trk,unsigned kind,unsigned lane);
static void tcf_take_written(void);
#ifndef TATER_C4_SESSION_EXPERIMENTAL
#define TATER_C4_SESSION_EXPERIMENTAL 1
#endif
#endif
#ifdef TATER_C4_SESSION_EXPERIMENTAL
/* TATER: sound overrides exist only while a practice snapshot is active. */
static int tcf_lesson_pattern(unsigned pat);
static void tcf_lesson_edited(unsigned part);
static int tcf_session_preview(unsigned pat,unsigned part,uint32_t *engine,uint32_t *pos);
static int tcf_session_take(unsigned part,unsigned owner);
static int tcf_session_has(unsigned owner,unsigned part,unsigned engine,unsigned pos);
static void tcf_session_stage(unsigned owner,unsigned part,void *stage);
#endif
#endif
