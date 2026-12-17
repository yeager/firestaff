#include "theron_v1_scene_lookup_traversal.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t banks[32][8192],maps[2]; unsigned count; } Memory;
static bool view(void *p,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Memory *m=p;
    if (bank<0x68 || bank>=0x88) return false;
    *out=(TheronV1SceneGroundBank){bank,m->banks[bank-0x68],8192}; return true;
}
static void map(void *p,unsigned n,uint8_t bank)
{
    Memory *m=p; assert(n==3 && m->count<2); m->maps[m->count++]=bank;
}
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); Memory *m=calloc(1,sizeof *m);
    assert(data && m && fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneLookupTraversalSource src;
    assert(theron_v1_scene_lookup_traversal_read(data,(size_t)n,md5,&src) && src.jp==jp);
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,(size_t)n,md5,(jp?0x81800u:0x82000u)+8192u*i,
                                     m->banks[i],8192));
    unsigned tab=jp?0x9e3u:0x9b7u;
    uint8_t *table=m->banks[12];
    unsigned types[]={0,4,14,15};
    for (unsigned k=0;k<4;++k) {
        unsigned type=types[k], idx=0; uint16_t handle=0x4000u|(type<<10);
        uint16_t start=(uint16_t)(table[tab+0x10u+type]|(unsigned)table[tab+0x20u+type]<<8);
        uint8_t stride=table[tab+type], bank=(uint8_t)(0x68u+table[tab+0x30u+type]);
        uint16_t ptr=0;
        for (;idx<1024;++idx) {
            ptr=(uint16_t)(start+idx*stride);
            if (bank>=0x68 && bank<0x88 && ptr>=0x6000 && ptr<=0x7ffe) break;
        }
        assert(idx<1024); handle|=(uint16_t)idx;
        memset(m->maps,0,sizeof m->maps); m->count=0;
        uint8_t ram[8192]={0}; ram[0]=0x68; ram[0x4b]=(uint8_t)handle;
        ram[0x4c]=(uint8_t)(handle>>8); ram[0x57]=1; ram[0x58]=2;
        ram[0x52]=1; ram[0x3f]=0;
        TheronV1SceneLookupTraversal state={0};
        assert(theron_v1_scene_lookup_traversal_begin(&src,ram,sizeof ram,false,&state)==
            THERON_LOOKUP_TRAVERSAL_NEXT);
        assert(ram[0x55]==(uint8_t)handle && ram[0x56]==(uint8_t)(handle>>8) &&
            ram[0x36]==(uint8_t)handle && ram[0x37]==(uint8_t)(handle>>8) &&
            ram[0x53]==0 && ram[0x54]==0 && ram[0x57]==0x20 &&
            ram[0x58]==0 && ram[0x7c4]==1 && ram[0x7c5]==1);
        uint8_t *record=m->banks[bank-0x68]+ptr-0x6000;
        uint16_t saved=(uint16_t)(record[0]|(unsigned)record[1]<<8);
        /* Controlled terminal word in a source-selected live record. */
        record[0]=0xfe; record[1]=0xff;
        TheronV1SceneLookupTraversalStep step;
        assert(theron_v1_scene_lookup_traversal_step(&src,&state,ram,sizeof ram,false,view,map,
            m,&step)==THERON_LOOKUP_TRAVERSAL_A686);
        assert(step.type==type && step.handle==handle && step.pointer==ptr &&
            step.bank==bank && step.next_handle==0xfffe && m->count==2 &&
            m->maps[0]==0x74 && m->maps[1]==bank && !state.active);
        assert(ram[0x36]==0xfe && ram[0x37]==0xff &&
            ram[0x3a]==(uint8_t)ptr && ram[0x3b]==(uint8_t)(ptr>>8));
        if (type==4) assert(ram[0x7af]==(uint8_t)handle && ram[0x7b0]==(uint8_t)(handle>>8));
        if (type==14) assert(ram[0x7b2]==1);
        if (type==15) assert(ram[0x7b3]==1);
        record[0]=(uint8_t)saved; record[1]=(uint8_t)(saved>>8);
    }
    uint8_t ram[8192]={0}; TheronV1SceneLookupTraversal state={0};
    assert(theron_v1_scene_lookup_traversal_begin(&src,ram,sizeof ram,true,&state)==
        THERON_LOOKUP_TRAVERSAL_INVALID && !state.active);
    ram[0x57]=8;
    assert(theron_v1_scene_lookup_traversal_begin(&src,ram,sizeof ram,false,&state)==
        THERON_LOOKUP_TRAVERSAL_UNSUPPORTED && !state.active);
    free(m); free(data); return 0;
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
    puts("PASS: bounded source lookup traversal"); return 0;
}
