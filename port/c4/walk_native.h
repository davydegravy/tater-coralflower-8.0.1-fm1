/* SPDX-License-Identifier: GPL-3.0-only
 * Compiled only into test_ui. The simulator accepts one gesture at a time.
 * No device protocol, synthetic matcher events or forced success states. */
static int walk_native(const char *file)
{
    FILE *f=fopen(file,"rb");
    if (!f) return 2;
    unsigned size=fread(course,1,sizeof course,f); fclose(f);
    web_boot(); web_step(2000);
    if (!tcf_mount_c4(course,size)) return 2;
    web_step(150); button(B_OCTUP); button(B_OCTUP);
    uint32_t held=0;
    for (;;) {
        cf4_engine *e=&tcf.engine;
        if (tcf.view==TCF_DONE && !tcf.prepared) { puts("done"); return 0; }
        if (tcf.view!=TCF_STEP || e->phase==CF4_ERROR || e->phase==CF4_HELP) return 3;
        const char *phase=e->phase==CF4_CHOOSE?"choice":e->phase==CF4_ACTION?"action":
            e->phase==CF4_LISTEN?"echo":"wait";
        printf("%u %u %s\n",e->step+1,e->revision,phase); fflush(stdout);
        unsigned op,id,count;
        if (scanf("%u %u %u",&op,&id,&count)!=3) return 4;
        if (op==1 && id<14) button(tcf_button_map[id]);
        else if (op==6 && id>=2 && id<=5 && count<=255) turn(EMU_E_K1+id-2,(int8_t)count);
        else if ((op==3 || op==4 || op==5) && id<27) {
            web_keys(held|(1u<<id)); web_step(op==4?600:100);
            if (op==5) held|=1u<<id;
            else { web_keys(held); web_step(140); }
        } else if (op==8) { held=0; web_keys(0); web_step(120); }
        else if (op==9 && id<=255 && count<=255) web_step(10u*(id+256u*count));
        else if (op==10) web_step(50);
        else return 5;
    }
}
