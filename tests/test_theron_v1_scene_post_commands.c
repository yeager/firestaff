#include "theron_v1_scene_post_commands.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t ram[8192], code[8192]; } Memory;
static uint8_t rd(void *ctx,uint16_t a)
{
    Memory *m=ctx;
    assert((a>=0x2000u && a<0x4000u) || a>=0xa000u);
    return a<0x4000u ? m->ram[a&8191u] : m->code[a&8191u];
}
static void wr(void *ctx,uint16_t a,uint8_t v)
{
    Memory *m=ctx;
    if (a<0x4000u) m->ram[a&8191u]=v;
    else m->code[a&8191u]=v;
}
static void map5(void *ctx,uint8_t b) { (void)ctx; (void)b; }
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if(n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); assert(data && fread(data,1,(size_t)n,f)==(size_t)n);
    fclose(f);
    TheronV1ScenePostCommandsSource source;
    assert(theron_v1_scene_post_commands_read(data,(size_t)n,md5,&source));
    Memory m={0}; TheronV1BitmapBlockBus bus={&m,rd,wr,map5};
    TheronV1ScenePostCommands state={0}; TheronV1ScenePostCommandsCall call={0};
    uint16_t done=jp?0xb0ec:0xb16f;
    m.ram[0x4b]=0xfe; m.ram[0x4c]=0xff; m.ram[0x47]=0xa0; m.ram[0x48]=0x0c;
    m.ram[1]=0x34; m.ram[2]=0x12;
    assert(theron_v1_scene_post_commands_begin(&source,&bus,m.ram,sizeof m.ram,done,
        0x70,false,7,9,&state,&call)==THERON_POST_COMMANDS_DISPLAY);
    assert(call.pc==0xc188 && call.inline_address==(jp?0xb0ff:0xb182) &&
        call.x==7 && call.y==3 && call.a==12 && call.nzcc==3);
    /* Supply actual live code and inline descriptor for the $C188 frame. */
    size_t base=jp?0x81800u:0x82000u;
    assert(scene_media_copy_user(data,(size_t)n,md5,base+8192u+0x188u,
        m.code+0x188u,20));
    assert(scene_media_copy_user(data,(size_t)n,md5,base+8u*8192u+
        ((jp?0xb0ffu:0xb182u)&8191u),m.code+((jp?0xb0ffu:0xb182u)&8191u),4));
    TheronV1ScenePostCommandsCall next={0};
    assert(theron_v1_scene_post_commands_display_begin(&source,&bus,m.ram,
        sizeof m.ram,&call,&state,&next));
    assert(next.pc==0xc39e && next.return_pc==0xc19a &&
        next.x==(jp?0x5c:0x4d) && next.y==(jp?0x7f:0x7c) && next.a==(jp?0x7f:0x7c));
    assert(m.ram[0xbe]==(jp?0x86:0x2b) && m.ram[0xbf]==0x6c && m.ram[0xc1]==0x0f &&
        m.ram[3]==0x97 && m.ram[4]==0xc1 &&
        m.ram[1]==(uint8_t)(jp?0xb0fe:0xb181) && state.display_saved_pointer==0x1234);
    assert(m.ram[0x57]==7 && m.ram[0x58]==9 && m.ram[0x52]==1 &&
        m.ram[1]==(uint8_t)(jp?0xb0fe:0xb181));
    memset(&state,0,sizeof state);
    m.ram[0x71c]=1; m.ram[0x48]=4;
    assert(theron_v1_scene_post_commands_begin(&source,&bus,m.ram,sizeof m.ram,done,
        0x70,false,2,8,&state,&call)==THERON_POST_COMMANDS_NEXT);
    assert(call.pc==(jp?0xb103:0xb186) && call.a==4 && call.y==8 && call.nzcc==0x80);
    memset(&state,0,sizeof state);
    m.ram[0x47]=0x40; m.ram[0x71c]=0; m.ram[0x4b]=1;
    assert(theron_v1_scene_post_commands_begin(&source,&bus,m.ram,sizeof m.ram,done,
        0x70,false,2,8,&state,&call)==THERON_POST_COMMANDS_LOOKUP);
    assert(call.pc==(jp?0xa61d:0xa62b) && call.return_pc==(jp?0xb0f7:0xb17a));
    assert(theron_v1_scene_post_commands_resume(&source,&bus,m.ram,sizeof m.ram,
        0x70,false,0,3,4,&state,&call)==THERON_POST_COMMANDS_INVALID);
    /* The external lookup can change live selectors. */
    m.ram[0x47]=0xa0; m.ram[0x48]=0x0c;
    assert(theron_v1_scene_post_commands_resume(&source,&bus,m.ram,sizeof m.ram,
        0x70,false,jp?0xb0f7:0xb17a,3,4,&state,&call)==THERON_POST_COMMANDS_DISPLAY);
    assert(call.pc==0xc188 && call.x==3 && call.y==4);
    memset(&state,0,sizeof state);
    assert(theron_v1_scene_post_commands_begin(&source,&bus,m.ram,sizeof m.ram,done,
        0x70,true,2,8,&state,&call)==THERON_POST_COMMANDS_INVALID);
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
    for(unsigned i=0;i<4;++i) if(paths[i]) {
        if(run(paths[i],ids[i],i<2)) return 1;
        ++count;
    }
    if(!count) return 77;
    puts("PASS: post-command source continuation"); return 0;
}
