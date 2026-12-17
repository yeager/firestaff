#include "theron_v1_cd_transfer.h"
#include "theron_v1_cold_stage2_cd_return.h"
#include "theron_v1_cold_stage2_dispatch.h"
#include "theron_v1_syscard_cd_exec.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t mainram[8192],cdram[32*8192],backup[2048];
static uint8_t out[17*2048];
static size_t written;
static bool write_byte(void *ctx,uint16_t a,uint8_t v)
{
    uint16_t start=*(const uint16_t *)ctx;
    assert(a==(uint16_t)(start+written));
    if (written>=sizeof out) return false;
    out[written++]=v; return true;
}
static bool mapped_write(void *ctx,uint16_t address,uint8_t value)
{ return theron_v1_scene_cold_bus_write(ctx,address,value); }
static bool fail_write(void *ctx,uint16_t a,uint8_t v)
{ (void)ctx; (void)a; (void)v; return false; }
static uint8_t user_byte(const uint8_t *raw,size_t offset)
{ return raw[(offset/2048u)*2352u+16u+offset%2048u]; }
static void run(const char *path,const char *md5,bool jp,bool iso)
{
    FILE *f=fopen(path,"rb"); assert(f);
    assert(!fseek(f,0,SEEK_END)); long length=ftell(f); assert(length>0);
    rewind(f);
    size_t size=(size_t)length; uint8_t *raw=malloc(size); assert(raw);
    assert(fread(raw,1,size,f)==size); fclose(f);
    TheronV1CdMedia *m=theron_v1_cd_media_open(raw,size,md5); assert(m);
    raw[0]^=1u; assert(!theron_v1_cd_media_open(raw,size,md5)); raw[0]^=1u;
    uint32_t start=jp ? 3738u : 3234u;
    TheronV1CdTransfer t={0};
    assert(!theron_v1_cd_transfer_begin(&t,m,start,start,0,2,0x3000));
    assert(!theron_v1_cd_transfer_begin(&t,m,start-1,start,1,2,0x3000));
    assert(!theron_v1_cd_transfer_begin(&t,m,start,start,1,1,0x3000));
    for (unsigned pass=0;pass<2;pass++) {
        uint16_t dest=pass ? 0x4000 : 0x3000;
        unsigned sectors=pass ? 17u : 2u;
        assert(theron_v1_cd_transfer_begin(&t,m,start+995u,start,1,sectors,dest));
        written=0;
        for (unsigned i=0;i<sectors*2048u;i++)
            assert(theron_v1_cd_transfer_byte(&t,write_byte,&dest));
        assert(!t.remaining && written==sectors*2048u &&
            !theron_v1_cd_transfer_byte(&t,write_byte,&dest));
        for (size_t i=0;i<written;i++) {
            size_t sector=995u+i/2048u;
            size_t off=iso ? sector*2048u+i%2048u :
                (sector+(jp ? 224u : 225u))*2352u+16u+i%2048u;
            assert(out[i]==raw[off]);
        }
    }
    assert(theron_v1_cd_transfer_begin(&t,m,start,start,1,2,0x3000));
    assert(!theron_v1_cd_transfer_byte(&t,fail_write,NULL) && t.failed);
    assert(!theron_v1_cd_transfer_byte(&t,fail_write,NULL));
    /* The same authenticated bytes must reach the actual logical bus
     * destinations under the live MPR mapping, including bank crossings. */
    {
        memset(mainram,0,sizeof mainram); memset(cdram,0,sizeof cdram);
        TheronV1SceneColdBusStorage storage={mainram,sizeof mainram,cdram,sizeof cdram,
            backup,sizeof backup,NULL,0,NULL,NULL,NULL};
        uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
        TheronV1SceneColdMappedBus bus;
        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        for (unsigned pass=0;pass<2;pass++) {
            uint16_t dest=pass ? 0x4000 : 0x3000;
            unsigned count=pass ? 17u : 2u;
            assert(theron_v1_cd_transfer_begin(&t,m,start+995u,start,1,count,dest));
            for (unsigned i=0;i<count*2048u;i++)
                assert(theron_v1_cd_transfer_byte(&t,mapped_write,&bus));
            for (unsigned i=0;i<count*2048u;i++) {
                uint8_t value;
                size_t sector=995u+i/2048u;
                size_t offset=iso ? sector*2048u+i%2048u :
                    (sector+(jp ? 224u : 225u))*2352u+16u+i%2048u;
                assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(dest+i),&value));
                assert(value==raw[offset]);
            }
        }
    }
    theron_v1_cd_media_close(m);
    if (!iso) {
        size_t base=jp ? 0x241800u : 0x242000u;
        memset(mainram,0,sizeof mainram); memset(cdram,0,sizeof cdram);
        for (size_t i=0;i<0x200u;i++)
            cdram[(0x80u-0x68u)*8192u+i]=user_byte(raw,base+i);
        TheronV1SceneColdBusStorage storage={mainram,sizeof mainram,cdram,sizeof cdram,
            backup,sizeof backup,NULL,0,NULL,NULL,NULL};
        uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
        TheronV1SceneColdMappedBus b; assert(theron_v1_scene_cold_bus_bind(&b,&storage,mpr,false));
        mainram[0x1fe]=0x6b; mainram[0x1ff]=0x40;
        mainram[0x1fc]=0xcf; mainram[0x1fd]=0x40;
        TheronV1ColdCpu c={.pc=0xe009,.sp=0xfb}; unsigned cycles;
        TheronV1ColdCpu returned={.pc=0x40d0,.a=0x80,.sp=0xfd};
        TheronV1ColdCpu wrong=returned; wrong.sp=0xff;
        assert(!theron_v1_cold_stage2_cd_resume(&b,&c,&wrong));
        assert(theron_v1_cold_stage2_cd_resume(&b,&c,&returned));
        assert(theron_v1_cold_stage2_dispatch_step(&b,&c,&cycles)==THERON_STAGE2_DISPATCH_STEP);
        assert(c.pc==0x40d2 && (c.p&0x83u)==0x81u);
        assert(theron_v1_cold_stage2_dispatch_step(&b,&c,&cycles)==THERON_STAGE2_DISPATCH_STEP && c.pc==0x40a9);
        c=(TheronV1ColdCpu){.pc=0x40d0,.a=0,.sp=0xfd};
        for (unsigned i=0;i<100 && c.pc!=0xe00f;i++)
            assert(theron_v1_cold_stage2_dispatch_step(&b,&c,&cycles)==THERON_STAGE2_DISPATCH_STEP);
        assert(c.pc==0xe00f && c.sp==0xfd && mainram[0x1fe]==0xa6 && mainram[0x1ff]==0x40);
        assert(mainram[0xfc]==0 && mainram[0xfe]==0xe7 && mainram[0xfd]==3 &&
            mainram[0xf8]==0x11 && mainram[0xfa]==0 && mainram[0xfb]==0x40 && mainram[0xff]==1);
        for (unsigned i=0;i<10 && c.pc!=0xec05;i++)
            assert(theron_v1_syscard_cd_exec_step(&b,&c,&cycles)==THERON_CD_EXEC_STEP);
        assert(c.pc==0xec05 && c.sp==0xfb && mainram[0x282]==0 && mainram[0x283]==0x40);
        assert(theron_v1_syscard_cd_exec_step(&b,&c,&cycles)==THERON_CD_EXEC_READ);
        /* Explicit test service return, including the popped BSR frame. */
        c.pc=0xebf8; c.sp=0xfd; c.a=0x80;
        assert(theron_v1_syscard_cd_exec_step(&b,&c,&cycles)==THERON_CD_EXEC_STEP);
        assert(theron_v1_syscard_cd_exec_step(&b,&c,&cycles)==THERON_CD_EXEC_STEP);
        assert(theron_v1_syscard_cd_exec_step(&b,&c,&cycles)==THERON_CD_EXEC_STEP && c.pc==0xe0f3);
        assert(theron_v1_syscard_cd_exec_step(&b,&c,&cycles)==THERON_CD_EXEC_ERROR);
        c.pc=0xebf8; c.a=0; c.sp=0xfd;
        for (unsigned i=0;i<6 && c.pc!=0x4000;i++) {
            TheronV1CdExecResult r=theron_v1_syscard_cd_exec_step(&b,&c,&cycles);
            assert(r==THERON_CD_EXEC_STEP || r==THERON_CD_EXEC_JUMP);
        }
        assert(c.pc==0x4000 && c.sp==0xff && c.x==0xff);
        /* A returned CD_EXEC is a separate explicit service outcome. */
        c=(TheronV1ColdCpu){.pc=0xe00f,.sp=0xfd};
        returned=(TheronV1ColdCpu){.pc=0x40a7,.sp=0xff,.a=1};
        assert(theron_v1_cold_stage2_cd_resume(&b,&c,&returned));
        assert(theron_v1_cold_stage2_dispatch_step(&b,&c,&cycles)==THERON_STAGE2_DISPATCH_STEP &&
            c.pc==0x4080);
        c.pc=0xe00f; c.sp=0xff;
        assert(theron_v1_syscard_cd_exec_step(&b,&c,&cycles)==THERON_CD_EXEC_INVALID);
    }
    free(raw);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) {
        run(paths[i],ids[i],i<2,(i&1u)!=0); ++n;
    }
    if (!n) return 77;
    puts("authenticated CD transfer and CD_EXEC passed"); return 0;
}
