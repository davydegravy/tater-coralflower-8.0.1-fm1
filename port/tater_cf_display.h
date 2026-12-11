/* SPDX-License-Identifier: GPL-3.0-only */
#include "tater_cf_canvas.h"
static int tcf_control_fill(unsigned tag)
{
    if (tag>=TC_DIAL_FRAME) {
        if (!tcf.record || tcf.record[3]!=TC_TURN || tcf.record[4]!=41+tag-TC_DIAL_FRAME) return 0;
        int goal=(int8_t)tcf.record[5],n=goal<0?-goal:goal;
        int amount=clampi(tcf.gesture.turns,0,n)*255/n;
        return goal<0?-amount:amount;
    }
    if (tag<TC_CONTROL_FRAME) return 0;
    unsigned id=tag-TC_CONTROL_FRAME;
    if (id>=14) return (((cu.pkeys|tcf.captured|tcf.forwarded)>>(id-14))&1u)?255:0;
    /* Universal control IDs follow the printed names; CoralFlower uses panel mappings. */
    static const uint8_t map[14]={B_OCTDN,B_OCTUP,B_FX,B_SCL,B_ENV,B_LFO,B_EDIT,B_GLO,B_HOME,B_SAVE,B_ARP,B_SEQ,B_PLAY,B_REC};
    return ((fm1_in.buttons>>panel.btn[map[id]])&1u)?255:0;
}
static const uint8_t *tcf_step_scene(void)
{
    if (tcf.transfer || tcf.view!=TCF_STEP || !tcf.record) return 0;
    const uint8_t *s=tcf.scenes;
    for (unsigned i=0;i<tcf.flat;i++) s+=2+tc_u16(s);
    return s;
}
static int tcf_strip(void)
{
    const uint8_t *s=tcf_step_scene();
    return s && s[2]!=0;
}
static uint16_t tcf_pixel(unsigned x,unsigned y,unsigned color)
{
    (void)x; /* Legacy strips span the full width. */
    if (y<tcf.overlay_top || y>=tcf.overlay_end) return fb_lut[color];
    uint16_t v=tcf_colors[color&31];
    if (color&32) v=(uint16_t)(0xfe54+0x9000-v);
    return (uint16_t)((v>>8)|(v<<8));
}
static void tcf_overlay(void)
{
    const uint8_t *s=tcf_step_scene();
    if (!s || !s[2]) return;
    fb_clip(0,tcf.overlay_top,240,tcf.overlay_end);
    fb_rect(0,tcf.overlay_top,240,tcf.overlay_end-tcf.overlay_top,0);
    tcf_scene(s+2,tc_u16(s));
    fb_unclip();
    tcf_painted();
}
static int tcf_draw(void)
{
    tcf.overlay_top=tcf.overlay_end=0;
    if (!tcf.view && !tcf.transfer) return 0;
    if (tcf_strip()) {
        const uint8_t *s=tcf_step_scene()+2;
        tcf.overlay_top=(uint8_t)tc_scene_top(s); tcf.overlay_end=(uint8_t)tc_scene_end(s);
        cf_palette_build();
        return 0;
    }
    tcf_palette(); fb_unclip(); fb_fill(0);
    if (tcf.transfer) { tcf_center(90,"Loading lessons..."); return 1; }
    if (tcf.view==TCF_STEP && tcf.record) {
        const uint8_t *s=tcf_step_scene();
        tcf_scene(s+2,tc_u16(s));
        return 1;
    }
    fb_text_c(&CF_FONT_UI,120,8,"TATER / CoralFlower 8.0.1",7,1);
    if (tcf.view==TCF_WELCOME) {
        tcf_center(45,"Play a major chord");
        tcf_center(78,tcf.mounted?(tcf.progress_at?"Completed. Try again?":"Ready for a lesson?"):"No lessons loaded.");
        tcf_center(110,tcf.error?"Stop music. Release keys.":"CoralFlower / ChoralRoot");
        tcf_center(136,"Felucca / Teachie Beachie");
        if (tcf.mounted) tcf_choice(1,"Start");
        else tcf_center(165,"Send a pack over USB.");
    } else if (tcf.view==TCF_DONE) {
        tcf_center(55,"Lesson complete!");
        tcf_center(90,"You played a major chord.");
        tcf_choice(1,"Again");
    }
    tcf_choice(0,"Just play");
    return 1;
}
