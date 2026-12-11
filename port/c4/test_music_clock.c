/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define TATER_CLOCK_TEST 1
#include "music_clock.h"
int main(void)
{
    tcf_music_sample(0,1,3);
    for (unsigned i=1;i<=72;i++) tcf_music_sample(i,1,3);
    assert(tcf_music.beats_q8==768 && tcf_music.bars_q8==256);
    tcf_music_sample(72,0,3); tcf_music_sample(120,0,3);
    assert(tcf_music.beats_q8==768 && tcf_music.bars_q8==256);
    tcf_music_sample(0,1,7); tcf_music_sample(168,1,7);
    assert(tcf_music.beats_q8==2560 && tcf_music.bars_q8==512);
    tcf_music_sample(0,1,7); /* backwards clock reset is not played time */
    assert(tcf_music.beats_q8==2560);
    memset((void *)&tcf_music,0,sizeof tcf_music);
    tcf_music_sample(UINT32_MAX-11,1,4); tcf_music_sample(12,1,4);
    assert(tcf_music.beats_q8==256 && tcf_music.bars_q8==64);
    puts("PASS C4 musical clock: 3/7 metre, stopped clock, restart, grid wrap");
}
