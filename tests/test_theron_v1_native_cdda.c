#include "theron_v1_native_cdda.h"
#include "theron_v1_adpcm_dma.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void wr(TheronV1CdDrive *d,unsigned r,uint8_t v)
{ assert(theron_v1_cd_drive_write(d,0x1ff800u+r,v)); }
static uint8_t rd(TheronV1CdDrive *d,unsigned r)
{ uint8_t v; assert(theron_v1_cd_drive_read(d,0x1ff800u+r,&v)); return v; }
static void ack(TheronV1CdDrive *d) { wr(d,2,0xe0); wr(d,2,0x60); }
static void command(TheronV1CdDrive *d,const uint8_t cmd[10],uint8_t status)
{
    wr(d,0,0);
    for (unsigned i=0;i<10;i++) { assert(rd(d,0)==0xd0); wr(d,1,cmd[i]); ack(d); }
    assert(rd(d,0)==0xd8 && rd(d,1)==status);
    assert(!!(d->irq_flags&0x20u)==(cmd[0]==0xd8u && status==0));
    ack(d);
    assert(rd(d,0)==0xf8 && rd(d,1)==0); ack(d);
    assert(rd(d,0)==0);
}
static uint64_t sector_tick(uint64_t n)
{ return (n*UINT64_C(37500)*122892u+16092u)/16093u; }
static int16_t pcm(const uint8_t *p)
{ return (int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8)); }
/* Arguments are provided by run_theron_v1_cd_drive_test.py --kind handoff.
 * FIRESTAFF_THERON_JP_CUE names the original paired CUE. */
int main(int argc,char **argv)
{
    assert(argc==6);
    const char *cue=getenv("FIRESTAFF_THERON_JP_CUE");
    if (!cue) return 77;
    FILE *f=fopen(argv[1],"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *bytes=malloc((size_t)len); assert(bytes);
    assert(fread(bytes,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1CdMedia *media=theron_v1_cd_media_open(bytes,(size_t)len,argv[2]);
    free(bytes); assert(media);
    TheronV1CdToc toc={0}; f=fopen(argv[5],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count==19);
    for (unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
    TheronV1CdDrive d; Theron_V1_AdpcmDevice dev; TheronV1AdpcmDma dma;
    TheronV1NativeCdda cd; uint8_t enable=0;
    assert(theron_v1_cd_drive_bind(&d,media,&toc));
    theron_v1_adpcm_init(&dev);
    assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enable,44100));
    assert(!theron_v1_native_cdda_bind(&cd,&d,&dma,cue,"00000000000000000000000000000000"));
    assert(theron_v1_native_cdda_bind(&cd,&d,&dma,cue,THERON_TRACK02_MD5_JP_ISO));
    uint8_t pause_start[10]={0xd8,0,0x13,0,0,0,0,0,0,0x80};
    uint8_t once[10]={0xd9,3,0x14,0,0,0,0,0,0,0x80};
    uint8_t pause[10]={0xda};
    command(&d,pause,1); /* No preceding CD-DA command. */
    command(&d,pause_start,0);
    assert(cd.live.mode==THERON_CDDA_SEEK_PAUSE && !(d.irq_flags&0x20u));
    command(&d,once,0);
    assert(!(d.irq_flags&0x20u)); /* SAPEP has no immediate completion IRQ. */
    assert(cd.live.mode==THERON_CDDA_SEEK_PLAY);
    uint64_t first=sector_tick(cd.live.sector);
    assert(first>0 && theron_v1_cd_drive_advance(&d,first-1));
    assert(cd.live.mode==THERON_CDDA_SEEK_PLAY);
    assert(theron_v1_cd_drive_advance(&d,1) && cd.live.mode==THERON_CDDA_PLAYING);
    assert(theron_v1_adpcm_fade_write(&dma,d.now,0x08));
    /* Choose a nonzero authentic sample after a second of the fade. */
    uint64_t idx=cd.live.sector*588u+44100u;
    while ((idx-cd.live.sector*588u)*4u+4u<cd.bytes[0] &&
        !pcm(cd.audio[0]+(idx-cd.live.sector*588u)*4u)) ++idx;
    uint64_t tick=(idx*UINT64_C(37500)*209u+16092u)/16093u;
    assert(tick>d.now && theron_v1_cd_drive_advance(&d,tick-d.now));
    dma.mix_tick=tick-1u; dma.mix_remainder=0;
    int16_t out[2]={0};
    theron_v1_adpcm_dma_mix(&dma,44100,out,NULL,1);
    uint64_t sample=(dma.mix_tick*16093u)/(UINT64_C(37500)*209u);
    size_t off=(size_t)(sample-cd.live.sector*588u)*4u;
    assert(off+4<=cd.bytes[0]);
    unsigned gain=theron_v1_adpcm_fade_gain(&dma,dma.mix_tick,true);
    assert(gain<30000 && out[0]==(int16_t)((int64_t)pcm(cd.audio[0]+off)*gain/30000));
    assert(out[1]==(int16_t)((int64_t)pcm(cd.audio[0]+off+2)*gain/30000));
    uint64_t last=sector_tick(cd.live.sector+cd.live.end-cd.live.start-1u);
    assert(last>d.now && theron_v1_cd_drive_advance(&d,last-d.now));
    assert(cd.live.mode==THERON_CDDA_STOPPED);
    pause_start[2]=0x17; once[2]=0x18; once[1]=2;
    command(&d,pause_start,0); command(&d,once,0);
    first=sector_tick(cd.live.sector);
    assert(theron_v1_cd_drive_advance(&d,first-d.now));
    assert(cd.live.mode==THERON_CDDA_PLAYING);
    command(&d,pause,0);
    assert(cd.live.mode==THERON_CDDA_PAUSED);
    int16_t l,r; theron_v1_native_cdda_sample(&cd,d.now,&l,&r); assert(!l && !r);
    once[1]=2; command(&d,once,0);
    first=sector_tick(cd.live.sector);
    assert(theron_v1_cd_drive_advance(&d,first-d.now));
    last=sector_tick(cd.live.sector+cd.live.end-cd.live.start-1u);
    d.irq_flags&=(uint8_t)~0x20u; /* Observe the independent end IRQ. */
    assert(theron_v1_cd_drive_advance(&d,last-d.now));
    assert(cd.live.mode==THERON_CDDA_STOPPED && (d.irq_flags&0x20u));
    once[1]=1; command(&d,once,0);
    first=sector_tick(cd.live.sector);
    assert(theron_v1_cd_drive_advance(&d,first-d.now));
    last=sector_tick(cd.live.sector+cd.live.end-cd.live.start-1u);
    assert(theron_v1_cd_drive_advance(&d,last-d.now));
    assert(cd.live.mode==THERON_CDDA_SEEK_PLAY); /* Loop seeks again. */
    /* Full-byte mode selection follows PCE Fast SAPSP/SAPEP.
     * A nonzero SAPSP byte starts playing; unknown SAPEP modes play normally. */
    pause_start[1]=0x80;
    command(&d,pause_start,0);
    assert(cd.live.mode==THERON_CDDA_SEEK_PLAY);
    once[1]=0x80;
    command(&d,once,0);
    assert(cd.live.mode==THERON_CDDA_SEEK_PLAY && cd.play_mode==3u);
    /* PCE Fast SAPSP refreshes its 190 ms window on every repeat, without
     * seeking again, even if the repeated CDB requests pause. Use the actual
     * authenticated TOC and a fresh command owner for exact clock boundaries. */
    TheronV1NativeCdda repeat={0};
    repeat.bound=true;
    repeat.start[0]=toc.tracks[12].start_lba;
    repeat.end[0]=toc.tracks[13].start_lba;
    repeat.head_lba=repeat.start[0];
    uint8_t sapsp[10]={0xd8,1,0x13,0,0,0,0,0,0,0x80};
    uint8_t status=255; bool done=false;
    const uint64_t limit=(UINT64_C(236250000)*190u+10999u)/11000u;
    assert(theron_v1_native_cdda_command(&repeat,&toc,100,sapsp,&status,&done));
    assert(!status && done && repeat.live.mode==THERON_CDDA_SEEK_PLAY);
    TheronV1CddaEvent original=repeat.live;
    sapsp[1]=0;
    assert(theron_v1_native_cdda_command(&repeat,&toc,100+limit-1,sapsp,&status,&done));
    assert(!status && done && repeat.live.tick==original.tick &&
        repeat.live.sector==original.sector && repeat.live.mode==original.mode);
    uint64_t playing=sector_tick(repeat.live.sector);
    assert(playing>100+limit-1);
    assert(theron_v1_native_cdda_advance(&repeat,playing,&done));
    assert(repeat.live.mode==THERON_CDDA_PLAYING);
    original=repeat.live;
    assert(theron_v1_native_cdda_command(&repeat,&toc,playing+1,sapsp,&status,&done));
    assert(repeat.live.tick==original.tick && repeat.last_sapsp_tick==playing+1);
    assert(theron_v1_native_cdda_command(&repeat,&toc,playing+limit,sapsp,&status,&done));
    assert(repeat.live.tick==original.tick); /* limit-1 since last repeat */
    assert(theron_v1_native_cdda_command(&repeat,&toc,playing+2*limit,sapsp,&status,&done));
    assert(repeat.live.mode==THERON_CDDA_SEEK_PAUSE && repeat.live.tick!=original.tick);
    /* SAPEP while playing changes the endpoint/mode without resetting
     * read_sec or CDDAReadPos. The source also leaves an ongoing seek intact. */
    TheronV1NativeCdda end_change={0};
    end_change.bound=true; end_change.start[0]=toc.tracks[12].start_lba;
    end_change.end[0]=toc.tracks[13].start_lba;
    end_change.audio[0]=cd.audio[0];
    end_change.head_lba=end_change.start[0];
    sapsp[1]=1;
    assert(theron_v1_native_cdda_command(&end_change,&toc,100,sapsp,&status,&done));
    TheronV1CddaEvent before=end_change.live;
    uint8_t end_cmd[10]={0xd9,2,0x14,0,0,0,0,0,0,0x80};
    assert(theron_v1_native_cdda_command(&end_change,&toc,101,end_cmd,&status,&done));
    assert(!status && !done && end_change.live.mode==THERON_CDDA_SEEK_PLAY &&
        end_change.live.sector==before.sector && end_change.live.start==before.start);
    playing=sector_tick(before.sector);
    assert(theron_v1_native_cdda_advance(&end_change,playing,&done));
    before=end_change.live;
    assert(before.mode==THERON_CDDA_PLAYING);
    assert(theron_v1_native_cdda_command(&end_change, &toc,
        playing+1000,end_cmd,&status,&done));
    assert(!status && !done && end_change.live.mode==THERON_CDDA_PLAYING &&
        end_change.live.sector==before.sector && end_change.live.start==before.start &&
        end_change.play_mode==2u);
    /* A real SAPSP restart selects NORMAL, replacing SAPEP interrupt.
     * A suppressed repeated SAPSP above deliberately leaves mode alone. */
    assert(playing+1001-100>limit);
    assert(theron_v1_native_cdda_command(&end_change,&toc,playing+1001,
        sapsp,&status,&done));
    assert(end_change.live.mode==THERON_CDDA_SEEK_PLAY && end_change.play_mode==3u);
    theron_v1_native_cdda_close(&cd);
    assert(!d.cdda && !dma.cdda);
    theron_v1_cd_media_close(media);
    puts("Native CD-DA authentic JP command, sector, fade and pause checks passed");
    return 0;
}
