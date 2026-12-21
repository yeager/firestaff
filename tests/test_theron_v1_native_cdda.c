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
    /* SAPSP alone sets the endpoint to leadout, not the end of
     * the selected track. SAPEP below supplies the normal endpoint. */
    TheronV1NativeCdda standalone=cd;
    uint8_t standalone_start[10]={0xd8,1,0x13,0,0,0,0,0,0,0x80};
    uint8_t standalone_status=255; bool standalone_done=false;
    assert(theron_v1_native_cdda_command(&standalone,&toc,d.now,
        standalone_start,&standalone_status,&standalone_done));
    assert(!standalone_status && standalone_done && standalone.live.end==toc.leadout);
    uint64_t across=sector_tick(standalone.live.sector+
        toc.tracks[13].start_lba-standalone.live.start+1u);
    assert(theron_v1_native_cdda_advance(&standalone,across,&standalone_done));
    assert(standalone.live.mode==THERON_CDDA_PLAYING);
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
    uint64_t last=sector_tick(cd.live.sector+cd.live.end-cd.live.start);
    /* Normal playback includes the complete final sector. Compare
     * an authentic PCM sample after that sector has started. */
    uint64_t final_sample=sector_tick(cd.live.sector+cd.live.end-cd.live.start-1u)+1234u;
    assert(final_sample<last);
    int16_t tail_l,tail_r;
    theron_v1_native_cdda_sample(&cd,final_sample,&tail_l,&tail_r);
    uint64_t tail_index=final_sample*16093u/(UINT64_C(37500)*209u)-cd.live.sector*588u;
    assert(tail_index*4u+4u<=cd.bytes[0]);
    assert(tail_l==pcm(cd.audio[0]+tail_index*4u) &&
        tail_r==pcm(cd.audio[0]+tail_index*4u+2u));
    assert(last>d.now && theron_v1_cd_drive_advance(&d,last-d.now-1u));
    assert(cd.live.mode==THERON_CDDA_PLAYING);
    assert(theron_v1_cd_drive_advance(&d,1u));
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
    last=sector_tick(cd.live.sector+cd.live.end-cd.live.start);
    d.irq_flags&=(uint8_t)~0x20u; /* Observe the independent end IRQ. */
    assert(theron_v1_cd_drive_advance(&d,last-d.now));
    assert(cd.live.mode==THERON_CDDA_STOPPED && (d.irq_flags&0x20u));
    /* Start a new track explicitly before testing a fresh loop.
     * SAPEP alone retains the stopped read position. */
    pause_start[1]=1; command(&d,pause_start,0);
    once[1]=1; command(&d,once,0);
    first=sector_tick(cd.live.sector);
    assert(theron_v1_cd_drive_advance(&d,first-d.now));
    uint64_t origin=cd.live.sector;
    last=sector_tick(origin+cd.live.end-cd.live.start-1u);
    assert(theron_v1_cd_drive_advance(&d,last-d.now));
    assert(cd.live.mode==THERON_CDDA_PLAYING && cd.live.sector==origin);
    /* The last sector is audible before the loop boundary. */
    int16_t final_l,final_r;
    theron_v1_native_cdda_sample(&cd,last+1234u,&final_l,&final_r);
    uint64_t final_index=(last+1234u)*16093u/(UINT64_C(37500)*209u)-origin*588u;
    assert(final_index*4u+4u<=cd.bytes[1]);
    assert(final_l==pcm(cd.audio[1]+final_index*4u) &&
        final_r==pcm(cd.audio[1]+final_index*4u+2u));
    uint64_t loop_at=sector_tick(origin+cd.live.end-cd.live.start);
    assert(theron_v1_cd_drive_advance(&d,loop_at-d.now));
    assert(cd.live.mode==THERON_CDDA_PLAYING && cd.live.sector>origin &&
        cd.live.tick==loop_at);
    /* Compare the first samples after the restart with original track 17. */
    uint64_t ordinary_sample_tick=loop_at+1234u;
    assert(theron_v1_cd_drive_advance(&d,ordinary_sample_tick-d.now));
    int16_t ordinary_l,ordinary_r;
    theron_v1_native_cdda_sample(&cd,ordinary_sample_tick,&ordinary_l,&ordinary_r);
    uint64_t index=ordinary_sample_tick*16093u/(UINT64_C(37500)*209u)-cd.live.sector*588u;
    assert(index*4u+4u<=cd.bytes[1]);
    assert(ordinary_l==pcm(cd.audio[1]+index*4u) &&
        ordinary_r==pcm(cd.audio[1]+index*4u+2u));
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
    /* Pause/resume retains the original PCM sample clock, including
     * sub-sector position. The reference copy plays uninterrupted. */
    TheronV1NativeCdda resume={0};
    resume.bound=true; resume.start[0]=toc.tracks[12].start_lba;
    resume.end[0]=toc.tracks[13].start_lba; resume.audio[0]=cd.audio[0];
    resume.bytes[0]=cd.bytes[0]; resume.head_lba=resume.start[0];
    /* The next audio track is only used to validate the extended range. */
    resume.extra[13]=cd.audio[0];
    assert(theron_v1_native_cdda_command(&resume,&toc,100,sapsp,&status,&done));
    end_cmd[2]=0x15;
    assert(theron_v1_native_cdda_command(&resume,&toc,101,end_cmd,&status,&done));
    uint64_t resume_first=sector_tick(resume.live.sector);
    assert(theron_v1_native_cdda_advance(&resume,resume_first,&done));
    uint64_t pause_at=resume_first+UINT64_C(236250000)/11u;
    assert(theron_v1_native_cdda_advance(&resume,pause_at,&done));
    TheronV1NativeCdda uninterrupted=resume;
    int16_t expected_l,expected_r,actual_l,actual_r;
    theron_v1_native_cdda_sample(&uninterrupted,pause_at+1234,&expected_l,&expected_r);
    assert(expected_l || expected_r);
    /* SAPEP SILENT stops output without resetting the sector or
     * intra-sector read position. A later SAPEP resumes at that position. */
    TheronV1NativeCdda silent_resume=resume;
    uint8_t silent_cmd[10]={0xd9,0,0x15,0,0,0,0,0,0,0x80};
    assert(theron_v1_native_cdda_command(&silent_resume,&toc,pause_at,
        silent_cmd,&status,&done));
    assert(!status && silent_resume.live.mode==THERON_CDDA_STOPPED);
    theron_v1_native_cdda_sample(&silent_resume,pause_at+1000,&actual_l,&actual_r);
    assert(!actual_l && !actual_r);
    uint64_t silent_end=pause_at+123456u;
    assert(theron_v1_native_cdda_command(&silent_resume,&toc,silent_end,
        end_cmd,&status,&done));
    assert(!status && silent_resume.live.mode==THERON_CDDA_PLAYING &&
        silent_resume.live.sector==resume.live.sector &&
        silent_resume.live.paused_ticks==123456u);
    theron_v1_native_cdda_sample(&silent_resume,silent_end+1234u,&actual_l,&actual_r);
    assert(actual_l==expected_l && actual_r==expected_r);
    uint8_t pause_cmd[10]={0xda};
    assert(theron_v1_native_cdda_command(&resume,&toc,pause_at,pause_cmd,&status,&done));
    assert(theron_v1_native_cdda_command(&resume,&toc,pause_at+100,pause_cmd,&status,&done));
    uint64_t resumed=pause_at+123456;
    theron_v1_native_cdda_sample(&resume,pause_at+1000,&actual_l,&actual_r);
    assert(!actual_l && !actual_r);
    assert(theron_v1_native_cdda_command(&resume,&toc,resumed,end_cmd,&status,&done));
    assert(resume.live.mode==THERON_CDDA_PLAYING && resume.live.paused_ticks==123456);
    theron_v1_native_cdda_sample(&resume,resumed+1234,&actual_l,&actual_r);
    assert(actual_l==expected_l && actual_r==expected_r);
    /* Change the endpoint to a sector already passed. The current sector
     * finishes before STOP/interrupt, with no seek or immediate IRQ. */
    uint64_t beyond=sector_tick(resume.live.sector+
        toc.tracks[13].start_lba-resume.start[0]+2u)+resume.live.paused_ticks+123u;
    assert(theron_v1_native_cdda_advance(&resume,beyond,&done));
    end_cmd[2]=0x14;
    /* A past endpoint also takes effect on the next sector load when
     * supplied while resuming from pause. Exercise all three modes. */
    for (unsigned mode=1;mode<=3u;++mode) {
        TheronV1NativeCdda paused=resume;
        end_cmd[1]=(uint8_t)mode;
        assert(theron_v1_native_cdda_command(&paused,&toc,beyond,pause_cmd,&status,&done));
        assert(theron_v1_native_cdda_command(&paused,&toc,beyond+123456u,end_cmd,&status,&done));
        uint64_t boundary=paused.live.finish_tick;
        assert(boundary>beyond+123456u && !done);
        assert(theron_v1_native_cdda_advance(&paused,boundary-1u,&done) && !done);
        assert(theron_v1_native_cdda_advance(&paused,boundary,&done));
        assert(done==(mode==2u));
        assert(paused.live.mode==(mode==1u ? THERON_CDDA_PLAYING : THERON_CDDA_STOPPED));
    }
    end_cmd[1]=2;
    assert(theron_v1_native_cdda_command(&resume,&toc,beyond,end_cmd,&status,&done));
    uint64_t finish=resume.live.finish_tick;
    assert(finish>beyond && !done && resume.live.mode==THERON_CDDA_PLAYING);
    /* The same past-end request in loop mode reloads the start sector
     * directly at the boundary, with no intervening seek or IRQ. */
    TheronV1NativeCdda loop=resume;
    end_cmd[1]=1;
    assert(theron_v1_native_cdda_command(&loop,&toc,beyond,end_cmd,&status,&done));
    assert(loop.live.finish_tick==finish && loop.play_mode==1u);
    assert(theron_v1_native_cdda_advance(&loop,finish-1,&done) && !done);
    assert(theron_v1_native_cdda_advance(&loop,finish,&done) && !done);
    assert(loop.live.mode==THERON_CDDA_PLAYING && loop.live.tick==finish &&
        loop.live.sector>resume.live.sector && loop.live.finish_tick>finish);
    uint64_t sample_tick=finish+1234u;
    uint64_t sample_index=(sample_tick-loop.live.paused_ticks)*16093u/
        (UINT64_C(37500)*209u)-loop.live.sector*588u;
    assert(sample_index*4u+4u<=cd.bytes[0]);
    int16_t loop_l,loop_r;
    theron_v1_native_cdda_sample(&loop,sample_tick,&loop_l,&loop_r);
    assert(loop_l==pcm(cd.audio[0]+sample_index*4u) &&
        loop_r==pcm(cd.audio[0]+sample_index*4u+2u));
    uint64_t next_finish=loop.live.finish_tick;
    assert(theron_v1_native_cdda_advance(&loop,next_finish,&done) && !done);
    assert(loop.live.mode==THERON_CDDA_PLAYING && loop.live.tick==next_finish &&
        loop.live.finish_tick>next_finish);
    assert(theron_v1_native_cdda_advance(&resume,finish-1,&done) && !done);
    assert(theron_v1_native_cdda_advance(&resume,finish,&done) && done &&
        resume.live.mode==THERON_CDDA_STOPPED);
    /* $1804 reset stops the actual CDDA transport and cancels pending
     * data reads. Holding reset high must not enqueue repeated stops. */
    pause_start[1]=1;
    command(&d,pause_start,0);
    uint64_t reset_first=sector_tick(cd.live.sector);
    assert(theron_v1_cd_drive_advance(&d,reset_first-d.now));
    assert(cd.live.mode==THERON_CDDA_PLAYING && cd.cd_active);
    wr(&d,4,2);
    assert(cd.live.mode==THERON_CDDA_STOPPED && !cd.cd_active &&
        d.phase==THERON_CD_BUS_FREE && !(d.irq_flags&0x70u));
    unsigned event_count=cd.count;
    wr(&d,4,2);
    assert(cd.count==event_count);
    int16_t reset_l,reset_r;
    theron_v1_native_cdda_sample(&cd,d.now,&reset_l,&reset_r);
    assert(!reset_l && !reset_r);
    /* Each READ(6) calls cdda_stop to acquire the drive. A long
     * sequence of reads while CDDA is idle must not exhaust the
     * mixer event queue even when no audio samples are consumed. */
    TheronV1NativeCdda idle=cd;
    unsigned idle_count=idle.count;
    for (unsigned i=0;i<THERON_CDDA_EVENTS+1u;i++)
        assert(theron_v1_native_cdda_stop(&idle,d.now+i));
    assert(idle.count==idle_count && idle.live.mode==THERON_CDDA_STOPPED);
    wr(&d,4,0);
    uint8_t read_cmd[6]={8,0,0,0,1,0};
    uint32_t data_lba=toc.tracks[1].start_lba;
    read_cmd[1]=(uint8_t)(data_lba>>16);
    read_cmd[2]=(uint8_t)(data_lba>>8); read_cmd[3]=(uint8_t)data_lba;
    wr(&d,0,0);
    for (unsigned i=0;i<6;i++) {
        assert(rd(&d,0)==0xd0); wr(&d,1,read_cmd[i]); ack(&d);
    }
    assert(d.sector_pending);
    uint64_t due=d.sector_due;
    wr(&d,4,2);
    assert(!d.sector_pending && d.phase==THERON_CD_BUS_FREE);
    assert(theron_v1_cd_drive_advance(&d,due-d.now+1u));
    assert(!(d.irq_flags&0x70u) && d.phase==THERON_CD_BUS_FREE);
    /* Manual ACK writes do not cancel the 45-tick auto-ACK timer.
     * Exercise the overlap using actual Track 02 bytes. */
    wr(&d,4,0); wr(&d,0,0);
    for (unsigned i=0;i<6;i++) {
        assert(rd(&d,0)==0xd0); wr(&d,1,read_cmd[i]); ack(&d);
    }
    assert(d.sector_pending);
    assert(theron_v1_cd_drive_advance(&d,d.sector_due-d.now));
    uint8_t sector_data[2048];
    assert(theron_v1_cd_media_read_sector(media,0,sector_data));
    assert(rd(&d,8)==sector_data[0] && d.ack_pending && d.ack);
    uint64_t clear_at=d.ack_due;
    wr(&d,2,0x60); assert(rd(&d,1)==sector_data[1] && d.ack_pending);
    wr(&d,2,0xe0); assert(d.ack && d.ack_pending);
    assert(theron_v1_cd_drive_advance(&d,clear_at-d.now-1u));
    assert(d.ack && d.ack_pending);
    assert(theron_v1_cd_drive_advance(&d,1));
    assert(!d.ack && !d.ack_pending && rd(&d,2)==0xe0 &&
        rd(&d,0)==0xc8 && rd(&d,1)==sector_data[2]);
    theron_v1_native_cdda_close(&cd);
    assert(!d.cdda && !dma.cdda);
    theron_v1_cd_media_close(media);
    puts("Native CD-DA authentic JP command, sector, fade and pause checks passed");
    return 0;
}
