/* SPDX-License-Identifier: GPL-3.0-only
 * Pure schema for the currently connected native adapter, shared with pack validation. */
#ifndef TATER_CF4_UI_SCHEMA_H
#define TATER_CF4_UI_SCHEMA_H
#include "bindings.h"
#include "../../player/collection.h"
/* Collections replace only the setup payload. A one-byte zero resource is
 * the shared silent entry for lessons that never request an arrangement. */
static int cf4_music_ok(const uint8_t *p,unsigned n)
{
    if (n==1 && !*p) return 1;
    return n>=2 && p[1]==CF4S_BACKING &&
        cf4_ops_ok(CF4_SETUP_FIELD,p,n,cf4_binding_ok) && cf4_backing_group(p,n);
}
static int cf4_collection_supports(unsigned tag,const uint8_t *p,unsigned n)
{
    if (tag==CF4_SETUP_FIELD && n && *p>=CF4S_BACKING && *p!=CF4S_FX)
        return n==1 && *p==CF4S_COLLECTION;
    return cf4_binding_ok(tag,p,n);
}
static int cf4_ui_supports(unsigned tag,const uint8_t *p,unsigned size)
{
    return cf4_binding_ok(tag,p,size);
}
static int tcf_ui_step_ok(const uint8_t *r,unsigned size,unsigned count,tc4_supports_fn supports)
{
    if (!cf4_step_ok(r,size,count,supports)) return 0;
    unsigned n;
    const uint8_t *setup=tc4_field(r,CF4_SETUP_FIELD,0,&n);
    if (setup && !cf4_backing_group(setup,n)) return 0;
    /* The shared engine knows more than this adapter currently connects. */
    if (tc4_field(r,CF4_ROBOT,0,&n) ||
        tc4_field(r,CF4_DIAL,0,&n)) return 0;
    const uint8_t *wait=tc4_field(r,CF4_WAIT_FIELD,0,&n);
    if (wait && wait[0]==4) return 0; /* CoralFlower songs loop; there is no natural stop to observe. */
    for (unsigned side=CF4_LEFT;side<=CF4_RIGHT;side++) {
        const uint8_t *p=tc4_field(r,side,0,&n);
        if (!p) continue;
        while (n && *p) { p++; n--; }
        p++; n--; /* Validated label terminator. */
        while (n) {
            unsigned size=*p++; n--;
            if (*p==4) return 0; /* Nested choice setup is not executed by the current engine. */
            p+=size; n-=size;
        }
    }
    const uint8_t *moves=tc4_field(r,CF4_DO,0,&n);
    unsigned remaining;
    const uint8_t *conditions=tc4_field(r,CF4_UNTIL,0,&remaining);
    for (const uint8_t *p=conditions;remaining;) {
        unsigned k=*p++;
        if (*p==CF4C_TAKE) {
            unsigned m;
            const uint8_t *page=tc4_field(r,CF4_PAGE,0,&m);
            if (remaining!=k+1 || p!=conditions+1 || !moves || n!=3 || moves[0]!=1 || moves[1]!=13 ||
                !page || *page!=CF4_TRACK_CHORDS+p[2] || r[2]<CF4_CARD || r[2]>CF4_CORNER) return 0;
            for (unsigned tag=CF4_LEFT;tag<=CF4_DIAL;tag++)
                if (tag!=CF4_DO && tag!=CF4_UNTIL && tag!=CF4_PAGE && tag!=CF4_HINT &&
                    tc4_field(r,tag,0,&m)) return 0;
            return 1;
        }
        if (*p==CF4C_DRUM_SET || *p==CF4C_NOTE_SET || *p==CF4C_COUNT) {
            unsigned m;
            const uint8_t *page=tc4_field(r,CF4_PAGE,0,&m);
            if (remaining!=k+1 || p!=conditions+1 || !page || *page!=p[1] ||
                r[2]<CF4_CARD || r[2]>CF4_CORNER) return 0;
            for (unsigned tag=CF4_LEFT;tag<=CF4_DIAL;tag++)
                if (tag!=CF4_UNTIL && tag!=CF4_PAGE && tag!=CF4_HINT && tc4_field(r,tag,0,&m)) return 0;
            return 1;
        }
        if (*p==CF4C_SONG_ORDER) {
            unsigned m;
            const uint8_t *page=tc4_field(r,CF4_PAGE,0,&m);
            if (remaining!=k+1 || p!=conditions+1 || !page || *page!=CF4_SONG ||
                tc4_field(r,CF4_SILENT,0,&m) || !moves || n!=3) return 0;
            return (moves[0]==3 && (moves[1]==1 || moves[1]==3)) ||
                (moves[0]==1 && moves[1]==3) ||
                (moves[0]==6 && (moves[1]==2 || moves[1]==3) && (moves[2]==1 || moves[2]==255));
        }
        p+=k; remaining-=k+1;
    }
    for (unsigned i=0;moves && i<n;i+=3) {
        unsigned kind=moves[i],id=moves[i+1];
        if (kind==1 && id==9) {
            /* SAVE only backs out of the temporary track editor. */
            unsigned len;
            const uint8_t *op=tc4_field(r,CF4_UNTIL,0,&len);
            if (n!=3 || !op || len!=3 || op[1]!=CF4C_PAGE || op[2]!=CF4_SEQ) return 0;
        } else if (kind==1 && !(id>=1 && id<=6) && id!=8 && id!=10 && id!=11 && id!=12) return 0;
        if (kind==11 && id!=1) return 0;
        if (kind==2 && id!=1) {
            /* Only page buttons can be held through a knob gesture. */
            unsigned len;
            const uint8_t *page=tc4_field(r,CF4_PAGE,0,&len);
            if (i || n!=9 || !page || id!=cf4_page_button(*page) ||
                moves[3]!=6 || moves[4]<2 || moves[4]>5 || !moves[5] || moves[6]!=8) return 0;
        }
        if (moves[i]==6 && (moves[i+1]<2 || moves[i+1]>5)) {
            /* The three left-hand encoders always have a readable target.
             * A bare count would also miss turns while a popup is visible. */
            unsigned len;
            const uint8_t *page=tc4_field(r,CF4_PAGE,0,&len);
            const uint8_t *op=tc4_field(r,CF4_UNTIL,0,&len);
            if (!page || n!=3 || moves[i+2]) return 0;
            int match=0;
            while (len) {
                unsigned k=*op++;
                if (op[0]==CF4C_DIAL && op[1]==*page && op[2]==moves[i+1]) match=1;
                op+=k; len-=k+1;
            }
            if (!match) return 0;
        }
    }
    return 1;
}
static unsigned cf4_body_size(const uint8_t *p) { return tc_u16(p+4)+tc_u16(p+8); }
/* Pair every music request with its own validated resource, including
 * after selecting only a subset of the original course. */
static int cf4_ui_image_ok(const uint8_t *p,unsigned size,unsigned schema)
{
    if (size<12 || size>0xc000u-64u) return 0;
    unsigned body=cf4_body_size(p);
    const uint8_t *bank=0;
    if (schema==1) {
        if (body!=size || !tc4_stream_ok(p,size,tcf_ui_step_ok,cf4_ui_supports)) return 0;
    } else {
        if (schema!=2 || body>=size || !tc4_stream_ok(p,body,tcf_ui_step_ok,cf4_collection_supports)) return 0;
        bank=p+body;
        if (!tc_bank_ok(bank,size-body,p[6],cf4_music_ok)) return 0;
    }
    for (unsigned i=1;i<=p[6];i++) {
        const uint8_t *lesson=p+tc_u16(p+8+2*i), *step=lesson+2;
        while (*step++) {}
        unsigned length=0,requests=0,occupied[2]={0},events[2][3]={{0}};
        const uint8_t *music=bank?tc_bank_item(bank,p[6],i,&length):
            tc4_field(step,CF4_SETUP_FIELD,0,&length);
        /* A take uses a vacant part or drum lane. Grid counts include the backing. */
        int backing=music && length>1 && music[1]==CF4S_BACKING;
        if (backing) for (unsigned k=0;k<length;k+=1+music[k]) {
            const uint8_t *row=music+k+1;
            if (*row==CF4S_DRUMS) {
                for (unsigned a=4;a<music[k];a++) if (row[a]) occupied[row[1]]|=1u<<(3+row[2]);
            }
            if (*row!=CF4S_NOTES) continue;
            occupied[row[1]]|=1u<<row[2];
            for (unsigned a=4;a<music[k];a+=3+row[a+2]) events[row[1]][row[2]]++;
        }
        for (unsigned j=0;j<lesson[1];j++,step+=tc_u16(step)) {
            unsigned n;
            const uint8_t *until=tc4_field(step,CF4_UNTIL,0,&n);
            if (until && n>=5 && (until[1]==CF4C_TAKE || until[1]==CF4C_COUNT)) {
                int take=until[1]==CF4C_TAKE;
                unsigned pat=take?until[2]:cf4_grid_pat(until[2]);
                unsigned track=take?until[3]:cf4_grid_track(until[2]), count=until[4];
                unsigned slot=track==3?3u+(take?until[5]:until[3]):track;
                if (!j || !backing || count>16u*music[13+pat] ||
                    (take && (occupied[pat]&(1u<<slot)))) return 0;
                occupied[pat]|=1u<<slot;
                unsigned *parts=events[pat];
                if (track<3 && parts[track]<count) parts[track]=count;
                if (parts[0]+parts[1]+parts[2]>CF4_EVENTS) return 0;
            }
            if (!bank) continue;
            const uint8_t *ops=tc4_field(step,CF4_SETUP_FIELD,0,&n);
            for (unsigned k=0;k<n;k+=1+ops[k]) if (ops[k+1]==CF4S_COLLECTION) {
                if (j || step[2]!=CF4_SETUP || n!=2) return 0;
                requests++;
            }
        }
        if (bank && requests!=(length>1)) return 0;
    }
    return 1;
}
static int cf4_ui_course_ok(const uint8_t *p,unsigned size)
{
    return size>=12 && cf4_ui_image_ok(p,size,cf4_body_size(p)==size?1:2);
}
#endif
