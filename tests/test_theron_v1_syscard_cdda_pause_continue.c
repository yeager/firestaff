#include "theron_v1_syscard_cdda_pause_continue.h"
#include "theron_v1_syscard_cd_hw_prefix.h"
#include "theron_v1_syscard_cd_select.h"
#include "theron_v1_syscard_cd_handshake.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_syscard_cdda_play_handshake.h"
#include "theron_v1_native_cdda.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test-only SCSI handshake. The payload is supplied from an authenticated
 * original .sub by the caller, never embedded in the test. */
typedef struct { uint8_t q[10],port; unsigned pos; } Device;
static bool read_io(void *ctx,uint32_t addr,uint8_t *v)
{
    Device *d=ctx;
    if (addr==0x1ff800u) *v=(uint8_t)(d->pos<10 ? (d->port&0x80u ? 0x88u : 0xc8u) :
        d->pos==10 ? (d->port&0x80u ? 0x98u : 0xd8u) :
        d->pos==11 ? (d->port&0x80u ? 0xb8u : 0xf8u) : 0u);
    else if (addr==0x1ff801u) *v=d->pos<10 ? d->q[d->pos] : 0u;
    else if (addr==0x1ff802u) *v=d->port;
    else return false;
    return true;
}
static bool write_io(void *ctx,uint32_t addr,uint8_t v)
{
    Device *d=ctx;
    if (addr!=0x1ff802u) return false;
    if ((d->port&0x80u) && !(v&0x80u)) ++d->pos;
    d->port=v; return true;
}
static void run(const char *path,const char *md5,size_t base,uint16_t jsr,const uint8_t *q)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*main=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0}; assert(raw && main && cd);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    for (size_t i=0;i<8192;i++) {
        size_t user=base+i,offset=(user/2048u)*2352u+16u+user%2048u;
        assert(offset<(size_t)len); cd[i]=raw[offset];
    }
    Device dev={0}; if (q) memcpy(dev.q,q,10);
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,read_io,write_io,&dev};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    main[0xfa]=0x56; main[0xfb]=0x22;
    uint16_t ret=(uint16_t)(jsr+2u);
    main[0x1ff]=(uint8_t)(ret>>8); main[0x1fe]=(uint8_t)ret;
    main[0x1fc]=0x9d; main[0x1fd]=0xef;
    TheronV1ColdCpu cpu={0xefd2,0xc8,0,0,0x01,0xfb};
    unsigned cycles=0;
    main[0x1fe]^=1;
    assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_CONTINUE_INVALID);
    main[0x1fe]^=1;
    for (unsigned i=0;i<6;i++) {
        TheronV1CddaPauseContinueResult r=theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles);
        assert(r==(i==5 ? THERON_CDDA_PAUSE_CONTINUE_INPUT : THERON_CDDA_PAUSE_CONTINUE_STEP));
        assert(cycles);
    }
    assert(cpu.pc==0xea3b && cpu.sp==0xf9 && main[0x1fa]==0xde && main[0x1fb]==0xef);
    assert(main[0xf8]==10 && main[0xf9]==0 && main[0xfa]==0x56 && main[0xfb]==0x22);
    if (q) {
        for (unsigned i=0;i<1000 && cpu.pc!=0xefdf;i++) {
            TheronV1CddaPauseContinueResult r=theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles);
            if (r!=THERON_CDDA_PAUSE_CONTINUE_STEP || !cycles) fprintf(stderr,"pc=%04x sp=%02x p=%02x r=%d pos=%u\n",cpu.pc,cpu.sp,cpu.p,r,dev.pos);
            assert(r==THERON_CDDA_PAUSE_CONTINUE_STEP && cycles);
        }
        assert(cpu.pc==0xefdf && cpu.sp==0xfb && dev.pos==10);
        assert(!memcmp(main+0x256,q,10));
        assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_CONTINUE_STEP);
        assert(cpu.pc==0xe9c5 && cpu.sp==0xf9 && cycles==7);
        assert(main[0x1fa]==0xe1 && main[0x1fb]==0xef);
        bool done=false;
        for (unsigned i=0;i<200;i++) {
            TheronV1CddaPauseContinueResult r=theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles);
            if (r==THERON_CDDA_PAUSE_CONTINUE_DONE) { done=true; break; }
            if (r!=THERON_CDDA_PAUSE_CONTINUE_STEP)
                fprintf(stderr,"status pc=%04x sp=%02x p=%02x r=%d pos=%u\n",cpu.pc,cpu.sp,cpu.p,r,dev.pos);
            assert(r==THERON_CDDA_PAUSE_CONTINUE_STEP && cycles);
        }
        assert(done && cycles==7 && cpu.pc==(uint16_t)(ret+1u) && cpu.sp==0xff);
        assert(dev.pos==12);

    }
    cpu.pc=0xefd2; cpu.a=0xd8; cpu.sp=0xfb;
    assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_CONTINUE_STEP);
    assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_CONTINUE_STEP);
    assert(cpu.pc==0xefdf);
    cpu.pc=0xefe6;
    assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_CONTINUE_STEP);
    assert(cpu.pc==0xe20b && cycles==7);
    /* $E900 and selection must accept only the genuine $EFCF frame. */
    cpu.pc=0xe900; cpu.sp=0xf9;
    main[0x1fa]=0xd1; main[0x1fb]=0xef;
    main[0x1fc]=0x9d; main[0x1fd]=0xef;
    main[0x1fe]=(uint8_t)ret; main[0x1ff]=(uint8_t)(ret>>8);
    assert(theron_v1_syscard_cd_hw_prefix_step(&bus,&cpu,&cycles)==THERON_CD_HW_PREFIX_STEP);
    assert(cpu.pc==0xe903);
    cpu.pc=0xe913;
    assert(theron_v1_syscard_cd_select_step(&bus,&cpu,&cycles)==THERON_CD_SELECT_STEP);
    assert(cpu.pc==0xe915);
    cpu.pc=0xe98a;
    assert(theron_v1_syscard_cd_handshake_step(&bus,&cpu,&cycles)==THERON_CD_HANDSHAKE_STEP);
    assert(cpu.pc==0xe98d);
    main[0x1fa]^=1; cpu.pc=0xe900;
    assert(theron_v1_syscard_cd_hw_prefix_step(&bus,&cpu,&cycles)==THERON_CD_HW_PREFIX_INVALID);
    free(raw); free(main); free(cd);
}
static void run_device(const char *path,const char *md5,size_t base,uint16_t jsr,
    const uint8_t *subbytes,size_t subsize,bool playing,unsigned fault)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*main=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0}; assert(raw && main && cd);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    for (size_t i=0;i<8192;i++) {
        size_t user=base+i,offset=(user/2048u)*2352u+16u+user%2048u;
        assert(offset<(size_t)len); cd[i]=raw[offset];
    }
    TheronV1CdSubchannel *sub=theron_v1_cd_subchannel_open(subbytes,subsize); assert(sub);
    theron_v1_cd_subchannel_observe(sub,48056u,48056u);
    TheronV1NativeCdda audio={.bound=true,.cd_active=true,.live={.sector=1000000000u,
        .start=48056u,.end=48057u,.mode=playing ? THERON_CDDA_SEEK_PLAY : THERON_CDDA_PAUSED}};
    TheronV1CdDrive drive={.bound=true,.subchannel=sub,.cdda=&audio};
    audio.drive=&drive;
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,
        theron_v1_cd_drive_read,theron_v1_cd_drive_write,&drive};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    main[0xfa]=0x56; main[0xfb]=0x22;
    uint16_t ret=(uint16_t)(jsr+2u);
    main[0x1ff]=(uint8_t)(ret>>8); main[0x1fe]=(uint8_t)ret;
    TheronV1ColdCpu cpu={0xe018,0x83,0x03,0x02,0x41,0xfd};
    unsigned cycles=0;
    bool subq=false,handshake=false,done=false;
    for (unsigned i=0;i<200000;i++) {
        TheronV1CddaPausePrefixResult r=theron_v1_syscard_cdda_pause_prefix_step(&bus,&cpu,&cycles);
        assert(r!=THERON_CDDA_PAUSE_PREFIX_INVALID && cycles);
        assert(theron_v1_cd_drive_advance(&drive,(uint64_t)cycles*3u));
        if (r==THERON_CDDA_PAUSE_PREFIX_SUBQ) { subq=true; break; }
    }
    assert(subq && cpu.pc==0xe900);
    for (unsigned i=0;i<200000;i++) {
        TheronV1CddaPlayHandshakeResult r=theron_v1_syscard_cdda_play_handshake_step(&bus,&cpu,&cycles);
        if (r==THERON_CDDA_PLAY_HANDSHAKE_INVALID)
            fprintf(stderr,"handshake pc=%04x sp=%02x p=%02x phase=%d\n",cpu.pc,cpu.sp,cpu.p,drive.phase);
        assert(r!=THERON_CDDA_PLAY_HANDSHAKE_INVALID && cycles);
        assert(theron_v1_cd_drive_advance(&drive,(uint64_t)cycles*3u));
        if (r==THERON_CDDA_PLAY_HANDSHAKE_RETURN) { handshake=true; break; }
    }
    assert(handshake && cpu.pc==0xefd2);
    bool nested=false,prefix=false;
    unsigned status_calls=0;
    bool sense_handshake=false,sense_command=false,sense_data=false,sense_status=false;
    uint8_t saved_command[10]={0};
    for (unsigned i=0;i<500000;i++) {
        if (cpu.pc==0xe9c5u && ++status_calls==(fault>=3u ? 1u : fault) && fault) {
            assert(theron_v1_scene_cold_bus_write(&bus,0x229b,1));
        }
        /* Exercise the source's $02 classifier branch after a real status
         * reset. The injected status is not a fabricated sense response. */
        if (fault>=3u && cpu.pc==0xefe6u) cpu.a=2;
        if (fault>=3u && cpu.pc==0xe213u) memcpy(saved_command,main+0x24c,10);
        if (fault==3u && cpu.pc==0xe900u) {
            TheronV1CddaPauseContinueResult r=
                theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles);
            assert(r==THERON_CDDA_PAUSE_CONTINUE_BOUNDARY && cycles==0);
            assert(!memcmp(main+0x291,saved_command,10));
            assert(main[0x24c]==3 && main[0x250]==10);
            for (unsigned j=0;j<10;j++) {
                if (j!=0 && j!=4) assert(main[0x24c+j]==0);
                assert(main[0x256+j]==0);
            }
            assert(main[0x100u+(uint8_t)(cpu.sp+1u)]==0x65);
            assert(main[0x100u+(uint8_t)(cpu.sp+2u)]==0xf0);
            assert(main[0x100u+(uint8_t)(cpu.sp+3u)]==0x20);
            assert(main[0x100u+(uint8_t)(cpu.sp+4u)]==0xe2);
            done=true; break;
        }
        if (fault==4u) {
            if (cpu.pc==0xe900u && !sense_command) {
                sense_command=true; sense_handshake=true;
                assert(main[0x100u+(uint8_t)(cpu.sp+1u)]==0x65);
                assert(main[0x100u+(uint8_t)(cpu.sp+2u)]==0xf0);
                assert(!memcmp(main+0x291,saved_command,10));
            }
            if (sense_handshake && cpu.pc==0xf066u) {
                unsigned slot=0x100u+(uint8_t)(cpu.sp+3u);
                main[slot]^=1u;
                assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==
                    THERON_CDDA_PAUSE_CONTINUE_INVALID);
                main[slot]^=1u;
                sense_handshake=false;
            }
            if (sense_handshake) {
                TheronV1CddaPlayHandshakeResult h=theron_v1_syscard_cdda_play_handshake_step(&bus,&cpu,&cycles);
                if (h==THERON_CDDA_PLAY_HANDSHAKE_INVALID)
                    fprintf(stderr,"sense handshake pc=%04x sp=%02x phase=%d\n",cpu.pc,cpu.sp,drive.phase);
                assert(h!=THERON_CDDA_PLAY_HANDSHAKE_INVALID && cycles);
                assert(theron_v1_cd_drive_advance(&drive,(uint64_t)cycles*3u));
                continue;
            }
            if (cpu.pc==0xf078u) sense_data=true;
            if (cpu.pc==0xf07bu) {
                sense_status=true;
                assert(main[0x256]==0x70 && main[0x25d]==0x0a);
            }
            if (cpu.pc==0xe221u) {
                TheronV1CddaPauseContinueResult r=
                    theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles);
                assert(r==THERON_CDDA_PAUSE_CONTINUE_BOUNDARY && !cycles);
                assert(sense_command && sense_data && sense_status && drive.phase==THERON_CD_BUS_FREE);
                done=true; break;
            }
        }
        if (cpu.pc==0xef94u || cpu.pc==0xefc2u) prefix=true;
        if (prefix) {
            TheronV1CddaPausePrefixResult p=theron_v1_syscard_cdda_pause_prefix_step(&bus,&cpu,&cycles);
            assert(p!=THERON_CDDA_PAUSE_PREFIX_INVALID && cycles);
            assert(theron_v1_cd_drive_advance(&drive,(uint64_t)cycles*3u));
            if (p==THERON_CDDA_PAUSE_PREFIX_SUBQ) { prefix=false; nested=true; }
            continue;
        }
        if (cpu.pc==0xe900u) nested=true;
        if (nested) {
            TheronV1CddaPlayHandshakeResult h=theron_v1_syscard_cdda_play_handshake_step(&bus,&cpu,&cycles);
            assert(h!=THERON_CDDA_PLAY_HANDSHAKE_INVALID && cycles);
            assert(theron_v1_cd_drive_advance(&drive,(uint64_t)cycles*3u));
            if (h==THERON_CDDA_PLAY_HANDSHAKE_RETURN) {
                assert(cpu.pc==0xefb2u || cpu.pc==0xefd2u); nested=false;
            }
            continue;
        }
        TheronV1CddaPauseContinueResult r=theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles);
        if (r==THERON_CDDA_PAUSE_CONTINUE_DONE) { done=true; break; }
        if (r!=THERON_CDDA_PAUSE_CONTINUE_STEP && r!=THERON_CDDA_PAUSE_CONTINUE_INPUT)
            fprintf(stderr,"continuation pc=%04x sp=%02x p=%02x r=%d\n",cpu.pc,cpu.sp,cpu.p,r);
        assert((r==THERON_CDDA_PAUSE_CONTINUE_STEP || r==THERON_CDDA_PAUSE_CONTINUE_INPUT) && cycles);
        assert(theron_v1_cd_drive_advance(&drive,(uint64_t)cycles*3u));
    }
    assert(done);
    if (fault==4u) {
        assert(cpu.pc==0xe221u && status_calls==2u);
        theron_v1_cd_subchannel_close(sub); free(raw); free(main); free(cd); return;
    }
    if (fault==3u) {
        assert(cpu.pc==0xe900u && status_calls==1u);
        theron_v1_cd_subchannel_close(sub); free(raw); free(main); free(cd); return;
    }
    assert(cpu.pc==(uint16_t)(ret+1u) && cpu.sp==0xff);
    if (playing) assert(audio.live.mode==THERON_CDDA_PAUSED);
    if (fault) assert(status_calls>=fault+1u);
    uint8_t expected[10];
    theron_v1_cd_subchannel_reply(sub,playing && fault!=2u ? 0u : 2u,expected);
    assert(!memcmp(main+0x256,expected,10));
    assert(drive.phase==THERON_CD_BUS_FREE);
    theron_v1_cd_subchannel_close(sub); free(raw); free(main); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (getenv("FIRESTAFF_THERON_SUB_DEVICE")) {
        const size_t size=177709u*96u;
        uint8_t *sub=malloc(size);
        assert(sub && fread(sub,1,size,stdin)==size && fgetc(stdin)==EOF);
        if (!us) { free(sub); return 77; }
        run_device(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x4456u,sub,size,false,0);
        run_device(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x44acu,sub,size,false,0);
        run_device(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x4456u,sub,size,true,0);
        run_device(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x4456u,sub,size,false,1);
        run_device(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x4456u,sub,size,true,2);
        run_device(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x4456u,sub,size,false,3);
        run_device(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x4456u,sub,size,false,4);
        free(sub); puts("PASS: authentic US CD_PAUSE through live $DD, RTS and REQUEST SENSE continuation"); return 0;
    }
    uint8_t q[10]; const uint8_t *payload=NULL;
    if (getenv("FIRESTAFF_THERON_SUB_STDIN")) {
        assert(fread(q,1,10,stdin)==10 && fgetc(stdin)==EOF); payload=q;
    }
    if (!jp && !us) return 77;
    if (jp) { run(jp,THERON_TRACK02_MD5_JP_BIN,0x81800u,0x4450u,payload); run(jp,THERON_TRACK02_MD5_JP_BIN,0x81800u,0x44a6u,payload); }
    if (us) { run(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x4456u,payload); run(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x44acu,payload); }
    puts("PASS: CD_PAUSE source continuation and live input loop"); return 0;
}
