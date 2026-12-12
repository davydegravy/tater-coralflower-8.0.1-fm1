/* SPDX-License-Identifier: GPL-3.0-only */
#define TATER_C4_EXPERIMENTAL 1
#include "../../firmware/tools/emu/web/emu_web.c"
#include <assert.h>
#include <strings.h>
static uint8_t course[49152];
static void button(unsigned role)
{
    web_buttons(1u<<role); web_step(60); web_buttons(0); web_step(100);
    for (unsigned i=0;i<400 && (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE);i++) web_step(10);
}
static void turn(unsigned role,int delta) { web_enc(role,delta); web_step(120); }
static void step(unsigned n)
{
    if (tcf.view!=TCF_STEP || tcf.engine.step!=n)
        fprintf(stderr,"expected step %u, got view %u step %u phase %u\n",n,tcf.view,tcf.engine.step,tcf.engine.phase);
    assert(tcf.view==TCF_STEP && tcf.engine.step==n);
}
static void tap_key(unsigned key)
{
    web_keys(1u<<key); web_step(120); web_keys(0); web_step(150);
}
static void env_restored(const cf4_session_snapshot *saved)
{
    assert(!memcmp(&cs,&saved->settings,sizeof cs) && cu.env_tgt==saved->env_tgt);
    for (unsigned part=0;part<3;part++) {
        const cf4_live_sound *s=&saved->sound[part];
        uint8_t blob[ENG_BLOB_MAX];
        assert(s->blen && cfk_deep(&trk[part]));
        cfk_deep(&trk[part])->blob_get(&trk[part],blob);
        if (memcmp(blob,s->blob,s->blen) || memcmp(trk[part].p,s->p,sizeof s->p))
            fprintf(stderr,"ENV view=%u part=%u owner=%u/%u engine=%u/%u patch=%d params=%d\n",
                tcf.view,part,cfk_own[part],s->owner,trk[part].engine,s->engine,
                memcmp(blob,s->blob,s->blen),memcmp(trk[part].p,s->p,sizeof s->p));
        assert(!memcmp(blob,s->blob,s->blen) && !memcmp(trk[part].p,s->p,sizeof s->p));
        assert(cu.edited[part]==s->edited && cfk_on[part]==s->on && cfk_gen[part]==s->gen);
    }
}
/* Exercise the actual engine column descriptors, including unused knobs. */
static void edit_labels(void)
{
    for (unsigned section=0;section<16;section++) {
        unsigned sec=section%8, id=CF4_EDIT_FIRST+section;
        for (unsigned pg=0;pg<cf4_edit_count(id);pg++) for (unsigned k=0;k<4;k++) {
            unsigned limit=cf4_edit_limit(id,pg,k);
            if (section<8) {
                const cfe_col_t *c=&cfe_fm6_page(sec,pg)->col[k];
                assert(limit==(unsigned)(c->max-c->min));
                if (limit) printf("%u|%u|%u|%s|%u\n",section,pg,k,c->name,limit);
            } else {
                const param_desc_t *d=&VA_PAGES[CFE_VA_SEC[sec][0]+pg].col[k];
                assert(limit==(unsigned)(d->max-d->min));
                if (!limit) continue;
                printf("%u|%u|%u|%s|%u",section,pg,k,d->label,limit);
                for (int v=d->min;v<=d->max;v++) {
                    char val[16]; const char *unit;
                    param_format(d,v,val,&unit); printf("|%s%s",val,unit);
                }
                puts("");
            }
        }
    }
}
static void extra_labels(void)
{
    for (int v=0;v<128;v++) {
        char label[16]; const char *unit;
        param_format(&VA_D_WAVE[VOM_MORPH],v,label,&unit);
        printf("%d|%s|%u\n",v,label,cfe_glide_ms(v));
    }
}
static void check_edit(void)
{
    web_keys(1u<<20); web_step(100);
    button(B_EDIT); web_keys(0); web_step(120); step(1);
    assert(cu.scr==SCR_EDIT && !cfc.held); /* the musical down still gets its up */
    tap_key(20); step(2); assert(cu.edit_part==1);
    tap_key(17); step(3); assert(cu.edit_sec==7);
    tap_key(22); step(3); assert(tcf_edit_hint()==21 && !tcf_visible_scene());
    int before=VA_DEEP.get(&trk[0],24,1);
    turn(EMU_E_K2,3); assert(VA_DEEP.get(&trk[0],24,1)==before);
    tap_key(20); turn(EMU_E_SELECT,1); step(3); assert(tcf_edit_hint()==TCF_EDIT_LEFT);
    int speed=fm6_patch[1][FP_LFS]; turn(EMU_E_K2,4); assert(fm6_patch[1][FP_LFS]==speed);
    turn(EMU_E_SELECT,-1); turn(EMU_E_K2,3); step(3);
    assert(tcf_control_fill(TC_DIAL_FRAME+3)==109);
    turn(EMU_E_K2,4); step(4); assert(fm6_patch[1][FP_FB]==7);
    turn(EMU_E_SELECT,1); step(5); turn(EMU_E_K1,4); step(6);
    tap_key(1); step(7); assert(cu.edit_sec==0 && cu.page[SCR_EDIT]==1);
    turn(EMU_E_SELECT,1); step(8); turn(EMU_E_K1,-14); step(9);
    tap_key(22); step(10); tap_key(10); step(11);
    turn(EMU_E_K1,10); step(11); turn(EMU_E_K1,3); step(12);
    turn(EMU_E_K2,16); step(13);
    turn(EMU_E_SELECT,1); step(14); turn(EMU_E_K4,25); step(15);
    tap_key(25); step(16); assert(cfp_cfg.cpart==CF_PART_LAYER);
    tap_key(17); step(17); turn(EMU_E_K1,5); step(18);
    turn(EMU_E_K2,14); step(19); turn(EMU_E_K3,20); step(20);
    assert(VA_DEEP.get(&trk[2],24,0)==5 && VA_DEEP.get(&trk[2],24,1)==14);
    turn(EMU_E_SELECT,8); step(21); assert(cfe_glide_pg(2,7,8));
    turn(EMU_E_K1,2); step(22); assert(trk[2].p[P_VOICE]==V_LEGATO);
    turn(EMU_E_K2,16); step(22);
    turn(EMU_E_K2,12); step(23); assert(trk[2].p[P_GLIDE]==40);
    turn(EMU_E_K3,2); step(24);
    tap_key(1); step(25); assert(cu.page[SCR_EDIT]==1);
    turn(EMU_E_K1,1); step(26); turn(EMU_E_SELECT,-1); step(27);
    turn(EMU_E_K1,8); step(28); assert(VA_DEEP.get(&trk[2],0,0)==48);
    turn(EMU_E_SELECT,1); step(29); turn(EMU_E_K2,4); step(30);
    assert(tcf_edit_hint()==TCF_EDIT_NOISE);
    turn(EMU_E_K2,-20); step(30); assert(VA_DEEP.get(&trk[2],1,1)==72);
    turn(EMU_E_K1,1); assert(tcf_edit_hint()==TCF_EDIT_LEFT);
    turn(EMU_E_SELECT,-1); assert(tcf_edit_hint()==TCF_EDIT_BROWN);
    turn(EMU_E_K1,1); turn(EMU_E_SELECT,1); step(30);
    turn(EMU_E_K2,-10); step(31);
    turn(EMU_E_SELECT,-1); step(32); turn(EMU_E_K1,1); step(33);
    turn(EMU_E_SELECT,1); step(34); turn(EMU_E_K2,12); step(35);
    turn(EMU_E_SELECT,-1); turn(EMU_E_K1,-2); turn(EMU_E_SELECT,1);
    turn(EMU_E_K2,-20); step(36);
    unsigned chord=cf_snd_pos(0),layer=cf_snd_pos(2);
    tap_key(22); turn(EMU_E_PRESETS,1); step(36);
    assert(tcf_edit_hint()==26 && cf_snd_pos(0)==chord && cf_snd_pos(2)==layer);
    tap_key(25);
    cf4_dial d=cf4_native_dial(CF4_EDIT_LAYER,6);
    assert(d.available && d.value==layer+1 && layer);
    turn(EMU_E_PRESETS,cf4_dial_distance(d,d.value,1,0));
    assert(cu.pop==POP_SOUND_LAYER && cf_snd_pos(0)==chord);
    web_step(1500); step(37); assert(cf_snd_pos(2)==0 && cfe_fm6(2));
    tap_key(17); step(38); turn(EMU_E_SELECT,3); step(39);
    turn(EMU_E_K2,127); step(40); assert(trk[2].p[P_GLIDE]==127);
    turn(EMU_E_K2,-100); step(41); assert(!trk[2].p[P_GLIDE]);
    web_keys(1u<<17); web_step(100); button(B_HOME); web_keys(0); web_step(120);
    step(42); assert(!cfc.held && cu.scr==SCR_HOME);
}
static void check_sound_edits(const char *path,int edit)
{
    FILE *f=fopen(path,"rb"); assert(f);
    unsigned n=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000); st_async_drain();
    cs.env_link=0; cu.env_tgt=2; sqk.song=0; sqk.last=0;
    /* Use a real sound owner. sq_home_poll drops empty patterns on exit. */
    sq_fresh(&sq_st.pat[0],4); sq_st.pat[0].bars=1;
    for (unsigned tr=0;tr<SQ_NTRK;tr++) sq_st.pat[0].tb[tr]=1;
    sq_st.pat[0].hit[0][0]=1;
    sq_home_poll(); assert(sq_cur_pat()==0 && sq_has(0));
    for (unsigned p=0;p<3;p++) {
        cf_snd_t meta; cf_snd_meta(p==1?ENGI_FM6:ENGI_VA,1,&meta);
        cfps_set(0,p,&meta);
    }
    sq_snd_poll(); web_step(150); sq_snd_poll();
    assert(cfe_va(0) && cfe_fm6(1) && cfe_va(2));
    /* Seed unsaved edits in both engines. Start on Bass, not Chord. */
    cf_env_step(0,0,-60); cf_env_step(0,1,60); cf_env_step(0,2,60); cf_env_step(0,3,-60);
    cf_env_step(1,2,-60); cf_env_step(2,0,-60);
    if (edit) {
        cu.edit_part=0; cu.edit_sec=2; cu.page[SCR_EDIT]=1;
        cfe_turn(1,7,0,1,-7); cfe_turn(1,7,1,0,-5); cfe_turn(1,0,2,0,14);
        cfe_turn(0,4,0,0,-30); cfe_turn(0,4,0,1,-30); cfe_turn(0,4,1,3,-30);
        for (unsigned k=0;k<3;k++) cfe_turn(2,7,0,k,-40);
        for (unsigned k=0;k<3;k++) cfe_turn(2,7,8,k,-100);
        cfe_turn(2,0,1,0,-2); cfe_turn(2,0,0,0,-5); cfe_turn(2,0,1,1,-30);
    }
    for (unsigned p=0;p<3;p++) cf_edited(p);
    cf_send_config(); web_step(100); st_async_drain();
    assert(tcf_mount_c4(course,n)); web_step(100); button(B_OCTUP); button(B_OCTUP); step(0);
    cf4_session_snapshot saved=tcf_session;
    static uint8_t flash[WEB_FLASH_SIZE]; memcpy(flash,web_flash(),sizeof flash);
    cfps_rec_t refs=cfps;
    if (edit) {
        check_edit();
        assert(!memcmp(flash,web_flash(),sizeof flash) && !memcmp(&refs,&cfps,sizeof refs));
        button(B_OCTUP); web_step(180); assert(tcf.view==TCF_DONE); env_restored(&saved);
        assert(!cu.edit_part && cu.edit_sec==2 && cu.page[SCR_EDIT]==1);
        button(B_OCTDN); step(0); button(B_EDIT); tap_key(20); tap_key(17); turn(EMU_E_K2,5);
        button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP); web_step(200);
        assert(tcf.view==TCF_CLOSED && !cu.edit_part && cu.edit_sec==2 && cu.page[SCR_EDIT]==1);
        env_restored(&saved);
        puts("PASS C4 EDIT: FM6, VA Morph/Noise, Layer Glide, layer preview, key ownership, restore and exit");
        return;
    }
    button(B_ENV); step(1); assert(cu.scr==SCR_ENV && cu.env_tgt==2);
    turn(EMU_E_SELECT,-1); step(2); assert(!cs.env_link && env_part()==0);
    turn(EMU_E_SELECT,1); assert(tcf_select_redirect()==CF4_ENV_CHORD && !tcf_visible_scene());
    uint32_t before=cf_env_val(1,0);
    turn(EMU_E_K1,30); step(2); assert(cf_env_val(1,0)==before);
    turn(EMU_E_SELECT,-1); step(2);
    turn(EMU_E_K1,10); step(2); assert(tcf_control_fill(TC_DIAL_FRAME+2)>0);
    turn(EMU_E_K1,12); step(3); assert(cf_env_val(0,0)==1199); /* screen rounds to 120 ms */
    turn(EMU_E_K2,-40); step(4);
    turn(EMU_E_K3,-22); step(5); assert(cf_env_val(0,2)<50 && !cf_env_val(1,2));
    turn(EMU_E_K4,32); step(6); assert(cf_env_val(0,3)==10559); /* 1.06 s */
    turn(EMU_E_SELECT,1); step(7);
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(100);
    assert(tcf.engine.phase==CF4_HELP && !tcf.show_offer);
    button(B_OCTDN); turn(EMU_E_K3,50); step(8); assert(cf_env_val(1,2)==100);
    turn(EMU_E_SELECT,1); step(9); assert(cfp_cfg.cpart==CF_PART_LAYER);
    turn(EMU_E_K1,1); step(10); assert(cf_env_val(2,0)==12);
    turn(EMU_E_SELECT,1); step(11); assert(cs.env_link && cfp_cfg.cpart==CF_PART_CHORD);
    assert(cf_env_val(1,2)<55);
    turn(EMU_E_K3,22); step(12); assert(cf_env_val(1,2)==100 && cf_env_val(0,2)==100);
    assert(!memcmp(flash,web_flash(),sizeof flash) && !memcmp(&refs,&cfps,sizeof refs));
    button(B_OCTUP); web_step(180); assert(tcf.view==TCF_DONE); env_restored(&saved);
    button(B_OCTDN); step(0); button(B_ENV); turn(EMU_E_SELECT,-2); step(1);
    assert(cs.env_link); turn(EMU_E_K3,25);
    button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP); web_step(200);
    assert(tcf.view==TCF_CLOSED); env_restored(&saved);
    puts("PASS C4 ENV: VA/FM6, linked, chord, bass, layer, ADSR, wrong part, unsaved edits, finish and exit");
}
static void check_sel(const char *path,char **labels)
{
    for (unsigned i=0;i<CF_NTYPES;i++) assert(!strcasecmp(labels[i],cf_type_name(i)));
    for (unsigned i=0;i<CF_NADDS;i++) assert(!strcasecmp(labels[CF_NTYPES+i],cf_adds_name(i)));
    FILE *f=fopen(path,"rb"); assert(f);
    unsigned n=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000); st_async_drain();
    cu.sel_btn=6; cs.chord.top[8].inv=2; cs.bass_on=1; cf_send_config(); web_step(100);
    cf_set_t original=cs;
    assert(tcf_mount_c4(course,n)); web_step(100); button(B_OCTUP); button(B_OCTUP); step(0);
    button(B_SCL); step(1); assert(cu.scr==SCR_SEL && cu.sel_btn==0);
    turn(EMU_E_SELECT,-1); step(1); assert(cu.sel_btn==10 && !cf4_native_dial(CF4_SEL,2).available);
    assert(tcf_control_fill(TC_DIAL_FRAME)==-85);
    turn(EMU_E_K1,1); assert(cf_is_off(&cs.chord,10)); /* HOLD */
    turn(EMU_E_SELECT,-2); step(2); assert(cu.sel_btn==8);
    turn(EMU_E_SELECT,1); step(2); assert(tcf_sel_redirect()==21 && !tcf_visible_scene());
    turn(EMU_E_K1,1); step(2); assert(cs.chord.top[9].type==CF_T_MIN);
    turn(EMU_E_SELECT,-1); turn(EMU_E_K1,1); step(3);
    turn(EMU_E_K2,1); step(4); turn(EMU_E_K3,1); step(5);
    turn(EMU_E_K4,1); step(6);
    tap_key(9); step(6); /* SELECT edits a form without latching it */
    tap_key(20); tap_key(7); step(6); /* right quality, wrong root */
    turn(EMU_E_K3,-1); tap_key(9); step(6); /* wrong inversion */
    turn(EMU_E_K3,1); turn(EMU_E_K4,-1); tap_key(9); step(6); /* wrong bass */
    turn(EMU_E_K4,1); turn(EMU_E_K2,-1); tap_key(9); step(6); /* missing seventh */
    turn(EMU_E_K2,1); step(6);
    web_keys(1u<<9); web_step(120);
    const uint8_t dm7[]={53,57,60,62};
    assert(cf_sn.out.n==4 && !memcmp(cf_sn.out.note,dm7,4) && cf_sn.nb && cf_sn.bass[0]%12==5);
    web_keys(0); web_step(150); step(7);
    assert(!tcf.observer.mask); /* no carry to the identical next target */
    tap_key(9); step(8);
    assert(tcf_sel_redirect()==1); /* F3 needs Side */
    turn(EMU_E_ALGO,2); web_step(1600); step(8); assert(cs.chord.algo==CF_ALG_SIDE_LOCK);
    turn(EMU_E_SELECT,3); step(9); assert(cu.sel_btn==3);
    web_step(45100); assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    button(B_OCTUP); web_step(1000); step(10);
    assert(cs.chord.side[3].inv==CF_INV_AUTO);
    button(B_OCTUP); web_step(180);
    assert(tcf.view==TCF_DONE && cu.sel_btn==6 && !memcmp(&cs,&original,sizeof cs));
    button(B_OCTDN); step(0); button(B_SCL); turn(EMU_E_SELECT,-3); turn(EMU_E_K1,1); step(3);
    button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP); web_step(200);
    assert(tcf.view==TCF_CLOSED && cu.sel_btn==6 && !memcmp(&cs,&original,sizeof cs));
    puts("PASS C4 SEL: Top/Side, HOLD, four knobs, fresh Dm7/F, wrong notes, help, finish and exit");
}
static void check_fx(const char *path)
{
    FILE *f=fopen(path,"rb"); assert(f);
    unsigned n=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000); st_async_drain();
    cu.fx_pos=1; cs.fx=CFX_DEFAULT; cf_send_config(); web_step(100);
    cf_set_t original=cs;
    assert(tcf_mount_c4(course,n)); web_step(100); button(B_OCTUP); button(B_OCTUP); step(0);
    button(B_FX); step(1); assert(cu.scr==SCR_FX && cfx_sel()==CFX_DIST);
    turn(EMU_E_SELECT,-1); step(2); assert(cfx_sel()==CFX_FILTER);
    turn(EMU_E_SELECT,1); turn(EMU_E_K1,1); step(2);
    assert(tcf_select_redirect()==CF4_FX_FILTER && !cfx_is_on(CFX_FILTER));
    turn(EMU_E_K1,-1); turn(EMU_E_SELECT,-1); turn(EMU_E_K3,-1); step(2);
    assert(!cf4_native_dial(CF4_FX_FILTER,4).available && cs.fx.v[CFX_FILTER][1]==99);
    turn(EMU_E_K1,1); step(3);
    web_step(45100); assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    button(B_OCTUP); web_step(1000); step(4); assert(cfx_set.v[CFX_FILTER][0]==2);
    turn(EMU_E_K1,-1); step(4); assert(tcf_fx_bypassed() && !tcf_visible_scene());
    turn(EMU_E_K3,-10); step(4); assert(cs.fx.v[CFX_FILTER][1]==99);
    turn(EMU_E_K1,1); step(4); assert(!tcf_fx_bypassed() && tcf_visible_scene());
    turn(EMU_E_K3,-53); step(4); assert(cs.fx.v[CFX_FILTER][1]==46);
    turn(EMU_E_K3,-1); step(5); /* 1.1 kHz at both 45 and 44 */
    turn(EMU_E_K3,-1); step(5);
    turn(EMU_E_K3,-1); step(6); assert(cfx_set.v[CFX_FILTER][1]==43);
    turn(EMU_E_K4,15); step(7);
    turn(EMU_E_ALGO,1); step(7); turn(EMU_E_ALGO,1); step(8);
    assert(cu.fx_pos==2 && cfx_set.order[2]==CFX_FILTER);
    turn(EMU_E_SELECT,2); step(9); assert(cfx_sel()==CFX_DELAY);
    turn(EMU_E_K2,-39); step(10); /* both 0 and 1 display 16 ms */
    turn(EMU_E_K2,-1); step(10); turn(EMU_E_K2,2); step(11);
    turn(EMU_E_K3,-5); step(12); turn(EMU_E_K4,12); step(13);
    turn(EMU_E_SELECT,1); step(14); turn(EMU_E_K2,1); step(15);
    turn(EMU_E_K3,20); step(16); turn(EMU_E_K4,20); step(17);
    turn(EMU_E_SELECT,-5); step(18); assert(cfx_sel()==CFX_DIST);
    turn(EMU_E_K1,1); step(18); /* independent of earlier wrong-effect test */
    turn(EMU_E_K2,1); step(19); turn(EMU_E_K3,1); step(20); turn(EMU_E_K4,-1); step(21);
    turn(EMU_E_SELECT,1); step(22); turn(EMU_E_K1,1); step(23);
    turn(EMU_E_K2,10); step(24); turn(EMU_E_K3,5); step(25); turn(EMU_E_K4,1); step(26);
    turn(EMU_E_SELECT,2); step(27); turn(EMU_E_K1,1); step(28);
    turn(EMU_E_K2,-10); step(29); turn(EMU_E_K3,1); step(30); turn(EMU_E_K4,1); step(31);
    turn(EMU_E_K1,-1); step(32);
    assert(!memcmp(&cs.fx,&cfx_set,sizeof cfx_set) && !cfx_is_on(CFX_PHASER));
    button(B_OCTUP); web_step(180);
    assert(tcf.view==TCF_DONE && !memcmp(&cs,&original,sizeof cs));
    assert(cu.fx_pos==1 && !memcmp(&cfx_set,&original.fx,sizeof cfx_set));
    button(B_OCTDN); step(0); button(B_FX); turn(EMU_E_SELECT,-1); turn(EMU_E_K1,1);
    turn(EMU_E_ALGO,1); turn(EMU_E_ALGO,1); assert(cu.fx_pos==2);
    button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP); web_step(200);
    assert(tcf.view==TCF_CLOSED && cu.fx_pos==1 && !memcmp(&cs,&original,sizeof cs));
    assert(!memcmp(&cfx_set,&original.fx,sizeof cfx_set));
    puts("PASS C4 FX: six effects, chain, bypass, rounded values, help, finish and exit");
}
int main(int argc,char **argv)
{
    if (argc==2 && !strcmp(argv[1],"--extra-labels")) { extra_labels(); return 0; }
    if (argc==2 && !strcmp(argv[1],"--edit-labels")) { edit_labels(); return 0; }
    if (argc==3 && !strcmp(argv[1],"--edit")) { check_sound_edits(argv[2],1); return 0; }
    if (argc==3 && !strcmp(argv[1],"--env")) { check_sound_edits(argv[2],0); return 0; }
    if (argc==2 && !strcmp(argv[1],"--env-labels")) {
        unsigned edge[]={0,1,99,100,104,105,9994,9995,10000,99949,99950,100000,599999,600000};
        for (unsigned i=0;i<128+sizeof edge/sizeof *edge;i++) {
            uint32_t raw=i<128?TIME_MS_X10[i]:edge[i-128];
            char label[16]; cf_env_fmt(label,0,raw);
            printf("%u|%s\n",cf4_env_time(raw),label);
        }
        return 0;
    }
    if (argc==3+CF_NTYPES+CF_NADDS && !strcmp(argv[1],"--sel")) { check_sel(argv[2],argv+3); return 0; }
    if (argc==3 && !strcmp(argv[1],"--fx")) { check_fx(argv[2]); return 0; }
    if (argc==2 && !strcmp(argv[1],"--fx-labels")) {
        cs.fx=CFX_DEFAULT;
        for (unsigned i=0;i<CFX_N;i++) {
            cu.fx_pos=i;
            unsigned e=cfx_sel(), k=e==CFX_FILTER?2:1;
            if (e!=CFX_FILTER && e!=CFX_DELAY && e!=CFX_CHORUS && e!=CFX_PHASER) continue;
            for (unsigned v=0;v<=(e==CFX_FILTER?99:100);v++) {
                cs.fx.v[e][k-1]=v;
                cf_knob_t o={0}; cfx_knob_info(k,&o);
                printf("%s|%u|%s\n",CFX_NAME[e],v,o.val);
            }
        }
        return 0;
    }
    unsigned base=3+CF_NSCALES+CF_NCLICKS;
    assert(argc==base+CF_ARP_NMODES+CF_ARP_NRATES+3);
    for (unsigned i=0;i<CF_ARP_NMODES;i++) assert(!strcasecmp(argv[base+i],CF_ARP_NAME[i]));
    for (unsigned i=0;i<CF_ARP_NRATES;i++) assert(!strcasecmp(argv[base+CF_ARP_NMODES+i],CF_ARP_RATE[i]));
    for (unsigned i=0;i<CF_NSCALES;i++) assert(!strcasecmp(argv[3+i],CF_SCALES[i].name));
    for (unsigned i=0;i<CF_NCLICKS;i++) assert(!strcasecmp(argv[3+CF_NSCALES+i],CF_CLICKS[i].name));
    FILE *f=fopen(argv[1],"rb"); assert(f);
    unsigned n=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000); st_async_drain();
    cs.bpm=110; cs.metro_level=40; cs.beats=4; dm_seq_to=1;
    cf_send_config(); cf_send_metro(); web_step(100);
    cf_set_t original=cs; unsigned original_click=cf_click_sound;
    assert(tcf_mount_c4(course,n)); web_step(100); button(B_OCTUP); button(B_OCTUP); step(0);
    assert(!cf4_native_dial(1,4).available);
    button(B_SEQ); step(1); assert(cu.scr==SCR_SEQ);
    button(B_SEQ); step(1); assert(cu.scr==SCR_SEQ); /* never enter a pattern editor */
    assert(!cf4_chord_key().available);
    turn(EMU_E_K2,1); step(1); assert(cf_click_sound!=original_click);
    turn(EMU_E_K3,5); step(1); assert(cs.bpm==115 && tcf_control_fill(TC_DIAL_FRAME+4)==127);
    turn(EMU_E_K3,7); step(1); assert(cs.bpm==122 && tcf_control_fill(TC_DIAL_FRAME+4)<0);
    turn(EMU_E_K3,-2); step(2);
    turn(EMU_E_K1,2); step(3); assert(cs.metro_level==50);
    unsigned ext=cf_sn.ext_clock,dm=cf_sn.dm_on;
    cf_sn.ext_clock=1; assert(!cf4_native_dial(1,4).available); cf_sn.ext_clock=ext;
    cf_sn.dm_on=1; assert(!cf4_native_dial(1,5).available); cf_sn.dm_on=dm;
    turn(EMU_E_K4,-1); step(4); assert(cs.beats==3);
    button(B_HOME); step(5); assert(cu.scr==SCR_HOME);
    turn(EMU_E_K1,2); step(6); assert(cs.chord.quantize==2);
    button(B_OCTUP); assert(tcf.view==TCF_DONE && !tcf.prepared);
    assert(!memcmp(&cs,&original,sizeof cs) && cf_click_sound==original_click && dm_seq_to==1);
    /* Run the same course through help. Stale or simultaneous input must
     * never apply a target. Only the requested control may change. */
    button(B_OCTDN); step(0); web_step(45100);
    assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    web_keys(1u<<7); button(B_OCTUP); assert(cu.scr==SCR_HOME && tcf.engine.phase==CF4_HELP);
    web_keys(0); web_step(80); button(B_OCTUP);
    assert(cu.scr==SCR_SEQ && tcf.engine.phase==CF4_SHOW);
    assert(tcf_control_fill(TC_CONTROL_FRAME+11)==255);
    web_step(1000); step(1);
    button(B_HOME); web_step(45100);
    assert(tcf.engine.phase==CF4_HELP && !tcf.show_offer && cs.bpm==110);
    button(B_OCTDN); button(B_SEQ); step(1);
    web_step(45100); assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    button(B_OCTUP); assert(cs.bpm==120 && tcf.engine.phase==CF4_SHOW);
    turn(EMU_E_K3,-5); assert(cs.bpm==120);
    /* A changed native result must time out instead of advancing or
     * submitting a second turn. */
    cs.bpm=119; web_step(3100);
    assert(tcf.engine.phase==CF4_HELP && cs.bpm==119 && tcf.show_offer);
    button(B_OCTUP); web_step(1000); step(2);
    button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP);
    assert(tcf.view==TCF_CLOSED && !memcmp(&cs,&original,sizeof cs));
    f=fopen(argv[2],"rb"); assert(f);
    n=fread(course,1,sizeof course,f); fclose(f);
    assert(n>64 && !memcmp(course,"TCF4",4) && tcf_mount_c4(course+64,n-64));
    web_step(100); int original_glide=trk[CF_PART_CHORD].p[P_GLIDE];
    button(B_OCTUP); button(B_OCTUP); step(0);
    turn(EMU_E_K1,-2); assert(!cf4_native_dial(0,4).available);
    turn(EMU_E_K1,1); turn(EMU_E_K3,2); step(0);
    assert(tcf_control_fill(TC_DIAL_FRAME+4)==127);
    turn(EMU_E_K3,2); step(1); assert(!strcmp(CF_SCALES[cs.chord.scale].shrt,"DOR"));
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(80);
    assert(tcf.engine.phase==CF4_HELP && !tcf.show_offer);
    button(B_OCTDN); turn(EMU_E_K4,-30); step(1);
    /* Every offered glide target must be reachable with the real knob. */
    for (unsigned i=0;i<23;i++) {
        cf4_dial d=cf4_native_dial(0,5);
        uint8_t op[]={0,5,2,d.value&255,d.value>>8};
        assert(cf4_dial_operand_ok(op,sizeof op));
        if (i<22) ui_knob_turn(3,1);
    }
    assert(cf4_native_dial(0,5).value==1463);
    turn(EMU_E_K4,-19); step(2);
    button(B_SEQ); step(3);
    turn(EMU_E_K2,1-(int)cs.click); step(4); assert(cf_click_sound==1);
    button(B_HOME); web_step(150); step(6);
    assert(cf_sn.running && tcf_music.metre==3);
    /* Sample the real LED matrix in the bright part of each blink cycle. */
    unsigned roots[]={7,11,14,7}, checked=0;
    for (unsigned i=0;i<600 && checked<4;i++) {
        web_step(10);
        unsigned bar=(cf_sn.beats_done-1)/3;
        if (bar!=checked || fm1_ms%700<420 || fm1_ms%700>620) continue;
        assert(web_leds()[roots[checked]]==2);
        assert(web_leds()[roots[(checked+1)%3]]!=2);
        checked++;
    }
    assert(checked==4);
    web_keys(1u<<7); web_step(100); assert(cf_sn.out.sounding);
    web_keys(0); web_step(100); button(B_OCTUP); web_step(200); step(8);
    assert(!cf_sn.running);
    for (unsigned i=0;i<3;i++) assert(web_leds()[roots[i]]==2);
    web_keys(1u<<11); web_step(80); web_keys(0); web_step(80);
    assert(tcf.engine.action==0);
    for (unsigned i=0;i<3;i++) {
        web_keys(1u<<roots[i]); web_step(80); web_keys(0); web_step(80);
    }
    step(9); assert(web_leds()[11]!=2);
    button(B_OCTUP); assert(tcf.view==TCF_DONE && !memcmp(&cs,&original,sizeof cs));
    assert(trk[CF_PART_CHORD].p[P_GLIDE]==original_glide && cf_click_sound==original_click);
    button(B_OCTDN); step(0); button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP);
    assert(tcf.view==TCF_CLOSED && !memcmp(&cs,&original,sizeof cs));
    f=fopen(argv[argc-2],"rb"); assert(f);
    n=fread(course,1,sizeof course,f); fclose(f);
    assert(n>64 && tcf_mount_c4(course+64,n-64));
    web_step(120); st_async_drain();
    cs.snd[0]=cs.snd[1]=1; cu.sel_btn=3; dm_seq_to=0;
    sq_snd_poll(); web_step(200); sq_snd_poll();
    assert(cf_snd_pos(0)==1 && cf_snd_pos(1)==1);
    original=cs;
    button(B_OCTUP); button(B_OCTUP); step(0);
    turn(EMU_E_ALGO,1); step(0); assert(cu.pop==POP_ALGO);
    assert(tcf_control_fill(TC_DIAL_FRAME+1)==127 && !cf4_chord_key().available);
    turn(EMU_E_ALGO,1); web_step(1500); step(1);
    assert(cs.chord.algo==CF_ALG_SIDE_LOCK);
    turn(EMU_E_ALGO,-2); web_step(1500); step(2);
    assert(cs.chord.algo==CF_ALG_TOP_LOCK);
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(80);
    assert(tcf.engine.phase==CF4_HELP && !tcf.show_offer);
    for (unsigned role=EMU_E_SELECT;role<=EMU_E_K4;role++) web_enc(role,1);
    web_step(100); assert(cf_snd_pos(0)==1);
    cf_set_t before_retry=cs; int glide=trk[0].p[P_GLIDE];
    button(B_OCTDN); step(2);
    assert(!cu.pop && cf_snd_pos(0)==1 && cf_snd_pos(1)==1);
    assert(!memcmp(&cs,&before_retry,sizeof cs) && trk[0].p[P_GLIDE]==glide);
    turn(EMU_E_SELECT,2); web_step(1300); step(2); /* wrong part */
    turn(EMU_E_PRESETS,1); step(2);
    assert(cu.pop==POP_SOUND_CHORD && tcf_control_fill(TC_DIAL_FRAME+6)==127);
    turn(EMU_E_PRESETS,2); step(2); assert(tcf_control_fill(TC_DIAL_FRAME+6)==-127);
    turn(EMU_E_PRESETS,-1); web_step(1300); step(3);
    assert(cf_snd_pos(0)==3 && cf_snd_pos(1)==3);
    turn(EMU_E_SELECT,-1); assert(cu.pop==POP_SOUND_BASS);
    assert(tcf_control_fill(TC_DIAL_FRAME)==-255);
    web_step(1300); step(4);
    assert(cf_snd_pos(1)==2 && cs.snd[0]==1 && cs.snd[1]==1);
    web_keys(1u<<20); web_step(100); web_keys(0); web_step(150); step(5);
    web_keys(1u<<7); web_step(100); assert(cf_sn.out.sounding);
    web_keys(0); web_step(120); step(6);
    button(B_SEQ); step(7);
    turn(EMU_E_SELECT,1); step(8); assert(dm_seq_to==1 && cf_snd_pos(1)==2);
    button(B_OCTUP); web_step(200);
    assert(tcf.view==TCF_DONE && !memcmp(&cs,&original,sizeof cs));
    assert(cu.sel_btn==3 && !dm_seq_to && cf_snd_pos(0)==1 && cf_snd_pos(1)==1);
    button(B_OCTDN); step(0); turn(EMU_E_PRESETS,-2);
    assert(cf_snd_pos(0)+1==cf_snd_count(0)); /* wrap to final sound */
    button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP); web_step(200);
    assert(tcf.view==TCF_CLOSED && cf_snd_pos(0)==1 && cf_snd_pos(1)==1);
    f=fopen(argv[argc-1],"rb"); assert(f);
    n=fread(course,1,sizeof course,f); fclose(f);
    assert(n>64 && tcf_mount_c4(course+64,n-64));
    web_step(120); st_async_drain();
    cs.bass_on=1; cs.bass_oct=1; cs.bass_level=91; cs.octaver=0;
    cf_send_config(); web_step(100); original=cs;
    button(B_OCTUP); button(B_OCTUP); step(0);
    assert(!cf4_native_dial(CF4_BASS,2).available);
    button(B_LFO); step(0); assert(cu.scr==SCR_BASS);
    turn(EMU_E_K1,-1); step(0); assert(!cs.bass_on); /* release too early */
    button(B_HOME); web_buttons(1u<<B_LFO); web_step(100);
    assert(tcf_control_fill(TC_CONTROL_FRAME+5)==255 && cu.scr==SCR_BASS);
    turn(EMU_E_K1,1); step(0); /* wrong direction */
    turn(EMU_E_K1,-1); step(0); assert(!cs.bass_on);
    web_buttons(0); web_step(150); step(1);
    web_keys(1u<<20); web_step(100); web_keys(0); web_step(150); step(2);
    web_keys(1u<<7); web_step(100);
    assert(cf_sn.out.sounding && !cf_sn.out.single && cf_sn.nb==0 && tcf.observer.no_bass);
    web_keys(0); web_step(150); step(3);
    turn(EMU_E_K1,1); step(4); assert(cs.bass_on);
    assert(cf4_native_dial(CF4_BASS,3).value==71);
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(100);
    assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    button(B_OCTUP); web_step(1050); step(5); assert(cs.bass_level==95);
    turn(EMU_E_K3,-1); step(6);
    web_keys(1u<<7); web_step(100); assert(cf_sn.out.sounding);
    turn(EMU_E_K3,-2); step(6); /* overshoot at release */
    web_keys(0); web_step(150); step(6);
    turn(EMU_E_K3,1); step(6); /* reaching -1 without the key cannot pass */
    turn(EMU_E_K3,1); step(6);
    web_keys(1u<<7); web_step(100); turn(EMU_E_K3,-1); step(6);
    assert(cs.bass_oct==-1 && tcf_control_fill(TC_DIAL_FRAME+4)==-255);
    web_keys(0); web_step(150); step(7);
    turn(EMU_E_K4,1); step(8); assert(cs.octaver);
    web_keys(1u<<7); web_step(100);
    fprintf(stderr,"Octaver check: chord=%u bass notes=%u [%u,%u]\n",!cf_sn.out.single,cf_sn.nb,cf_sn.bass[0],cf_sn.bass[1]);
    assert(tcf.observer.octave_bass && cf_sn.out.sounding && cf_sn.nb==2 && cf_sn.bass[1]==cf_sn.bass[0]+12);
    web_keys(0); web_step(150); step(9);
    button(B_HOME); step(10); button(B_OCTUP);
    assert(tcf.view==TCF_DONE && !memcmp(&cs,&original,sizeof cs));
    assert(trk[CF_PART_BASS].p[P_LEVEL]==91);
    button(B_OCTDN); step(0); button(B_LFO); turn(EMU_E_K2,6);
    button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP); web_step(200);
    assert(tcf.view==TCF_CLOSED && !memcmp(&cs,&original,sizeof cs));
    assert(cu.scr==SCR_HOME && trk[CF_PART_BASS].p[P_LEVEL]==91);
    f=fopen(argv[argc-3],"rb"); assert(f);
    n=fread(course,1,sizeof course,f); fclose(f);
    /* An already latched performance belongs to the musician. */
    cu.arp_on=1; cu.page[SCR_ARP]=1; cs.arp=(cf_arp_t)CF_ARP_DEFAULT;
    cs.arp.latch=1; cf_send_config(); web_step(120);
    web_keys(1u<<7); web_step(120); web_keys(0); web_step(150);
    assert(cf_sn.arp_latched && cf_sn.arp_n);
    assert(tcf_mount_c4(course,n)); web_step(100);
    button(B_OCTUP); button(B_OCTUP);
    assert(tcf.view==TCF_LIST && tcf.error && !tcf.prepared && cf_sn.arp_latched);
    button(B_OCTDN); button(B_OCTDN); assert(tcf.view==TCF_CLOSED);
    button(B_ARP); assert(cu.scr==SCR_ARP);
    turn(EMU_E_K4,-1); assert(!cf_sn.arp_latched && !cf_sn.arp_n);
    turn(EMU_E_K4,1); original=cs;
    assert(tcf_mount_c4(course,n)); web_step(100);
    button(B_OCTUP); button(B_OCTUP); step(0);
    assert(!cu.arp_on && !cs.arp.latch && !cu.page[SCR_ARP]);
    button(B_ARP); step(1); assert(cu.scr==SCR_ARP);
    turn(EMU_E_K1,1); step(2); assert(cf_sn.arp_on);
    turn(EMU_E_K2,1); step(2); assert(tcf_control_fill(TC_DIAL_FRAME+3)==127);
    turn(EMU_E_K2,1); step(3);
    turn(EMU_E_K3,1); step(4); assert(cs.arp.oct==2);
    turn(EMU_E_K4,1); step(5);
    turn(EMU_E_SELECT,1); step(6); assert(cu.page[SCR_ARP]==1);
    assert(!cf4_native_dial(CF4_PATTERN,2).available);
    turn(EMU_E_SELECT,-1); step(6); assert(tcf_select_redirect()==CF4_FEEL && !tcf_visible_scene());
    turn(EMU_E_SELECT,1); step(6); assert(!tcf_select_redirect() && tcf_visible_scene());
    turn(EMU_E_K1,124-cs.bpm); step(7);
    tcf.engine.hint_ms=fm1_ms-45100u; web_step(100);
    assert(tcf.engine.phase==CF4_HELP && tcf.show_offer);
    button(B_OCTUP); web_step(1050); step(8); assert(cs.arp.gate==55);
    turn(EMU_E_K3,7); step(8); assert(cs.arp.swing==57); /* strict boundary */
    turn(EMU_E_K3,3); step(9); assert(cs.arp.swing==60); /* freely overshoot */
    const uint8_t cutoff[]={CF4C_DIAL,CF4_FEEL,4,CF4_AT_MOST,60,0};
    assert(cf4_chord_condition(&tcf.observer,cutoff,sizeof cutoff));
    turn(EMU_E_K4,1); step(10); assert(!cf_sn.arp_latched);
    web_keys(1u<<20); web_step(100); web_keys(0); web_step(120); step(11);
    web_keys(1u<<7); web_step(180); step(11); assert(!cf_sn.arp_latched);
    web_keys(0); web_step(140); step(12);
    assert(cf_sn.arp_latched && cf_sn.arp_n==3);
    unsigned strikes=cf_sn.arp_steps; web_step(480);
    assert(cf_sn.arp_steps!=strikes); /* the released chord is still playing */
    turn(EMU_E_SELECT,-1); step(13);
    turn(EMU_E_K2,6); step(14); assert(cs.arp.mode==CF_ARP_STRUM_DOWN);
    assert(!cf4_dial_valid(cf4_native_dial(CF4_PATTERN,5),5));
    assert(!cf4_chord_condition(&tcf.observer,cutoff,sizeof cutoff));
    turn(EMU_E_SELECT,1); step(14);
    assert(tcf_select_redirect()==CF4_PATTERN && !tcf_visible_scene());
    assert(!cf4_native_dial(CF4_FEEL,3).available && !cf4_native_dial(CF4_FEEL,4).available);
    turn(EMU_E_K2,1); turn(EMU_E_K3,-1); assert(cs.arp.gate==55 && cs.arp.swing==60);
    turn(EMU_E_SELECT,-1); turn(EMU_E_K4,-7); step(15);
    assert(cs.arp.strum_ms==5 && cf_sn.arp_latched);
    button(B_OCTUP); web_step(180);
    assert(tcf.view==TCF_DONE && !memcmp(&cs,&original,sizeof cs));
    assert(cu.scr==SCR_ARP && cu.page[SCR_ARP]==1 && cu.arp_on && !cf_sn.arp_latched && !cf_sn.arp_n);
    button(B_OCTDN); step(0); button(B_ARP); turn(EMU_E_K1,1);
    turn(EMU_E_SELECT,1); turn(EMU_E_K4,1);
    web_keys(1u<<7); web_step(100); web_keys(0); web_step(120); assert(cf_sn.arp_latched);
    button(B_OCTDN); turn(EMU_E_SELECT,5); button(B_OCTUP); web_step(200);
    assert(tcf.view==TCF_CLOSED && !cf_sn.arp_n && !cf_sn.arp_latched && !memcmp(&cs,&original,sizeof cs));
    puts("PASS C4 ARP: Pattern/Feel, live latch, hidden controls, strum units, protected entry, finish and early exit");
    puts("PASS C4 bass: held LFO and key, early release, wrong direction, signed octave, zero vs two bass notes, level help, restore and exit");
    puts("PASS C4 encoders: algorithm order, preview fill/reversal, wrong part, wrap, metronome destination, replay, restore");
    puts("PASS C4 guides: native scale, glide and click, steady keys, three-beat bar lights, wrap, ordered roots, replay and exit");
    puts("PASS C4 Show me: page, tempo, unavailable page help, held key, captured turns, exit");
    puts("PASS C4 dials: native HOME/metronome navigation, tempo fill/reversal, level/meter/quantize targets, unavailable controls, complete restoration");
}
