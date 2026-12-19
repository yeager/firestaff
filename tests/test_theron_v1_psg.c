#include "theron_v1_psg.h"
#include <assert.h>
#include <string.h>

static void write_reg(TheronV1Psg *p,unsigned reg,unsigned value)
{ assert(theron_v1_psg_write(p,(uint16_t)reg,(uint8_t)value)); }
int main(void)
{
    TheronV1Psg p,q;
    int16_t l,r;
    /* PCE Fast RecalcUOFunc and Write(6): DDA remains selected with
     * channel enable clear. Noise requires enable, and writes update the
     * DDA latch only while enable is set. */
    {
        theron_v1_psg_init(&p);
        write_reg(&p,1,0xff);
        write_reg(&p,0,4);
        write_reg(&p,5,0xff);
        write_reg(&p,4,0xdf);
        write_reg(&p,6,31);
        write_reg(&p,7,0x9f);
        write_reg(&p,4,0x5f);
        theron_v1_psg_sample(&p,&l,&r);
        assert(l>0 && r>0);
        write_reg(&p,6,0);
        theron_v1_psg_sample(&p,&l,&r);
        assert(l>0 && r>0 && p.channel[4].dda_sample==31);
        write_reg(&p,4,0x1f);
        theron_v1_psg_sample(&p,&l,&r);
        assert(!l && !r);
    }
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
    assert(l<0 && r==0);
    theron_v1_psg_advance(&p,1);
    theron_v1_psg_sample(&p,&l,&r);
    assert(l>0 && r==0);
    write_reg(&p,4,0xdf);
    write_reg(&p,6,24);
    theron_v1_psg_sample(&p,&l,&r);
    assert(l>0 && r==0);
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
    /* Noise clocks while muted and while DDA is selected. Noise output
     * overrides DDA, and the waveform still advances under noise. */
    {
        theron_v1_psg_init(&p);
        write_reg(&p,0,4);
        write_reg(&p,7,0x9f); /* shortest noise divider */
        theron_v1_psg_advance(&p,33);
        assert(p.channel[4].lfsr==0x30000u);
        assert(p.channel[4].noise_out==0);
        write_reg(&p,1,0xff);
        write_reg(&p,5,0xff);
        write_reg(&p,4,0xdf);
        write_reg(&p,6,31);
        theron_v1_psg_sample(&p,&l,&r);
        assert(l<0 && r<0); /* noise, not the positive DDA value */
        write_reg(&p,4,0x9f);
        write_reg(&p,2,2);
        unsigned phase=p.channel[4].phase;
        theron_v1_psg_advance(&p,8);
        assert(p.channel[4].phase!=phase);
        write_reg(&p,7,0x1f);
        write_reg(&p,4,0);
        q=p;
        theron_v1_psg_advance(&p,4096);
        for (unsigned i=0;i<4096;i++) theron_v1_psg_advance(&q,1);
        assert(!memcmp(&p,&q,sizeof p));
        assert(p.channel[4].lfsr!=p.channel[5].lfsr);
    }
    /* PCE Fast LFO frequency multiplication, depth, trigger and
     * independent channel output. */
    {
        theron_v1_psg_init(&p);
        write_reg(&p,1,0xff);
        write_reg(&p,0,0);
        write_reg(&p,4,0x9f);
        write_reg(&p,5,0xff);
        write_reg(&p,2,10);
        write_reg(&p,0,1);
        write_reg(&p,4,0x9f);
        write_reg(&p,5,0xff);
        write_reg(&p,2,3);
        p.channel[1].wave[0]=16;
        p.channel[1].wave[1]=17;
        write_reg(&p,8,2);
        write_reg(&p,9,2);
        theron_v1_psg_advance(&p,1);
        assert(p.channel[0].timer==9 && p.channel[1].phase==1);
        assert(p.channel[1].timer==5);
        theron_v1_psg_advance(&p,6);
        assert(p.channel[1].phase==2 && p.channel[0].timer==3);
        /* Trigger holds phase zero, even with LFO depth nonzero. */
        write_reg(&p,9,0x83);
        assert(p.channel[1].phase==0);
        theron_v1_psg_advance(&p,100);
        assert(p.channel[1].phase==0);
        write_reg(&p,0,0);
        write_reg(&p,4,0);
        write_reg(&p,0,1);
        write_reg(&p,4,0xdf);
        write_reg(&p,6,31);
        theron_v1_psg_sample(&p,&l,&r);
        assert(l>0 && r>0); /* channel 1 remains audible */
        write_reg(&p,4,0x9f);
        write_reg(&p,8,0);
        write_reg(&p,9,1);
        q=p;
        theron_v1_psg_advance(&p,100000);
        for (unsigned i=0;i<100000;i++) theron_v1_psg_advance(&q,1);
        assert(!memcmp(&p,&q,sizeof p));
    }
    /* PCE Fast GetVL scale_tab and 5-bit attenuation. Exercise all
     * master/channel balances and volume values using a steady DDA sample. */
    {
        static const unsigned scale[16]={0,3,5,7,9,11,13,15,16,19,21,23,25,27,29,31};
        double gain[32]={1.0};
        for (unsigned i=1;i<31;++i) gain[i]=gain[i-1]*0.8408964152537145;
        gain[31]=0;
        theron_v1_psg_init(&p);
        write_reg(&p,0,0);
        write_reg(&p,4,0xdf);
        write_reg(&p,6,31);
        for (unsigned master=0;master<256;++master)
            for (unsigned balance=0;balance<256;++balance)
                for (unsigned volume=0;volume<32;++volume) {
                    write_reg(&p,1,master);
                    write_reg(&p,5,balance);
                    write_reg(&p,4,0xc0u|volume);
                    unsigned a=31u-volume+31u-scale[master>>4]+31u-scale[balance>>4];
                    unsigned b=31u-volume+31u-scale[master&15]+31u-scale[balance&15];
                    if (a>31) a=31;
                    if (b>31) b=31;
                    int el=(int)(15*gain[a]*(32767.0/96.0));
                    int er=(int)(15*gain[b]*(32767.0/96.0));
                    theron_v1_psg_sample(&p,&l,&r);
                    assert(l>=el-1 && l<=el+1 && r>=er-1 && r<=er+1);
                    if (a==31) assert(l==0);
                    if (b==31) assert(r==0);
                }
    }
    assert(!theron_v1_psg_write(&p,0x400,0));
    return 0;
}
