/* SPDX-License-Identifier: GPL-3.0-only
 * Six practice sounds, separate from the project and its autosave index.
 * Keep only the parameters cfk_build stores, plus the native FM6/VA blob. */
typedef struct {
    int16_t p[64];
    uint8_t blob[ENG_BLOB_MAX];
    uint8_t edited,engine,pos,blen;
} tcf_patch;
static tcf_patch tcf_patches[2][3] __attribute__((section(".pool"),aligned(4)));
_Static_assert(sizeof tcf_patches<=1792,"check practice patch budget");
static int tcf_patch_matches(const tcf_patch *p,unsigned engine,unsigned pos)
{
    return p->edited && p->engine==engine && p->pos==pos;
}
static void tcf_patch_params(const tcf_patch *patch,int16_t *params)
{
    unsigned j=0;
    for (unsigned i=0;i<P_COUNT;i++) if (!param_kept(i)) params[i]=patch->p[j++];
}
/* Called only by the foreground edit gesture, before a later bar can replace
 * the sound. Never capture the user's initial sound or a pending swap. */
static void tcf_lesson_edited(unsigned part)
{
    unsigned pat=sq_cur_pat();
    if (!tcf_lesson_pattern(pat) || part>=3 || cfk_own[part]!=pat+1 || cf_stage[part].taken) return;
    tcf_patch *patch=&tcf_patches[pat][part];
    const track_t *track=&trk[part];
    const eng_deep_t *deep=cfk_deep(track);
    unsigned j=0;
    for (unsigned i=0;i<P_COUNT;i++) if (!param_kept(i)) {
        if (j>=NELEM(patch->p)) return; /* Also checked at capture. */
        patch->p[j++]=track->p[i];
    }
    patch->blen=deep?deep->blob_size:0;
    if (deep) deep->blob_get(track,patch->blob);
    patch->engine=cf_snd[part].engine;
    patch->pos=cf_snd[part].pos;
    patch->edited=1;
}
static unsigned tcf_edit_count(void)
{
    unsigned count=0;
    for (unsigned pat=0;pat<2;pat++) for (unsigned part=0;part<3;part++)
        count+=tcf_patches[pat][part].edited;
    return count;
}
