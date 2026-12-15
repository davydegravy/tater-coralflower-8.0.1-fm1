/* SPDX-License-Identifier: GPL-3.0-only
 * Compiled only into test_ui. The simulator accepts one gesture at a time.
 * No device protocol, synthetic matcher events or forced success states. */
static int walk_native(const char *file,unsigned lesson,const char *capture)
{
    FILE *f=fopen(file,"rb");
    if (!f) return 2;
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000);
    if (!tcf_mount_c4(course,size)) return 2;
    if (!lesson || lesson>course[6]) return 2;
    web_step(150); button(B_OCTUP);
    if (tcf.bank) button(B_OCTUP); /* All lessons */
    if (lesson>1) turn(EMU_E_SELECT,lesson-1);
    if (tcf.view!=TCF_LIST || tcf_selection()!=lesson) return 3;
    if (capture) {
        while (web_avail()) web_render(web_avail()>1024?1024:web_avail());
        walk_pcm=fopen(capture,"wb");
        if (!walk_pcm) return 7;
    }
    button(B_OCTUP);
    uint32_t held=0,buttons=0;
    const char *screens=getenv("TCF_WALK_SCREENS");
    unsigned last_shot=0;
    for (;;) {
        cf4_engine *e=&tcf.engine;
        if (tcf.view==TCF_DONE && !tcf.prepared) { puts("done"); return 0; }
        if (tcf.view!=TCF_STEP || e->phase==CF4_ERROR || e->phase==CF4_HELP) return 3;
        const char *phase=e->phase==CF4_CHOOSE?"choice":e->phase==CF4_ACTION?"action":
            e->phase==CF4_LISTEN?"echo":"wait";
        if (screens && *screens && e->revision!=last_shot && tcf.painted &&
            (e->phase==CF4_ACTION || e->phase==CF4_CHOOSE || e->phase==CF4_DELAY ||
             e->phase==CF4_LISTEN) && cf4_has(e,CF4_TEXT)) {
            char dest[1024];
            if (snprintf(dest,sizeof dest,"%s/%02u-%03u.ppm",screens,lesson,e->step+1)>=(int)sizeof dest) return 7;
            shot_file(dest);
            last_shot=e->revision;
        }
        printf("%u %u %s\n",e->step+1,e->revision,phase); fflush(stdout);
        unsigned op,id,count;
        if (scanf("%u %u %u",&op,&id,&count)!=3) return 4;
        if (op==1 && id<14) button(tcf_button_map[id]);
        else if (op==2 && ((id>=2 && id<=6) || id==8 || id==10 || id==11)) {
            buttons|=1u<<tcf_button_map[id]; web_buttons(buttons); walk_step(100);
        }
        else if (op==6 && id<7 && count<=255) {
            static const uint8_t roles[]={EMU_E_SELECT,EMU_E_ALGO,EMU_E_K1,EMU_E_K2,EMU_E_K3,EMU_E_K4,EMU_E_PRESETS};
            int delta=(int8_t)count;
            if (!count) {
                unsigned n;
                const uint8_t *p=cf4_field(e,CF4_UNTIL,&n);
                if (n!=7 || p[1]!=CF4C_DIAL || p[3]!=id ||
                    !((p[2]==CF4_HOME && (id==0 || id==6)) || (p[2]==CF4_EDIT_LAYER && id==6))) return 6;
                cf4_dial d=cf4_native_dial(p[2],id);
                if (!cf4_dial_valid(d,tc_u16(p+5))) return 6;
                delta=cf4_dial_distance(d,d.value,tc_u16(p+5),0);
            }
            turn(roles[id],delta);
        }
        else if ((op==3 || op==4 || op==5) && id<27) {
            web_keys(held|(1u<<id)); walk_step(op==4?600:100);
            if (op==5) held|=1u<<id;
            else { web_keys(held); walk_step(140); }
        } else if (op==8) { held=buttons=0; web_keys(0); web_buttons(0); walk_step(120); }
        else if (op==9 && id<=255 && count<=255) walk_step(10u*(id+256u*count));
        else if (op==10) walk_step(50);
        else return 5;
    }
}
