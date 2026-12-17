#include "theron_v1_scene_project_arithmetic.h"
#include "theron_v1_scene_ground_projection.h"

#define ARITH_TAG UINT32_C(0x41524931)

bool theron_v1_scene_project_arithmetic_read(const uint8_t *data,size_t size,
    const char *md5,TheronV1SceneProjectArithmeticSource *out)
{
    TheronV1SceneGroundProjectionSource source;
    if (!out || !theron_v1_scene_ground_projection_read(data,size,md5,&source))
        return false;
    *out=(TheronV1SceneProjectArithmeticSource){source.jp,ARITH_TAG};
    return true;
}

/* $59B9/$59BB. The source grows its accumulator from XY to
 * $1C/$1D and shifts $14/$15 and $16..$19 in place. Preserve untouched
 * scratch bytes on the early exits as well as on the ordinary path. */
static void multiply(uint8_t *r)
{
    uint16_t xy=0;
    r[0x1c]=r[0x1d]=0;
    if (!(r[0x16]|r[0x17]) || !(r[0x14]|r[0x15])) goto done;
    do {
        unsigned bit=r[0x14]&1u;
        uint16_t m=(uint16_t)(r[0x14]|(unsigned)r[0x15]<<8);
        m>>=1; r[0x14]=(uint8_t)m; r[0x15]=(uint8_t)(m>>8);
        if (bit) {
            unsigned sum=(unsigned)xy+r[0x16]+((unsigned)r[0x17]<<8);
            xy=(uint16_t)sum;
            if (sum>65535u) ++r[0x1c];
        }
        m=(uint16_t)(r[0x16]|(unsigned)r[0x17]<<8);
        r[0x16]=(uint8_t)(m<<1); r[0x17]=(uint8_t)(m>>7);
        if (m&0x8000u) goto phase2;
    } while (r[0x14]|r[0x15]);
    goto done;
phase2:
    r[0x18]=1;
    while (r[0x14]|r[0x15]) {
        unsigned bit=r[0x14]&1u;
        uint16_t m=(uint16_t)(r[0x14]|(unsigned)r[0x15]<<8);
        m>>=1; r[0x14]=(uint8_t)m; r[0x15]=(uint8_t)(m>>8);
        uint32_t mul=r[0x16]|(unsigned)r[0x17]<<8|(unsigned)r[0x18]<<16;
        if (bit) {
            unsigned sum=(unsigned)xy+(mul&65535u);
            xy=(uint16_t)sum;
            unsigned high=r[0x1c]+(mul>>16)+(sum>>16);
            r[0x1c]=(uint8_t)high;
            if (high>255u) ++r[0x1d];
        }
        uint32_t shifted=mul<<1;
        r[0x16]=(uint8_t)shifted; r[0x17]=(uint8_t)(shifted>>8);
        r[0x18]=(uint8_t)(shifted>>16);
        if (shifted&0x1000000u) goto phase3;
    }
    goto done;
phase3:
    r[0x19]=1;
    while (r[0x14]|r[0x15]) {
        unsigned bit=r[0x14]&1u;
        uint16_t m=(uint16_t)(r[0x14]|(unsigned)r[0x15]<<8);
        m>>=1; r[0x14]=(uint8_t)m; r[0x15]=(uint8_t)(m>>8);
        uint32_t mul=r[0x16]|(unsigned)r[0x17]<<8|(unsigned)r[0x18]<<16|
                     (uint32_t)r[0x19]<<24;
        if (bit) {
            unsigned sum=(unsigned)xy+(mul&65535u);
            xy=(uint16_t)sum;
            unsigned high=r[0x1c]+((mul>>16)&255u)+(sum>>16);
            r[0x1c]=(uint8_t)high;
            r[0x1d]=(uint8_t)(r[0x1d]+(mul>>24)+(high>>8));
        }
        mul<<=1;
        r[0x16]=(uint8_t)mul; r[0x17]=(uint8_t)(mul>>8);
        r[0x18]=(uint8_t)(mul>>16); r[0x19]=(uint8_t)(mul>>24);
    }
done:
    r[0x1a]=(uint8_t)xy; r[0x1b]=(uint8_t)(xy>>8);
}

/* $5A74/$5A76. The projected dividend has been shifted twice and is
 * at most $3FFF. Thus a nonzero divisor can be scaled without wrapping.
 * The source returns quotient in XY and remainder in $0B. */
static TheronV1SceneProjectArithmeticResult divide(uint8_t *r,uint16_t value,
    uint8_t divisor)
{
    if (!divisor) return (TheronV1SceneProjectArithmeticResult){0,0,0};
    uint8_t x=(uint8_t)value, a=(uint8_t)(value>>8), mask=255,shift=0;
    r[0x0d]=a; r[0x13]=mask;
    while (divisor<=r[0x0d]) {
        ++shift; divisor=(uint8_t)(divisor<<1);
        mask=(uint8_t)(mask<<1);
    }
    r[0x13]=mask; r[0x11]=divisor;
    for (unsigned n=shift+8u;n;--n) {
        unsigned carry=x>>7;
        x=(uint8_t)(x<<1);
        unsigned next=((unsigned)a<<1)|carry;
        a=(uint8_t)next;
        if (next>255u || a>=divisor) { a=(uint8_t)(a-divisor); ++x; }
    }
    r[0x0d]=a;
    a&=mask;
    a=(uint8_t)(a>>shift);
    r[0x0b]=a;
    uint8_t y=(uint8_t)((mask^255u)&r[0x0d]);
    return (TheronV1SceneProjectArithmeticResult){a,x,y};
}

bool theron_v1_scene_project_arithmetic(const TheronV1SceneProjectArithmeticSource *s,
    uint8_t *r,size_t size,bool decimal,TheronV1SceneProjectArithmeticResult *out)
{
    if (!s || s->tag!=ARITH_TAG || !r || size<8192u || decimal || !out)
        return false;
    r[0x14]=r[0xb8]; r[0x15]=r[0xb9];
    r[0x16]=0xb9; r[0x17]=0x7a;
    multiply(r);
    uint16_t p=(uint16_t)(r[0x1a]|(unsigned)r[0x1b]<<8);
    p>>=1; r[0x1a]=(uint8_t)p; r[0x1b]=(uint8_t)(p>>8);
    r[0x1e]=r[0x1a]; r[0x1f]=r[0x1b];
    r[0x14]=r[0xb6]; r[0x15]=r[0xb7];
    r[0x16]=11; r[0x17]=0;
    multiply(r);
    p=(uint16_t)((r[0x1a]|(unsigned)r[0x1b]<<8)+
                 (r[0x1e]|(unsigned)r[0x1f]<<8));
    r[0x1a]=(uint8_t)p; r[0x1b]=(uint8_t)(p>>8);
    p=(uint16_t)(p+8u);
    p>>=2; r[0x14]=(uint8_t)p;
    /* $5756 leaves $15 from the multiply untouched. */
    TheronV1SceneProjectArithmeticResult result=divide(r,p,r[0xba]);
    /* A is loaded from $0B after the divide, including divisor zero. */
    result.a=r[0x0b];
    *out=result;
    return true;
}
