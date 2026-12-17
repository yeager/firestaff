#include "theron_v1_syscard_cdda_transaction.h"
#include "theron_v1_native_cdda.h"
#include "theron_v1_track02.h"
#include "theron_v1_cd_toc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static TheronV1SyscardCddaResult finish(TheronV1SyscardCddaTransaction *t)
{
    for (unsigned i=0;i<100;i++) {
        TheronV1SyscardCddaResult r=theron_v1_syscard_cdda_step(t);
        if (r!=THERON_SYSCARD_CDDA_STEP) return r;
    }
    return THERON_SYSCARD_CDDA_INVALID;
}
int main(int argc,char **argv)
{
    assert(argc==6);
    bool jp=!strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN);
    if (jp ? !getenv("FIRESTAFF_THERON_JP_CUE") :
        (!getenv("FIRESTAFF_THERON_US_CCD") || !getenv("FIRESTAFF_THERON_US_IMG"))) return 77;
    FILE *f=fopen(argv[1],"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1CdMedia *media=theron_v1_cd_media_open(raw,(size_t)len,argv[2]);
    free(raw); assert(media);
    TheronV1CdToc toc={0}; f=fopen(argv[5],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count==19);
    for(unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
    if (!jp) assert(theron_v1_cd_toc_resolve_us_clonecd(getenv("FIRESTAFF_THERON_US_CCD"),&toc));
    TheronV1CdDrive drive; Theron_V1_AdpcmDevice dev; TheronV1AdpcmDma dma;
    TheronV1NativeCdda cd; uint8_t enabled=0;
    assert(theron_v1_cd_drive_bind(&drive,media,&toc));
    theron_v1_adpcm_init(&dev);
    assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enabled,44100));
    if (jp) assert(theron_v1_native_cdda_bind(&cd,&drive,&dma,
        getenv("FIRESTAFF_THERON_JP_CUE"),THERON_TRACK02_MD5_JP_ISO));
    else assert(theron_v1_native_cdda_bind_us_clonecd(&cd,&drive,&dma,
        getenv("FIRESTAFF_THERON_US_CCD"),getenv("FIRESTAFF_THERON_US_IMG")));
    TheronV1SyscardCddaTransaction t;
    uint8_t regs[8]={0x13,0,0,0x80,0x14,0,0,0x83};
    assert(!theron_v1_syscard_cdda_begin(&t,&drive,&dma,THERON_V1_AUDIO_CD_SUBQ,regs));
    regs[3]=0; assert(!theron_v1_syscard_cdda_begin(&t,&drive,&dma,THERON_V1_AUDIO_CD_PLAY,regs));
    regs[3]=0x80;
    for (unsigned i=0;i<2;i++) {
        regs[0]=i?0x17:0x13; regs[4]=i?0x18:0x14;
        assert(theron_v1_syscard_cdda_begin(&t,&drive,&dma,THERON_V1_AUDIO_CD_PLAY,regs));
        assert(t.cdb[0][0]==0xd8 && t.cdb[0][2]==regs[0] && t.cdb[0][9]==0x80);
        assert(t.cdb[1][0]==0xd9 && t.cdb[1][1]==3 && t.cdb[1][2]==regs[4]);
        assert(finish(&t)==THERON_SYSCARD_CDDA_DONE);
        assert(cd.live.mode==THERON_CDDA_SEEK_PLAY);
        assert(cd.live.start==toc.tracks[(i?17u:13u)-1u].start_lba);
        uint64_t ticks=(cd.live.sector*UINT64_C(37500)*122892u+16092u)/16093u;
        assert(ticks>drive.now && theron_v1_cd_drive_advance(&drive,ticks-drive.now));
        assert(cd.live.mode==THERON_CDDA_PLAYING);
    }
    regs[0]=0x0c;
    assert(theron_v1_syscard_cdda_begin(&t,&drive,&dma,THERON_V1_AUDIO_CD_FADE,regs));
    assert(finish(&t)==THERON_SYSCARD_CDDA_DONE && dma.fade_live.control==0x0c);
    assert(theron_v1_syscard_cdda_begin(&t,&drive,&dma,THERON_V1_AUDIO_CD_PAUSE,regs));
    assert(finish(&t)==THERON_SYSCARD_CDDA_DONE && cd.live.mode==THERON_CDDA_PAUSED);
    assert(theron_v1_syscard_cdda_begin(&t,&drive,&dma,THERON_V1_AUDIO_CD_PAUSE,regs));
    assert(finish(&t)==THERON_SYSCARD_CDDA_DONE);
    theron_v1_native_cdda_close(&cd); theron_v1_cd_media_close(media);
    puts("Native System Card CDDA transaction checks passed"); return 0;
}
