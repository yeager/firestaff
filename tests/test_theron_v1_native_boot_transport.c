#include "theron_v1_native_boot_transport.h"
#include "theron_v1_host_audio_clock_bridge.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool scan(void *context,TheronV1HostScanEvent event,unsigned line,int flags)
{
    (void)context; (void)event; (void)line; (void)flags;
    return true;
}
static void advance_to(TheronV1HostAudioClockBridge *clock,TheronV1CdDrive *drive,
    uint64_t due)
{
    assert(due>drive->now);
    while (drive->now<due) {
        uint64_t ticks=due-drive->now,used=0;
        if (ticks>100u*1365u) ticks=100u*1365u;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(clock,ticks,102,&used);
        assert(used && (r==THERON_V1_CLOCK_BRIDGE_ADVANCED || r==THERON_V1_CLOCK_BRIDGE_FRAME));
        assert(clock->line->master.elapsed_master==drive->now);
        int16_t samples[2*THERON_V1_ADPCM_MIX_MAX]={0};
        while (theron_v1_adpcm_schedule_mix(clock->audio,samples,THERON_V1_ADPCM_MIX_MAX)) {}
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME)
            assert(theron_v1_host_audio_clock_next_frame(clock));
    }
}
int main(int argc,char **argv)
{
    assert(argc==4 || argc==6);
    FILE *f=fopen(argv[1],"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneColdBootstrap *receipt=malloc(sizeof *receipt); assert(receipt);
    assert(theron_v1_scene_cold_bootstrap_read(track,(size_t)len,argv[2],receipt));
    TheronV1CdMedia *media=theron_v1_cd_media_open(track,(size_t)len,argv[2]); assert(media);
    TheronV1CdToc toc={0}; f=fopen(argv[argc-1],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count<=99);
    for (unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
    uint8_t *main=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(main && cd);
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1CdDrive drive;
    assert(theron_v1_cd_drive_bind(&drive,media,&toc));
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
    theron_v1_vdc_device_init(vdc);
    TheronV1VdcDisplayClock display={0};
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    TheronV1HostLineClock line={0};
    uint8_t control=0;
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_line_clock_attach_cd(&line,&drive));
    TheronV1AdpcmSchedule audio={0};
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    TheronV1HostAudioClockBridge clock={0};
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    TheronV1NativeBootTransport transport={0};
    bus.mpr[2]=0x81;
    assert(!theron_v1_native_boot_transport_begin(&transport,&drive,&bus,receipt));
    bus.mpr[2]=0x80;
    assert(theron_v1_native_boot_transport_begin(&transport,&drive,&bus,receipt));
    unsigned waits=0;
    for (unsigned n=0;;n++) {
        assert(n<13000);
        TheronV1NativeBootTransportResult result=theron_v1_native_boot_transport_step(&transport);
        assert(result!=THERON_BOOT_TRANSPORT_FAILED);
        if (result==THERON_BOOT_TRANSPORT_DONE) break;
        if (result==THERON_BOOT_TRANSPORT_WAIT) {
            uint64_t due=drive.ack_pending ? drive.ack_due : drive.sector_due;
            advance_to(&clock,&drive,due);
            waits++;
        }
    }
    assert(waits>0 && transport.written==sizeof receipt->bytes &&
        drive.phase==THERON_CD_BUS_FREE && !memcmp(cd+24*8192,receipt->bytes,sizeof receipt->bytes));
    assert(theron_v1_native_boot_transport_step(&transport)==THERON_BOOT_TRANSPORT_FAILED);
    receipt->bytes[0]^=1;
    assert(theron_v1_native_boot_transport_begin(&transport,&drive,&bus,receipt));
    advance_to(&clock,&drive,drive.sector_due);
    assert(theron_v1_native_boot_transport_step(&transport)==THERON_BOOT_TRANSPORT_FAILED);
    assert(transport.failed && !transport.written);
    free(vdc); free(main); free(cd); free(receipt); theron_v1_cd_media_close(media); free(track);
    puts("Theron native boot transport passed");
    return 0;
}
