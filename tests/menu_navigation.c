/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "course.h"
#include "collection.h"
#include "collection_menu.h"

/* Test against a prevalidated directory. Rows use the same interned label
 * offsets as the builder. Music and font decoding are tested separately. */
static uint8_t b[1024];
static tc_menu m;
static unsigned n=6;

static void row(unsigned i,unsigned author,unsigned course)
{
    uint8_t *r=b+5*i;
    r[0]=author;
    r[1]=2;
    r[2]=course;
    r[3]=2;
}
static void press(int back)
{
    assert(!tc_menu_press(&m,b,n,1,back));
    assert(m.count && m.index<m.count);
}
static void lesson(unsigned i)
{
    assert(tc_menu_lesson(&m,0)==i);
}
int main(void)
{
    /* One unnamed course and two authors. One contributes to two courses
     * and both appear on a collaborative course in non-contiguous rows. */
    memcpy(b+512,"\0A\0B\0X\0Y\0Z",11);
    row(1,0,9); row(2,1,5); row(3,3,5); row(4,1,7); row(5,1,5); row(6,0,9);
    tc_menu_init(&m);
    assert(tc_menu_press(&m,b,n,1,1));
    tc_menu_turn(&m,8);
    press(0);
    assert(m.page==TC_MENU_CREATORS && m.count==3);
    assert(!strcmp(tc_menu_label(&m,b,0),"A") && m.row[0].count==3);
    assert(!strcmp(tc_menu_label(&m,b,2),"Other lessons") && m.row[2].count==2);
    press(0);
    assert(m.page==TC_MENU_COURSES && m.count==2 && m.row[0].count==2);
    press(0); lesson(2);
    tc_menu_turn(&m,8); lesson(5);
    assert(tc_menu_press(&m,b,n,5,0));
    press(1); tc_menu_turn(&m,1); press(0); lesson(4);
    press(1); assert(m.index==1); press(1);
    tc_menu_turn(&m,1); press(0); lesson(3);
    press(1); assert(m.index==1);
    tc_menu_turn(&m,1); press(0); lesson(1);
    tc_menu_turn(&m,1); lesson(6);
    press(1); assert(m.index==2);
    press(1); assert(m.page==TC_MENU_ROOT && m.index==2);
    tc_menu_turn(&m,-1); press(0);
    assert(m.page==TC_MENU_COURSES && m.count==3);
    tc_menu_turn(&m,1); press(0); lesson(2); tc_menu_turn(&m,1); lesson(3);
    press(1); press(1); tc_menu_turn(&m,-10);
    assert(!tc_menu_press(&m,b,n,5,0)); lesson(5);
    tc_menu_turn(&m,30); lesson(6); press(1);

    n=63;
    for (unsigned i=1;i<=n;i++) {
        b[512+2*i]=32+i;
        row(i,i==1?0:2*i,5);
    }
    tc_menu_turn(&m,2); press(0);
    assert(m.count==63 && m.row[62].number==1);
    tc_menu_turn(&m,99); press(0); lesson(1); press(1);
    assert(m.index==62);
    return 0;
}
