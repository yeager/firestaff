#include "theron_v1_scene_row_callback.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t banks[32][8192], ram[8192], mpr[8]; } Memory;
static uint8_t *at(Memory *m,uint16_t a)
{
    unsigned bank=m->mpr[a>>13];
    if (bank==0xf8) return m->ram+(a&8191u);
    assert(bank>=0x68 && bank<=0x87);
    return m->banks[bank-0x68]+(a&8191u);
}
static uint8_t rd(void *ctx,uint16_t a) { return *at(ctx,a); }
static void wr(void *ctx,uint16_t a,uint8_t v) { *at(ctx,a)=v; }
static void map(void *ctx,unsigned n,uint8_t bank)
{ assert(n==6); ((Memory *)ctx)->mpr[n]=bank; }
static void map5(void *ctx,uint8_t bank) { (void)ctx; (void)bank; assert(0); }
static const char *field(const char *line,const char *name)
{ const char *p=strstr(line,name); assert(p); return p+strlen(name); }
static unsigned num(const char *l,const char *key)
{ unsigned v; assert(sscanf(field(l,key),"%x",&v)==1); return v; }
static unsigned nib(char c)
{ if (c>='0' && c<='9') return (unsigned)(c-'0'); assert(c>='a' && c<='f'); return (unsigned)(c-'a'+10); }
static void unhex(const char *p,uint8_t *out,size_t n)
{ for (size_t i=0;i<n;++i) out[i]=(uint8_t)(16*nib(p[2*i])+nib(p[2*i+1])); }
typedef struct { uint16_t address[8],word[8]; unsigned n; } Writes;
static void observe(void *ctx,uint16_t a,uint16_t v)
{
    Writes *w=ctx; assert(w->n<8);
    w->address[w->n]=a; w->word[w->n++]=v;
}
static void seed(Memory *m,const Memory *image,const char *l)
{
    memcpy(m,image,sizeof *m); m->mpr[1]=0xf8;
    static const char *keys[]={"m2=","m3=","m4=","m5=","m6="};
    for (unsigned i=2;i<=6;++i) m->mpr[i]=(uint8_t)num(l,keys[i-2]);
    unhex(field(l,"zp="),m->ram,256);
    unhex(field(l,"state="),m->ram+0x900,0x600);
    uint8_t p[2]; unhex(field(l,"patch4620="),p,2);
    *at(m,0x4620)=p[0]; *at(m,0x4621)=p[1];
}
static void compare(Memory *m,const char *l,unsigned sample)
{
    uint8_t zp[256],state[0x600],patch[2];
    unhex(field(l,"zp="),zp,256); unhex(field(l,"state="),state,sizeof state);
    unhex(field(l,"patch4620="),patch,2);
    /* $C52E STZ $24 ran before the captured $C530 boundary. */
    m->ram[0x24]=0;
    for (unsigned i=0;i<256;++i) if (zp[i]!=m->ram[i])
        fprintf(stderr,"sample %u zp %02x source %02x native %02x\n",sample,i,zp[i],m->ram[i]);
    assert(!memcmp(zp,m->ram,256));
    assert(!memcmp(state,m->ram+0x900,sizeof state));
    assert(*at(m,0x4620)==patch[0] && *at(m,0x4621)==patch[1]);
    assert(m->mpr[6]==num(l,"m6="));
}
static void trace(const TheronV1SceneRowCallbackSource *s,const char *path,
                  const uint8_t *data,size_t size,const char *md5)
{
    Memory *image=calloc(1,sizeof *image),*m=malloc(sizeof *m);
    Theron_V1_VdcDevice *d=malloc(sizeof *d); assert(image && m && d);
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,size,md5,0x81800u+8192u*i,image->banks[i],8192));
    FILE *f=fopen(path,"r"); assert(f);
    char *line=NULL; size_t cap=0; unsigned calls=0,ports=0;
    bool pending=false; Writes w={0}; uint8_t lows[8], highs[8];
    TheronV1SceneRowCallbackResult r={0};
    while (getline(&line,&cap,f)>0) {
        unsigned pc=num(line,"pc=");
        if (pc==0xc529) {
            assert(!pending); pending=true; ports=0; memset(&w,0,sizeof w);
            seed(m,image,line); theron_v1_vdc_device_init(d);
            theron_v1_vdc_device_set_vwr_observer(d,observe,&w);
            TheronV1BitmapBlockBus bus={m,rd,wr,map5};
            assert(theron_v1_scene_row_callback(s,d,&bus,map,m->mpr[6],
                (uint8_t)num(line,"a="),(uint8_t)num(line,"y="),false,&r));
        } else if (pending && line[0]=='p') {
            static const unsigned lo_pc[]={0xd6a8,0xd6b7,0xd6c9,0xd6e6};
            static const unsigned hi_pc[]={0xd6ae,0xd6c1,0xd6d0,0xd6e9};
            for (unsigned k=0;k<4;++k) {
                unsigned i=(ports/8u)*4u+k;
                if (pc==lo_pc[k] || pc==hi_pc[k]) {
                    unsigned idx=(ports/8u)*4u+k; assert(idx<8);
                    if (pc==lo_pc[k]) lows[idx]=(uint8_t)num(line,"a=");
                    else highs[idx]=pc==0xd6e9 ? 0 : (uint8_t)num(line,"a=");
                    ++ports;
                }
                (void)i;
            }
        } else if (pending && pc==0xc530) {
            assert(ports==16 && w.n==8);
            for (unsigned i=0;i<8;++i) {
                assert(w.address[i]==0x7f00u+i);
                assert(w.word[i]==(uint16_t)(lows[i]|((unsigned)highs[i]<<8)));
            }
            assert(r.a==num(line,"a=") && r.x==num(line,"x=") && r.y==num(line,"y="));
            compare(m,line,calls); ++calls; pending=false;
        }
    }
    assert(!ferror(f)); fclose(f); free(line); assert(calls==55 && !pending);
    free(d); free(m); free(image);
}
static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); if (!data) return 1;
    if (fread(data,1,(size_t)n,f)!=(size_t)n) { free(data); fclose(f); return 1; }
    fclose(f); TheronV1SceneRowCallbackSource s,save;
    assert(theron_v1_scene_row_callback_source_read(data,(size_t)n,md5,&s));
    save=s; data[0]^=1;
    assert(!theron_v1_scene_row_callback_source_read(data,(size_t)n,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); data[0]^=1;
    const char *t=getenv("FIRESTAFF_THERON_ROW_CALLBACK_TRACE");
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
    puts("PASS: source row callback"); return 0;
}
