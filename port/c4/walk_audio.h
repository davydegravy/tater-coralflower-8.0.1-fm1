/* SPDX-License-Identifier: GPL-3.0-only
 * Optional computer-only capture from the same native stereo output as
 * CoralFlower's cf_headless.c. Drain only frames already rendered so that
 * recording a walk never advances the clock beyond a scripted input. */
static FILE *walk_pcm;
static int walk_list_sounds(int factory)
{
    web_boot(); web_step(2000);
    for (unsigned part=0;part<2;part++) {
        for (unsigned i=0;i<cf_snd_count(part);i++) {
            uint32_t engine,pos;
            cf_snd_t m;
            cf_snd_at(part,i,&engine,&pos);
            cf_snd_meta(engine,pos,&m);
            if (factory) {
                if (m.kind==PK_FACTORY) {
                    assert((engine==ENGI_FM6 || engine==ENGI_VA) && m.fk<128);
                    printf("CF4_FACTORY(%u, %u, \"%s:%s\")\n",part,
                           m.fk+(engine==ENGI_VA?128u:0u),engine==ENGI_FM6?"FM6":"VA",m.name);
                }
                continue;
            }
            printf("%s %03u %s %s\n",part?"bass":"chords/layer",i+1,
                   engine==ENGI_FM6?"FM6":engine==ENGI_VA?"VA":"other",m.name);
        }
    }
    return 0;
}
static int16_t walk_sample(float x)
{
    return (int16_t)(x>1?32767:x<-1?-32767:x*32767);
}
static void walk_step(unsigned ms)
{
    if (!walk_pcm) { web_step(ms); return; }
    while (ms) {
        unsigned chunk=ms>10?10:ms;
        web_step(chunk); ms-=chunk;
        while (web_avail()) {
            unsigned frames=web_avail()>512?512:web_avail();
            int16_t pcm[512*2];
            web_render(frames);
            for (unsigned i=0;i<frames;i++) {
                pcm[2*i]=walk_sample(web_out_l()[i]);
                pcm[2*i+1]=walk_sample(web_out_r()[i]);
            }
            if (fwrite(pcm,4,frames,walk_pcm)!=frames) exit(7);
        }
    }
}
