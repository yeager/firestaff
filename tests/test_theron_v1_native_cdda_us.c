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
static void command(TheronV1CdDrive *d,const uint8_t cmd[10])
{
    wr(d,0,0);
    for (unsigned i=0;i<10;i++) { assert(rd(d,0)==0xd0); wr(d,1,cmd[i]); ack(d); }
    assert(rd(d,0)==0xd8 && rd(d,1)==0); ack(d);
    assert(rd(d,0)==0xf8 && rd(d,1)==0); ack(d); assert(rd(d,0)==0);
}
static uint64_t sector_tick(uint64_t n)
{ return (n*UINT64_C(37500)*122892u+16092u)/16093u; }
static TheronV1CdToc read_toc(const char *path)
{
    FILE *f=fopen(path,"rb"); assert(f);
    TheronV1CdToc toc={0}; char line[256]; int point=-1,control=-1,entry=0;
    while (fgets(line,sizeof line,f)) {
        if (!strncmp(line,"[Entry ",7)) { ++entry; point=control=-1; }
        else if (!strncmp(line,"Point=",6)) point=(int)strtol(line+6,NULL,0);
        else if (!strncmp(line,"Control=",8)) control=(int)strtol(line+8,NULL,0);
        else if (!strncmp(line,"PLBA=",5) && entry) {
            uint32_t lba=(uint32_t)strtoul(line+5,NULL,0);
            if (point==0xa2) toc.leadout=lba;
            else if (point>=1 && point<=19) {
                assert(control>=0); toc.tracks[point-1]=(TheronV1CdTocTrack){
                    (uint8_t)point,(uint8_t)control,lba}; ++toc.count;
            }
        }
    }
    fclose(f); return toc;
}
/* Extract only authenticated MODE1 user sectors from the original IMG.
 * The drive verifies the complete resulting US ISO identity. */
int main(void)
{
    const char *ccd=getenv("FIRESTAFF_THERON_US_CCD");
    const char *img=getenv("FIRESTAFF_THERON_US_IMG");
    if (!ccd || !img) return 77;
    TheronV1CdToc toc=read_toc(ccd); assert(toc.count==19);
    FILE *f=fopen(img,"rb"); assert(f);
    assert(!fseek(f,3234L*2352L,SEEK_SET));
    uint8_t *iso=malloc(6596608u),sector[2352]; assert(iso);
    for (unsigned i=0;i<3221;i++) {
        assert(fread(sector,1,sizeof sector,f)==sizeof sector);
        assert(sector[15]==1); memcpy(iso+i*2048u,sector+16,2048);
    }
    TheronV1CdMedia *media=theron_v1_cd_media_open(iso,6596608u,THERON_TRACK02_MD5_US_ISO);
    free(iso); assert(media);
    TheronV1CdDrive d; Theron_V1_AdpcmDevice dev; TheronV1AdpcmDma dma;
    TheronV1NativeCdda cd; uint8_t enabled=0;
    assert(theron_v1_cd_drive_bind(&d,media,&toc));
    theron_v1_adpcm_init(&dev);
    assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enabled,44100));
    assert(!theron_v1_native_cdda_bind_us_clonecd(&cd,&d,&dma,img,img));
    assert(theron_v1_native_cdda_bind_us_clonecd(&cd,&d,&dma,ccd,img));
    uint8_t start[10]={0xd8,0,0x13,0,0,0,0,0,0,0x80};
    uint8_t end[10]={0xd9,3,0x14,0,0,0,0,0,0,0x80};
    for (unsigned i=0;i<2;i++) {
        if (i) { start[2]=0x17; end[2]=0x18; }
        command(&d,start); command(&d,end);
        uint64_t first=sector_tick(cd.live.sector);
        assert(theron_v1_cd_drive_advance(&d,first-d.now));
        assert(cd.live.mode==THERON_CDDA_PLAYING);
        uint64_t tick=first+UINT64_C(236250000)/11u;
        assert(theron_v1_cd_drive_advance(&d,tick-d.now));
        int16_t l,r; theron_v1_native_cdda_sample(&cd,tick,&l,&r);
        uint64_t frame=tick*16093u/(UINT64_C(37500)*209u)-cd.live.sector*588u;
        uint64_t offset=(uint64_t)cd.start[i]*2352u+frame*4u;
        assert(!fseek(f,(long)offset,SEEK_SET) && fread(sector,1,4,f)==4);
        int16_t el=(int16_t)((uint16_t)sector[0]|((uint16_t)sector[1]<<8));
        int16_t er=(int16_t)((uint16_t)sector[2]|((uint16_t)sector[3]<<8));
        assert((el || er) && l==el && r==er);
        /* An actual US PCM track must resume at the same sample rather
         * than seeking back to its beginning after PAUSE/SAPEP. */
        TheronV1NativeCdda uninterrupted=cd;
        int16_t expected_l,expected_r;
        theron_v1_native_cdda_sample(&uninterrupted,tick+1234u,&expected_l,&expected_r);
        uint8_t pause[10]={0xda};
        command(&d,pause);
        assert(cd.live.mode==THERON_CDDA_PAUSED);
        uint64_t resumed=tick+123456u;
        assert(theron_v1_cd_drive_advance(&d,resumed-d.now));
        command(&d,end);
        assert(cd.live.mode==THERON_CDDA_PLAYING);
        assert(theron_v1_cd_drive_advance(&d,1234u));
        theron_v1_native_cdda_sample(&cd,resumed+1234u,&l,&r);
        assert(l==expected_l && r==expected_r);

    }
    theron_v1_native_cdda_close(&cd); fclose(f);
    theron_v1_cd_media_close(media);
    puts("Authentic US CloneCD CD-DA track 13/17 checks passed"); return 0;
}
