#include "theron_v1_scene_ground_commands.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t banks[32][8192],ram[8192],mpr[8]; } Memory;
static uint8_t *at(Memory *m,uint16_t a)
{
    uint8_t b=m->mpr[a>>13];
    if (b==0xf8) return m->ram+(a&8191u);
    assert(b>=0x68 && b<0x88); return m->banks[b-0x68]+(a&8191u);
}
static uint8_t rd(void *p,uint16_t a) { return *at(p,a); }
static void wr(void *p,uint16_t a,uint8_t v) { *at(p,a)=v; }
static void map(void *p,unsigned n,uint8_t b) { ((Memory *)p)->mpr[n]=b; }
static void map5(void *p,uint8_t b) { map(p,5,b); }
static bool view(void *p,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Memory *m=p; if (bank<0x68 || bank>=0x88) return false;
    *out=(TheronV1SceneGroundBank){bank,m->banks[bank-0x68],8192}; return true;
}
static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); Memory *m=calloc(1,sizeof *m);
    assert(data && m && fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneGroundCommandsSource source;
    assert(theron_v1_scene_ground_commands_read(data,(size_t)n,md5,&source));
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,(size_t)n,md5,(jp?0x81800u:0x82000u)+8192u*i,
                                     m->banks[i],8192));
    m->mpr[1]=0xf8; m->mpr[2]=0x69; m->mpr[3]=0x6a;
    m->mpr[4]=0x6b; m->mpr[5]=0x70; m->mpr[6]=0x69;
    TheronV1BitmapBlockBus bus={m,rd,wr,map5};
    m->ram[1]=0x34; m->ram[2]=0x12; m->ram[0x4b]=0xfe; m->ram[0x4c]=0xff;
    TheronV1SceneGroundCommands state={0}; uint16_t pc=0;
    TheronV1SceneGroundOwnerCall owner={0};
    owner.pc=jp?0xb02d:0xb0b0; owner.inline_address=jp?0xb0d9:0xb15c;
    assert(theron_v1_scene_ground_commands_after_owner(&source,&owner,&bus,m->ram,
        sizeof m->ram,&state,&pc)==THERON_COMMANDS_NEXT);
    m->ram[0x47]=0; /* skip first tag */
    assert(theron_v1_scene_ground_commands_step(&source,&bus,map,m->ram,sizeof m->ram,
        view,m,0x70,false,0,&state,&pc)==THERON_COMMANDS_NEXT);
    m->ram[0x47]=0xf0; /* live change selects the second tag */
    assert(theron_v1_scene_ground_commands_step(&source,&bus,map,m->ram,sizeof m->ram,
        view,m,0x70,false,1,&state,&pc)==THERON_COMMANDS_RTS);
    assert(pc==(jp?0xb147u:0xb1cau) && m->ram[0x71c]==1);
    assert(!theron_v1_scene_ground_commands_rts(&source,0,&state));
    assert(theron_v1_scene_ground_commands_rts(&source,jp?0xb06d:0xb0f0,&state));
    m->ram[0x47]=0x40; m->ram[0x48]=4;
    assert(theron_v1_scene_ground_commands_step(&source,&bus,map,m->ram,sizeof m->ram,
        view,m,0x70,false,1,&state,&pc)==THERON_COMMANDS_RTS);
    assert(pc==(jp?0xb29eu:0xb321u) && m->ram[0x47]==0);
    assert(theron_v1_scene_ground_commands_rts(&source,jp?0xb06d:0xb0f0,&state));
    for (unsigned i=0;i<4;++i)
        assert(theron_v1_scene_ground_commands_step(&source,&bus,map,m->ram,sizeof m->ram,
            view,m,0x70,false,1,&state,&pc)==
            (i==3?THERON_COMMANDS_DONE:THERON_COMMANDS_NEXT));
    assert(pc==(jp?0xb0ecu:0xb16fu) && m->ram[1]==0x34 && m->ram[2]==0x12 &&
        m->ram[3]==(uint8_t)pc && m->ram[4]==(uint8_t)(pc>>8));
    /* Select the first $F1 tag and exercise the real lookup bridge through
       both $B104 passes. Only the live record is controlled for this test. */
    unsigned tab=jp?0x9e3u:0x9b7u, type=5, index=0;
    uint8_t *table=m->banks[12];
    uint16_t start=(uint16_t)(table[tab+0x10u+type]|(unsigned)table[tab+0x20u+type]<<8);
    uint8_t stride=table[tab+type], bank=(uint8_t)(0x68u+table[tab+0x30u+type]);
    uint16_t ptr=0;
    for (;index<1024;++index) {
        ptr=(uint16_t)(start+index*stride);
        if (bank>=0x68 && bank<0x88 && ptr>=0x6000 && ptr<=0x7ffe) break;
    }
    assert(index<1024);
    uint8_t *record=m->banks[bank-0x68]+ptr-0x6000;
    record[0]=0xfe; record[1]=0xff;
    uint16_t handle=(uint16_t)(0x4000u|(type<<10)|index);
    memset(m->ram,0,sizeof m->ram);
    m->ram[0]=0x68; m->ram[1]=0x34; m->ram[2]=0x12;
    m->ram[0x47]=0xf1; m->ram[0x4b]=(uint8_t)handle;
    m->ram[0x4c]=(uint8_t)(handle>>8);
    m->mpr[2]=0x69; m->mpr[3]=0x6a; m->mpr[4]=0x6b;
    m->mpr[5]=0x70; m->mpr[6]=0x69;
    memset(&state,0,sizeof state);
    assert(theron_v1_scene_ground_commands_after_owner(&source,&owner,&bus,m->ram,
        sizeof m->ram,&state,&pc)==THERON_COMMANDS_NEXT);
    TheronV1SceneGroundCommandsAction a=theron_v1_scene_ground_commands_step(
        &source,&bus,map,m->ram,sizeof m->ram,view,m,0x70,false,1,&state,&pc);
    assert(a==THERON_COMMANDS_SCAN);
    unsigned steps=0;
    do {
        a=theron_v1_scene_ground_commands_step(&source,&bus,map,m->ram,sizeof m->ram,
            view,m,0x70,false,1,&state,&pc);
        assert(++steps<=8);
    } while (a==THERON_COMMANDS_SCAN);
    assert(a==THERON_COMMANDS_CONTINUE && pc==(jp?0xb111:0xb194));
    a=theron_v1_scene_ground_commands_continue(&source,&bus,map,m->ram,sizeof m->ram,
        0x70,false,1,&state,&pc);
    assert(a==THERON_COMMANDS_SCAN);
    do {
        a=theron_v1_scene_ground_commands_step(&source,&bus,map,m->ram,sizeof m->ram,
            view,m,0x70,false,1,&state,&pc);
        assert(++steps<=16);
    } while (a==THERON_COMMANDS_SCAN);
    assert(a==THERON_COMMANDS_RTS && pc==(jp?0xb11f:0xb1a2));
    assert(m->ram[0x71c]==1);
    assert(theron_v1_scene_ground_commands_rts(&source,jp?0xb06d:0xb0f0,&state));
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
    puts("PASS: live ground command dispatch"); return 0;
}
