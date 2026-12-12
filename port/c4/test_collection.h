/* SPDX-License-Identifier: GPL-3.0-only
 * Exercise the normal storage, panel, practice and restore paths. */
#include "test_shot.h"
static sq_store_t original;
static void check_original(void)
{
    assert(!tcf.prepared);
    assert(!memcmp(&sq_st.song,&original.song,sizeof original.song));
    assert(!memcmp(sq_st.pat,original.pat,sizeof original.pat));
}
static void browse(unsigned knob,int change,unsigned lesson)
{
    web_enc(knob,change); web_step(200);
    assert(tcf_selection()==lesson && tcf.view==TCF_LIST && tcf.painted);
    check_original();
}
static void page(unsigned kind,unsigned index,unsigned count)
{
    assert(tcf.view==TCF_LIST && tcf.painted && tcf.browse.page==kind);
    assert(tcf.browse.index==index && tcf.browse.count==count);
    check_original();
}
/* Use CoralFlower's real restore dispatcher. Stage only, never commit. */
static int restore_begin(void)
{
    uint8_t frame[16]={0x7d,0x46,0x4c,CRB_PUT,0,CFB_SEQ,SQ_CHUNK&127,SQ_CHUNK>>7};
    return crb_handle(frame,sizeof frame);
}
static void restore_partial(void)
{
    assert(restore_begin() && !CRB_OUT[7] && crb.put);
    uint8_t frame[]={0x7d,0x46,0x4c,CRB_PUT,1,CFB_SEQ,0,0,0,0,0,1,42};
    assert(crb_handle(frame,sizeof frame) && !CRB_OUT[7]);
    assert(crb.pos==1 && cfb_raw[0]==170);
}
static void restore_cancel(unsigned status)
{
    uint8_t frame[]={0x7d,0x46,0x4c,CRB_PUT,3,CFB_SEQ};
    assert(crb_handle(frame,sizeof frame) && CRB_OUT[7]==status && !crb.put);
}
static void check_staging(void)
{
    unsigned saved=tcf.saved_lesson;
    restore_partial();
    button(B_OCTUP); page(TC_MENU_LESSONS,1,5);
    assert(tcf.error==2 && tcf.saved_lesson==saved && tcf.lesson==saved);
    assert(crb.put && crb.pos==1 && cfb_raw[0]==170);
    restore_cancel(0);
    restore_partial(); crb.usb++; /* Simulate the connection changing. */
    assert(!crb_put_active()); restore_cancel(5);
    restore_partial(); crb.ms=fm1_ms-15000u;
    assert(crb_put_active()); /* Still valid at the boundary. */
    crb.ms--; /* The next lesson start expires the abandoned PUT. */
}
static void check_arrangement(unsigned tempo)
{
    button(B_OCTUP); web_step(600);
    assert(tcf.view==TCF_STEP && tcf_session.valid && tcf.engine.step==(tempo!=0));
    if (tempo) {
        unsigned n;
        assert(tcf_session.backing==tc_bank_item(tcf.bank,tcf.course[6],tcf.lesson,&n));
        assert(cs.bpm==tempo);
        assert(!crb.put && !restore_begin());
        assert(!memcmp(cfb_raw,(const uint8_t *)&original.pat+sizeof sq_loop_buf,TCF_PATTERN_TAIL_BYTES));
        if (tempo==118) {
            assert(sq_st.pat[0].hit[0][0]==0x1041 && sq_st.pat[0].ev[0].note[0]==38);
            assert(sq_st.song.n==2 && sq_st.song.pat[1]==1 && sq_st.pat[1].hit[1][0]==0x1010);
        } else {
            assert(sq_st.song.n==1 && !sq_st.pat[0].hit[0][0]);
            assert(sq_st.pat[0].ev[0].note[0]==48 && sq_st.pat[0].ev[0].n==4);
        }
        button(B_PLAY); web_step(250); assert(cf_sn.sq_on);
        /* Check the live part metadata, including the return to 118. */
        if (tempo==118) {
            assert(!strcmp(cf_snd[0].name,"CLAVINET"));
            assert(!strcmp(cf_snd[1].name,"PUNCH BASS"));
            assert(!strcmp(cf_snd[2].name,"WARM PAD"));
        } else {
            assert(cf_snd_pos(0)==0 && cf_snd_pos(1)==1 && cf_snd_pos(2)==2);
        }
        button(B_PLAY); web_step(200); assert(!cf_sn.sq_on);
    } else assert(!tcf_session.backing && !memcmp(sq_st.pat,original.pat,sizeof original.pat));
    if (tempo) {
        button(B_OCTDN); /* The authored local jump back to PLAY. */
        assert(tcf.engine.step==1 && tcf.view==TCF_STEP);
    }
    web_buttons(1u<<B_OCTDN); web_step(900); web_buttons(0); web_step(150);
    assert(tcf.view==TCF_MENU);
    web_enc(EMU_E_SELECT,4); web_step(120);
    button(B_OCTUP); web_step(300); assert(tcf.view==TCF_LIST);
    check_original();
}
static void collection_checks(const char *image)
{
    web_boot(); web_step(2000);
    sq_st.pat[0].hit[0][0]=0x8888; sq_st.pat[1].hit[1][0]=0x8000;
    sq_st.song.n=1; sq_st.song.pat[0]=1;
    original=sq_st;
    upload(); web_step(300);
    assert(tcf.bank && tcf.bank[4]==3 && tcf.course[6]==5);
    shot("collection-home");
    memcpy(outside,web_flash(),sizeof outside);
    unsigned bpm=cs.bpm;
    button(B_OCTUP); page(TC_MENU_ROOT,0,3);
    web_buttons((1u<<B_OCTDN)|(1u<<B_OCTUP)); web_step(100);
    web_buttons(0); web_step(150); page(TC_MENU_ROOT,0,3);
    browse(EMU_E_SELECT,2,1); page(TC_MENU_ROOT,2,3); shot("collection-root");
    button(B_OCTUP); page(TC_MENU_CREATORS,0,3);
    assert(tcf.browse.row[1].count==3 && !strcmp(tc_menu_label(&tcf.browse,tcf.bank,2),"Other lessons"));
    shot("collection-creators");
    button(B_OCTUP); page(TC_MENU_LESSONS,0,1); shot("collection-first");
    browse(EMU_E_K1,1,1); browse(EMU_E_K2,1,1); browse(EMU_E_SELECT,2,1);
    button(B_OCTDN); page(TC_MENU_CREATORS,0,3);
    browse(EMU_E_SELECT,2,1); button(B_OCTUP); page(TC_MENU_LESSONS,0,1);
    assert(tcf_selection()==5); shot("collection-solo");
    button(B_OCTDN); page(TC_MENU_CREATORS,2,3);
    browse(EMU_E_SELECT,-1,1); button(B_OCTUP); page(TC_MENU_COURSES,0,2);
    assert(tcf.browse.row[0].count==1 && tcf.browse.row[1].count==2);
    browse(EMU_E_SELECT,1,1); button(B_OCTUP); page(TC_MENU_LESSONS,0,2);
    browse(EMU_E_K1,-1,3); browse(EMU_E_SELECT,1,4); web_step(700);
    button(B_OCTDN); page(TC_MENU_COURSES,1,2);
    button(B_OCTDN); page(TC_MENU_CREATORS,1,3);
    button(B_OCTDN); page(TC_MENU_ROOT,2,3);
    browse(EMU_E_SELECT,-1,1); button(B_OCTUP); page(TC_MENU_COURSES,0,3);
    assert(tcf.browse.row[0].count==2); shot("collection-courses");
    button(B_OCTUP); page(TC_MENU_LESSONS,0,2);
    browse(EMU_E_SELECT,1,2); button(B_OCTDN); page(TC_MENU_COURSES,0,3);
    button(B_OCTDN); page(TC_MENU_ROOT,1,3); button(B_OCTDN);
    assert(tcf.view==TCF_WELCOME && tcf.saved_lesson==1 && tcf.lesson==1);
    assert(!memcmp(outside,web_flash(),sizeof outside) && cs.bpm==bpm && !cf_sn.sq_on);
    button(B_OCTUP); page(TC_MENU_ROOT,0,3); button(B_OCTUP); page(TC_MENU_LESSONS,0,5);
    assert(!strcmp(tc_bank_label(tcf.bank,1,0),"Mira") && !strcmp(tc_bank_label(tcf.bank,1,1),"First Light"));
    check_arrangement(118);
    browse(EMU_E_K1,1,2); check_staging(); check_arrangement(118);
    restore_cancel(5); /* No stale continuation after practice. */
    restore_partial(); restore_cancel(0);
    printf("PASS restore staging: %u bytes reused, %zu available, live PUT, cancel, reset, expiry and re-entry\n",
           (unsigned)TCF_PATTERN_TAIL_BYTES,sizeof cfb_raw);
    browse(EMU_E_K2,1,3);
    assert(!strcmp(tc_bank_label(tcf.bank,3,0),"Vale") && !strcmp(tc_bank_label(tcf.bank,3,1),"Night Sky"));
    shot("collection-third");
    check_arrangement(72);
    browse(EMU_E_SELECT,1,4); check_arrangement(0);
    browse(EMU_E_K1,-1,1); check_arrangement(118);
    /* Start through Vale > Night Sky, return to the same filter, then
     * highlight a different card without committing that selection. */
    button(B_OCTDN); page(TC_MENU_ROOT,0,3); browse(EMU_E_SELECT,2,1);
    button(B_OCTUP); browse(EMU_E_SELECT,1,1); button(B_OCTUP);
    browse(EMU_E_SELECT,1,1); button(B_OCTUP); assert(tcf_selection()==3);
    check_arrangement(72); page(TC_MENU_LESSONS,0,2);
    browse(EMU_E_SELECT,1,4); web_step(700);
    memcpy(outside,web_flash(),sizeof outside);
    uint8_t header[64]; memcpy(header,pack,64);
    tcf4_w32(header+24,TCF4_SIZE+1); tcf4_w32(header+36,st_crc32(header,36));
    assert(test_send(1,header,64,0)==1 && !memcmp(outside,web_flash(),sizeof outside));
    assert(tcf.mounted && tcf.lesson==3 && tcf.saved_lesson==3);
    save(image);
    puts("PASS native collection: browse, play 118/118/72, silent, return to 118, project restored, oversized BEGIN refused");
}
static void collection_restart(const char *image)
{
    FILE *f=fopen(image,"rb"); assert(f);
    assert(fread(web_flash_stage(),1,web_flash_size(),f)==web_flash_size()); fclose(f);
    web_flash_stage_len(web_flash_size()); web_boot(); web_step(2000);
    original=sq_st; /* New process, snapshot the booted project before browsing. */
    button(B_OCTUP);
    assert(tcf.mounted && tcf.bank && tcf.lesson==3 && tcf.view==TCF_LIST);
    assert(!strcmp((const char *)cf4_lesson(&tcf.engine,3)+2,"Orbit"));
    page(TC_MENU_ROOT,0,3); button(B_OCTUP); page(TC_MENU_LESSONS,2,5);
    assert(tcf_selection()==3); shot("collection-resume");
    /* The uncredited standalone card is a one-step lesson. Finishing it
     * and choosing Next stays inside the active creator filter. */
    button(B_OCTDN); browse(EMU_E_SELECT,2,3); button(B_OCTUP);
    browse(EMU_E_SELECT,2,3); button(B_OCTUP); page(TC_MENU_LESSONS,0,1);
    button(B_OCTUP); web_step(300); assert(tcf.view==TCF_STEP && tcf.lesson==5);
    button(B_OCTUP); web_step(300); assert(tcf.view==TCF_DONE);
    button(B_OCTUP); page(TC_MENU_LESSONS,0,1); assert(tcf_selection()==5);
    button(B_OCTDN); page(TC_MENU_CREATORS,2,3);
    printf("PASS new process: last started lesson restored, browser %zu bytes, player %zu bytes\n",sizeof(tc_menu),sizeof tcf);
}
