/* SPDX-License-Identifier: GPL-3.0-only
 * TATER: universal scenes on CoralFlower's indexed framebuffer.
 * Font ramps and rounded control rings follow the SLOOP fit / Teachie Beachie.
 * The shared compiler supplies control names, knob icons and layout. */
static const uint16_t tcf_colors[32] = {
    0xfe54,0xe550,0xdc6e,0xcb8b,0xbaa8,0xa9c5,0xa0e3,0x9000,
    0xfe54,0xd40d,0xb226,0x9000,
    0xfe54,0xbaa8,0x9061,0xbaa8,0xb247,0xf5d2,0x9061,0xf5d2,0xfe54,
    0xfe54,0xa123,0x9000,0xa123,0xa984,0x9061,0x9000,0x9061,0x9000,
    0x98c2,0xed70
};
static void tcf_palette(void)
{
    for (unsigned i=0;i<64;i++) {
        uint16_t v=tcf_colors[i&31];
        if (i&32) v=(uint16_t)(0xfe54+0x9000-v);
        uint16_t s=(uint16_t)((v>>8)|(v<<8));
        if (fb_lut[i]!=s) { fb_lut[i]=s; fb_full=1; }
    }
}
static const uint8_t *tcf_font(unsigned large)
{
    if (!tcf.course) return 0;
    const uint8_t *table=tcf.course+tc_u16(tcf.course+4);
    return table+tc_u16(table+(large?6:4));
}
static unsigned tcf_width(const uint8_t *f,const char *s,unsigned n)
{
    unsigned w=0;
    for (unsigned i=0;i<n;i++) w+=f[6+8*((uint8_t)s[i]-32)+4];
    return w;
}
static void tcf_text(int center,int y,unsigned large,const char *s,unsigned n)
{
    const uint8_t *f=tcf_font(large);
    int x=center-(int)tcf_width(f,s,n)/2;
    unsigned depth=f[5],mask=(1u<<depth)-1;
    for (unsigned j=0;j<n;j++) {
        const uint8_t *g=f+6+8*((uint8_t)s[j]-32), *bits=f+6+8*f[0]+tc_u16(g+6);
        for (unsigned i=0;i<(unsigned)g[0]*g[1];i++) {
            unsigned q=i*depth,a=((unsigned)bits[q/8]<<8|bits[q/8+1])>>(16-depth-(q&7));
            unsigned v=a&mask;
            if (v) fb_pset(x+(int8_t)g[2]+i%g[0],y+(int8_t)g[3]-f[4]+i/g[0],(large?8:0)+v);
        }
        x+=g[4];
    }
}
static void tcf_frame(unsigned x,unsigned y,unsigned w,unsigned h,int fill)
{
    /* Same three-pixel rounded corners and one-pixel ring as the SLOOP lesson player. */
    unsigned amount=fill<0?-fill:fill,columns=w>2?amount*(w-2)/255:0,start=fill<0?w-1-columns:1;
    static const uint8_t other_corner[9]={0,22,7,22,30,31,7,31,0};
    for (unsigned row=0;row<h;row++) for (unsigned col=0;col<w;col++) {
        unsigned dx=col<w-1-col?col:w-1-col,dy=row<h-1-row?row:h-1-row;
        unsigned inked=amount==255 || (col>=start && col<start+columns);
        if (dx<3 && dy<3) fb_pset(x+col,y+row,inked?21+dy*3+dx:columns?other_corner[dy*3+dx]:12+dy*3+dx);
        else if (!dx || !dy) fb_pset(x+col,y+row,7);
        else if (inked && x+col<240 && y+row<240) fb[(y+row)*240+x+col]^=32;
    }
}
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
static void tcf_scene(const uint8_t *p,unsigned size)
{
    const uint8_t *end=p+size;
    p+=tc_scene_header_size(p);
    while (p<end) {
        unsigned tag=*p++,x=*p++,y=*p++;
        if (tag<TC_RECT) { unsigned n=tag&63; tcf_text(x,y,tag>>6,(const char *)p,n); p+=n; }
        else {
            unsigned w=*p++,h=*p++;
            if (tag==TC_RECT) fb_rect(x,y,w,h,7);
            else tcf_frame(x,y,w,h,tcf_control_fill(tag));
        }
    }
}
static void tcf_center(int y,const char *s)
{
    if (tcf.course) tcf_text(120,y,0,s,str_len(s));
    else fb_text_c(&CF_FONT_UI,120,y,s,7,1);
}
static void tcf_choice(unsigned right,const char *label)
{
    const char *name=right?"OCT+":"OCT-";
    const uint8_t *f=tcf_font(0);
    unsigned w=f?tcf_width(f,name,4):(unsigned)fb_text_w(&CF_FONT_UI,name,1);
    unsigned cap=f?f[3]:14,x=right?220-w:12;
    if (f) {
        tcf_text(x+4+w/2,192,0,name,4);
        unsigned n=str_len(label),lw=tcf_width(f,label,n);
        tcf_text(right?228-lw/2:12+lw/2,216,0,label,n);
    } else {
        fb_text(&CF_FONT_UI,x+4,192,name,7,1);
        if (right) fb_text_r(&CF_FONT_UI,228,216,label,7,1);
        else fb_text(&CF_FONT_UI,12,216,label,7,1);
    }
    tcf_frame(x,188,w+8,cap+8,0);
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
static uint16_t tcf_pixel(unsigned y,unsigned color)
{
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
