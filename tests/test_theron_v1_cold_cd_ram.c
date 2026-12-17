#include "theron_v1_cold_cd_ram.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0); rewind(f);
    uint8_t *track=malloc((size_t)n);
    TheronV1ColdCdRam *ram=malloc(sizeof *ram);
    assert(track && ram && fread(track,1,(size_t)n,f)==(size_t)n); fclose(f);
    uint8_t value=0x5a;
    assert(theron_v1_cold_cd_ram_begin(ram,md5));
    assert(!theron_v1_cold_cd_ram_read(ram,0x68,0,&value) && value==0x5a);
    assert(!theron_v1_cold_cd_ram_write(ram,0x68,0,1));
    {
        TheronV1SceneColdBootstrap receipt;
        assert(theron_v1_scene_cold_bootstrap_read(track,(size_t)n,md5,&receipt));
        assert(theron_v1_cold_cd_ram_apply_bootstrap(ram,&receipt));
        assert(theron_v1_cold_cd_ram_read(ram,0x80,6143,&value));
        assert(value==receipt.bytes[6143]);
        assert(!theron_v1_cold_cd_ram_read(ram,0x80,6144,&value));
        assert(!theron_v1_cold_cd_ram_write(ram,0x80,6144,1));
        assert(theron_v1_cold_cd_ram_write(ram,0x80,6143,0x5a));
        receipt.track02_md5[0]^=1;
        assert(!theron_v1_cold_cd_ram_apply_bootstrap(ram,&receipt));
    }
    {
        TheronV1SceneColdBank87 receipt;
        assert(theron_v1_scene_cold_bank87_read(track,(size_t)n,md5,&receipt));
        assert(theron_v1_cold_cd_ram_apply_87(ram,&receipt));
        const uint8_t *bytes=(const uint8_t *)receipt.bytes;
        for (unsigned b=0;b<1u;++b) for (unsigned i=0;i<8192u;++i) {
            assert(theron_v1_cold_cd_ram_read(ram,(uint8_t)(0x87u+b),(uint16_t)i,&value));
            assert(value==bytes[b*8192u+i]);
        }
        receipt.track02_md5[0]^=1;
        assert(!theron_v1_cold_cd_ram_apply_87(ram,&receipt));
        receipt.track02_md5[0]^=1;
        receipt.ready=false;
        assert(!theron_v1_cold_cd_ram_apply_87(ram,&receipt));
    }
    {
        TheronV1SceneColdBanks84To86 receipt;
        assert(theron_v1_scene_cold_banks84_86_read(track,(size_t)n,md5,&receipt));
        assert(theron_v1_cold_cd_ram_apply_84_86(ram,&receipt));
        const uint8_t *bytes=(const uint8_t *)receipt.bytes;
        for (unsigned b=0;b<3u;++b) for (unsigned i=0;i<8192u;++i) {
            assert(theron_v1_cold_cd_ram_read(ram,(uint8_t)(0x84u+b),(uint16_t)i,&value));
            assert(value==bytes[b*8192u+i]);
        }
        receipt.track02_md5[0]^=1;
        assert(!theron_v1_cold_cd_ram_apply_84_86(ram,&receipt));
        receipt.track02_md5[0]^=1;
        receipt.ready=false;
        assert(!theron_v1_cold_cd_ram_apply_84_86(ram,&receipt));
    }
    {
        TheronV1SceneColdBanks80To83 receipt;
        assert(theron_v1_scene_cold_banks80_83_read(track,(size_t)n,md5,&receipt));
        assert(theron_v1_cold_cd_ram_apply_80_83(ram,&receipt));
        const uint8_t *bytes=(const uint8_t *)receipt.bytes;
        for (unsigned b=0;b<4u;++b) for (unsigned i=0;i<8192u;++i) {
            assert(theron_v1_cold_cd_ram_read(ram,(uint8_t)(0x80u+b),(uint16_t)i,&value));
            assert(value==bytes[b*8192u+i]);
        }
        receipt.track02_md5[0]^=1;
        assert(!theron_v1_cold_cd_ram_apply_80_83(ram,&receipt));
        receipt.track02_md5[0]^=1;
        receipt.ready=false;
        assert(!theron_v1_cold_cd_ram_apply_80_83(ram,&receipt));
    }
    {
        TheronV1SceneColdBanks7CTo7F receipt;
        assert(theron_v1_scene_cold_banks7c_7f_read(track,(size_t)n,md5,&receipt));
        assert(theron_v1_cold_cd_ram_apply_7c_7f(ram,&receipt));
        const uint8_t *bytes=(const uint8_t *)receipt.bytes;
        for (unsigned b=0;b<4u;++b) for (unsigned i=0;i<8192u;++i) {
            assert(theron_v1_cold_cd_ram_read(ram,(uint8_t)(0x7cu+b),(uint16_t)i,&value));
            assert(value==bytes[b*8192u+i]);
        }
        receipt.track02_md5[0]^=1;
        assert(!theron_v1_cold_cd_ram_apply_7c_7f(ram,&receipt));
        receipt.track02_md5[0]^=1;
        receipt.ready=false;
        assert(!theron_v1_cold_cd_ram_apply_7c_7f(ram,&receipt));
    }
    {
        TheronV1SceneColdBanks78To7B receipt;
        assert(theron_v1_scene_cold_banks78_7b_read(track,(size_t)n,md5,&receipt));
        assert(theron_v1_cold_cd_ram_apply_78_7b(ram,&receipt));
        const uint8_t *bytes=(const uint8_t *)receipt.bytes;
        for (unsigned b=0;b<4u;++b) for (unsigned i=0;i<8192u;++i) {
            assert(theron_v1_cold_cd_ram_read(ram,(uint8_t)(0x78u+b),(uint16_t)i,&value));
            assert(value==bytes[b*8192u+i]);
        }
        receipt.track02_md5[0]^=1;
        assert(!theron_v1_cold_cd_ram_apply_78_7b(ram,&receipt));
        receipt.track02_md5[0]^=1;
        receipt.ready=false;
        assert(!theron_v1_cold_cd_ram_apply_78_7b(ram,&receipt));
    }
    {
        TheronV1SceneColdBanks74To77 receipt;
        assert(theron_v1_scene_cold_banks74_77_read(track,(size_t)n,md5,&receipt));
        assert(theron_v1_cold_cd_ram_apply_74_77(ram,&receipt));
        const uint8_t *bytes=(const uint8_t *)receipt.bytes;
        for (unsigned b=0;b<4u;++b) for (unsigned i=0;i<8192u;++i) {
            assert(theron_v1_cold_cd_ram_read(ram,(uint8_t)(0x74u+b),(uint16_t)i,&value));
            assert(value==bytes[b*8192u+i]);
        }
        receipt.track02_md5[0]^=1;
        assert(!theron_v1_cold_cd_ram_apply_74_77(ram,&receipt));
        receipt.track02_md5[0]^=1;
        receipt.ready=false;
        assert(!theron_v1_cold_cd_ram_apply_74_77(ram,&receipt));
    }
    {
        TheronV1SceneColdBanks70To73 receipt;
        assert(theron_v1_scene_cold_banks70_73_read(track,(size_t)n,md5,&receipt));
        assert(theron_v1_cold_cd_ram_apply_70_73(ram,&receipt));
        const uint8_t *bytes=(const uint8_t *)receipt.bytes;
        for (unsigned b=0;b<4u;++b) for (unsigned i=0;i<8192u;++i) {
            assert(theron_v1_cold_cd_ram_read(ram,(uint8_t)(0x70u+b),(uint16_t)i,&value));
            assert(value==bytes[b*8192u+i]);
        }
        receipt.track02_md5[0]^=1;
        assert(!theron_v1_cold_cd_ram_apply_70_73(ram,&receipt));
        receipt.track02_md5[0]^=1;
        receipt.ready=false;
        assert(!theron_v1_cold_cd_ram_apply_70_73(ram,&receipt));
    }
    {
        TheronV1SceneColdBanks6CTo6F receipt;
        assert(theron_v1_scene_cold_banks6c_6f_read(track,(size_t)n,md5,&receipt));
        assert(theron_v1_cold_cd_ram_apply_6c_6f(ram,&receipt));
        const uint8_t *bytes=(const uint8_t *)receipt.bytes;
        for (unsigned b=0;b<4u;++b) for (unsigned i=0;i<8192u;++i) {
            assert(theron_v1_cold_cd_ram_read(ram,(uint8_t)(0x6cu+b),(uint16_t)i,&value));
            assert(value==bytes[b*8192u+i]);
        }
        receipt.track02_md5[0]^=1;
        assert(!theron_v1_cold_cd_ram_apply_6c_6f(ram,&receipt));
        receipt.track02_md5[0]^=1;
        receipt.ready=false;
        assert(!theron_v1_cold_cd_ram_apply_6c_6f(ram,&receipt));
    }
    {
        TheronV1SceneColdBanks68To6B receipt;
        assert(theron_v1_scene_cold_banks68_6b_read(track,(size_t)n,md5,&receipt));
        assert(theron_v1_cold_cd_ram_apply_68_6b(ram,&receipt));
        const uint8_t *bytes=(const uint8_t *)receipt.bytes;
        for (unsigned b=0;b<4u;++b) for (unsigned i=0;i<8192u;++i) {
            assert(theron_v1_cold_cd_ram_read(ram,(uint8_t)(0x68u+b),(uint16_t)i,&value));
            assert(value==bytes[b*8192u+i]);
        }
        receipt.track02_md5[0]^=1;
        assert(!theron_v1_cold_cd_ram_apply_68_6b(ram,&receipt));
        receipt.track02_md5[0]^=1;
        receipt.ready=false;
        assert(!theron_v1_cold_cd_ram_apply_68_6b(ram,&receipt));
    }
    assert(ram->valid==UINT32_MAX);
    assert(theron_v1_cold_cd_ram_write(ram,0x68,8191,0x4a));
    assert(theron_v1_cold_cd_ram_read(ram,0x68,8191,&value) && value==0x4a);
    assert(!theron_v1_cold_cd_ram_write(ram,0x68,8192,0));
    assert(!theron_v1_cold_cd_ram_read(ram,0x67,0,&value));
    assert(!theron_v1_cold_cd_ram_read(ram,0x88,0,&value));
    assert(!theron_v1_cold_cd_ram_begin(ram,"unknown") && ram->valid==UINT32_MAX);
    assert(theron_v1_cold_cd_ram_begin(ram,md5) && ram->valid==0);
    free(ram); free(track);
}
int main(void)
{
    static const struct { const char *env,*md5; } cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(cases[i].env);
        if (path) { check(path,cases[i].md5); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authentic cold transfers in mutable bank storage");
    return 0;
}
