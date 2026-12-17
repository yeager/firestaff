#include "theron_v1_scene_lookup_finish.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); assert(data && fread(data,1,(size_t)n,f)==(size_t)n);
    fclose(f); TheronV1SceneLookupFinishSource src;
    assert(theron_v1_scene_lookup_finish_read(data,(size_t)n,md5,&src) && src.jp==jp);
    uint8_t ram[8192],before[8192]; uint16_t pc=0;
    for (unsigned i=0;i<4;++i) {
        memset(ram,0,sizeof ram); ram[1]=0xfe; ram[2]=0xb1;
        ram[0x7af]=ram[0x7b0]=0xff; ram[0x53]=(i&1)?2:1;
        ram[0x7c4]=(i&2)?1:0; ram[0x7c3]=0x55;
        memcpy(before,ram,sizeof ram); ram[0x7b2]=1;
        assert(!theron_v1_scene_lookup_finish(&src,ram,sizeof ram,0x1234,false,&pc));
        ram[0x7b2]=0; assert(!memcmp(before,ram,sizeof ram));
        assert(!theron_v1_scene_lookup_finish(&src,ram,sizeof ram,0x1234,true,&pc));
        assert(theron_v1_scene_lookup_finish(&src,ram,sizeof ram,0x1234,false,&pc));
        assert(pc==0xb202 && ram[3]==2 && ram[4]==0xb2 && ram[1]==0x34 &&
            ram[2]==0x12 && ram[0x7c3]==((i==1)?0:1));
    }
    free(data); return 0;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned count=0;
    for (unsigned i=0;i<4;++i) if(paths[i]) {
        if (run(paths[i],ids[i],i<2)) return 1;
        ++count;
    }
    if (!count) return 77;
    puts("PASS: bounded lookup finish"); return 0;
}
