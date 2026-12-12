/* SPDX-License-Identifier: GPL-3.0-only
 * C4 header-last transfer and two-sector progress journal, all within the
 * previously allocated 0xA4000..0xB1FFF TATER region. */
#define TCF4_BASE 0xA4000u
#define TCF4_SIZE 0xC000u
#define TCF4_LOG_A 0xB0000u
#define TCF4_LOG_B 0xB1000u
#define TCF4_END 0xB2000u
#define TCF4_HEAD 64u
#define TCF4_IDENT "CF8.0.1-TATER"
static const uint8_t *tcf4_flash(uint32_t off)
{
#ifdef CF_EMU
    return emu_flash+off;
#else
    return (const uint8_t *)FL_XIP(off);
#endif
}
static void tcf4_w32(uint8_t *p,uint32_t value)
{ for (unsigned i=0;i<4;i++) p[i]=(uint8_t)(value>>(8*i)); }
static int tcf4_program(uint32_t off,const uint8_t *p,unsigned n)
{
    if (off<TCF4_BASE || off>TCF4_END || n>TCF4_END-off) return -1;
    while (n) {
        unsigned k=256u-(off&255u); if (k>n) k=n;
        if (st_prog(off,p,k) || memcmp(tcf4_flash(off),p,k)) return -1;
        off+=k; p+=k; n-=k;
    }
    return 0;
}
static int tcf4_header_ok(const uint8_t *p)
{
    unsigned n=tc_u32(p+24);
    if (memcmp(p,"TCF4\1\100\0\0",8) || memcmp(p+8,TCF4_IDENT,sizeof TCF4_IDENT) ||
        p[21] || p[22] || p[23] || n<TCF4_HEAD+12 || n>TCF4_SIZE ||
        (tc_u32(p+32)!=1 && tc_u32(p+32)!=2) || tc_u32(p+36)!=st_crc32(p,36)) return 0;
    for (unsigned i=40;i<64;i++) if (p[i]) return 0;
    return 1;
}
static int tcf4_loader_safe(void)
{
    for (unsigned off=TCF4_BASE;off<TCF4_END;off+=4096) {
        const uint8_t *p=tcf4_flash(off+3840);
        if (tc_u16(p+6)==0x5441u && tc_u16(p)) return 0;
    }
    return 1;
}
static int tcf4_payload_ok(const uint8_t *h)
{
    const uint8_t *p=tcf4_flash(TCF4_BASE+TCF4_HEAD);
    unsigned n=tc_u32(h+24)-TCF4_HEAD;
    return st_crc32(p,n)==tc_u32(h+28) && cf4_ui_image_ok(p,n,tc_u32(h+32)) && tcf4_loader_safe();
}
static int tcf4_blank(const uint8_t *p,unsigned n)
{ while (n--) if (*p++!=255) return 0; return 1; }
static int tcf4_progress_ok(const uint8_t *p)
{
    if (memcmp(p+28,"CPG1",4) || tc_u32(p)!=tcf.pack_crc || tc_u32(p+4)!=tcf.pack_length ||
        !tc_u32(p+8) || !p[20] || p[20]>tcf.course[6] || p[21] || p[22] || p[23] ||
        tc_u32(p+24)!=st_crc32(p,24)) return 0;
    uint64_t completed=tc_u32(p+12)|((uint64_t)tc_u32(p+16)<<32);
    return !(completed>>tcf.course[6]); /* C4 has at most 63 lessons. */
}
static void tcf4_read_progress(void)
{
    tcf.progress_seq=0; tcf.progress_bank=0; tcf.progress_at=0;
    tcf.lesson=1; tcf.completed_low=tcf.completed_high=0;
    for (unsigned bank=0;bank<2;bank++) for (unsigned at=0;at<3840;at+=32) {
        const uint8_t *p=tcf4_flash(TCF4_LOG_A+4096*bank+at);
        if (tcf4_progress_ok(p) && (!tcf.progress_seq || (int32_t)(tc_u32(p+8)-tcf.progress_seq)>0)) {
            tcf.progress_seq=tc_u32(p+8); tcf.progress_bank=bank;
            tcf.lesson=p[20]; tcf.completed_low=tc_u32(p+12); tcf.completed_high=tc_u32(p+16);
        }
    }
    /* Do not try to overwrite a torn record, even if its commit is missing. */
    for (unsigned at=0;at<3840;at+=32)
        if (!tcf4_blank(tcf4_flash(TCF4_LOG_A+4096*tcf.progress_bank+at),32)) tcf.progress_at=at+32;
    tcf.saved_lesson=tcf.lesson; tcf.saved_low=tcf.completed_low; tcf.saved_high=tcf.completed_high;
}
static void tcf4_save_progress(void)
{
    if (!tcf.mounted || tcf.transfer || tcf.storage_error || !tcf.course ||
        (tcf.lesson==tcf.saved_lesson && tcf.completed_low==tcf.saved_low && tcf.completed_high==tcf.saved_high)) return;
    uint8_t p[32]={0};
    unsigned bank=tcf.progress_bank, at=tcf.progress_at;
    st_async_drain();
    if (at==3840) {
        bank^=1; at=0;
        /* Keep the current bank intact until the replacement record commits. */
        if (st_erase(TCF4_LOG_A+4096*bank)) { tcf.storage_error=1; return; }
    }
    uint32_t seq=tcf.progress_seq+1; if (!seq) seq=1;
    tcf4_w32(p,tcf.pack_crc); tcf4_w32(p+4,tcf.pack_length); tcf4_w32(p+8,seq);
    tcf4_w32(p+12,tcf.completed_low); tcf4_w32(p+16,tcf.completed_high); p[20]=tcf.lesson;
    tcf4_w32(p+24,st_crc32(p,24)); memcpy(p+28,"CPG1",4);
    /* Reserve the slot on failure too. Never repair a partially programmed NOR word. */
    tcf.progress_bank=bank; tcf.progress_at=at+32;
    if (tcf4_program(TCF4_LOG_A+4096*bank+at,p,28) ||
        tcf4_program(TCF4_LOG_A+4096*bank+at+28,p+28,4)) { tcf.storage_error=1; return; }
    tcf.progress_seq=seq; tcf.saved_lesson=tcf.lesson;
    tcf.saved_low=tcf.completed_low; tcf.saved_high=tcf.completed_high; tcf.storage_error=0;
}
static void tcf4_mount(void)
{
    tcf.host_epoch++; tcf.host_token=0;
    tcf.mounted=0; tcf.course=tcf.bank=0; cf4_close(&tcf.engine);
    tcf.lesson=1; tcf.completed_low=tcf.completed_high=0;
    const uint8_t *h=tcf4_flash(TCF4_BASE);
    if (!flash_ok || !tcf4_header_ok(h) || !tcf4_payload_ok(h)) return;
    if (!tcf_mount_c4(h+TCF4_HEAD,tc_u32(h+24)-TCF4_HEAD)) return;
    tcf.pack_crc=tc_u32(h+28); tcf.pack_length=tc_u32(h+24); tcf.mounted=1;
    tcf4_read_progress();
}
static void tcf4_abort(void)
{
    if (!tcf.transfer) return; /* A refused BEGIN/ABORT must preserve the live lesson. */
    tcf.transfer=0; tcf4_mount(); tcf_view(TCF_WELCOME);
}
#include "host.h"
/* TCF4 marker and schema 1 are discovered before BEGIN. Reply is deliberately
 * different from TC1: marker/version/fit identity precede transfer status. */
static int tcf_wire(const uint8_t *f,uint32_t n)
{
    if (n<4 || f[0]!=0x7d || f[1]!=0x46 || f[2]!=0x4c || f[3]!=90) return 0;
    if (n>=8 && !memcmp(f+4,"TCH4",4)) return tcf_host_wire(f,n);
    unsigned op=n>=9?f[8]:127, rc=1;
    if (n<9 || memcmp(f+4,"TCF4",4)) goto reply;
    /* Op 5 is a read-only collection probe. Keep the old op 0 reply. */
    if ((!op || op==5) && n==9) rc=0;
    else if (op==4 && n==9) { tcf4_abort(); rc=0; }
    else if (op==1) {
        if (tcf.prepared || tcf.view==TCF_SAVING || tcf.transfer || cu.keys || fm1_in.buttons || cf_sn.out.sounding || cf_sn.arp_latched ||
            cf_sn.running || cf_sn.sq_on || cf_sn.dm_on || cf_sn.sq_rec!=255 || cr_safe || cfs_restore_lock) { rc=2; goto reply; }
        if (crb_unpack(f+9,n-9,tcf.header,64)!=64 || !tcf4_header_ok(tcf.header)) goto reply;
        tcf.transfer=1; tcf.storage_error=0; tcf.mounted=0; tcf.course=tcf.bank=0; cf4_close(&tcf.engine);
        tcf.length=tc_u32(tcf.header+24); tcf.pos=64; tcf.pending_ms=fm1_ms;
        tcf_view(TCF_WELCOME); st_async_drain();
        for (unsigned off=TCF4_BASE;off<TCF4_END;off+=4096)
            if (st_erase(off)) { tcf.transfer=0; tcf.storage_error=1; rc=3; goto reply; }
        rc=0;
    } else if (op==2 && tcf.transfer && n>=15 && f[13]<=15) {
        unsigned off=crb_r32(f+9), k=crb_unpack(f+14,n-14,tcf.chunk,256);
        if (!k || off!=tcf.pos || off>tcf.length || k>tcf.length-off) goto reply;
        if (tcf4_program(TCF4_BASE+off,tcf.chunk,k)) { rc=3; goto reply; }
        tcf.pos+=k; tcf.pending_ms=fm1_ms; rc=0;
    } else if (op==3 && n==9 && tcf.transfer && tcf.pos==tcf.length) {
        if (!tcf4_payload_ok(tcf.header)) { rc=4; goto reply; }
        /* Magic last, even within the header: torn headers cannot mount. */
        if (tcf4_program(TCF4_BASE+4,tcf.header+4,60) || tcf4_program(TCF4_BASE,tcf.header,4)) { rc=3; goto reply; }
        tcf.transfer=0; tcf4_mount(); tcf_view(TCF_WELCOME); rc=tcf.mounted?0:4;
    }
reply:
    crb_n=5; crb_b(op); crb_b(rc);
    for (unsigned i=0;i<4;i++) crb_b("TCF4"[i]); crb_b(op==5?5:1);
    for (unsigned i=0;i<sizeof TCF4_IDENT;i++) crb_b(TCF4_IDENT[i]);
    crb_u32(tcf.pos); crb_b(tcf.mounted); crb_b(tcf.lesson); crb_b(tcf.transfer);
    crb_send(90,5); return 1;
}
