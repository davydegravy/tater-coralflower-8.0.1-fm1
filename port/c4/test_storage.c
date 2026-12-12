/* SPDX-License-Identifier: GPL-3.0-only
 * Real native SysEx dispatcher/NOR tests. Cut-point tests reconstruct power-loss
 * flash images; they do not model electrical timing or a physical USB cable. */
#define TATER_C4_EXPERIMENTAL 1
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
#include <unistd.h>
static uint8_t pack[TCF4_SIZE], outside[0x100000];
static unsigned pack_size;
static unsigned send_marker(const char *marker,unsigned op,const uint8_t *p,unsigned size,unsigned offset)
{
    uint8_t frame[400]={0x7d,0x46,0x4c,90}; unsigned n=9;
    memcpy(frame+4,marker,4); frame[8]=op;
    if (op==2) for (unsigned i=0;i<5;i++) frame[n++]=(offset>>(7*i))&127;
    for (unsigned at=0;at<size;) {
        unsigned k=size-at<7?size-at:7,m=n++; frame[m]=0;
        for (unsigned i=0;i<k;i++) { frame[m]|=(p[at+i]>>7)<<i; frame[n++]=p[at+i]&127; }
        at+=k;
    }
    assert(crb_handle(frame,n)); assert(CRB_OUT[5]==op);
    return CRB_OUT[6];
}
static unsigned test_send(unsigned op,const uint8_t *p,unsigned size,unsigned offset)
{ return send_marker("TCF4",op,p,size,offset); }
static void payload(void)
{
    for (unsigned at=64;at<pack_size;at+=256) {
        unsigned n=pack_size-at<256?pack_size-at:256;
        assert(!test_send(2,pack+at,n,at));
    }
}
static void upload(void)
{ assert(!test_send(1,pack,64,0)); payload(); assert(!test_send(3,0,0,0) && tcf.mounted); }
static void save(const char *path)
{
    FILE *f=fopen(path,"wb"); assert(f);
    assert(fwrite(web_flash(),1,web_flash_size(),f)==web_flash_size()); fclose(f);
}
static void button(unsigned role)
{ web_buttons(1u<<role); web_step(80); web_buttons(0); web_step(150);     for (unsigned i=0;i<300 && (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE);i++) web_step(10);
}
static void key(unsigned k)
{ web_keys(1u<<k); web_step(100); web_keys(0); web_step(150); }
static void complete_lesson(void)
{
    web_step(300); button(B_OCTUP); button(B_OCTUP); assert(tcf.prepared);
    unsigned step=tcf.engine.step;
    assert(test_send(1,pack,64,0)==2); assert(!test_send(4,0,0,0)); /* refused begin must not abort practice */
    assert(tcf.prepared && tcf.engine.step==step);
    button(B_OCTUP); key(20); key(7); web_enc(EMU_E_K2,2); web_step(180);
    button(B_OCTUP); button(B_OCTUP); assert(tcf.view==TCF_DONE && (tcf.completed_low&1));
}
static void rpc(void)
{
    FILE *output=fdopen(dup(STDOUT_FILENO),"wb"); assert(output);
    fflush(stdout); assert(dup2(STDERR_FILENO,STDOUT_FILENO)>=0);
    web_boot(); web_step(2000);
    uint8_t size[4],frame[400];
    while (fread(size,1,4,stdin)==4) {
        unsigned n=tc_u32(size); assert(n<=sizeof frame && fread(frame,1,n,stdin)==n);
        /* Pipe-only simulator commands, never exposed through crb_handle. */
        if (n==5 && frame[0]==255) {
            unsigned id=frame[2], amount=tc_u16(frame+3);
            switch (frame[1]) {
            case 0: web_step(amount); break;
            case 1: assert(id<14); button(tcf_button_map[id]); break;
            case 2: assert(id<27); key(id); break;
            case 3: assert(id<4); web_enc(EMU_E_K1+id,(int16_t)amount); web_step(150); break;
            case 4: assert(id<27); web_keys(amount?1u<<id:0); web_step(80); break;
            case 5: {
                /* Same published roles as the author walk, using physical inputs. */
                static const uint8_t roles[]={EMU_E_SELECT,EMU_E_ALGO,EMU_E_K1,EMU_E_K2,EMU_E_K3,EMU_E_K4,EMU_E_PRESETS};
                assert(id<7);
                web_enc(roles[id],(int16_t)amount); web_step(160);
                break;
            }
            default: assert(0);
            }
            uint8_t state[]={tcf.prepared,cf_sn.running,cf_sn.out.sounding,cs.chord.tonic,
                             tcf_session.valid,tcf.completed_low&127u,tcf.demo_owned!=0,cu.scr,
                             cf_snd_pos(0)+1,cf_snd_pos(1)+1,cu.sel_btn,
                             cs.bpm&255,cs.bpm>>8};
            tcf4_w32(size,sizeof state); fwrite(size,1,4,output);
            fwrite(state,1,sizeof state,output); fflush(output); continue;
        }
        assert(crb_handle(frame,n)); unsigned length=crb_n-2;
        tcf4_w32(size,length); fwrite(size,1,4,output); fwrite(CRB_OUT+1,1,length,output); fflush(output);
    }
    assert(tcf.mounted && !tcf.transfer); fclose(output);
}
#include "test_collection.h"
int main(int argc,char **argv)
{
    if (argc==2 && !strcmp(argv[1],"rpc")) { rpc(); return 0; }
    assert(argc==4); FILE *f=fopen(argv[1],"rb"); assert(f);
    pack_size=fread(pack,1,sizeof pack,f); fclose(f);
    if (!strcmp(argv[3],"collection")) { collection_checks(argv[2]); return 0; }
    if (!strcmp(argv[3],"collection-restart")) { collection_restart(argv[2]); return 0; }
    if (!strcmp(argv[3],"resume")) {
        f=fopen(argv[2],"rb"); assert(f);
        assert(fread(web_flash_stage(),1,web_flash_size(),f)==web_flash_size()); fclose(f);
        web_flash_stage_len(web_flash_size()); web_boot(); web_step(2000);
        assert(tcf.mounted && tcf.lesson==2 && tcf.completed_low==1);
        puts("PASS C4 restart: course, selected lesson and completion restored from a separate process"); return 0;
    }
    web_boot(); web_step(2000); memcpy(outside,web_flash(),sizeof outside);
    unsigned dirty=web_flash_dirty();
    assert(!test_send(0,0,0,0)); assert(send_marker("TCF1",1,pack,64,0)==1);
    cf_sn.arp_latched=1; /* simulated busy snapshot at the dispatcher boundary */
    assert(test_send(1,pack,64,0)==2 && !tcf.transfer && web_flash_dirty()==dirty);
    cf_sn.arp_latched=0;
    pack[4]=2; assert(test_send(1,pack,64,0)==1); pack[4]=1;
    pack[8]^=1; assert(test_send(1,pack,64,0)==1); pack[8]^=1;
    assert(web_flash_dirty()==dirty);
    assert(!test_send(1,pack,64,0)); assert(test_send(2,pack+64,128,65)==1);
    assert(!test_send(2,pack+64,128,64)); assert(test_send(3,0,0,0)==1);
    assert(!test_send(4,0,0,0) && !tcf.mounted);
    assert(!test_send(1,pack,64,0)); web_step(15100); assert(!tcf.transfer && !tcf.mounted);
    pack[100]^=1; assert(!test_send(1,pack,64,0)); payload(); assert(test_send(3,0,0,0)==4);
    assert(memcmp(tcf4_flash(TCF4_BASE),"TCF4",4)); assert(!test_send(4,0,0,0)); pack[100]^=1;
    pack[64]^=1;
    tcf4_w32(pack+28,st_crc32(pack+64,pack_size-64)); tcf4_w32(pack+36,st_crc32(pack,36));
    assert(!test_send(1,pack,64,0)); payload(); assert(test_send(3,0,0,0)==4); /* CRC-valid but malformed stream */
    assert(!test_send(4,0,0,0)); pack[64]^=1;
    tcf4_w32(pack+28,st_crc32(pack+64,pack_size-64)); tcf4_w32(pack+36,st_crc32(pack,36));
    assert(tcf4_program(TCF4_BASE-1,pack,1)==-1 && tcf4_program(TCF4_END,pack,1)==-1);
    upload();
    /* Every partial header (body first, magic last) remains unmounted. */
    for (unsigned cut=0;cut<64;cut++) {
        memset(emu_flash+TCF4_BASE,255,64);
        if (cut<=60) memcpy(emu_flash+TCF4_BASE+4,pack+4,cut);
        else { memcpy(emu_flash+TCF4_BASE+4,pack+4,60); memcpy(emu_flash+TCF4_BASE,pack,cut-60); }
        tcf4_mount(); assert(!tcf.mounted);
    }
    memcpy(emu_flash+TCF4_BASE,pack,64); tcf4_mount(); assert(tcf.mounted);
    complete_lesson(); tcf.lesson=2; tcf4_save_progress();
    assert(tcf.progress_seq && tcf.saved_lesson==2);
    /* New journal record: all 32 cut points recover the preceding record. */
    unsigned bank=tcf.progress_bank, at=tcf.progress_at;
    tcf.lesson=1; tcf4_save_progress(); uint8_t record[32];
    memcpy(record,tcf4_flash(TCF4_LOG_A+4096*bank+at),32);
    for (unsigned cut=0;cut<32;cut++) {
        memset(emu_flash+TCF4_LOG_A+4096*bank+at,255,32);
        memcpy(emu_flash+TCF4_LOG_A+4096*bank+at,record,cut);
        tcf4_mount(); assert(tcf.mounted && tcf.lesson==2 && tcf.completed_low==1);
    }
    memcpy(emu_flash+TCF4_LOG_A+4096*bank+at,record,32); tcf4_mount(); assert(tcf.lesson==1);
    while (tcf.progress_at<3840) { tcf.lesson=tcf.lesson==1?2:1; tcf4_save_progress(); }
    unsigned old_bank=tcf.progress_bank, old_lesson=tcf.lesson;
    tcf.lesson=tcf.lesson==1?2:1; tcf4_save_progress(); assert(tcf.progress_bank!=old_bank);
    unsigned new_bank=tcf.progress_bank, new_lesson=tcf.lesson;
    memcpy(record,tcf4_flash(TCF4_LOG_A+4096*new_bank),32);
    for (unsigned cut=0;cut<32;cut++) {
        memset(emu_flash+TCF4_LOG_A+4096*new_bank,255,4096);
        memcpy(emu_flash+TCF4_LOG_A+4096*new_bank,record,cut);
        tcf4_mount(); assert(tcf.lesson==old_lesson && tcf.completed_low==1);
    }
    memcpy(emu_flash+TCF4_LOG_A+4096*new_bank,record,32); tcf4_mount(); assert(tcf.lesson==new_lesson);
    /* Progress from another pack, impossible lesson and impossible completion bits are rejected. */
    uint8_t changed[32]; memcpy(changed,record,32); changed[0]^=1;
    tcf4_w32(changed+24,st_crc32(changed,24)); assert(!tcf4_progress_ok(changed));
    memcpy(changed,record,32); changed[20]=63; tcf4_w32(changed+24,st_crc32(changed,24)); assert(!tcf4_progress_ok(changed));
    memcpy(changed,record,32); changed[19]=128; tcf4_w32(changed+24,st_crc32(changed,24)); assert(!tcf4_progress_ok(changed));
    assert(tcf4_loader_safe());
    for (unsigned b=0;b<2;b++) assert(tcf4_blank(tcf4_flash(TCF4_LOG_A+4096*b+3840),256));
    upload(); assert(tcf.lesson==1 && !tcf.completed_low && !tcf.completed_high); /* replacement resets progress */
    complete_lesson(); tcf.lesson=2; tcf4_save_progress(); save(argv[2]);
    assert(!memcmp(outside,web_flash(),TCF4_BASE));
    assert(!memcmp(outside+TCF4_END,web_flash()+TCF4_END,sizeof outside-TCF4_END));
    printf("PASS C4 storage: negotiation, bounds, interruption/CRC, 64 header cuts, 64 journal cuts/rollover, reset and native lesson; state=%zu bytes\n",sizeof tcf);
}
