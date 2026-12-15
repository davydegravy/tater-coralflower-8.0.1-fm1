/* SPDX-License-Identifier: GPL-3.0-only */
static void shot_file(const char *path)
{
    FILE *f=fopen(path,"wb"); assert(f); fprintf(f,"P6\n240 240\n255\n");
    const uint16_t *pixels=web_fb();
    for (unsigned i=0;i<240*240;i++) {
        uint16_t v=(pixels[i]>>8)|(pixels[i]<<8);
        uint8_t rgb[]={(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31}; fwrite(rgb,1,3,f);
    }
    fclose(f);
}
static void shot(const char *name)
{
    char path[256]; snprintf(path,sizeof path,"build/parity/%s.ppm",name);
    shot_file(path);
}
