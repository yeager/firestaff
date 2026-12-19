#include "theron_v1_cd_drive.h"
#include "theron_v1_native_cdda.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t rd(TheronV1CdDrive *d,unsigned reg) {
    uint8_t v=0; assert(theron_v1_cd_drive_read(d,0x1ff800u+reg,&v)); return v;
}
static void wr(TheronV1CdDrive *d,unsigned reg,uint8_t v) {
    assert(theron_v1_cd_drive_write(d,0x1ff800u+reg,v));
}
static void ack(TheronV1CdDrive *d) { wr(d,2,0xe0); wr(d,2,0x60); }
static void command(TheronV1CdDrive *d,const uint8_t *cmd,unsigned n) {
    wr(d,1,0x81); wr(d,0,0);
    for (unsigned i=0;i<n;i++) {
        assert(rd(d,0)==0xd0); wr(d,1,cmd[i]); ack(d);
    }
}
static void finish(TheronV1CdDrive *d) {
    assert(rd(d,0)==0xd8 && rd(d,1)==0); ack(d);
    assert(rd(d,0)==0xf8 && rd(d,1)==0); ack(d);
    assert(rd(d,0)==0);
}
static uint8_t data(TheronV1CdDrive *d) {
    assert(rd(d,0)==0xc8);
    uint8_t v=rd(d,8);
    assert(theron_v1_cd_drive_advance(d,44));
    assert(d->ack);
    assert(theron_v1_cd_drive_advance(d,1));
    return v;
}
/* Consume CHECK CONDITION and its persistent sense. */
static void condition(TheronV1CdDrive *d,uint8_t key,uint8_t asc) {
    assert(!d->unsupported && rd(d,0)==0xd8 && rd(d,1)==1);
    ack(d); assert(rd(d,0)==0xf8 && rd(d,1)==0);
    ack(d); assert(rd(d,0)==0);
    const uint8_t request[6]={3,0,0,0,18,0};
    command(d,request,6);
    for (unsigned j=0;j<18;j++) {
        uint8_t expected=j==0 ? 0x70 : j==2 ? key :
            j==7 ? 0x0a : j==12 ? asc : 0;
        assert(data(d)==expected);
    }
    finish(d);
}
/* Usage: test TRACK02 MD5 TOC. TOC is a real resolved disc table:
 * count leadout followed by number control start_lba for every track. */
int main(int argc,char **argv) {
    assert(argc==4 || argc==5);
    FILE *f=fopen(argv[1],"rb"); assert(f);
    assert(fseek(f,0,SEEK_END)==0); long n=ftell(f); assert(n>0);
    rewind(f); uint8_t *bytes=malloc((size_t)n); assert(bytes);
    assert(fread(bytes,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1CdMedia *m=theron_v1_cd_media_open(bytes,(size_t)n,argv[2]); assert(m);
    assert(!theron_v1_cd_media_open(bytes,(size_t)n,"00000000000000000000000000000000"));
    TheronV1CdToc toc={0}; f=fopen(argv[3],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2);
    assert(toc.count>=2 && toc.count<=THERON_CD_DRIVE_TRACKS);
    for(unsigned i=0;i<toc.count;i++) {
        unsigned number,control,lba;
        assert(fscanf(f,"%u %u %u",&number,&control,&lba)==3);
        assert(number<=99 && control<=15);
        toc.tracks[i]=(TheronV1CdTocTrack){(uint8_t)number,(uint8_t)control,lba};
    }
    fclose(f);
    TheronV1CdDrive d;
    assert(theron_v1_cd_drive_bind(&d,m,&toc));
    uint8_t signature;
    static const unsigned offsets[]={0xc1,0xc2,0xc3,0xc5,0xc6,0xc7};
    static const uint8_t values[]={0xaa,0x55,0,0xaa,0x55,3};
    for (unsigned i=0;i<sizeof values;i++) {
        assert(theron_v1_cd_drive_read(&d,0x1ff800u+offsets[i],&signature));
        assert(signature==values[i]);
    }

    TheronV1CdToc bad=toc; bad.tracks[1].control=0;
    assert(!theron_v1_cd_drive_bind(&d,m,&bad));
    uint8_t out[2048];
    assert(!theron_v1_cd_media_read_sector(m,theron_v1_cd_media_sector_count(m),out));
    /* PCE TEST UNIT READY ignores the remaining CDB bytes with media present. */
    const uint8_t ready[][6]={{0,0,0,0,0,0},{0,1,2,3,4,0xff}};
    for (unsigned i=0;i<sizeof ready/sizeof ready[0];i++) {
        command(&d,ready[i],6);
        finish(&d);
    }
    uint8_t dir[10]={0xde,0,0,0,0,0,0,0,0,0};
    wr(&d,2,0x60);
    command(&d,dir,10);
    assert(!theron_v1_cd_drive_irq_pending(&d));
    assert(data(&d)==0x01);
    unsigned count=toc.count; assert(data(&d)==(uint8_t)(((count/10)<<4)|(count%10)));
    assert(theron_v1_cd_drive_irq_pending(&d));
    assert(rd(&d,0)==0xd8 && (rd(&d,3)&0x20u));
    ack(&d);
    assert(rd(&d,0)==0xf8 && (rd(&d,3)&0x20u));
    ack(&d);
    assert(rd(&d,0)==0 && !(rd(&d,3)&0x20u));
    assert(!theron_v1_cd_drive_irq_pending(&d));
    /* PCE GET DIRECTORY INFO defaults unknown mode bytes to mode 0.
     * The high bit is not masked as it is in the PC-FX command. */
    static const uint8_t unknown_modes[]={3,0x81,0xff};
    for (unsigned i=0;i<sizeof unknown_modes;i++) {
        dir[1]=unknown_modes[i]; command(&d,dir,10);
        assert(data(&d)==0x01);
        assert(data(&d)==(uint8_t)(((count/10)<<4)|(count%10)));
        finish(&d);
    }
    dir[1]=1; command(&d,dir,10);
    uint32_t lead=toc.leadout+150u;
    unsigned lead_msf[]={lead/4500,lead/75%60,lead%75};
    for (unsigned i=0;i<3;i++)
        assert(data(&d)==(uint8_t)(((lead_msf[i]/10)<<4)|(lead_msf[i]%10)));
    finish(&d);
    dir[1]=2; dir[2]=2; command(&d,dir,10);
    uint32_t frame=toc.tracks[1].start_lba+150;
    unsigned msf[]={frame/4500,frame/75%60,frame%75};
    for(unsigned i=0;i<3;i++) assert(data(&d)==(uint8_t)(((msf[i]/10)<<4)|(msf[i]%10)));
    assert(data(&d)==toc.tracks[1].control);
    assert(theron_v1_cd_drive_irq_pending(&d)); finish(&d);
    assert(!theron_v1_cd_drive_irq_pending(&d));
    /* GETDIRINFO uses unchecked BCD_to_U8, then rejects values above
     * 99 (except AA, whose control is not available in this TOC). */
    static const uint8_t invalid_tracks[]={0x9a,0xa0,0xff};
    for (unsigned i=0;i<sizeof invalid_tracks;i++) {
        dir[2]=invalid_tracks[i]; command(&d,dir,10);
        condition(&d,5,0x22);
    }
    dir[2]=0x99; command(&d,dir,10);
    assert(toc.count<99);
    assert(data(&d)==0 && data(&d)==2 && data(&d)==0 && data(&d)==0);
    finish(&d);
    dir[2]=0x0a; command(&d,dir,10);
    frame=toc.tracks[9].start_lba+150u;
    msf[0]=frame/4500; msf[1]=frame/75%60; msf[2]=frame%75;
    for (unsigned i=0;i<3;i++)
        assert(data(&d)==(uint8_t)(((msf[i]/10)<<4)|(msf[i]%10)));
    assert(data(&d)==toc.tracks[9].control);
    finish(&d);
    /* At leadout the source starts the timed read; beyond it the
     * condition is immediate. */
    uint64_t first=UINT64_C(3)*2048*236250000/(UINT64_C(11)*126000);
    for (unsigned beyond=0;beyond<2;beyond++) {
        uint32_t at=toc.leadout+beyond;
        uint8_t r[6]={8,(uint8_t)(at>>16),(uint8_t)(at>>8),(uint8_t)at,1,0};
        command(&d,r,6);
        if (!beyond) {
            assert(rd(&d,0)==0x90);
            assert(theron_v1_cd_drive_advance(&d,first-1));
            assert(rd(&d,0)==0x90);
            assert(theron_v1_cd_drive_advance(&d,1));
        }
        condition(&d,5,0x25);
    }
    uint32_t lba=toc.tracks[1].start_lba+995;
    assert(lba<0x200000 && theron_v1_cd_media_sector_count(m)>996);
    uint8_t read[6]={8,(uint8_t)(lba>>16),(uint8_t)(lba>>8),(uint8_t)lba,2,0};
    command(&d,read,6);
    assert(rd(&d,0)==0x90 && !theron_v1_cd_drive_irq_pending(&d));
    assert(theron_v1_cd_drive_advance(&d,first-1)); assert(rd(&d,0)==0x90);
    assert(theron_v1_cd_drive_advance(&d,1)); assert(rd(&d,0)==0xc8);
    wr(&d,2,0x60); assert(theron_v1_cd_drive_irq_pending(&d));
    size_t width=(size_t)n==6596608u ? 2048u : 2352u;
    size_t gap=width==2048u ? 0u : (strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN)==0 ? 224u : 225u);
    for(unsigned sector=0;sector<2;sector++) {
        for(unsigned j=0;j<2048;j++) {
            size_t offset=(995u+sector+gap)*width+(width==2352u?16u:0u)+j;
            assert(offset<(size_t)n); assert(data(&d)==bytes[offset]);
        }
        if(!sector) {
            assert(rd(&d,0)==0x88);
            assert(theron_v1_cd_drive_advance(&d,UINT64_C(2048)*236250000/(UINT64_C(11)*126000)));
        }
    }
    assert(rd(&d,0)==0xd8 && theron_v1_cd_drive_irq_pending(&d));
    finish(&d); assert(!theron_v1_cd_drive_irq_pending(&d));
    if (!strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN)) {
        /* The original multi-BIN and normalized CUE use different
         * track starts. Read the same authenticated Track 02 offset. */
        assert(toc.tracks[1].start_lba==3738u || toc.tracks[1].start_lba==3590u);
        lba=toc.tracks[1].start_lba+84u;
        read[1]=(uint8_t)(lba>>16); read[2]=(uint8_t)(lba>>8);
        read[3]=(uint8_t)lba; read[4]=1;
        command(&d,read,6);
        assert(theron_v1_cd_drive_advance(&d,first));
        size_t start=(84u+gap)*width+(width==2352u ? 16u : 0u);
        assert(start+2048u<=(size_t)n);
        uint32_t hash=UINT32_C(2166136261);
        for (unsigned j=0;j<2048;j++) {
            uint8_t v=data(&d);
            assert(v==bytes[start+j]);
            if (j>=0x291u && j<0x303u)
                hash=(hash^v)*UINT32_C(16777619);
        }
        assert(hash==UINT32_C(0xa3abfd33));
        finish(&d);
    }
    /* Unknown command opcodes complete with ILLEGAL REQUEST / INVALID
     * COMMAND. REQUEST SENSE reports and clears it. Exercise both CDB
     * lengths and then a valid read on the same drive. */
    static const struct { uint8_t opcode; unsigned length; } unknown[]={
        {0x12,6},{0x28,10},{0xff,10}
    };
    for (unsigned i=0;i<sizeof unknown/sizeof *unknown;i++) {
        uint8_t bad[12]={0}; bad[0]=unknown[i].opcode;
        command(&d,bad,unknown[i].length);
        assert(!d.unsupported && rd(&d,0)==0xd8 && rd(&d,1)==1);
        ack(&d); assert(rd(&d,0)==0xf8 && rd(&d,1)==0);
        ack(&d); assert(rd(&d,0)==0);
        uint8_t sense[6]={3,0,0,0,18,0};
        command(&d,sense,6);
        for (unsigned j=0;j<18;j++) {
            uint8_t expected=j==0 ? 0x70 : j==2 ? 5 :
                j==7 ? 0x0a : j==12 ? 0x20 : 0;
            assert(data(&d)==expected);
        }
        finish(&d);
    }
    /* DoREAD6 ignores reserved address bits and the control byte. The
     * address and payload still come from the authenticated data track. */
    lba=toc.tracks[1].start_lba+995u;
    read[1]=(uint8_t)(0xe0u|(lba>>16));
    read[2]=(uint8_t)(lba>>8); read[3]=(uint8_t)lba;
    read[4]=1; read[5]=0xff;
    command(&d,read,6);
    assert(theron_v1_cd_drive_advance(&d,first));
    for (unsigned j=0;j<2048;j++) {
        size_t offset=(995u+gap)*width+(width==2352u ? 16u : 0u)+j;
        assert(data(&d)==bytes[offset]);
    }
    finish(&d);
    read[1]&=0x1fu; read[4]=2; read[5]=0;
    /* READ(6) to audio or outside the disc is a SCSI CHECK
     * CONDITION, followed by a persistent REQUEST SENSE response.
     * This differs from a valid data track whose bytes are unavailable
     * to this host, which remains unsupported. */
    for (unsigned bad=0;bad<2;bad++) {
        uint32_t at=bad ? toc.leadout+1u : toc.tracks[0].start_lba;
        uint8_t read_bad[6]={8,(uint8_t)(at>>16),(uint8_t)(at>>8),(uint8_t)at,1,0};
        command(&d,read_bad,6);
        assert(rd(&d,0)==0xd8 && rd(&d,1)==1 && !d.unsupported);
        ack(&d); assert(rd(&d,0)==0xf8 && rd(&d,1)==0);
        ack(&d); assert(rd(&d,0)==0);
        uint8_t request[6]={3,0,0,0,18,0};
        command(&d,request,6);
        for (unsigned j=0;j<18;j++) {
            uint8_t expected=j==0 ? 0x70 : j==2 ? (bad ? 5 : 3) :
                j==7 ? 0x0a : j==12 ? (bad ? 0x25 : 0x1d) : 0;
            assert(data(&d)==expected);
        }
        assert(rd(&d,3)&0x20u);
        finish(&d);
        assert(!(rd(&d,3)&0x20u));
    }
    uint8_t tur[6]={0}; command(&d,tur,6); finish(&d);
    /* A stopped transport rejects PAUSE. REQUEST SENSE reports the
     * reference's ILLEGAL REQUEST / AUDIO NOT PLAYING, then clears it. */
    TheronV1NativeCdda audio={.bound=true,.drive=&d};
    d.cdda=&audio;
    uint8_t pause[10]={0xda},sense[6]={3,0,0,0,10,0};
    command(&d,pause,10);
    assert(rd(&d,0)==0xd8 && rd(&d,1)==1);
    ack(&d); assert(rd(&d,0)==0xf8 && rd(&d,1)==0);
    ack(&d); assert(rd(&d,0)==0);
    for (unsigned attempt=0;attempt<2;attempt++) {
        command(&d,sense,6);
        for (unsigned j=0;j<18;j++) {
            uint8_t expected=j==0 ? 0x70 : j==7 ? 0x0a :
                !attempt && j==2 ? 5 : !attempt && j==12 ? 0x2c : 0;
            assert(data(&d)==expected);
        }
        finish(&d);
    }
    /* PCE Fast clears transfer-done on BUS_FREE, not on status/message
     * entry. Exercise both CD-DA commands using the authentic disc TOC.
     * The bound transport's first track is sufficient for this handshake
     * test; no audio samples are requested. */
    audio.start[0]=toc.tracks[0].start_lba;
    audio.end[0]=toc.tracks[1].start_lba;
    uint8_t cdda_cmd[10]={0xd8,1,1,0,0,0,0,0,0,0x80};
    for (unsigned op=0;op<2;op++) {
        cdda_cmd[0]=op ? 0xd9 : 0xd8;
        if (op) cdda_cmd[1]=0;
        command(&d,cdda_cmd,10);
        assert(rd(&d,0)==0xd8 && !!(rd(&d,3)&0x20u)==!op);
        ack(&d);
        assert(rd(&d,0)==0xf8 && !!(rd(&d,3)&0x20u)==!op);
        ack(&d);
        assert(rd(&d,0)==0 && !(rd(&d,3)&0x20u));
        assert(!theron_v1_cd_drive_irq_pending(&d));
    }
    d.cdda=NULL;
    wr(&d,4,2); assert(rd(&d,0)==0); wr(&d,4,0);
    uint8_t status3=rd(&d,3);
    assert((status3&~2u)==0 && rd(&d,3)==(uint8_t)(status3^2u));
    assert(!theron_v1_cd_drive_advance(&d,UINT64_MAX));
    if (argc==5) {
        f=fopen(argv[4],"rb"); assert(f);
        assert(fseek(f,0,SEEK_END)==0); long n19=ftell(f); assert(n19>0); rewind(f);
        uint8_t *b19=malloc((size_t)n19); assert(b19);
        assert(fread(b19,1,(size_t)n19,f)==(size_t)n19); fclose(f);
        bool jp=!strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN) ||
                !strcmp(argv[2],THERON_TRACK02_MD5_JP_ISO);
        const char *md19=jp ? (n19==6291456L ?
            "f9f069a5e489b91207f3156059b756f1" : THERON_V1_TRACK19_JP_REV1_RAW_MD5) :
            (n19==5984256L ? "51b40a17b92a30339957ba564aa0015c" :
             THERON_V1_TRACK19_US_RAW_MD5);
        TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(b19,(size_t)n19,md19);
        assert(m19 && toc.count==19);
        assert(theron_v1_cd_drive_bind_disc(&d,m,m19,&toc));
        TheronV1CdTransfer transfer;
        assert(!theron_v1_cd_transfer_begin(&transfer,m19,0,0,1,2,0x3000));
        lba=toc.tracks[18].start_lba+10;
        read[1]=(uint8_t)(lba>>16); read[2]=(uint8_t)(lba>>8);
        read[3]=(uint8_t)lba; read[4]=1;
        command(&d,read,6);
        assert(theron_v1_cd_drive_advance(&d,first));
        size_t width19=(size_t)n19==6291456u || (size_t)n19==5984256u ? 2048u : 2352u;
        size_t gap19=width19==2048u ? 0u : (jp ? 224u : 225u);
        for(unsigned j=0;j<2048;j++)
            assert(data(&d)==b19[(gap19+10u)*width19+(width19==2352u ? 16u : 0u)+j]);
        finish(&d);
        /* When the bound final track reaches leadout, a two-sector
         * request delivers its last sector before reporting end-of-volume. */
        size_t nsectors=theron_v1_cd_media_sector_count(m19);
        if (nsectors==toc.leadout-toc.tracks[18].start_lba) {
            lba=toc.leadout-1u;
            read[1]=(uint8_t)(lba>>16); read[2]=(uint8_t)(lba>>8);
            read[3]=(uint8_t)lba; read[4]=2;
            command(&d,read,6);
            assert(theron_v1_cd_drive_advance(&d,first));
            for (unsigned j=0;j<2048;j++)
                assert(data(&d)==b19[(gap19+nsectors-1u)*width19+
                    (width19==2352u ? 16u : 0u)+j]);
            assert(rd(&d,0)==0x88);
            assert(theron_v1_cd_drive_advance(&d,
                UINT64_C(2048)*236250000/(UINT64_C(11)*126000)));
            condition(&d,5,0x25);
        }
        theron_v1_cd_media_close(m19); free(b19);
    }
    theron_v1_cd_media_close(m); free(bytes);
    puts("Theron authenticated CD drive passed");
    return 0;
}
