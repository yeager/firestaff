#include "theron_v1_native_cdda.h"
#include "theron_v1_adpcm_dma.h"
#include "theron_v1_native_zip.h"
#include "theron_v1_native_jp_zip.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "theron_v1_cd_toc.h"

static uint64_t sector_tick(uint64_t n)
{ return (n*UINT64_C(37500)*122892u+16092u)/16093u; }
static uint8_t bcd(unsigned t)
{ return (uint8_t)((t/10u)*16u+t%10u); }
static void check_tracks(TheronV1NativeCdda *c,const TheronV1CdToc *toc)
{
    uint64_t tick=0;
    for (unsigned t=1;t<=18u;t++) {
        if (t==2u) continue;
        uint8_t start[10]={0xd8,0,0,0,0,0,0,0,0,0x80};
        uint8_t end[10]={0xd9,3,0,0,0,0,0,0,0,0x80};
        uint8_t status; bool done;
        start[2]=bcd(t); end[2]=bcd(t+1u);
        assert(theron_v1_native_cdda_command(c,toc,tick,start,&status,&done));
        assert(done && !status);
        assert(theron_v1_native_cdda_command(c,toc,tick,end,&status,&done));
        assert(!done && !status);
        uint64_t first=sector_tick(c->live.sector);
        assert(theron_v1_native_cdda_advance(c,first,&done) && !done);
        tick=first+UINT64_C(236250000)/110u;
        assert(theron_v1_native_cdda_advance(c,tick,&done) && !done);
        int16_t l,r; theron_v1_native_cdda_sample(c,tick,&l,&r);
        uint64_t sample=tick*16093u/(UINT64_C(37500)*209u);
        uint64_t offset=sample-c->live.sector*588u;
        const uint8_t *p=NULL;
        if (t==13u || t==17u) {
            unsigned i=t==13u ? 0u : 1u;
            p=c->audio[i]+offset*4u;
        } else {
            assert(c->extra[t-1u]);
            uint64_t pos=(toc->tracks[t-1u].start_lba-c->extra_base[t-1u])*2352u+
                offset*4u;
            assert(pos+4u<=c->extra_bytes[t-1u]);
            p=c->extra[t-1u]+pos;
        }
        int16_t el=(int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
        int16_t er=(int16_t)((uint16_t)p[2]|((uint16_t)p[3]<<8));
        assert(l==el && r==er);
        tick+=1000u;
    }
}
/* Ares AudioSetStopPosition sets an independent end LBA. Exercise a
 * verified second audio track using original JP/US bytes. */
static void check_range(TheronV1NativeCdda *c,const TheronV1CdToc *toc)
{
    uint8_t start[10]={0xd8,0,0x13,0,0,0,0,0,0,0x80};
    uint8_t end[10]={0xd9,3,0x15,0,0,0,0,0,0,0x80};
    uint8_t status; bool done;
    uint64_t tick=UINT64_C(1000000000000);
    assert(theron_v1_native_cdda_command(c,toc,tick,start,&status,&done));
    assert(done && !status);
    assert(theron_v1_native_cdda_command(c,toc,tick,end,&status,&done));
    assert(!done && !status && c->live.end==toc->tracks[14].start_lba);
    uint64_t sector=c->live.sector+toc->tracks[13].start_lba-toc->tracks[12].start_lba;
    tick=sector_tick(sector)+5000u;
    assert(theron_v1_native_cdda_advance(c,tick,&done) && !done);
    int16_t l,r; theron_v1_native_cdda_sample(c,tick,&l,&r);
    uint64_t sample=tick*16093u/(UINT64_C(37500)*209u);
    uint64_t offset=sample-c->live.sector*588u;
    uint32_t lba=c->live.start+(uint32_t)(offset/588u);
    assert(lba>=toc->tracks[13].start_lba && lba<toc->tracks[14].start_lba);
    assert(c->extra[13]);
    size_t pos=(size_t)(lba-c->extra_base[13])*2352u+(size_t)(offset%588u)*4u;
    assert(pos+4u<=c->extra_bytes[13]);
    const uint8_t *p=c->extra[13]+pos;
    assert(l==(int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8)));
    assert(r==(int16_t)((uint16_t)p[2]|((uint16_t)p[3]<<8)));
    /* Missing audio and data-track crossings cannot be played. */
    tick++;
    assert(theron_v1_native_cdda_command(c,toc,tick,start,&status,&done));
    const uint8_t *saved=c->extra[13]; c->extra[13]=NULL;
    assert(!theron_v1_native_cdda_command(c,toc,tick,end,&status,&done));
    c->extra[13]=saved;
    start[2]=0x01; end[2]=0x03;
    assert(theron_v1_native_cdda_command(c,toc,tick,start,&status,&done));
    assert(!theron_v1_native_cdda_command(c,toc,tick,end,&status,&done));
}
/* Vectors follow Mednafen CDAccess_Image::MakeSubPQ over the original
 * Rev 1 CUE, including stored pregaps and CRC-16/CCITT. The P channel is
 * stripped by PCE Fast StuffSubchannel. */
static void check_jp_subcode(TheronV1NativeCdda *original,TheronV1CdDrive *drive)
{
    static const struct { uint32_t lba; uint8_t q[12]; } vectors[]={
        {3366,{0x01,0x02,0x00,0x00,0x02,0x73,0x00,0x00,0x46,0x66,0x85,0xc3}},
        {3440,{0x41,0x02,0x00,0x00,0x01,0x74,0x00,0x00,0x47,0x65,0x5d,0xbf}},
        {3590,{0x41,0x02,0x01,0x00,0x00,0x00,0x00,0x00,0x49,0x65,0xe8,0x43}},
        {6811,{0x01,0x03,0x00,0x00,0x01,0x74,0x00,0x01,0x32,0x61,0x44,0x9e}},
        {6961,{0x01,0x03,0x01,0x00,0x00,0x00,0x00,0x01,0x34,0x61,0x78,0xcb}},
        {101622,{0x01,0x13,0x01,0x00,0x00,0x00,0x00,0x22,0x36,0x72,0xb0,0x93}},
        {174975,{0x01,0x19,0x00,0x00,0x02,0x73,0x00,0x38,0x55,0x00,0xe4,0xc2}},
        {175199,{0x41,0x19,0x01,0x00,0x00,0x00,0x00,0x38,0x57,0x74,0xf1,0x6e}}
    };
    TheronV1CdSubchannel *sub=drive->subchannel;
    assert(sub && theron_v1_cd_subchannel_matches_jp_original(sub,&drive->toc));
    uint8_t v=0;
    assert(!theron_v1_cd_subchannel_symbol(sub,drive->toc.leadout,0,&v));
    assert(!theron_v1_cd_subchannel_symbol(sub,0,96,&v));
    for (unsigned n=0;n<sizeof vectors/sizeof vectors[0];n++) {
        for (unsigned bit=0;bit<96;bit++) {
            assert(theron_v1_cd_subchannel_symbol(sub,vectors[n].lba,bit,&v));
            uint8_t want=(vectors[n].q[bit/8u] & (0x80u>>(bit%8u))) ? 0x40u : 0u;
            assert(v==want);
        }
    }
    /* Exercise the clocked FIFO on a copy of the real bound transport.
     * The source track 13 is authenticated by the original JP archive. */
    TheronV1NativeCdda c=*original;
    TheronV1CdDrive d=*drive;
    c.drive=&d; d.cdda=&c; d.port2=0x10;
    uint8_t start[10]={0xd8,0,0x13,0,0,0,0,0,0,0x80};
    uint8_t end[10]={0xd9,3,0x14,0,0,0,0,0,0,0x80};
    uint8_t status; bool done;
    assert(theron_v1_native_cdda_command(&c,&d.toc,0,start,&status,&done));
    assert(theron_v1_native_cdda_command(&c,&d.toc,0,end,&status,&done));
    uint64_t first=c.live.sector*588u;
    for (unsigned n=0;n<98u;n++) {
        uint64_t sample=first+n*6u;
        uint64_t tick=(sample*UINT64_C(37500)*209u+16092u)/16093u;
        assert(theron_v1_native_cdda_advance(&c,tick,&done) && !done);
        assert(theron_v1_cd_drive_irq_pending(&d));
        assert(theron_v1_cd_drive_read(&d,0x1ff807u,&v));
        uint8_t want=n==0 ? 0 : n==1 ? 0x80u :
            (vectors[5].q[(n-2u)/8u] & (0x80u>>((n-2u)%8u))) ? 0x40u : 0;
        assert(v==want && !theron_v1_cd_drive_irq_pending(&d));
    }
}
/* PAUSE checks the transport status, independently of whether a prior
 * SAPSP left a position available for a subsequent SAPEP. */
static void check_pause_stopped(TheronV1NativeCdda *original,const TheronV1CdToc *toc)
{
    TheronV1NativeCdda c=*original;
    c.drive=NULL; /* Exercise commands without changing the live drive. */
    uint8_t start[10]={0xd8,1,0x13,0,0,0,0,0,0,0x80};
    uint8_t end[10]={0xd9,3,0x14,0,0,0,0,0,0,0x80};
    uint8_t pause[10]={0xda},status;
    bool done;
    assert(theron_v1_native_cdda_command(&c,toc,0,start,&status,&done) && !status);
    assert(theron_v1_native_cdda_command(&c,toc,0,end,&status,&done) && !status);
    uint64_t finish=sector_tick(c.live.sector+c.live.end-c.live.start);
    assert(theron_v1_native_cdda_advance(&c,finish,&done) &&
        c.live.mode==THERON_CDDA_STOPPED);
    assert(theron_v1_native_cdda_command(&c,toc,finish,pause,&status,&done) &&
        status==1u && !done && c.live.mode==THERON_CDDA_STOPPED);
    /* A stopped position remains usable by SAPEP. */
    assert(theron_v1_native_cdda_command(&c,toc,finish+1u,end,&status,&done) &&
        !status && c.live.mode==THERON_CDDA_PLAYING);
    assert(theron_v1_native_cdda_command(&c,toc,finish+2u,pause,&status,&done) &&
        !status && c.live.mode==THERON_CDDA_PAUSED);
    assert(theron_v1_native_cdda_command(&c,toc,finish+3u,pause,&status,&done) &&
        !status && c.live.mode==THERON_CDDA_PAUSED);
    end[1]=0;
    assert(theron_v1_native_cdda_command(&c,toc,finish+4u,end,&status,&done) &&
        !status && c.live.mode==THERON_CDDA_STOPPED);
    assert(theron_v1_native_cdda_command(&c,toc,finish+5u,pause,&status,&done) &&
        status==1u && !done && c.live.mode==THERON_CDDA_STOPPED);
}
/* PCE Fast accepts the same original audio range in LBA and BCD
 * absolute MSF formats. Check both directions through the drive. */
static void set_address(uint8_t cmd[10],uint32_t lba,bool msf)
{
    memset(cmd+2,0,4);
    if (msf) {
        uint32_t f=lba+150u;
        cmd[2]=bcd(f/4500u);
        cmd[3]=bcd((f/75u)%60u);
        cmd[4]=bcd(f%75u);
        cmd[9]=0x40;
    } else {
        cmd[3]=(uint8_t)(lba>>16);
        cmd[4]=(uint8_t)(lba>>8);
        cmd[5]=(uint8_t)lba;
        cmd[9]=0;
    }
}
static void check_address_modes(TheronV1NativeCdda *original,TheronV1CdDrive *drive)
{
    for (unsigned mode=0;mode<2u;mode++) {
        TheronV1NativeCdda c=*original;
        TheronV1CdDrive d=*drive;
        c.drive=&d; d.cdda=&c;
        uint8_t cmds[2][10]={{0xd8,1},{0xd9,3}};
        set_address(cmds[0],d.toc.tracks[12].start_lba,mode!=0);
        set_address(cmds[1],d.toc.tracks[13].start_lba,mode==0);
        for (unsigned n=0;n<2u;n++) {
            assert(theron_v1_cd_drive_write(&d,0x1ff800u,0));
            for (unsigned i=0;i<10u;i++) {
                assert(theron_v1_cd_drive_write(&d,0x1ff801u,cmds[n][i]));
                assert(theron_v1_cd_drive_write(&d,0x1ff802u,0x80u));
                assert(theron_v1_cd_drive_write(&d,0x1ff802u,0));
            }
            uint8_t status;
            assert(d.phase==THERON_CD_STATUS &&
                theron_v1_cd_drive_read(&d,0x1ff801u,&status) && !status);
            for (unsigned i=0;i<2u;i++) {
                assert(theron_v1_cd_drive_write(&d,0x1ff802u,0x80u));
                assert(theron_v1_cd_drive_write(&d,0x1ff802u,0));
            }
            assert(d.phase==THERON_CD_BUS_FREE && !d.unsupported);
        }
        assert(c.live.start==d.toc.tracks[12].start_lba &&
            c.live.end==d.toc.tracks[13].start_lba);
        uint64_t first=sector_tick(c.live.sector);
        assert(theron_v1_cd_drive_advance(&d,first));
        uint64_t tick=first+UINT64_C(236250000)/110u;
        assert(theron_v1_cd_drive_advance(&d,tick-first));
        int16_t l,r; theron_v1_native_cdda_sample(&c,tick,&l,&r);
        uint64_t sample=tick*16093u/(UINT64_C(37500)*209u)-c.live.sector*588u;
        assert(sample*4u+4u<=c.bytes[0]);
        const uint8_t *p=c.audio[0]+sample*4u;
        assert(l==(int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8)) &&
            r==(int16_t)((uint16_t)p[2]|((uint16_t)p[3]<<8)));
    }
}
/* SAPSP/SAPEP interpret BCD track 00 as track 01 in PCE Fast.
 * Verify the alias through the drive handshake and authentic PCM. */
static void check_track_zero(TheronV1NativeCdda *original,TheronV1CdDrive *drive)
{
    TheronV1NativeCdda c=*original;
    TheronV1CdDrive d=*drive;
    c.drive=&d; d.cdda=&c;
    const uint8_t cmds[2][10]={
        {0xd8,1,0x00,0,0,0,0,0,0,0x80},
        {0xd9,3,0x02,0,0,0,0,0,0,0x80}
    };
    for (unsigned n=0;n<2u;n++) {
        assert(theron_v1_cd_drive_write(&d,0x1ff800u,0));
        for (unsigned i=0;i<10u;i++) {
            assert(theron_v1_cd_drive_write(&d,0x1ff801u,cmds[n][i]));
            assert(theron_v1_cd_drive_write(&d,0x1ff802u,0x80u));
            assert(theron_v1_cd_drive_write(&d,0x1ff802u,0));
        }
        uint8_t status;
        assert(d.phase==THERON_CD_STATUS &&
            theron_v1_cd_drive_read(&d,0x1ff801u,&status) && !status);
        for (unsigned i=0;i<2u;i++) {
            assert(theron_v1_cd_drive_write(&d,0x1ff802u,0x80u));
            assert(theron_v1_cd_drive_write(&d,0x1ff802u,0));
        }
        assert(d.phase==THERON_CD_BUS_FREE && !d.unsupported);
    }
    assert(c.live.start==d.toc.tracks[0].start_lba &&
        c.live.end==d.toc.tracks[1].start_lba);
    uint64_t first=sector_tick(c.live.sector);
    assert(theron_v1_cd_drive_advance(&d,first));
    int16_t l,r;
    uint64_t tick=first+UINT64_C(236250000)/110u;
    assert(theron_v1_cd_drive_advance(&d,tick-first));
    theron_v1_native_cdda_sample(&c,tick,&l,&r);
    uint64_t sample=tick*16093u/(UINT64_C(37500)*209u)-c.live.sector*588u;
    assert(c.extra[0] && sample*4u+4u<=c.extra_bytes[0]);
    const uint8_t *p=c.extra[0]+sample*4u;
    assert(l==(int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8)) &&
        r==(int16_t)((uint16_t)p[2]|((uint16_t)p[3]<<8)));
}
/* PCE Fast SAPEP mode 0 sets the endpoint and STOPPED even after
 * reset. The command succeeds without a transfer-done interrupt. */
static void check_idle_silent(TheronV1NativeCdda *original,TheronV1CdDrive *drive)
{
    TheronV1NativeCdda c=*original;
    TheronV1CdDrive d=*drive;
    c.drive=&d; d.cdda=&c;
    assert(!c.cd_active && c.live.mode==THERON_CDDA_STOPPED);
    const uint8_t cmd[10]={0xd9,0,0x14,0,0,0,0,0,0,0x80};
    assert(theron_v1_cd_drive_write(&d,0x1ff800u,0));
    for (unsigned i=0;i<10u;i++) {
        assert(theron_v1_cd_drive_write(&d,0x1ff801u,cmd[i]));
        assert(theron_v1_cd_drive_write(&d,0x1ff802u,0x80u));
        assert(theron_v1_cd_drive_write(&d,0x1ff802u,0));
    }
    uint8_t status;
    assert(d.phase==THERON_CD_STATUS && theron_v1_cd_drive_read(&d,0x1ff801u,&status));
    assert(!status && !(d.irq_flags&0x20u) && c.live.mode==THERON_CDDA_STOPPED);
    for (unsigned i=0;i<2u;i++) {
        assert(theron_v1_cd_drive_write(&d,0x1ff802u,0x80u));
        assert(theron_v1_cd_drive_write(&d,0x1ff802u,0));
    }
    assert(d.phase==THERON_CD_BUS_FREE && !d.unsupported);
}
static void run_us(const char *path)
{
    TheronV1NativeZip z={0};
    assert(theron_v1_native_zip_open_us(path,&z));
    TheronV1CdMedia *m=theron_v1_cd_media_open(z.track02,z.size02,THERON_TRACK02_MD5_US_ISO);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(z.track19,z.size19,"51b40a17b92a30339957ba564aa0015c");
    TheronV1CdDrive d; Theron_V1_AdpcmDevice dev; TheronV1AdpcmDma dma;
    TheronV1NativeCdda c={0}; uint8_t enabled=0;
    assert(m && m19 && theron_v1_cd_drive_bind_disc(&d,m,m19,&z.toc));
    theron_v1_adpcm_init(&dev); assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enabled,44100));
    assert(theron_v1_native_cdda_bind_us_clonecd_bytes(&c,&d,&dma,z.ccd,z.ccd_size,z.img,z.img_size));
    assert(c.audio_borrowed && c.audio[0]==z.img+(size_t)c.start[0]*2352u);
    check_address_modes(&c,&d);
    check_track_zero(&c,&d);
    check_idle_silent(&c,&d);
    check_pause_stopped(&c,&z.toc);
    check_tracks(&c,&z.toc);
    check_range(&c,&z.toc);
    theron_v1_native_cdda_close(&c);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m);
    theron_v1_native_zip_close(&z);
}
static void run_jp(const char *path)
{
    TheronV1NativeJpZip z={0};
    assert(theron_v1_native_jp_zip_open(path,&z));
    TheronV1CdMedia *m=theron_v1_cd_media_open(z.track02,z.size02,THERON_TRACK02_MD5_JP_BIN);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(z.track19,z.size19,"27d54f58154662885bb67d5967e5111e");
    TheronV1CdDrive d; Theron_V1_AdpcmDevice dev; TheronV1AdpcmDma dma;
    TheronV1NativeCdda c={0}; uint8_t enabled=0;
    assert(m && m19 && theron_v1_cd_drive_bind_disc(&d,m,m19,&z.toc));
    theron_v1_adpcm_init(&dev); assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enabled,44100));
    assert(theron_v1_native_cdda_bind_jp_original(&c,&d,&dma,z.audio13,z.size13,z.audio17,z.size17));
    assert(theron_v1_native_cdda_enable_jp_zip(&c,path));
    assert(!theron_v1_native_cdda_enable_jp_zip(&c,path));
    TheronV1CdSubchannel *sub=theron_v1_cd_subchannel_open_jp_original(&z.toc);
    assert(sub && theron_v1_cd_drive_bind_subchannel(&d,sub));
    check_jp_subcode(&c,&d);
    check_address_modes(&c,&d);
    check_track_zero(&c,&d);
    check_idle_silent(&c,&d);
    check_pause_stopped(&c,&z.toc);
    check_tracks(&c,&z.toc);
    check_range(&c,&z.toc);
    theron_v1_native_cdda_close(&c);
    theron_v1_cd_subchannel_close(sub);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m);
    theron_v1_native_jp_zip_close(&z);
}
static uint8_t *read_file(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && n<=16777216L && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p && fread(p,1,(size_t)n,f)==(size_t)n);
    fclose(f); *size=(size_t)n; return p;
}
static void run_jp_loose(const char *cue,const char *track02,const char *track19)
{
    char root[4096]; assert(strlen(cue)<sizeof root);
    strcpy(root,cue); char *slash=strrchr(root,'/'); assert(slash); *slash=0;
    size_t n2,n19;
    uint8_t *a=read_file(track02,&n2),*b=read_file(track19,&n19);
    TheronV1CdMedia *m=theron_v1_cd_media_open(a,n2,THERON_TRACK02_MD5_JP_ISO);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(b,n19,"f9f069a5e489b91207f3156059b756f1");
    TheronV1CdToc toc; assert(m && m19 && theron_v1_cd_toc_resolve(cue,root,m,m19,&toc));
    TheronV1CdDrive d; Theron_V1_AdpcmDevice dev; TheronV1AdpcmDma dma;
    TheronV1NativeCdda c={0}; uint8_t enabled=0;
    assert(theron_v1_cd_drive_bind_disc(&d,m,m19,&toc));
    theron_v1_adpcm_init(&dev); assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enabled,44100));
    assert(theron_v1_native_cdda_bind(&c,&d,&dma,cue,THERON_TRACK02_MD5_JP_ISO));
    check_tracks(&c,&toc);
    theron_v1_native_cdda_close(&c);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m); free(a); free(b);
}
static uint8_t *read_user_data(FILE *f,uint32_t first,unsigned count)
{
    uint8_t *p=malloc((size_t)count*2048u),sector[2352]; assert(p);
    assert(!fseek(f,(long)first*2352L,SEEK_SET));
    for (unsigned i=0;i<count;i++) {
        assert(fread(sector,1,sizeof sector,f)==sizeof sector);
        memcpy(p+(size_t)i*2048u,sector+16,2048u);
    }
    return p;
}
static void run_us_loose(const char *ccd,const char *img)
{
    TheronV1CdToc toc; assert(theron_v1_cd_toc_resolve_us_clonecd(ccd,&toc));
    FILE *f=fopen(img,"rb"); assert(f);
    uint8_t *a=read_user_data(f,toc.tracks[1].start_lba,3221u);
    uint8_t *b=read_user_data(f,toc.tracks[18].start_lba,2922u); fclose(f);
    TheronV1CdMedia *m=theron_v1_cd_media_open(a,3221u*2048u,THERON_TRACK02_MD5_US_ISO);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(b,2922u*2048u,"51b40a17b92a30339957ba564aa0015c");
    TheronV1CdDrive d; Theron_V1_AdpcmDevice dev; TheronV1AdpcmDma dma;
    TheronV1NativeCdda c={0}; uint8_t enabled=0;
    assert(m && m19 && theron_v1_cd_drive_bind_disc(&d,m,m19,&toc));
    theron_v1_adpcm_init(&dev); assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enabled,44100));
    assert(theron_v1_native_cdda_bind_us_clonecd(&c,&d,&dma,ccd,img));
    check_tracks(&c,&toc);
    theron_v1_native_cdda_close(&c);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m); free(a); free(b);
}
static void run_jp_original(const char *cue)
{
    char root[4096],p2[4096],p19[4096];
    assert(strlen(cue)+20u<sizeof root);
    strcpy(root,cue);
    char *ext=strrchr(root,'.'); assert(ext && !strcmp(ext,".cue")); *ext=0;
    snprintf(p2,sizeof p2,"%s (Track 02).bin",root);
    snprintf(p19,sizeof p19,"%s (Track 19).bin",root);
    char *slash=strrchr(root,'/'); assert(slash); *slash=0;
    size_t n2,n19;
    uint8_t *a=read_file(p2,&n2),*b=read_file(p19,&n19);
    TheronV1CdMedia *m=theron_v1_cd_media_open(a,n2,THERON_TRACK02_MD5_JP_BIN);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(b,n19,"27d54f58154662885bb67d5967e5111e");
    TheronV1CdToc toc;
    assert(m && m19 && theron_v1_cd_toc_resolve(cue,root,m,m19,&toc));
    assert(theron_v1_jp_original_toc_matches(&toc));
    TheronV1CdDrive d; Theron_V1_AdpcmDevice dev; TheronV1AdpcmDma dma;
    TheronV1NativeCdda c={0}; uint8_t enabled=0;
    assert(theron_v1_cd_drive_bind_disc(&d,m,m19,&toc));
    theron_v1_adpcm_init(&dev); assert(theron_v1_adpcm_dma_bind(&dma,&dev,&enabled,44100));
    assert(theron_v1_native_cdda_bind(&c,&d,&dma,cue,THERON_TRACK02_MD5_JP_ISO));
    check_tracks(&c,&toc);
    theron_v1_native_cdda_close(&c);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m); free(a); free(b);
}
int main(void)
{
    const char *us=getenv("FIRESTAFF_THERON_US_ZIP"),*jp=getenv("FIRESTAFF_THERON_JP_ZIP");
    const char *ccd=getenv("FIRESTAFF_THERON_US_CCD"),*img=getenv("FIRESTAFF_THERON_US_IMG");
    const char *cue=getenv("FIRESTAFF_THERON_JP_CUE"),*p2=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    const char *p19=getenv("FIRESTAFF_THERON_JP_TRACK19");
    const char *original=getenv("FIRESTAFF_THERON_JP_ORIGINAL_CUE");
    if (!us && !jp && !(ccd && img) && !(cue && p2 && p19) && !original) return 77;
    if (us) run_us(us);
    if (jp) run_jp(jp);
    if (ccd && img) run_us_loose(ccd,img);
    if (cue && p2 && p19) run_jp_loose(cue,p2,p19);
    if (original) run_jp_original(original);
    puts("PASS: original regional CDDA audio tracks"); return 0;
}
