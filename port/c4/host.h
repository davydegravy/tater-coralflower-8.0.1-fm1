/* SPDX-License-Identifier: GPL-3.0-only
 * Foreground TCH4 protocol. Only installed records run. No USB gesture injection.
 * The owner refreshes a five-second lease. Inspection alone never renews it. */
enum { TCH_STATUS, TCH_START, TCH_PING, TCH_NEXT, TCH_RETRY, TCH_END };
static void tcf_host_end(void)
{
    if (!tcf_session.valid) {
        /* Entry is still waiting on native work. Nothing was captured or changed. */
        tcf.engine.host=0; tcf.prepared=0; tcf_view(TCF_LIST);
    } else tcf_leave(TCF_LIST);
}
static void tcf_host_expire(void)
{
    if (tcf.engine.host && fm1_ms-tcf.host_ms>=5000u) tcf_host_end();
}
static unsigned tcf_host_command(const uint8_t *f,unsigned n,unsigned op)
{
    if (n<10 || f[9]!=1 || op>TCH_END) return 1;
    if (op==TCH_STATUS) return n==10?0:1;
    if (n!=37) return 1;
    for (unsigned i=10;i<n;i++) if (f[i]>127) return 1;
    if (f[14]>15 || f[19]>15 || f[24]>15 || f[29]>15 || f[36]>15) return 1;
    if (!tcf.mounted || tcf.transfer || !tcf.course || crb_r32(f+10)!=tcf.pack_crc ||
        crb_r32(f+15)!=tcf.pack_length || crb_r32(f+20)!=tcf.host_epoch) return 3;
    uint32_t token=crb_r32(f+25),revision=crb_r32(f+32);
    unsigned lesson=f[30],step=f[31];
    if (!token || !lesson || lesson>tcf.course[6]) return 1;
    cf4_engine *e=&tcf.engine;
    if (op==TCH_START) {
        if (tcf.prepared || fm1_in.notes || fm1_in.buttons ||
            (tcf.view!=TCF_WELCOME && tcf.view!=TCF_LIST && tcf.view!=TCF_DONE)) return 2;
        if (step || revision!=e->revision) return 3;
        unsigned old=tcf.lesson;
        tcf.lesson=lesson; tcf_start();
        if (!tcf.prepared) { tcf.lesson=old; return 2; }
        if (tcf.bank) {
            /* A host can start a lesson outside the current panel filter. */
            tc_menu_init(&tcf.browse);
            tc_menu_press(&tcf.browse,tcf.bank,tcf.course[6],lesson,0);
        }
        tcf.host_epoch++; tcf.host_token=token; e->host=1;
    } else {
        if (!e->host || token!=tcf.host_token || lesson!=tcf.lesson) return 3;
        if (op==TCH_PING || op==TCH_END) {
            if (step || revision) return 1;
            if (op==TCH_END) { tcf_host_end(); return 0; }
        } else {
            if (tcf.view!=TCF_STEP || !e->record || step!=e->step+1u || revision!=e->revision) return 3;
            if (op==TCH_NEXT) {
                if (!cf4_host_next(e,revision,tcf_clock())) return 2;
                tcf_reset_prompt();
            } else {
                if (tcf.take || e->phase==CF4_PAINT || e->phase==CF4_APPLY) return 2;
                tcf_present(e->step);
            }
        }
    }
    tcf.host_ms=fm1_ms;
    return 0;
}
static int tcf_host_wire(const uint8_t *f,unsigned n)
{
    tcf_host_expire();
    unsigned op=n>8?f[8]:127, rc=tcf_host_command(f,n,op);
    crb_n=5; crb_b(op); crb_b(rc);
    for (unsigned i=0;i<4;i++) crb_b("TCH4"[i]);
    crb_b(1);
    for (unsigned i=0;i<sizeof TCF4_IDENT;i++) crb_b(TCF4_IDENT[i]);
    crb_u32(tcf.mounted?tcf.pack_crc:0); crb_u32(tcf.mounted?tcf.pack_length:0);
    crb_u32(tcf.host_epoch); crb_u32(tcf.host_token);
    crb_b(tcf.lesson); crb_b(tcf.engine.record?tcf.engine.step+1u:0); crb_u32(tcf.engine.revision);
    crb_b(tcf.view); crb_b(tcf.engine.phase); crb_b(tcf.engine.host);
    crb_send(90,5); return 1;
}
