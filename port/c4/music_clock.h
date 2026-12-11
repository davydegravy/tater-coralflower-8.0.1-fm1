/* SPDX-License-Identifier: GPL-3.0-only
 * Read CoralFlower's actual audio-side 24-pulse beat grid. No wall-clock tempo
 * estimate, no sequencer cursor inference, no synthetic song-end event. */
#ifndef TATER_CF4_MUSIC_CLOCK_H
#define TATER_CF4_MUSIC_CLOCK_H
#include <stdint.h>
static volatile struct {
    uint32_t beats_q8, bars_q8, last_grid;
    uint16_t beat_remainder, bar_remainder;
    uint8_t running, metre;
} tcf_music
#ifndef TATER_CLOCK_TEST
    __attribute__((section(".pool"), aligned(4)))
#endif
    ;
static void tcf_music_sample(uint32_t grid,unsigned running,unsigned beats)
{
    uint32_t delta=grid-tcf_music.last_grid;
    if (tcf_music.metre!=beats) tcf_music.bar_remainder=0;
    /* Do no division between grid pulses. A reset/large locate is not played time. */
    if (running && tcf_music.running && delta && delta<0x01000000u && beats) {
        uint32_t amount=delta*256u+tcf_music.beat_remainder;
        tcf_music.beats_q8+=amount/24u; tcf_music.beat_remainder=amount%24u;
        amount=delta*256u+tcf_music.bar_remainder;
        tcf_music.bars_q8+=amount/(24u*beats); tcf_music.bar_remainder=amount%(24u*beats);
    }
    tcf_music.last_grid=grid; tcf_music.running=running!=0; tcf_music.metre=beats;
}
#endif
