#include "theron_v1_scene_square_scan.h"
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
static void map(void *ctx,unsigned n,uint8_t b)
{ assert(n==3); ((Memory *)ctx)->mpr[n]=b; }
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
}
static void compare(Memory *m,const char *l)
{
    uint8_t r[8192]; unhex(field(l,"ram="),r,sizeof r);
    /* CPU stack is owned by the caller. */
    memcpy(r+0x100,m->ram+0x100,0x100);
    for (unsigned i=0;i<8192;++i) if (r[i]!=m->ram[i])
        fprintf(stderr,"pc=%04x RAM %04x source=%02x native=%02x\n",
            num(l,"pc="),0x2000u+i,r[i],m->ram[i]);
    assert(!memcmp(r,m->ram,sizeof r));
    assert(m->mpr[3]==num(l,"m3=") && m->mpr[4]==num(l,"m4=") &&
           m->mpr[5]==num(l,"m5=") && m->mpr[6]==num(l,"m6="));
}
static void trace(const TheronV1SceneSquareScanSource *s,const char *path,
    const uint8_t *data,size_t size,const char *md5)
{
    Memory *image=calloc(1,sizeof *image),*m=malloc(sizeof *m);
    assert(image && m);
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,size,md5,0x81800u+8192u*i,image->banks[i],8192));
    FILE *f=fopen(path,"r"); assert(f);
    char *line=malloc(550000); assert(line); unsigned scans=0,finishes=0;
    bool scanning=false,finishing=false;
    TheronV1SceneSquareScanResult r={0};
    while (fgets(line,550000,f)) {
        if (strncmp(line,"snap ",5)) continue;
        unsigned pc=num(line,"pc=");
        if (!s->jp) {
            assert(num(line,"mpr0=")==0xff && num(line,"mpr1=")==0xf8 &&
                num(line,"mpr2=")==0x68 && num(line,"mpr5=")==0x70 &&
                num(line,"mpr7=")==0x00);
        }
        if (pc==(s->jp ? 0x552du : 0x552fu)) {
            seed(m,image,line);
            uint16_t next=0,raw=(uint16_t)(m->ram[1]|(unsigned)m->ram[2]<<8);
            assert(m->ram[0x4d]==0); /* Source $552B already cleared it. */
            m->ram[0x4d]=0xa5; /* Exercise the source clear before comparison. */
            uint8_t old=m->ram[0x4e];
            assert(!theron_v1_scene_square_scan_begin(s,m->ram,sizeof m->ram,
                (uint16_t)(raw+1u),false,&next));
            assert(m->ram[0x4d]==0xa5 && m->ram[0x4e]==old && next==0);
            assert(theron_v1_scene_square_scan_begin(s,m->ram,sizeof m->ram,raw,false,&next));
            assert(m->ram[0x4d]==0);
            assert(next==(s->jp ? 0x5034u : 0x5039u));
        } else if (pc==(s->jp ? 0x5533u : 0x5535u)) {
            compare(m,line);
        } else if (pc==(s->jp ? 0x4fceu : 0x4fd3u)) {
            assert(!scanning); seed(m,image,line);
            /* US runtime banks have been mutated since the initial CD load.
             * The optional trace owns the live bytes at this entry boundary. */
            if (!s->jp) {
                const char *banks=field(line,"banks=");
                assert(strlen(banks)>=2u*sizeof m->banks);
                unhex(banks,&m->banks[0][0],sizeof m->banks);
            }
            TheronV1BitmapBlockBus bus={m,rd,wr,NULL};
            assert(theron_v1_scene_square_scan(s,m->ram,sizeof m->ram,&bus,map,
                (uint8_t)num(line," x="),(uint8_t)num(line," y="),false,&r));
            scanning=true;
        } else if (scanning && (pc==(s->jp ? 0x5025u : 0x502au) ||
                   pc==(s->jp ? 0x4fdau : 0x4fdfu))) {
            compare(m,line);
            if (pc==(s->jp ? 0x5025u : 0x502au)) {
                assert(r.next_pc==pc && r.x==num(line," x=") && r.y==num(line," y="));
            } else assert(r.next_pc==(s->jp ? 0x4fdeu : 0x4fe3u) && r.x==0xff && r.y==0xff);
            scanning=false; ++scans;
        } else if (s->jp && pc==0x503e) {
            assert(!finishing); seed(m,image,line);
            TheronV1BitmapBlockBus bus={m,rd,wr,NULL};
            assert(theron_v1_scene_square_scan_finish(s,m->ram,sizeof m->ram,&bus,map,
                (uint8_t)num(line," x="),(uint8_t)num(line," y="),false,&r));
            finishing=true;
        } else if (finishing && pc==0x5553) {
            compare(m,line);
            assert(r.x==num(line," x=") && r.y==num(line," y="));
            assert(r.next_pc==((m->ram[0x47]) ? 0x5629 : 0x555a));
            finishing=false; ++finishes;
        }
    }
    /* US capture ends inside the final scan. Only completed pairs are checked. */
    if (s->jp) assert(!scanning && !finishing && scans==3 && finishes==3);
    else assert(scans==29 && scanning && !finishing && finishes==0);
    fclose(f); free(line); free(m); free(image);
}
static int run(const char *path,const char *md5,bool check_trace)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); assert(data);
    assert(fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneSquareScanSource source,save;
    assert(theron_v1_scene_square_scan_read(data,(size_t)n,md5,&source));
    save=source; data[0]^=1;
    assert(!theron_v1_scene_square_scan_read(data,(size_t)n,md5,&source));
    assert(!memcmp(&source,&save,sizeof source)); data[0]^=1;
    uint8_t ram[8192]={0};
    uint16_t next=0;
    ram[1]=0x34; ram[2]=0x12;
    ram[0x4c]=0x42; ram[0x4d]=0xa5;
    ram[0x4e]=ram[0x4f]=ram[0x50]=0x77; ram[0x51]=0x21;
    assert(!theron_v1_scene_square_scan_begin(&source,ram,sizeof ram,0x1235,false,&next));
    assert(ram[0x4d]==0xa5 && ram[0x4e]==0x77 && next==0);
    assert(theron_v1_scene_square_scan_begin(&source,ram,sizeof ram,0x1234,false,&next));
    assert(ram[0x4d]==0 && ram[0x4e]==0 && ram[0x4f]==0 && ram[0x50]==0);
    assert(ram[0x4c]==0x42 && ram[0x51]==0x21);
    assert(next==(source.jp ? 0x5034u : 0x5039u));
    if (check_trace) trace(&source,getenv(source.jp ? "FIRESTAFF_THERON_SQUARE_SCAN_TRACE" :
        "FIRESTAFF_THERON_US_SQUARE_SCAN_TRACE"),data,(size_t)n,md5);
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
        if (run(paths[i],ids[i],((i==0 && getenv("FIRESTAFF_THERON_SQUARE_SCAN_TRACE")) ||
            (i==2 && getenv("FIRESTAFF_THERON_US_SQUARE_SCAN_TRACE")) ||
            (i==3 && getenv("FIRESTAFF_THERON_US_SQUARE_SCAN_TRACE"))))) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: live scene square scan"); return 0;
}
