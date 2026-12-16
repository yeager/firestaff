#include "theron_v1_scene_a097_tail.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error Assertions required
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long size=ftell(f);
    assert(size>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)size);
    assert(track && fread(track,1,(size_t)size,f)==(size_t)size);
    fclose(f);
    TheronV1SceneA097CallsSource source;
    assert(theron_v1_scene_a097_calls_read(track,(size_t)size,md5,&source));
    track[0]^=1;
    assert(!theron_v1_scene_a097_calls_read(track,(size_t)size,md5,&source));
    free(track);
    static const unsigned offsets[]={0,1,2,4,3};
    for (unsigned i=0;i<5;++i) assert(source.offsets[i]==offsets[i]);
    uint8_t bytes[0xbd],before[0xbd];
    memset(bytes,0x55,sizeof bytes);
    TheronV1SceneA097Ram ram={.ram_2702=bytes,.ram_size=sizeof bytes,
        .zp3f=1,.zp40=2,.zp41=3};
    TheronV1SceneA097Calls s={0};
    assert(!theron_v1_scene_a097_calls_begin(&s,&source,&ram,0x68,true));
    assert(!s.active && bytes[0]==0x55);
    assert(theron_v1_scene_a097_calls_begin(&s,&source,&ram,0x68,false));
    assert(s.active && ram.mpr5==0x70 && !ram.zp28);
    for (unsigned i=0;i<5;++i) {
        memcpy(before,bytes,sizeof bytes);
        ram.ram_size=1;
        assert(!theron_v1_scene_a097_calls_resume(&s,&source,&ram,0xaa));
        assert(!memcmp(before,bytes,sizeof bytes) && s.next==i);
        ram.ram_size=sizeof bytes;
        assert(theron_v1_scene_a097_calls_resume(&s,&source,&ram,(uint8_t)(0x20+i)));
        assert(bytes[offsets[i]]==0x20+i);
        for (unsigned j=0;j<=i;++j) assert(bytes[offsets[j]]==0x20+j);
    }
    assert(!s.active && s.next==5);
    assert(!theron_v1_scene_a097_calls_resume(&s,&source,&ram,0));
    for (unsigned mask=0;mask<8;++mask) {
        memset(bytes,0x55,sizeof bytes);
        s=(TheronV1SceneA097Calls){0};
        assert(theron_v1_scene_a097_calls_begin(&s,&source,&ram,0x68,false));
        for (unsigned i=0;i<5;++i)
            assert(theron_v1_scene_a097_calls_resume(&s,&source,&ram,1));
        memcpy(before,bytes,sizeof bytes);
        TheronV1SceneA097Tail tail={0};
        assert(theron_v1_scene_a097_tail_begin(&tail,&source,&s,&ram,mask&1));
        assert(bytes[0x15]==((mask&1)?before[0x15]:0x4f));
        assert(bytes[0x12]==((mask&1)?before[0x12]:0x90));
        assert(theron_v1_scene_a097_tail_resume(&tail,&ram,(mask>>1)&1));
        assert(bytes[6]==((mask>>1)&1));
        if (!(mask&2)) {
            assert(bytes[0x14]==0x3f && bytes[0x15]==0x3f);
            assert(bytes[0x11]==0xa0 && bytes[0x12]==0xa0);
        }
        assert(theron_v1_scene_a097_tail_resume(&tail,&ram,(mask>>2)&1));
        assert(bytes[9]==((mask>>2)&1) && !tail.active && tail.next==7);
        if (!(mask&4)) {
            assert(bytes[0x13]==0x1f && bytes[0x14]==0x1f && bytes[0x15]==0x1f);
            assert(bytes[0x10]==0xc0 && bytes[0x11]==0xc0 && bytes[0x12]==0xc0);
        }
        assert(!theron_v1_scene_a097_tail_resume(&tail,&ram,0));
    }
    return 0;
}
int main(void)
{
    static const struct { const char *env,*md5; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        if (run(path,variants[i].md5)) return 1;
        ran=true;
    }
    return ran?0:77;
}
