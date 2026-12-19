#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Independent instruction-by-instruction oracle for this bounded path.
 * The opcode stream is read from the authenticated track mapping. */
static uint8_t ref_read(TheronV1SceneColdMappedBus *b,uint16_t a)
{
    uint8_t v=0;
    assert(theron_v1_scene_cold_bus_read(b,a,&v));
    return v;
}
static void ref_write(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(b,a,v)); }
static uint8_t ref_fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{ return ref_read(b,c->pc++); }
static void ref_nz(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&0x7du)|(v&0x80u)|(!v ? 2u : 0u));
}
static void ref_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ ref_write(b,(uint16_t)(0x2100u|c->sp),v); --c->sp; }
static uint8_t ref_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{ ++c->sp; return ref_read(b,(uint16_t)(0x2100u|c->sp)); }
static uint16_t ref_zp_word(TheronV1SceneColdMappedBus *b,uint8_t zp)
{
    unsigned lo=ref_read(b,(uint16_t)(0x2000u|zp));
    unsigned hi=ref_read(b,(uint16_t)(0x2000u|(uint8_t)(zp+1u)));
    return (uint16_t)(lo|(hi<<8));
}
static unsigned ref_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t op=ref_fetch(b,c),z,v;
    uint16_t address,ret;
    unsigned sum;
    switch(op) {
    case 0xa5:
        z=ref_fetch(b,c); c->a=ref_read(b,(uint16_t)(0x2000u|z));
        ref_nz(c,c->a); return 4;
    case 0x85:
        z=ref_fetch(b,c); ref_write(b,(uint16_t)(0x2000u|z),c->a); return 4;
    case 0xc6: case 0xe6:
        z=ref_fetch(b,c); address=(uint16_t)(0x2000u|z);
        v=(uint8_t)(ref_read(b,address)+(op==0xe6 ? 1 : -1));
        ref_write(b,address,v); ref_nz(c,v); return 6;
    case 0x44: {
        int8_t delta=(int8_t)ref_fetch(b,c); ret=(uint16_t)(c->pc-1u);
        ref_push(b,c,(uint8_t)(ret>>8)); ref_push(b,c,(uint8_t)ret);
        c->pc=(uint16_t)(c->pc+delta); return 8;
    }
    case 0xa9: c->a=ref_fetch(b,c); ref_nz(c,c->a); return 2;
    case 0x0a:
        c->p=(uint8_t)((c->p&0xfeu)|(c->a>>7)); c->a<<=1;
        ref_nz(c,c->a); return 2;
    case 0x18: c->p&=0xfeu; return 2;
    case 0x65: {
        z=ref_fetch(b,c); v=ref_read(b,(uint16_t)(0x2000u|z));
        sum=c->a+v+(c->p&1u);
        uint8_t result=(uint8_t)sum;
        c->p=(uint8_t)((c->p&0xbeu)|(sum>255u ? 1u : 0u)|
            ((~(c->a^v)&(c->a^result)&0x80u) ? 0x40u : 0u));
        c->a=result; ref_nz(c,c->a); return 4;
    }
    case 0x90: {
        int8_t delta=(int8_t)ref_fetch(b,c);
        if (!(c->p&1u)) { c->pc=(uint16_t)(c->pc+delta); return 4; }
        return 2;
    }
    case 0x60:
        z=ref_pop(b,c); v=ref_pop(b,c);
        c->pc=(uint16_t)((z|((unsigned)v<<8))+1u); return 7;
    case 0xb2:
        z=ref_fetch(b,c); address=ref_zp_word(b,z);
        c->a=ref_read(b,address); ref_nz(c,c->a); return 7;
    case 0x7f: {
        z=ref_fetch(b,c); int8_t delta=(int8_t)ref_fetch(b,c);
        if (!(ref_read(b,(uint16_t)(0x2000u|z)) & 0x80u)) {
            c->pc=(uint16_t)(c->pc+delta); return 8;
        }
        return 6;
    }
    case 0x29: c->a&=ref_fetch(b,c); ref_nz(c,c->a); return 2;
    case 0x92:
        z=ref_fetch(b,c); address=ref_zp_word(b,z);
        ref_write(b,address,c->a); return 7;
    case 0x64: z=ref_fetch(b,c); ref_write(b,(uint16_t)(0x2000u|z),0); return 4;
    default: fprintf(stderr,"unexpected HuC6280 opcode %02x\n",op); abort();
    }
}

static void check(const char *path, bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len),*ram=calloc(1,8192);
    uint8_t *cd=calloc(1,262144),backup[2048]={0};
    assert(media && ram && cd && fread(media,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(media,(size_t)len,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN));
    /* Original Track 02 bytes for mapped CD bank $82. */
    assert(scene_media_copy_user(media,(size_t)len,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN,
        jp ? 0x267800u : 0x268000u,cd+26u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned bit=0;bit<2;bit++) {
        ram[0x1f1]=0xd4; ram[0x1f2]=0x3a;
        ram[0x1f8]=0x43; ram[0x1f9]=0x46;
        ram[0x1fa]=0x1d; ram[0x1fb]=0x40;
        ram[0x0e]=bit ? 0x81 : 1;
        ram[0x5a]=3;
        cd[26u*8192u+0xe0f]=0xff;
        TheronV1ColdCpu cpu={.pc=0x4d3f,.sp=0xf0,.p=0};
        unsigned cycles=0;
        ram[0x1f8]^=1;
        assert(!theron_v1_native_stage_4cfe_step(&bus,&cpu,&cycles));
        ram[0x1f8]^=1;
        cd[26u*8192u+0xd3f]^=1;
        assert(!theron_v1_native_stage_4cfe_step(&bus,&cpu,&cycles));
        cd[26u*8192u+0xd3f]^=1;
        uint8_t *ref_ram=malloc(8192),*ref_cd=malloc(262144),ref_backup[2048];
        assert(ref_ram && ref_cd);
        memcpy(ref_ram,ram,8192); memcpy(ref_cd,cd,262144);
        memcpy(ref_backup,backup,sizeof backup);
        TheronV1SceneColdBusStorage ref_storage={.main_ram=ref_ram,.main_size=8192,
            .cd_ram=ref_cd,.cd_size=262144,.backup_ram=ref_backup,
            .backup_size=sizeof ref_backup};
        TheronV1SceneColdMappedBus ref_bus;
        assert(theron_v1_scene_cold_bus_bind(&ref_bus,&ref_storage,mpr,false));
        TheronV1ColdCpu ref=cpu;
        bool branch=false;
        for (unsigned i=0;i<100 && cpu.pc!=0x3ad5;i++) {
            uint16_t pc=cpu.pc;
            assert(theron_v1_native_stage_4cfe_step(&bus,&cpu,&cycles));
            unsigned expected_cycles=ref_step(&ref_bus,&ref);
            assert(cycles==expected_cycles && cpu.pc==ref.pc && cpu.a==ref.a &&
                cpu.x==ref.x && cpu.y==ref.y && cpu.p==ref.p && cpu.sp==ref.sp);
            assert(!memcmp(ram,ref_ram,8192) && !memcmp(cd,ref_cd,262144) &&
                !memcmp(backup,ref_backup,sizeof backup));
            if (pc==0x4d49) {
                branch=true;
                assert(cpu.pc==(bit ? 0x4d4c : 0x4d4e));
                assert(cycles==(bit ? 6u : 8u));
            }
        }
        assert(branch && cpu.pc==0x3ad5 && cpu.sp==0xf2);
        assert(ram[0x10]==(bit ? 0x81 : 1) && ram[0x5a]==0);
        assert(cd[26u*8192u+0xe0f]==(bit ? 0x7d : 0xfd));
        free(ref_ram); free(ref_cd);
    }
    free(media); free(ram); free(cd);
    printf("%s $4D3F both BBR branches and corrupt guards passed\n",jp ? "JP" : "US");
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,true);
    if (us) check(us,false);
    return 0;
}
