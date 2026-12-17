#include "theron_v1_scene_bitmap.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t banks[32][8192], ram[8192], mpr[8];
} Memory;

static uint8_t *at(Memory *m,uint16_t a)
{
    unsigned bank=m->mpr[a>>13u];
    if (bank==0xf8u) return m->ram+(a&8191u);
    assert(bank>=0x68u && bank<=0x87u);
    return m->banks[bank-0x68u]+(a&8191u);
}
static uint8_t rd(void *ctx,uint16_t a) { return *at(ctx,a); }
static void wr(void *ctx,uint16_t a,uint8_t v) { *at(ctx,a)=v; }
static void map(void *ctx,unsigned n,uint8_t bank)
{
    assert(n==3u || n==5u); ((Memory *)ctx)->mpr[n]=bank;
}
static void map5(void *ctx,uint8_t bank) { map(ctx,5,bank); }
static const char *field(const char *line,const char *name)
{
    const char *p=strstr(line,name); assert(p); return p+strlen(name);
}
static unsigned number(const char *line,const char *name)
{
    unsigned v; assert(sscanf(field(line,name),"%x",&v)==1); return v;
}
static unsigned nibble(char c)
{
    if (c>='0' && c<='9') return (unsigned)(c-'0');
    assert(c>='a' && c<='f'); return (unsigned)(c-'a'+10);
}
static void unhex(const char *p,uint8_t *out,unsigned n)
{
    for (unsigned i=0;i<n;++i) out[i]=(uint8_t)(16*nibble(p[2*i])+nibble(p[2*i+1]));
}
static const unsigned patches[]={0xc715,0xc716,0xc874,0xc875,0xc718,0xc719,0xca0c,0xca0d};

static void seed(Memory *m,const Memory *image,const char *line)
{
    memcpy(m,image,sizeof *m);
    m->mpr[1]=0xf8;
    for (unsigned i=2;i<=6;++i) {
        static const char *names[]={"m2=","m3=","m4=","m5=","m6="};
        m->mpr[i]=(uint8_t)number(line,names[i-2]);
    }
    unhex(field(line,"zp="),m->ram,256);
    unhex(field(line,"bounds="),m->ram+0x71b,0x85);
    uint8_t p[8]; unhex(field(line,"codepatch="),p,8);
    for (unsigned i=0;i<8;++i) *at(m,(uint16_t)patches[i])=p[i];
}
static void compare(Memory *m,const char *line,unsigned sample)
{
    uint8_t expected[256],bounds[0x85],p[8];
    unhex(field(line,"zp="),expected,256);
    unhex(field(line,"bounds="),bounds,0x85);
    unhex(field(line,"codepatch="),p,8);
    for (unsigned i=0;i<256;++i) if (expected[i]!=m->ram[i])
        fprintf(stderr,"sample %u zp %02x source %02x native %02x\n",sample,i,expected[i],m->ram[i]);
    assert(!memcmp(expected,m->ram,256));
    assert(!memcmp(bounds,m->ram+0x71b,0x85));
    for (unsigned i=0;i<8;++i) assert(*at(m,(uint16_t)patches[i])==p[i]);
    assert(m->mpr[3]==number(line,"m3=") && m->mpr[5]==number(line,"m5="));
}
static void trace(const TheronV1SceneBitmapSource *s,const char *path,
                  const uint8_t *track,size_t size,const char *md5)
{
    Memory *image=calloc(1,sizeof *image),*m=malloc(sizeof *m);
    assert(image && m);
    size_t base=s->jp ? 0x81800u : 0x82000u;
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(track,size,md5,base+8192u*i,image->banks[i],8192));
    FILE *f=fopen(path,"r"); assert(f);
    char line[2048],before[2048]={0}; unsigned pending=0,begin=0,tiles=0,rows=0;
    uint16_t row_destination=0, pending_destination=0;
    while (fgets(line,sizeof line,f)) {
        unsigned pc=number(line,"pc=");
        if (pc==0xc518) {
            uint8_t zp[256]; unhex(field(line,"zp="),zp,256);
            row_destination=(uint16_t)(zp[0x21]|((unsigned)zp[0x22]<<8));
        }
        if (pc==0xc515 || pc==0xc618 || pc==0xc530) {
            assert(!pending); pending=pc;
            if (pc==0xc530) pending_destination=row_destination;
            memcpy(before,line,strlen(line)+1);
        } else if (pending==0xc515 && pc==0xc522) {
            seed(m,image,before);
            TheronV1BitmapBlockBus bus={m,rd,wr,map5};
            TheronV1SceneBitmapState state;
            assert(theron_v1_scene_bitmap_begin(s,&bus,false,&state));
            assert(state.active && !state.row_pending);
            compare(m,line,begin);
            ++begin; pending=0;
        } else if (pending==0xc530 && (pc==0xc522 || pc==0xc546)) {
            seed(m,image,before);
            TheronV1BitmapBlockBus bus={m,rd,wr,map5};
            TheronV1SceneBitmapState state={.row_destination=pending_destination,
                                            .active=true,.row_pending=true};
            TheronV1SceneBitmapAction action;
            assert(theron_v1_scene_bitmap_row_resume(s,&bus,false,&state,&action));
            assert(action==(pc==0xc546 ? THERON_SCENE_BITMAP_DONE :
                                          THERON_SCENE_BITMAP_NEXT_TILE));
            compare(m,line,rows);
            ++rows; pending=0;
        } else if (pending==0xc618 && (pc==0xc522 || pc==0xc529)) {
            seed(m,image,before);
            TheronV1BitmapBlockBus bus={m,rd,wr,map5};
            Theron_V1_VdcDevice *vdc=malloc(sizeof *vdc); assert(vdc);
            theron_v1_vdc_device_init(vdc);
            TheronV1SceneBitmapState state={.active=true};
            TheronV1SceneBitmapAction action;
            assert(theron_v1_scene_bitmap_tile(s,vdc,&bus,map,false,&state,&action));
            assert(action==(pc==0xc529 ? THERON_SCENE_BITMAP_ROW_CALL_C45DD :
                                          THERON_SCENE_BITMAP_NEXT_TILE));
            compare(m,line,tiles);
            free(vdc); ++tiles; pending=0;
        }
    }
    assert(!ferror(f)); fclose(f);
    assert(begin==11 && tiles>=470 && rows==40 && !pending);
    free(m); free(image);
}
static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); if (!data) return 1;
    if (fread(data,1,(size_t)n,f)!=(size_t)n) { free(data); fclose(f); return 1; }
    fclose(f);
    TheronV1SceneBitmapSource s,save;
    assert(theron_v1_scene_bitmap_source_read(data,(size_t)n,md5,&s));
    save=s; data[0]^=1;
    assert(!theron_v1_scene_bitmap_source_read(data,(size_t)n,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); data[0]^=1;
    const char *t=getenv("FIRESTAFF_THERON_DRAW_FLOW_TRACE");
    if (t && s.jp) trace(&s,t,data,(size_t)n,md5);
    free(data); return 0;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        if (run(paths[i],ids[i])) return 1;
        ++n;
    }
    if (!n) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: source scene bitmap flow"); return 0;
}
