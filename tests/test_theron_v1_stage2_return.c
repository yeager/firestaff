#include "theron_v1_stage2_return.h"
#include "theron_v1_stage2_runtime_handoff.h"
#ifdef NDEBUG
#error Assertions required
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)n); assert(track);
    assert(fread(track,1,(size_t)n,f)==(size_t)n); fclose(f);
    Theron_V1Stage2RuntimeHandoff h;
    assert(theron_v1_stage2_runtime_handoff_from_original_media(track,(size_t)n,md5,&h));
    uint8_t ram[0x2000],saved[sizeof ram];
    memset(ram,0xa5,sizeof ram);
    ram[0x78a]=0x12; ram[0x78b]=0x34; ram[0x78c]=0xff;
    memcpy(saved,ram,sizeof ram);
    TheronV1Stage2ReturnRegisters r={0};
    assert(theron_v1_stage2_return_from_media(track,(size_t)n,md5,
        h.stage3_cd_read_record,1,ram,sizeof ram,&r)==THERON_STAGE2_RETURN_RETRY);
    assert(!memcmp(ram,saved,sizeof ram) && !r.pc);
    assert(theron_v1_stage2_return_from_media(track,(size_t)n,md5,
        h.stage3_cd_read_record+1u,0,ram,sizeof ram,&r)==THERON_STAGE2_RETURN_INVALID);
    assert(!memcmp(ram,saved,sizeof ram) && !r.pc);
    track[h.stage3_cd_read_user_data_offset]^=1;
    assert(theron_v1_stage2_return_from_media(track,(size_t)n,md5,
        h.stage3_cd_read_record,0,ram,sizeof ram,&r)==THERON_STAGE2_RETURN_INVALID);
    assert(!memcmp(ram,saved,sizeof ram) && !r.pc);
    track[h.stage3_cd_read_user_data_offset]^=1;
    assert(theron_v1_stage2_return_from_media(track,(size_t)n,md5,
        h.stage3_cd_read_record,0,ram,sizeof ram,&r)==THERON_STAGE2_RETURN_STAGE3);
    assert(r.a==0x12 && r.x==0x34 && r.y==0 && r.zero && !r.negative && r.pc==0x3800);
    for (size_t i=0x6ff;i<0x1800;++i) assert(!ram[i]);
    assert(!memcmp(ram,saved,0x6ff));
    assert(!memcmp(ram+0x1800,track+h.stage3_cd_read_user_data_offset,2048));
    free(track);
}

int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp || !us) return 77;
    run(jp,THERON_TRACK02_MD5_JP_BIN); run(us,THERON_TRACK02_MD5_US_BIN);
    puts("PASS: authenticated stage-two return projection"); return 0;
}
