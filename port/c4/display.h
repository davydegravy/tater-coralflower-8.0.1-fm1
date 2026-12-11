/* SPDX-License-Identifier: GPL-3.0-only
 * Shared SLOOP-style canvas with C4 scenes and two-dimensional palette ownership. */
#include "../tater_cf_canvas.h"
static int tcf_control_fill(unsigned tag)
{
    if (tag>=TC_DIAL_FRAME) {
        unsigned encoder=tag-TC_DIAL_FRAME,n;
        const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
        while (n) {
            unsigned size=*p++;
            if (p[0]==CF4C_DIAL && size==6 && p[2]==encoder)
                return cf4_dial_fill(&tcf.dial,cf4_native_dial(p[1],p[2]),(int16_t)tc_u16(p+4));
            p+=size; n-=size+1;
        }
        p=cf4_field(&tcf.engine,CF4_DO,&n);
        if (p && tcf.engine.action<n/3) {
            p+=3*tcf.engine.action;
            if (p[0]==6 && p[1]==encoder && p[2]) {
                int goal=(int8_t)p[2],span=goal<0?-goal:goal;
                int fill=clampi(tcf.engine.turns,0,span)*255/span;
                return goal<0?-fill:fill;
            }
        }
        return 0;
    }
    if (tag<TC_CONTROL_FRAME) return 0;
    unsigned id=tag-TC_CONTROL_FRAME;
    if (id>=14) return ((fm1_in.notes|tcf.demo_owned)&(1u<<(id-14)))?255:0;
    if (tcf.engine.phase==CF4_SHOW && id==tcf_show_button()) return 255;
    return (fm1_in.buttons&(1u<<panel.btn[tcf_button_map[id]]))?255:0;
}
static const uint8_t *tcf_visible_scene(void)
{
    if (tcf.transfer || tcf.view!=TCF_STEP || tcf.engine.phase==CF4_HELP || tcf.engine.phase==CF4_ERROR) return 0;
    return tcf.engine.scene;
}
static int tcf_strip(void)
{
    const uint8_t *s=tcf_visible_scene();
    return s && s[0];
}
static uint16_t tcf_pixel(unsigned x,unsigned y,unsigned color)
{
    if (x>=tcf.overlay_width || y<tcf.overlay_top || y>=tcf.overlay_end) return fb_lut[color];
    uint16_t v=tcf_colors[color&31];
    if (color&32) v=(uint16_t)(0xfe54+0x9000-v);
    return (uint16_t)((v>>8)|(v<<8));
}
static void tcf_overlay(void)
{
    const uint8_t *s=tcf_visible_scene();
    if (!s || !s[0]) return;
    fb_clip(0,tcf.overlay_top,tcf.overlay_width,tcf.overlay_end);
    fb_rect(0,tcf.overlay_top,tcf.overlay_width,tcf.overlay_end-tcf.overlay_top,0);
    tcf_scene(s,tcf.engine.scene_size); fb_unclip(); tcf_painted();
}
static void tcf_title(const char *title,int y)
{
    const uint8_t *font=tcf_font(0);
    for (unsigned row=0;*title && row<3;row++) {
        unsigned n=0,word=0;
        while (title[n] && tcf_width(font,title,n+1)<=216) { if (title[n]==' ') word=n; n++; }
        if (!n) return;
        if (title[n] && word) n=word;
        tcf_text(120,y+row*24,0,title,n);
        title+=n; while (*title==' ') title++;
    }
}
static void tcf_select_hint(int y)
{
    /* Same SELECT frame and turn glyph as the SLOOP lesson picker. */
    const uint8_t *font=tcf_font(0);
    unsigned lead=tcf_width(font,"< Turn ",7), name=tcf_width(font,"SELECT |",8);
    unsigned tail=tcf_width(font," >",2), frame=name+8;
    int x=(240-(int)(lead+frame+tail))/2;
    tcf_text(x+lead/2,y,0,"< Turn ",7); x+=lead;
    tcf_frame(x,y-4,frame,font[3]+8,0); tcf_text(x+frame/2,y,0,"SELECT |",8);
    tcf_text(x+frame+tail/2,y,0," >",2);
}
static int tcf_draw(void)
{
    tcf.overlay_top=tcf.overlay_end=tcf.overlay_width=0;
    if (!tcf.view && !tcf.transfer) return 0;
    if (tcf_strip()) {
        const uint8_t *s=tcf_visible_scene();
        tcf.overlay_top=tc_scene_top(s); tcf.overlay_end=tc_scene_end(s); tcf.overlay_width=tc_scene_width(s);
        cf_palette_build(); return 0;
    }
    tcf_palette(); fb_unclip(); fb_fill(0);
    if (tcf.transfer) { tcf_center(90,"Loading lessons..."); return 1; }
    if (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE || tcf.view==TCF_FAULT) {
        tcf_center(65,tcf.view==TCF_ENTER?"Preparing lesson...":tcf.view==TCF_RESTORE?"Restoring your sounds...":"Session is paused.");
        tcf_center(110,"Release all controls.");
        if (tcf.view==TCF_FAULT) tcf_choice(1,"Retry");
        if (tcf.view==TCF_FAULT && !tcf_session.valid && !tcf.restore_phase) tcf_choice(0,"Cancel");
        return 1;
    }
    if (tcf.view==TCF_STEP) {
        if (tcf.engine.phase==CF4_HELP) {
            tcf_center(65,"Need a hand?"); tcf_choice(0,"Try again"); tcf_choice(1,tcf.show_offer?"Show me":"Continue");
        } else if (tcf.engine.phase==CF4_ERROR) {
            tcf_center(65,"This step cannot run."); tcf_choice(0,"Lesson menu");
        } else if (tcf.engine.scene) tcf_scene(tcf.engine.scene,tcf.engine.scene_size);
        else {
            tcf_center(65,tcf.engine.phase==CF4_DEMO?"Listen...":tcf.engine.phase==CF4_LISTEN?"Your turn":"Wait...");
            tcf_center(110,"Follow the key lights.");
        }
        return 1;
    }
    if (tcf.view==TCF_WELCOME) {
        tcf_center(25,"TATER"); tcf_center(60,"CoralFlower 8.0.1");
        tcf_center(96,tcf.course?"Learn by playing":"No C4 lessons loaded");
        tcf_center(128,"CoralFlower / ChoralRoot"); tcf_center(153,"Felucca / Teachie Beachie");
        tcf_choice(0,"Just play"); if (tcf.course) tcf_choice(1,"Lessons");
    } else if (tcf.view==TCF_LIST || tcf.view==TCF_DONE) {
        char label[24]="Lesson "; fmt_int(label+7,tcf.lesson);
        if (tcf.view==TCF_DONE) tcf_center(25,"Lesson complete!"); else tcf_select_hint(25);
        tcf_center(58,label); tcf_title((const char *)cf4_lesson(&tcf.engine,tcf.lesson)+2,86);
        if (tcf.error) tcf_center(165,"Stop music. Release keys.");
        else if (tcf.storage_error) tcf_center(165,"Progress was not saved.");
        tcf_choice(0,tcf.view==TCF_DONE?"Replay":"Home");
        tcf_choice(1,tcf.view==TCF_DONE?"Next":"Begin");
    } else if (tcf.view==TCF_MENU) {
        static const char *options[]={"Retry this step","Previous step","Next step","Restart lesson","Lessons","Just play"};
        tcf_center(30,"Lesson menu"); tcf_select_hint(66);
        tcf_center(110,options[tcf.menu]); tcf_choice(0,"Back"); tcf_choice(1,"Choose");
        if (tcf.error) tcf_center(165,"Stop music. Release keys.");
        else if (tcf.storage_error) tcf_center(165,"Progress was not saved.");
    }
    return 1;
}
