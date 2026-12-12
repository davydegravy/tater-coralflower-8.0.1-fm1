/* SPDX-License-Identifier: GPL-3.0-only
 * C4 setup: one header, then drum lanes and pitched rows, all length-prefixed.
 * No native struct or untrusted pointer is copied out of the lesson. */
#ifndef TATER_CF4_BACKING_SCHEMA_H
#define TATER_CF4_BACKING_SCHEMA_H
enum { CF4_BARS=8, CF4_LANES=11, CF4_EVENTS=96, CF4_ORDER=14 };
static int cf4_backing_op(const uint8_t *p,unsigned n)
{
    if (!n) return 0;
    if (*p==CF4S_BACKING) {
        /* bpm, kit, swing, three sound numbers, four levels, bars A/B, order */
        if (n<CF4_ORDER || n>CF4_ORDER+CF4_SLOTS || tc_u16(p+1)<30 || tc_u16(p+1)>300 ||
            p[3]>=CF4_KITS || p[4]>100 || !p[12] || p[12]>CF4_BARS || p[13]>CF4_BARS) return 0;
        for (unsigned i=5;i<8;i++) if (!p[i] || p[i]>160) return 0;
        for (unsigned i=8;i<12;i++) if (p[i]>100) return 0;
        for (unsigned i=CF4_ORDER;i<n;i++) if (p[i]>1 || !p[12+p[i]]) return 0;
        return 1;
    }
    if (n<6 || p[1]>1) return 0;
    if (*p==CF4S_FACTORY) {
        /* Low seven bits are native preset IDs. Bit 7 selects VA over FM6. */
        static const uint8_t parts[256]={
#define CF4_FACTORY(part,key,label) [key]=1+part,
#include "factory.inc"
#undef CF4_FACTORY
        };
        return n==6 && p[2]<=15 && parts[p[3]]==1 && parts[p[4]]==2 && parts[p[5]]==1;
    }
    if (*p==CF4S_PATTERN) {
        if (n!=6 || p[2]>15) return 0;
        for (unsigned i=3;i<6;i++) if (!p[i] || p[i]>160) return 0;
        return 1;
    }
    if (*p==CF4S_DRUMS) return p[2]<CF4_LANES && p[3]<=100 && !(n&1) && n<=4+2*CF4_BARS;
    if (*p!=CF4S_NOTES || p[2]>2 || p[3]>=CF4_BARS) return 0;
    unsigned next=0;
    for (unsigned i=4;i<n;) {
        if (n-i<4 || p[i]<next || p[i]>=16 || !p[i+1] || p[i+1]>128) return 0;
        next=p[i]+1;
        unsigned count=p[i+2];
        if (!count || count>6 || (p[2]==1 && count!=1) || count>n-i-3) return 0;
        for (unsigned j=0;j<count;j++) {
            if (p[i+3+j]>127) return 0;
            for (unsigned k=0;k<j;k++) if (p[i+3+k]==p[i+3+j]) return 0;
        }
        i+=3+count;
    }
    return 1;
}
/* Called after cf4_ops_ok has checked every individual operation. */
static int cf4_backing_group(const uint8_t *ops,unsigned length)
{
    const uint8_t *header=0;
    unsigned events[2]={0}, drums[2]={0}, rows[2]={0}, audible=0, configured=0;
    for (unsigned at=0;at<length;) {
        unsigned n=ops[at++];
        const uint8_t *p=ops+at;
        if (*p==CF4S_BACKING) {
            if (at!=1) return 0;
            header=p;
        } else if (*p==CF4S_FX) {
            /* FX is a complete setup step, never a row in a score. */
            return at==1 && at+n==length;
        } else if (*p==CF4S_PATTERN || *p==CF4S_FACTORY) {
            if (!header || !header[12+p[1]] || (configured&(1u<<p[1]))) return 0;
            configured|=1u<<p[1];
        } else if (*p==CF4S_NOTES || *p==CF4S_DRUMS) {
            if (!header) return 0;
            unsigned pat=p[1], bars=header[12+pat];
            if (*p==CF4S_DRUMS) {
                unsigned bit=1u<<p[2];
                if ((drums[pat]&bit) || n!=4+2*bars) return 0;
                drums[pat]|=bit;
                for (unsigned i=4;i<n;i++) if (p[i]) audible|=1u<<pat;
            } else {
                unsigned bit=1u<<(8*p[2]+p[3]);
                if (p[3]>=bars || (rows[pat]&bit)) return 0;
                rows[pat]|=bit;
                for (unsigned i=4;i<n;i+=3+p[i+2]) if (++events[pat]>CF4_EVENTS) return 0;
                audible|=1u<<pat;
            }
        } else if (header) return 0;
        at+=n;
    }
    return !header || audible==(header[13]?3u:1u);
}
#endif
