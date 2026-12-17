#include "theron_v1_psg.h"
#include <assert.h>
#include <string.h>

static void write_reg(TheronV1Psg *p,unsigned reg,unsigned value)
{ assert(theron_v1_psg_write(p,(uint16_t)reg,(uint8_t)value)); }
int main(void)
{
    TheronV1Psg p,q;
    int16_t l,r;
    theron_v1_psg_init(&p);
    write_reg(&p,1,0xff);
    write_reg(&p,0,0);
    write_reg(&p,5,0xf0);
    write_reg(&p,6,0);
    write_reg(&p,6,31);
    write_reg(&p,2,2);
    write_reg(&p,3,0);
    write_reg(&p,4,0x9f);
    theron_v1_psg_sample(&p,&l,&r);
    assert(l<0 && r<0 && l<r);
    theron_v1_psg_advance(&p,1);
    theron_v1_psg_sample(&p,&l,&r);
    assert(l>0 && r>0 && l>r);
    write_reg(&p,4,0xdf);
    write_reg(&p,6,24);
    theron_v1_psg_sample(&p,&l,&r);
    assert(l>0 && r>0);
    write_reg(&p,0,4);
    write_reg(&p,5,0xff);
    write_reg(&p,4,0x9f);
    write_reg(&p,7,0x9f);
    q=p;
    theron_v1_psg_advance(&p,12345);
    for (unsigned i=0;i<12345;i++) theron_v1_psg_advance(&q,1);
    assert(!memcmp(&p,&q,sizeof p));
    write_reg(&p,0,1);
    write_reg(&p,5,0xff);
    write_reg(&p,4,0x9f);
    write_reg(&p,2,3);
    write_reg(&p,8,7);
    write_reg(&p,9,2);
    q=p;
    theron_v1_psg_advance(&p,12345);
    for (unsigned i=0;i<12345;i++) theron_v1_psg_advance(&q,1);
    assert(!memcmp(&p,&q,sizeof p));
    assert(!theron_v1_psg_write(&p,0x400,0));
    return 0;
}
