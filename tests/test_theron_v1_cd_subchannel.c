#include "theron_v1_cd_subchannel.h"
#include "theron_v1_native_cdda.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void expected(const uint8_t *raw,unsigned lba,uint8_t mode,uint8_t out[10])
{
    const uint8_t *q=raw+(size_t)lba*96u+12u;
    out[0]=mode; out[1]=0;
    memcpy(out+2,q+1,5); memcpy(out+7,q+7,3);
}
static void check(TheronV1CdSubchannel *s,const uint8_t *raw,unsigned lba,uint8_t mode)
{
    uint8_t a[10],b[10]; expected(raw,lba,mode,a);
    theron_v1_cd_subchannel_reply(s,mode,b); assert(!memcmp(a,b,10));
}
static void command(TheronV1CdDrive *d,const uint8_t expected_reply[10])
{
    uint8_t v;
    assert(theron_v1_cd_drive_write(d,0x1ff800u,0));
    for (unsigned i=0;i<10;i++) {
        assert(theron_v1_cd_drive_write(d,0x1ff801u,i ? 0 : 0xdd));
        assert(theron_v1_cd_drive_write(d,0x1ff802u,0x80));
        assert(theron_v1_cd_drive_write(d,0x1ff802u,0));
    }
    for (unsigned i=0;i<10;i++) {
        assert(theron_v1_cd_drive_read(d,0x1ff801u,&v) && v==expected_reply[i]);
        assert(theron_v1_cd_drive_write(d,0x1ff802u,0x80));
        assert(theron_v1_cd_drive_write(d,0x1ff802u,0));
    }
    assert(d->phase==THERON_CD_STATUS);
    for (unsigned i=0;i<2;i++) {
        assert(theron_v1_cd_drive_write(d,0x1ff802u,0x80));
        assert(theron_v1_cd_drive_write(d,0x1ff802u,0));
    }
    assert(d->phase==THERON_CD_BUS_FREE);
}
/* PCE Fast clocks 98 symbols per sector, one per six stereo samples.
 * These are timing vectors over the authentic .sub, not generated disc data. */
static uint64_t sample_tick(unsigned sample)
{
    return ((uint64_t)sample*37500u*209u+16092u)/16093u;
}
static uint8_t raw_symbol(const uint8_t *raw,unsigned lba,unsigned index)
{
    uint8_t v=0;
    for (unsigned ch=1;ch<8u;ch++)
        if (raw[(size_t)lba*96u+ch*12u+index/8u] & (0x80u>>(index%8u)))
            v|=(uint8_t)(0x80u>>ch);
    return v;
}
static void check_fifo(TheronV1CdSubchannel *s,const uint8_t *raw)
{
    TheronV1NativeCdda c={.bound=true,.live={.sector=0,.start=727,.end=731,
        .mode=THERON_CDDA_PLAYING}};
    TheronV1CdDrive d={.bound=true,.subchannel=s,.cdda=&c,.port2=0x10};
    c.drive=&d;
    bool complete=false;
    uint8_t v;
    assert(!theron_v1_cd_subchannel_symbol(s,177709u,0,&v));
    assert(!theron_v1_cd_subchannel_symbol(s,0,96,&v));
    assert(!theron_v1_cd_drive_subcode(&d,0,96));
    assert(theron_v1_native_cdda_advance(&c,0,&complete));
    assert(theron_v1_cd_drive_irq_pending(&d));
    assert(theron_v1_cd_drive_read(&d,0x1ff807u,&v) && v==0);
    assert(!theron_v1_cd_drive_irq_pending(&d));
    assert(theron_v1_native_cdda_advance(&c,sample_tick(6)-1u,&complete));
    assert(!theron_v1_cd_drive_irq_pending(&d));
    assert(theron_v1_native_cdda_advance(&c,sample_tick(6),&complete));
    assert(theron_v1_cd_drive_read(&d,0x1ff807u,&v) && v==0x80u);
    for (unsigned i=0;i<96u;i++) {
        assert(theron_v1_native_cdda_advance(&c,sample_tick((i+2u)*6u),&complete));
        assert(theron_v1_cd_drive_irq_pending(&d));
        assert(theron_v1_cd_drive_read(&d,0x1ff807u,&v));
        assert(v==raw_symbol(raw,727,i));
        assert(!theron_v1_cd_drive_irq_pending(&d));
    }
    /* Full FIFO retains the first 16 symbols and drops later arrivals. */
    assert(theron_v1_native_cdda_advance(&c,sample_tick(588u+6u*20u),&complete));
    assert(d.subcode_count==16u && theron_v1_cd_drive_irq_pending(&d));
    d.port2=0;
    assert(!theron_v1_cd_drive_irq_pending(&d));
    d.port2=0x10;
    for (unsigned i=0;i<16u;i++) {
        uint8_t expected=i==0 ? 0 : i==1 ? 0x80u : raw_symbol(raw,728,i-2u);
        assert(theron_v1_cd_drive_read(&d,0x1ff807u,&v) && v==expected);
        assert(theron_v1_cd_drive_irq_pending(&d)==(i!=15u));
    }
    assert(theron_v1_cd_drive_read(&d,0x1ff807u,&v) && v==0);
    assert(theron_v1_native_cdda_advance(&c,sample_tick(588u+6u*21u)-1u,&complete));
    assert(!theron_v1_cd_drive_irq_pending(&d));
    assert(theron_v1_native_cdda_advance(&c,sample_tick(588u+6u*21u),&complete));
    assert(theron_v1_cd_drive_read(&d,0x1ff807u,&v) && v==raw_symbol(raw,728,19));
    /* A drive without raw P-W cannot supply authentic R-W. */
    d.subchannel=NULL;
    assert(!theron_v1_cd_drive_subcode(&d,727,0));
    assert(!theron_v1_cd_drive_read(&d,0x1ff807u,&v));
}
int main(void)
{
    const size_t size=177709u*96u;
    uint8_t *raw=malloc(size);
    assert(raw && fread(raw,1,size,stdin)==size && fgetc(stdin)==EOF);
    assert(!theron_v1_cd_subchannel_open(raw,size-1u));
    TheronV1CdSubchannel *s=theron_v1_cd_subchannel_open(raw,size); assert(s);
    uint8_t a[10]={0},b[10];
    theron_v1_cd_subchannel_reply(s,3,b); a[0]=3; assert(!memcmp(a,b,10));
    /* Authentic LBA 94 is ADR=2 and LBA 727 has a bad CRC. */
    theron_v1_cd_subchannel_observe(s,93,93); check(s,raw,93,0);
    theron_v1_cd_subchannel_observe(s,94,94); check(s,raw,93,2);
    theron_v1_cd_subchannel_observe(s,726,727); check(s,raw,726,3);
    TheronV1NativeCdda c={.bound=true,.live={.sector=0,.start=93,.end=96,.mode=THERON_CDDA_SEEK_PLAY}};
    TheronV1CdDrive d={.bound=true,.subchannel=s,.cdda=&c};
    c.drive=&d;
    bool complete;
    assert(theron_v1_native_cdda_advance(&c,0,&complete) && !complete);
    check(s,raw,93,0);
    assert(theron_v1_native_cdda_advance(&c,286400u,&complete) && !complete);
    check(s,raw,93,0); /* Sector 94 does not replace time Q. */
    assert(theron_v1_native_cdda_advance(&c,572800u,&complete) && !complete);
    check(s,raw,95,3); /* Normal end stops after reading sector 95. */
    expected(raw,95,3,a); command(&d,a);
    c.live.mode=THERON_CDDA_PAUSED;
    expected(raw,95,2,a); command(&d,a);
    c.live.mode=THERON_CDDA_PLAYING;
    expected(raw,95,0,a); command(&d,a);
    const char *path=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (path) {
        FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
        long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
        uint8_t *track=malloc((size_t)len); assert(track);
        assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
        TheronV1CdMedia *media=theron_v1_cd_media_open(track,(size_t)len,THERON_TRACK02_MD5_US_BIN);
        assert(media); free(track);
        d=(TheronV1CdDrive){.bound=true,.subchannel=s,.active_media=media,
            .active_start=3234u,.next_lba=3649u,.sector_due=1u,.sectors_left=1u,
            .sector_pos=2048u,.sector_len=2048u,.sector_pending=true,
            .phase=THERON_CD_READ_WAIT};
        assert(theron_v1_cd_drive_advance(&d,1u));
        check(s,raw,3649,3);
        assert(d.phase==THERON_CD_DATA_IN); /* First sector byte is pending. */
        /* This test consumed no data from the sector; finish it through ACK. */
        for (unsigned i=0;i<2048u;i++) {
            assert(theron_v1_cd_drive_write(&d,0x1ff802u,0x80));
            assert(theron_v1_cd_drive_write(&d,0x1ff802u,0));
        }
        assert(d.phase==THERON_CD_STATUS);
        for (unsigned i=0;i<2;i++) {
            assert(theron_v1_cd_drive_write(&d,0x1ff802u,0x80));
            assert(theron_v1_cd_drive_write(&d,0x1ff802u,0));
        }
        assert(d.phase==THERON_CD_BUS_FREE);
        expected(raw,3649,3,a); command(&d,a);
        theron_v1_cd_media_close(media);
    }
    check_fifo(s,raw);
    theron_v1_cd_subchannel_close(s); free(raw);
    puts("PASS: authentic US Q, CRC/ADR retention, timed audio and $DD response");
    return 0;
}
