#include "theron_v1_scene_gate_object_bridge.h"
#include "theron_v1_startup_runtime_entry.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t banks[32][8192],ram[8192],mpr[8]; } Memory;
static uint8_t *at(Memory *m,uint16_t a)
{
    unsigned b=m->mpr[a>>13];
    if (b==0xf8) return m->ram+(a&8191u);
    assert(b>=0x68 && b<=0x87);
    return m->banks[b-0x68]+(a&8191u);
}
static uint8_t rd(void *ctx,uint16_t a) { return *at(ctx,a); }
static void wr(void *ctx,uint16_t a,uint8_t v) { *at(ctx,a)=v; }
static void map(void *ctx,unsigned n,uint8_t bank)
{ assert(n==3 || n==4); ((Memory *)ctx)->mpr[n]=bank; }
static void map5(void *ctx,uint8_t bank) { ((Memory *)ctx)->mpr[5]=bank; }
static const char *field(const char *l,const char *k)
{ const char *p=strstr(l,k); assert(p); return p+strlen(k); }
static unsigned num(const char *l,const char *k)
{ unsigned v; assert(sscanf(field(l,k),"%x",&v)==1); return v; }
static unsigned nib(char c)
{ if (c>='0' && c<='9') return (unsigned)(c-'0'); assert(c>='a' && c<='f'); return (unsigned)(c-'a'+10); }
static void unhex(const char *p,uint8_t *out,size_t n)
{ for (size_t i=0;i<n;++i) out[i]=(uint8_t)(16*nib(p[2*i])+nib(p[2*i+1])); }
static void seed(Memory *m,const Memory *image,const char *l)
{
    memcpy(m,image,sizeof *m); m->mpr[1]=0xf8;
    static const char *keys[]={"m2=","m3=","m4=","m5=","m6="};
    for (unsigned i=2;i<=6;++i) m->mpr[i]=(uint8_t)num(l,keys[i-2]);
    unhex(field(l,"ram="),m->ram,sizeof m->ram);
    uint8_t p[4]; unhex(field(l,"patch="),p,4);
    *at(m,0xaff2)=p[0]; *at(m,0xaff3)=p[1];
    *at(m,0xb026)=p[2]; *at(m,0xb027)=p[3];
}
static void compare(Memory *m,const char *l)
{
    uint8_t r[8192],p[4]; unhex(field(l,"ram="),r,sizeof r);
    unhex(field(l,"patch="),p,4);
    memcpy(r+0x100,m->ram+0x100,0x100);
    for (unsigned i=0;i<8192;++i) if (r[i]!=m->ram[i])
        fprintf(stderr,"pc=%04x RAM %04x source=%02x native=%02x\n",
            num(l,"pc="),0x2000u+i,r[i],m->ram[i]);
    assert(!memcmp(r,m->ram,sizeof r));
    assert(*at(m,0xaff2)==p[0] && *at(m,0xaff3)==p[1] &&
           *at(m,0xb026)==p[2] && *at(m,0xb027)==p[3]);
    assert(m->mpr[3]==num(l,"m3=") && m->mpr[4]==num(l,"m4=") &&
           m->mpr[5]==num(l,"m5=") && m->mpr[6]==num(l,"m6="));
}
static void trace(const TheronV1SceneGateOwnerSource *s,Theron_V1_World *world,
    const char *path,const uint8_t *track,size_t size,const char *md5)
{
    Memory *image=calloc(1,sizeof *image),*m=malloc(sizeof *m),*ref=malloc(sizeof *ref);
    assert(image && m && ref);
    TheronV1SceneObjectEntrySource entry;
    assert(theron_v1_scene_object_entry_read(track,size,md5,&entry));
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(track,size,md5,0x81800u+8192u*i,image->banks[i],8192));
    FILE *f=fopen(path,"r"); assert(f);
    char *line=malloc(20000),*before=calloc(1,20000),*setup=calloc(1,20000),
         *returned=calloc(1,20000);
    assert(line && before && setup && returned);
    unsigned count=0; bool pending=false;
    TheronV1SceneGateOwner state={0};
    while (fgets(line,20000,f)) {
        assert(strlen(line)<19999 || feof(f));
        unsigned pc=num(line,"pc=");
        if (pc==num(line,"site=")) {
            assert(!pending); strcpy(before,line); pending=true;
        } else if (pending && pc==0xb022) {
            strcpy(setup,line);
            seed(m,image,before);
            world->party.leader_x=m->ram[0x40]; world->party.leader_y=m->ram[0x41];
            world->party.leader_dir=m->ram[0x3f];
            unsigned site=num(before,"site="),cursor=(site-0xa1dfu)/9u;
            TheronV1BitmapBlockBus bus={m,rd,wr,NULL}; uint16_t next=0;
            assert(!state.pending);
            assert(theron_v1_scene_gate_owner_begin(s,cursor,world,m->ram,sizeof m->ram,
                &bus,0x68,0x70,0x69,false,&state,&next)==THERON_GATE_OWNER_SETUP);
            assert(next==0xb022 && state.index==cursor);
            compare(m,setup);
            if (!count) {
                /* All conditional predicates are false; the last is
                 * unconditional. Check the skipped-gate pointer handling. */
                seed(ref,image,before);
                memset(ref->ram+0x702,0,0x19);
                ref->ram[1]=0x34; ref->ram[2]=0x12;
                TheronV1BitmapBlockBus rb={ref,rd,wr,NULL};
                TheronV1SceneGateOwner st={0}; uint16_t pc=0;
                assert(theron_v1_scene_gate_owner_begin(s,0,world,ref->ram,
                    sizeof ref->ram,&rb,0x68,0x70,0x69,false,&st,&pc)==THERON_GATE_OWNER_SETUP);
                assert(st.index==10 && st.saved_pointer==0x1234 && pc==0xb022);
                assert(ref->ram[1]==0x3b && ref->ram[2]==0xa2 &&
                       ref->ram[3]==0xeb && ref->ram[4]==0xaf);
                unsigned cursor2=0;
                assert(theron_v1_scene_gate_owner_after_draw(&st,ref->ram,
                    sizeof ref->ram,&cursor2,&pc));
                assert(cursor2==11 && pc==0xa242 && ref->ram[1]==0x34 &&
                       ref->ram[2]==0x12 && ref->ram[3]==0x42 && ref->ram[4]==0xa2);
            }
        } else if (pending && pc==0xb025) {
            assert(state.pending);
            assert(state.gate.draw_entry==(uint16_t)(*at(m,0xb026)|((unsigned)*at(m,0xb027)<<8)));
            seed(m,image,line); memcpy(ref,m,sizeof *ref);
            TheronV1BitmapBlockBus bus={m,rd,wr,map5}, rb={ref,rd,wr,map5};
            TheronV1SceneObjectEntry a,b; uint16_t na=0,nb=0;
            TheronV1SceneTileSetup setup={.gate=state.gate};
            assert(theron_v1_scene_gate_object_bridge(s,&state,&entry,world,m->ram,
                sizeof m->ram,&bus,map,0x70,0x69,false,&a,&na)==THERON_OBJECT_ENTRY_TILE);
            assert(theron_v1_scene_object_entry_begin(&entry,&setup,world,ref->ram,
                sizeof ref->ram,&rb,map,0x70,0x69,false,&b,&nb)==THERON_OBJECT_ENTRY_TILE);
            assert(na==0xc522 && na==nb && !memcmp(m->ram,ref->ram,sizeof m->ram));
            assert(!memcmp(m->mpr,ref->mpr,sizeof m->mpr));
        } else if (pending && pc==0xb028) {
            strcpy(returned,line); seed(m,image,returned);
            unsigned cursor=0; uint16_t next=0;
            assert(theron_v1_scene_gate_owner_after_draw(&state,m->ram,sizeof m->ram,&cursor,&next));
            assert(next==num(before,"site=")+9u && cursor==state.index+1u);
        } else if (pending && pc==num(before,"site=")+9u) {
            assert(!state.pending); compare(m,line);
            ++count; pending=false;
        }
    }
    assert(!ferror(f)); fclose(f); free(line); free(before); free(setup); free(returned);
    free(ref); free(m); free(image); assert(count==6 && !pending);
}
static int run(const char *path,const char *md5,bool trace_enabled)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); assert(data);
    assert(fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneGateOwnerSource source,save;
    assert(theron_v1_scene_gate_owner_read(data,(size_t)n,md5,&source));
    save=source; data[0]^=1;
    assert(!theron_v1_scene_gate_owner_read(data,(size_t)n,md5,&source));
    assert(!memcmp(&source,&save,sizeof source)); data[0]^=1;
    if (trace_enabled) {
        Theron_V1_World *world=calloc(1,sizeof *world); assert(world);
        theron_v1_world_init(world);
        assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
            data,(size_t)n,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
        trace(&source,world,getenv("FIRESTAFF_THERON_GATE_OWNER_TRACE"),data,(size_t)n,md5);
        free(world);
    }
    free(data); return 0;
}
int main(int argc,char **argv)
{
    bool with_trace=argc==2 && !strcmp(argv[1],"--trace");
    if (argc!=1 && !with_trace) return 2;
    if (with_trace && (!getenv("FIRESTAFF_THERON_GATE_OWNER_TRACE") ||
                       !getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"))) return 77;
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        if (run(paths[i],ids[i],i==0 && with_trace)) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: live scene gate owner"); return 0;
}
