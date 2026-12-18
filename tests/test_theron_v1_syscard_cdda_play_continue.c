#include "theron_v1_adpcm_dma.h"
#include "theron_v1_syscard_cdda_play_prefix.h"
#include "theron_v1_syscard_cdda_play_handshake.h"
#include "theron_v1_syscard_cdda_play_continue.h"
#include "theron_v1_native_cdda.h"
#include "theron_v1_cd_toc.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv)
{
    assert(argc==6);
    bool jp=!strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN);
    if (jp ? !getenv("FIRESTAFF_THERON_JP_CUE") :
        (!getenv("FIRESTAFF_THERON_US_CCD") || !getenv("FIRESTAFF_THERON_US_IMG"))) return 77;
    FILE *f=fopen(argv[1],"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*main=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0}; assert(raw && main && cd);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,argv[2]));
    TheronV1CdMedia *media=theron_v1_cd_media_open(raw,(size_t)len,argv[2]); assert(media);
    size_t base=jp ? 0x81800u : 0x82000u;
    for (size_t i=0;i<8192;i++) {
        size_t user=base+i,off=(user/2048u)*2352u+16u+user%2048u;
        assert(off<(size_t)len); cd[i]=raw[off];
    }
    TheronV1CdToc toc={0}; f=fopen(argv[5],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count==19);
    for (unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
    if (!jp) assert(theron_v1_cd_toc_resolve_us_clonecd(getenv("FIRESTAFF_THERON_US_CCD"),&toc));
    TheronV1CdDrive drive; Theron_V1_AdpcmDevice dev; TheronV1AdpcmDma dma;
    TheronV1NativeCdda audio; uint8_t enabled=0;
    assert(theron_v1_cd_drive_bind(&drive,media,&toc));
    theron_v1_adpcm_init(&dev); assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enabled,44100));
    if (jp) assert(theron_v1_native_cdda_bind(&audio,&drive,&dma,
        getenv("FIRESTAFF_THERON_JP_CUE"),THERON_TRACK02_MD5_JP_ISO));
    else assert(theron_v1_native_cdda_bind_us_clonecd(&audio,&drive,&dma,
        getenv("FIRESTAFF_THERON_US_CCD"),getenv("FIRESTAFF_THERON_US_IMG")));
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,
        theron_v1_cd_drive_read,theron_v1_cd_drive_write,&drive};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    uint16_t frame=jp ? 0x440d : 0x4411;
    main[0x1ff]=(uint8_t)(frame>>8); main[0x1fe]=(uint8_t)frame;
    const uint8_t regs[]={0x13,0,0,0x80,0x14,0,0,0x83};
    memcpy(main+0xf8,regs,8);
    TheronV1ColdCpu cpu={0xe012,0x83,0x03,0x02,0x41,0xfd};
    unsigned cycles; bool selected=false,first=false,returned=false,sent=false,second=false,saw_second_return=false;
    TheronV1CddaPlayContinuation continuation={0};
    for (unsigned i=0;i<1000000;i++) {
        if (!selected) {
            TheronV1CddaPlayPrefixResult r=theron_v1_syscard_cdda_play_prefix_step(&bus,&cpu,&cycles);
            assert(r!=THERON_CDDA_PLAY_PREFIX_INVALID);
            selected=r==THERON_CDDA_PLAY_PREFIX_HANDOFF;
        } else if (!first) {
            if (cpu.pc==0xe91bu || cpu.pc==0xe947u) {
                main[(uint8_t)(cpu.sp+1u)+0x100u]^=1;
                assert(theron_v1_syscard_cdda_play_handshake_step(&bus,&cpu,&cycles)==THERON_CDDA_PLAY_HANDSHAKE_INVALID);
                main[(uint8_t)(cpu.sp+1u)+0x100u]^=1;
            }
            TheronV1CddaPlayHandshakeResult r=theron_v1_syscard_cdda_play_handshake_step(&bus,&cpu,&cycles);
            if (r==THERON_CDDA_PLAY_HANDSHAKE_INVALID) fprintf(stderr,"invalid PC %04x step %u\n",cpu.pc,i);
            assert(r!=THERON_CDDA_PLAY_HANDSHAKE_INVALID);
            if (drive.command_size && drive.command[0]==0xd8) sent=true;
            first=r==THERON_CDDA_PLAY_HANDSHAKE_RETURN;
        } else {
            if (cpu.pc==0xeec1) saw_second_return=true;
            TheronV1CddaPlayContinueResult r=theron_v1_syscard_cdda_play_continue_step(
                &continuation,&bus,&cpu,&cycles);
            if (r==THERON_CDDA_CONTINUE_INVALID || r==THERON_CDDA_CONTINUE_BOUNDARY)
                fprintf(stderr,"continuation result %d PC %04x phase %u step %u\n",r,cpu.pc,continuation.phase,i);
            assert(r==THERON_CDDA_CONTINUE_STEP || r==THERON_CDDA_CONTINUE_DONE);
            if (drive.command_size && drive.command[0]==0xd9) second=true;
            returned=r==THERON_CDDA_CONTINUE_DONE;
        }
        assert(cycles && theron_v1_cd_drive_advance(&drive,(uint64_t)cycles*3u));
        if (returned) break;
    }
    assert(selected && sent && first && second && saw_second_return && returned);
    assert(cpu.pc==(uint16_t)(frame+1u) && cpu.sp==0xff);
    assert(main[0x29c]==0 && main[0x24c]==0xd9 && main[0x24d]==3);
    assert(audio.cd_active && audio.live.mode==THERON_CDDA_SEEK_PLAY);
    theron_v1_native_cdda_close(&audio); theron_v1_cd_media_close(media);
    free(raw); free(main); free(cd);
    puts("PASS: authentic CD_PLAY status, second command and source RTS"); return 0;
}
