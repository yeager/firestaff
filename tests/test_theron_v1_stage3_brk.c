#include "theron_v1_stage3_brk.h"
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
    uint8_t ram[8192]={0};
    TheronV1Stage2ReturnRegisters transfer;
    assert(theron_v1_stage2_return_from_media(track,(size_t)n,md5,
        h.stage3_cd_read_record,0,ram,sizeof ram,&transfer)==THERON_STAGE2_RETURN_STAGE3);
    /* The vector is a supplied bus value, not inferred from the track. */
    const uint8_t vector[]={0x36,0xe7};
    uint8_t stack[256], saved[256]; memset(stack,0xa5,sizeof stack);
    memcpy(saved,stack,sizeof stack);
    TheronV1Stage3Cpu cpu={transfer.pc,1u,0xe9u}, before=cpu;
    assert(!theron_v1_stage3_brk_enter(&cpu,ram+0x1800,1,stack,sizeof stack,vector,2));
    assert(cpu.pc==before.pc && cpu.sp==before.sp && cpu.p==before.p);
    assert(!memcmp(stack,saved,sizeof stack));
    assert(theron_v1_stage3_brk_enter(&cpu,ram+0x1800,2048,stack,sizeof stack,vector,2));
    assert(cpu.pc==0xe736u && cpu.sp==0xfeu && cpu.p==0xc5u);
    assert(stack[1]==0x38 && stack[0]==0x02 && stack[255]==0xd9);
    free(track);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp || !us) return 77;
    run(jp,THERON_TRACK02_MD5_JP_BIN); run(us,THERON_TRACK02_MD5_US_BIN);
    puts("PASS: stage-three BRK after authentic stage-two transfer"); return 0;
}
