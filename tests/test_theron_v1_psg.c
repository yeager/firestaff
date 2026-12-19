#include "theron_v1_psg.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

static void write_reg(TheronV1Psg *p,unsigned reg,unsigned value)
{ assert(theron_v1_psg_write(p,(uint16_t)reg,(uint8_t)value)); }
/* Exercise PCE Fast Write(4/6) with bytes from authenticated game
 * executable sectors. The register sequence is a hardware test vector,
 * not a claim that the executable bytes are a game waveform. */
static void media_latch(const char *path, bool jp)
{
    if (!path) return;
    size_t size=jp ? 8102640u : 8104992u;
    const char *md5=jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN;
    FILE *f=fopen(path,"rb");
    assert(f);
    uint8_t *raw=malloc(size);
    assert(raw && fread(raw,1,size,f)==size && fgetc(f)==EOF);
    fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,size,md5));
    /* Track-relative user offset $264000 contains the native code. */
    size_t sector=(jp ? 224u : 225u)+0x264000u/2048u;
    const uint8_t *bytes=raw+sector*2352u+16u;
    TheronV1Psg p;
    theron_v1_psg_init(&p);
    write_reg(&p,0,0);
    for (unsigned i=0;i<32;++i) write_reg(&p,6,bytes[i]);
    assert(p.channel[0].phase==0);
    for (unsigned i=0;i<32;++i) assert(p.channel[0].wave[i]==(bytes[i]&31u));
    write_reg(&p,2,2);
    write_reg(&p,4,0x40);
    write_reg(&p,4,0);
    write_reg(&p,4,0x9f);
    assert(p.channel[0].phase==1 && p.channel[0].dda_sample==(bytes[1]&31u));
    theron_v1_psg_advance(&p,2);
    assert(p.channel[0].phase==2 && p.channel[0].dda_sample==(bytes[2]&31u));
    write_reg(&p,6,bytes[7]);
    assert(p.channel[0].phase==2 && p.channel[0].wave[2]==(bytes[7]&31u));
    assert(p.channel[0].dda_sample==(bytes[7]&31u));
    write_reg(&p,4,0);
    assert(p.channel[0].phase==2);
    write_reg(&p,6,bytes[8]);
    assert(p.channel[0].phase==3 && p.channel[0].wave[2]==(bytes[8]&31u));
    write_reg(&p,4,0xdf);
    write_reg(&p,6,bytes[9]);
    assert(p.channel[0].dda_sample==(bytes[9]&31u));
    write_reg(&p,4,0);
    assert(p.channel[0].phase==0 && p.channel[0].dda_sample==(bytes[0]&31u));
    assert(p.channel[0].timer==1);
    write_reg(&p,4,0x9f);
    assert(p.channel[0].phase==1 && p.channel[0].dda_sample==(bytes[1]&31u));
    free(raw);
}
int main(void)
{
    TheronV1Psg p,q;
    int16_t l,r;
    media_latch(getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),true);
    media_latch(getenv("FIRESTAFF_THERON_TRACK02_RAW"),false);
    /* Reset counter is 4096 clocks even when period registers are
     * subsequently written. Only DDA exit reloads the counter. */
    {
        theron_v1_psg_init(&p);
        write_reg(&p,2,2);
        write_reg(&p,4,0x9f);
        assert(p.channel[0].phase==1 && p.channel[0].timer==4095u);
        theron_v1_psg_advance(&p,4095);
        assert(p.channel[0].phase==1 && p.channel[0].timer==0);
        theron_v1_psg_advance(&p,1);
        assert(p.channel[0].phase==2 && p.channel[0].timer==1);
        write_reg(&p,4,0xdf);
        write_reg(&p,2,5);
        write_reg(&p,4,0x9f);
        assert(p.channel[0].phase==0 && p.channel[0].timer==4);
    }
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
    for (unsigned i=0;i<32;++i) write_reg(&p,6,i==2 ? 31 : 0);
    write_reg(&p,2,2);
    write_reg(&p,3,0);
    write_reg(&p,4,0x40);
    write_reg(&p,4,0);
    write_reg(&p,4,0x9f);
    theron_v1_psg_sample(&p,&l,&r);
    assert(l<0 && r==0);
    theron_v1_psg_advance(&p,2);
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
        theron_v1_psg_advance(&p,4096);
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
        write_reg(&p,4,0x40);
        write_reg(&p,4,0);
        write_reg(&p,4,0x9f);
        write_reg(&p,0,1);
        for (unsigned i=0;i<32;++i) write_reg(&p,6,i==3 ? 17 : 16);
        write_reg(&p,2,3);
        write_reg(&p,8,2);
        write_reg(&p,9,2);
        write_reg(&p,4,0x40);
        write_reg(&p,4,0);
        write_reg(&p,4,0x9f);
        write_reg(&p,5,0xff);
        theron_v1_psg_advance(&p,1);
        assert(p.channel[0].timer==8 && p.channel[1].phase==1);
        assert(p.channel[1].timer==4);
        theron_v1_psg_advance(&p,5);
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
