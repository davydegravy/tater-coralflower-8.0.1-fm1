/* SPDX-License-Identifier: GPL-3.0-only */
/* TATER: measure upstream's actual object map; no flash operations are allowed.
 * From the fit root:
 * cc -std=c11 -O1 port/measure_storage.c -o build/measure_storage
 * build/measure_storage
 * These map-affecting flags match CoralFlower 8.0.1's coralflower.c. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FELUCCA_CZ 0
#define FELUCCA_QUAD 0
#define CF_LOOP_STORE 1
#include "../firmware/firmware/src/storage.c"

static int st_read(uint32_t off, void *dst, uint32_t n)
{ (void)off; (void)dst; (void)n; abort(); }
static int st_erase(uint32_t off)
{ (void)off; abort(); }
static int st_prog(uint32_t off, const void *src, uint32_t n)
{ (void)off; (void)src; (void)n; abort(); }

int main(void)
{
    const uint32_t lo = 0xA4000u, hi = 0xB2000u;
    unsigned overlaps = 0;
    for (uint32_t obj = 0; obj < OBJ_COUNT; obj++) {
        for (uint32_t copy = 0; copy < 2; copy++) {
            uint32_t off = st_sector(obj, copy);
            if (off < hi && off + ST_SECTOR > lo) {
                printf("OVERLAP object=%u copy=%u sector=0x%05X\n", obj, copy, off);
                overlaps++;
            }
        }
    }
    printf("objects=%u copies=%u candidate=0x%05X..0x%05X bytes=%u overlaps=%u\n",
           OBJ_COUNT, OBJ_COUNT * 2u, lo, hi - 1u, hi - lo, overlaps);
    return overlaps ? 1 : 0;
}
