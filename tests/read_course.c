/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdio.h>
#include <string.h>
#include "course.h"
#include "course4_stream.h"
#include "scene.h"

/* This example fit accepts one card with one TEXT field. */
static int check_card(const uint8_t *step, unsigned n, unsigned count, tc4_supports_fn supports)
{
    (void)supports;
    if (count != 1 || n < 8 || step[2] != 1 || step[3] || step[4] != 1 ||
        tc_u16(step+5) != n-7)
        return 0;
    return tater_scene_version_ok(step+7, n-7, 4);
}

int main(void)
{
    static uint8_t content[65536];
    size_t n = fread(content, 1, sizeof(content), stdin);
    return !feof(stdin) || ferror(stdin) ||
           !tc4_stream_ok(content, (unsigned)n, check_card, NULL);
}
