/* SPDX-License-Identifier: GPL-3.0-only
 * TATER: a small CoralFlower fit, using the universal card reader and matcher.
 * Included after cf_backup.c; all interpretation and flash writes run in the foreground. */
#include "../player/course.h"
#include "../player/gesture.h"
#define TCF_BASE 0xA4000u
#define TCF_SIZE 0xD000u
#define TCF_PROGRESS 0xB1000u
#define TCF_HEAD 64u
#define TCF_IDENT "CF8.0.1-TATER"
#define TCF_CMD 90u
enum { TCF_CLOSED, TCF_WELCOME, TCF_STEP, TCF_DONE };
/* Larger state belongs in the existing pool, not the nearly full ordinary RAM. */
static struct {
    const uint8_t *course, *record, *checks;
    uint32_t length, pos, serial, lost, captured, forwarded, pending_ms, buttons;
    uint16_t flat, revision, progress_at;
    uint8_t view, mounted, transfer, prepared, painted, armed, evidence, released;
    uint8_t lesson, step, read, write, overflow, page, arp, error, menu_down;
    cf_chord_cfg_t saved;
    tc_gesture gesture;
    struct { uint16_t rev; uint8_t id, down; } events[32];
    uint8_t header[TCF_HEAD], chunk[256];
} tcf __attribute__((section(".pool"), aligned(4)));

static const uint8_t *tcf_flash(uint32_t off)
{
#ifdef CF_EMU
    return emu_flash + off;
#else
    return (const uint8_t *)FL_XIP(off);
#endif
}
static int tcf_busy(void) { return tcf.prepared || tcf.transfer; }
static int tcf_header_ok(const uint8_t *h)
{
    uint32_t n = tc_u32(h+24), c = tc_u32(h+32), checks = tc_u32(h+36);
    if (memcmp(h,"TCF1",4) || h[4]!=1 || h[5]!=TCF_HEAD || h[6] || h[7] ||
        memcmp(h+8, TCF_IDENT, sizeof TCF_IDENT) || h[21] || h[22] || h[23] ||
        n<TCF_HEAD+10 || n>TCF_SIZE || c<10 || c>n-TCF_HEAD ||
        checks!=n-TCF_HEAD-c || checks<1 || checks>127) return 0;
    for (unsigned i=40;i<TCF_HEAD;i++) if (h[i]) return 0;
    return 1;
}
/* A pack must not resemble the update loader's cleanup records at sector tails. */
static int tcf_no_update_record(void)
{
    for (uint32_t off=TCF_BASE;off<TCF_PROGRESS+4096u;off+=4096u) {
        const uint8_t *r=tcf_flash(off+3840u);
        if (tc_u16(r+6)==0x5441u && tc_u16(r)) return 0;
    }
    return 1;
}
static int tcf_payload_ok(const uint8_t *h)
{
    const uint8_t *c=tcf_flash(TCF_BASE+TCF_HEAD);
    uint32_t len=tc_u32(h+32), total=tc_u32(h+24)-TCF_HEAD, n=0;
    if (st_crc32(c,total)!=tc_u32(h+28) || !tc_course_ok(c,len) || !tcf_no_update_record()) return 0;
    /* Initial fit intentionally supports one lesson, cards, OCT+ choices and sounding key taps. */
    if (c[6]!=1) return 0;
    const uint8_t *lesson=tc_lesson(c,1);
    if (lesson[1]!=tc_u32(h+36)) return 0;
    for (unsigned s=1;s<=lesson[1];s++,n++) {
        const uint8_t *r=tc_step(lesson,s);
        uint8_t check=c[len+n];
        if (r[2]!=1 || check>2 || !((r[3]==TC_PRESS && r[4]==1 && r[1]==1 && !check) ||
            (r[3]==TC_TAP && r[1]==0))) return 0;
        if (check==1 && r[4]!=34) return 0; /* BLACK 9 = C#5, physical key 20. */
        if (check==2 && cf_key_is_upper(r[4]-14)) return 0;
        const uint8_t *p=r+6;
        unsigned lines=1,width=0;
        const uint8_t *font=c+tc_u16(c+4)+8;
        for (;*p;p++) {
            if (*p=='\n') { if (width>232) return 0; width=0; lines++; }
            else width+=font[6+8*(*p-32)+4];
        }
        if (lines>5 || width>232) return 0;
    }
    return 1;
}
static int tcf_program(uint32_t off,const uint8_t *p,uint32_t n)
{
    if (off<TCF_BASE || off>TCF_PROGRESS+4096u || n>TCF_PROGRESS+4096u-off) return -1;
    while (n) {
        uint32_t k=256u-(off&255u); if (k>n) k=n;
        if (st_prog(off,p,k) || memcmp(tcf_flash(off),p,k)) return -1;
        off+=k; p+=k; n-=k;
    }
    return 0;
}
static void tcf_mount(void)
{
    const uint8_t *h=tcf_flash(TCF_BASE);
    tcf.mounted=0; tcf.course=tcf.record=tcf.checks=0;
    if (!flash_ok || !tcf_header_ok(h) || !tcf_payload_ok(h)) return;
    tcf.course=h+TCF_HEAD; tcf.checks=tcf.course+tc_u32(h+32); tcf.mounted=1;
    tcf.progress_at=0;
    /* Progress is a completion log, outside the immutable CRC. Never write in the scanned tail. */
    while (tcf.progress_at<3840 && tcf_flash(TCF_PROGRESS)[tcf.progress_at]!=255) tcf.progress_at++;
}
static void tcf_new_step(void)
{
    tcf.record=tc_step(tc_lesson(tcf.course,1),tcf.step);
    tcf.flat=tcf.step-1; tcf.revision++; tcf.painted=0; tcf.armed=0;
    tcf.evidence=tcf.released=0; tcf.read=tcf.write=0;
    memset(&tcf.gesture,0,sizeof tcf.gesture);
    tcf.serial=cf_sn.out.serial; tcf.lost=cf_evq_lost;
}
static void tcf_exit(void)
{
    if (tcf.prepared) {
        /* Events are ordered with existing note releases; a panic also clears temporary Lock/HOLD. */
        cf_post(CFE_PANIC,0,0,0);
        cs.chord=tcf.saved; cu.arp_on=tcf.arp; cu.scr=tcf.page;
        cf_send_config();
    }
    tcf.prepared=0; tcf.view=TCF_CLOSED; tcf.record=0; tcf.revision++;
    tcf.read=tcf.write=0; tcf.painted=0; fb_full=1;
}
static void tcf_start(void)
{
    if (!tcf.mounted || cr_safe || cfs_restore_lock || cu.keys || cf_sn.running ||
        cf_sn.sq_on || cf_sn.dm_on || cf_sn.sq_rec!=255 || cf_sn.out.sounding) { tcf.error=1; return; }
    st_async_drain();
    tcf.saved=cs.chord; tcf.page=cu.scr; tcf.arp=cu.arp_on;
    tcf.prepared=1; tcf.error=0;
    cf_chord_defaults(&cs.chord); cu.arp_on=0; cu.scr=SCR_HOME;
    cf_post(CFE_PANIC,0,0,0); cf_send_config();
    tcf.view=TCF_STEP; tcf.lesson=1; tcf.step=1; tcf_new_step();
}
static void tcf_init(void) { tcf_mount(); tcf.view=TCF_WELCOME; }
static void tcf_enqueue(unsigned id,int down)
{
    if (!tcf.painted || !tcf.armed || tcf.view!=TCF_STEP) return;
    if ((uint8_t)(tcf.write-tcf.read)>=32) { tcf.overflow=1; return; }
    unsigned at=tcf.write++ & 31u;
    tcf.events[at].id=(uint8_t)id; tcf.events[at].down=(uint8_t)down;
    tcf.events[at].rev=tcf.revision;
}
static int tcf_key(unsigned key,int down)
{
    uint32_t bit=1u<<key;
    if (down) {
        int take=tcf.transfer || (tcf.view && !(tcf.view==TCF_STEP && tcf.record && tcf.record[3]==TC_TAP));
        if (take) tcf.captured|=bit; else tcf.forwarded|=bit;
    }
    int take=(tcf.captured&bit)!=0;
    if (!take) tcf_enqueue(14+key,down);
    if (!down) { tcf.captured&=~bit; tcf.forwarded&=~bit; }
    return take;
}
static int tcf_controls(uint32_t pr,uint32_t rel)
{
    /* The upstream native HAL reports presses only; retain levels to observe releases in both paths. */
    rel |= (tcf.buttons & ~fm1_in.buttons) | (pr & ~fm1_in.buttons);
    tcf.buttons=fm1_in.buttons;
    if (!tcf.view && !tcf.transfer) return 0;
    /* Consume encoders while a card owns the controls; MASTER remains the physical volume. */
    for (unsigned e=0;e<NE;e++) (void)panel_enc(e);
    uint32_t minus=1u<<panel.btn[B_OCTDN], plus=1u<<panel.btn[B_OCTUP];
    if (tcf.transfer) return 1;
    if (pr&minus) { tcf_exit(); return 1; }
    if (tcf.view!=TCF_STEP && (pr&plus) && tcf.painted) tcf.menu_down=1;
    if (tcf.view==TCF_WELCOME && (rel&plus) && tcf.menu_down) { tcf.menu_down=0; tcf_start(); }
    else if (tcf.view==TCF_DONE && (rel&plus) && tcf.menu_down) { tcf.menu_down=0; tcf_exit(); tcf.view=TCF_WELCOME; }
    else if (tcf.view==TCF_STEP) {
        if (pr&plus) tcf_enqueue(1,1);
        if (rel&plus) tcf_enqueue(1,0);
    }
    return 1;
}
static void tcf_tick(void)
{
    if (tcf.transfer && fm1_ms-tcf.pending_ms>15000u) {
        tcf.transfer=0; tcf_mount(); tcf.view=TCF_WELCOME; tcf.painted=0;
    }
    if (tcf.view!=TCF_STEP || !tcf.record) return;
    if (tcf.overflow || cf_evq_lost!=tcf.lost) {
        tcf.overflow=0; tcf_new_step(); return;
    }
    if (!tcf.armed && tcf.painted && !cu.keys && !fm1_in.buttons) tcf.armed=1;
    while (tcf.read!=tcf.write) {
        unsigned at=tcf.read++ & 31u;
        if (tcf.events[at].rev!=tcf.revision) continue;
        if (tcf.events[at].down && tcf.events[at].id==tcf.record[4]) tcf.evidence=tcf.released=0;
        if (tc_feed(&tcf.gesture,tcf.record,tcf.events[at].id,tcf.events[at].down?1:-1)) tcf.released=1;
    }
    unsigned check=tcf.checks[tcf.flat];
    if (!check) tcf.evidence=1;
    else if (tcf.gesture.down) {
        const cf_chord_out_t *o=&cf_sn.out;
        if (check==1 && o->buttons==(1u<<8)) tcf.evidence=1;
        if (check==2 && !o->single && o->sounding && o->type==CF_T_MAJ && o->n>=3 &&
            o->root_note==cf_key_root_note(&cs.chord,tcf.record[4]-14) &&
            o->serial!=tcf.serial && (cu.pkeys&(1u<<(tcf.record[4]-14)))) tcf.evidence=1;
    }
    if (tcf.evidence && tcf.released) {
        if (tcf.step<tc_lesson(tcf.course,1)[1]) { tcf.step++; tcf_new_step(); }
        else {
            tcf.view=TCF_DONE; tcf.record=0; tcf.revision++; tcf.painted=0;
            if (tcf.progress_at<3840) {
                uint8_t done=1;
                st_async_drain();
                if (!tcf_program(TCF_PROGRESS+tcf.progress_at,&done,1)) tcf.progress_at++;
            }
        }
    }
    /* Overlay only the prompted light; stock lights remain underneath. */
    if (tcf.record && ((fm1_ms/350u)&1u)) {
        unsigned id=tcf.record[4];
        cf_led(fm1_led,id<14?panel.btn[id==1?B_OCTUP:B_OCTDN]:id,1);
    }
}
static const uint8_t *tcf_font(void)
{ return tcf.course ? tcf.course+tc_u16(tcf.course+4)+8 : 0; }
static unsigned tcf_width(const char *s)
{
    const uint8_t *f=tcf_font(); unsigned w=0;
    for (;*s && *s!='\n';s++) w+=f[6+8*((uint8_t)*s-32)+4];
    return w;
}
static void tcf_text(int x,int y,const char *s)
{
    const uint8_t *f=tcf_font();
    if (!f) { fb_text(&CF_FONT_UI,x,y,s,FL_INK,1); return; }
    for (;*s && *s!='\n';s++) {
        const uint8_t *g=f+6+8*((uint8_t)*s-32), *bits=f+6+8*95+tc_u16(g+6);
        for (unsigned i=0;i<(unsigned)g[0]*g[1];i++) {
            unsigned q=i*3, a=((unsigned)bits[q/8]<<8 | bits[q/8+1]) >> (13-(q&7));
            unsigned v=a&7u;
            if (v>=2) fb_pset(x+(int8_t)g[2]+i%g[0],y+(int8_t)g[3]+i/g[0],v>=6?FL_INK:v>=4?FL_INK2:FL_INK3);
        }
        x+=g[4];
    }
}
static void tcf_center(int y,const char *s)
{
    if (tcf_font()) tcf_text((240-(int)tcf_width(s))/2,y,s);
    else fb_text_c(&CF_FONT_UI,120,y,s,FL_INK,1);
}
static int tcf_draw(void)
{
    if (!tcf.view && !tcf.transfer) return 0;
    fb_unclip(); fb_fill(FL_BG);
    fb_text_c(&CF_FONT_UI,120,8,"TATER / CoralFlower 8.0.1",FL_INK2,1);
    if (tcf.transfer) { tcf_center(90,"Loading lessons..."); return 1; }
    if (tcf.view==TCF_WELCOME) {
        tcf_center(45,"Play a major chord");
        tcf_center(78,tcf.mounted?(tcf.progress_at?"Completed. Try again?":"Ready for a lesson?"):"No lessons loaded.");
        tcf_center(110,tcf.error?"Stop music. Release keys.":"CoralFlower / ChoralRoot");
        tcf_center(136,"Felucca / Teachie Beachie");
        tcf_center(165,tcf.mounted?"OCT+ Start lesson":"Send a pack over USB.");
    } else if (tcf.view==TCF_DONE) {
        tcf_center(55,"Lesson complete!");
        tcf_center(90,"You played a major chord.");
        tcf_center(140,"OCT+ Lesson start");
    } else if (tcf.record) {
        const char *s=(const char *)tcf.record+6; int y=45;
        while (*s) { tcf_center(y,s); while (*s && *s!='\n') s++; if (*s) s++; y+=26; }
        tcf_center(185,tcf.record[3]==TC_PRESS?"OCT+ Next":"Follow the blinking key.");
    }
    tcf_center(215,"OCT- Just play");
    return 1;
}
static void tcf_painted(void) { tcf.painted=1; }

/* Existing USB SysEx envelope 7D 46 4C, command 90, then TCF1 and operation.
 * 0 discovery, 1 BEGIN+64-byte pack7 header, 2 WRITE+u32 position+pack7 data,
 * 3 COMMIT, 4 ABORT. Reply echoes operation, status, identity, position and view.
 * A committed header is always last. An interrupted replacement is unavailable. */
static int tcf_wire(const uint8_t *f,uint32_t n)
{
    if (n<4 || f[0]!=0x7d || f[1]!=0x46 || f[2]!=0x4c || f[3]!=TCF_CMD) return 0;
    uint32_t op=n>=9?f[8]:127, rc=1;
    if (n<9 || memcmp(f+4,"TCF1",4)) goto reply;
    if (op==0 && n==9) rc=0;
    else if (op==4 && n==9) {
        if (tcf.transfer) { tcf.transfer=0; tcf_mount(); tcf.view=TCF_WELCOME; tcf.painted=0; }
        rc=0;
    }
    else if (op==1) {
        if (tcf.prepared || cu.keys || fm1_in.buttons || cf_sn.out.sounding || cf_sn.running ||
            cf_sn.sq_on || cf_sn.dm_on || cf_sn.sq_rec!=255 || cr_safe || cfs_restore_lock) { rc=2; goto reply; }
        if (crb_unpack(f+9,n-9,tcf.header,TCF_HEAD)!=TCF_HEAD || !tcf_header_ok(tcf.header)) goto reply;
        tcf.transfer=1; tcf.mounted=0; tcf.course=tcf.record=0;
        tcf.length=tc_u32(tcf.header+24); tcf.pos=TCF_HEAD; tcf.pending_ms=fm1_ms;
        st_async_drain();
        for (uint32_t off=TCF_BASE;off<TCF_PROGRESS+4096u;off+=4096u)
            if (st_erase(off)) { tcf.transfer=0; rc=3; goto reply; }
        rc=0;
    } else if (op==2 && tcf.transfer && n>=15 && f[13]<=15) {
        uint32_t off=crb_r32(f+9), k=crb_unpack(f+14,n-14,tcf.chunk,256);
        if (!k || off!=tcf.pos || off>tcf.length || k>tcf.length-off) goto reply;
        if (tcf_program(TCF_BASE+off,tcf.chunk,k)) { rc=3; goto reply; }
        tcf.pos+=k; tcf.pending_ms=fm1_ms; rc=0;
    } else if (op==3 && n==9 && tcf.transfer && tcf.pos==tcf.length) {
        if (!tcf_payload_ok(tcf.header)) { rc=4; goto reply; }
        if (tcf_program(TCF_BASE,tcf.header,TCF_HEAD)) { rc=3; goto reply; }
        tcf.transfer=0; tcf_mount(); tcf.view=TCF_WELCOME; tcf.error=0; tcf.painted=0;
        rc=tcf.mounted?0:4;
    }
reply:
    crb_n=5; crb_b(op); crb_b(rc);
    for (unsigned i=0;i<sizeof TCF_IDENT;i++) crb_b(TCF_IDENT[i]);
    crb_u32(tcf.pos); crb_b(tcf.view); crb_b(tcf.step); crb_b(tcf.mounted);
    crb_send(TCF_CMD,5);
    return 1;
}
