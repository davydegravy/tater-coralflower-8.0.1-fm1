/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "course.h"
#include "collection.h"

static int music(const uint8_t *p,unsigned n)
{
    return n==3 && (!memcmp(p,"one",3) || !memcmp(p,"two",3));
}

int main(void)
{
    uint8_t b[1024];
    unsigned n=fread(b,1,sizeof b,stdin), length;
    if (!tc_bank_ok(b,n,3,music)) return 1;
    if (tc_bank_jump(b,3,1,0,1)!=3 || tc_bank_jump(b,3,3,1,-1)!=1 ||
        tc_bank_jump(b,3,2,1,5)!=3 || tc_bank_jump(b,3,1,0,-1)!=1) return 2;
    if (strcmp(tc_bank_label(b,1,0),"Artist A") || strcmp(tc_bank_label(b,3,1),"Two")) return 3;
    const uint8_t *data=tc_bank_item(b,3,3,&length);
    return length!=3 || memcmp(data,"two",3);
}
