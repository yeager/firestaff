#include "theron_v1_scene_object_render.h"
#include "theron_v1_track02.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t banks[32][8192], ram[8192], mpr[8];
} Memory;

static uint8_t *at(Memory *m,uint16_t a)
{
    unsigned bank=m->mpr[a>>13];
    if (bank==0xf8) return m->ram+(a&8191u);
    if (bank<0x68 || bank>0x87) fprintf(stderr,"unmapped %04x bank %02x\n",a,bank);
    assert(bank>=0x68 && bank<=0x87);
    return m->banks[bank-0x68]+(a&8191u);
}
static uint8_t rd(void *ctx,uint16_t a) { return *at(ctx,a); }
static void wr(void *ctx,uint16_t a,uint8_t v) { *at(ctx,a)=v; }
static void map(void *ctx,unsigned n,uint8_t v)
{ assert(n<8); ((Memory *)ctx)->mpr[n]=v; }
static void map5(void *ctx,uint8_t v) { map(ctx,5,v); }
static const char *field(const char *line,const char *name)
{ const char *p=strstr(line,name); assert(p); return p+strlen(name); }
static unsigned num(const char *line,const char *name)
{ unsigned v; assert(sscanf(field(line,name),"%x",&v)==1); return v; }
static void unhex(const char *line,const char *name,uint8_t *out,unsigned n)
{
    const char *p=field(line,name);
    for (unsigned i=0;i<n;++i) {
        unsigned v; assert(sscanf(p+2*i,"%2x",&v)==1); out[i]=(uint8_t)v;
    }
}
static void seek_pc(FILE *f,char line[2048],unsigned pc)
{
    while (fgets(line,2048,f)) if (num(line,"pc=")==pc) return;
    assert(0);
}

static void trace(const TheronV1SceneObjectRenderSource *s,
    const uint8_t *data,size_t size,const char *md5)
{
    Memory *image=calloc(1,sizeof *image),*m=malloc(sizeof *m);
    Theron_V1_VdcDevice *vdc=malloc(sizeof *vdc);
    assert(image && m && vdc);
    for (unsigned i=0;i<32;++i)
        assert(scene_media_copy_user(data,size,md5,0x81800u+8192u*i,image->banks[i],8192));
    FILE *c=fopen(getenv("FIRESTAFF_THERON_C200_TRACE"),"r");
    FILE *g=fopen(getenv("FIRESTAFF_THERON_CLIP_FINISH_TRACE"),"r");
    FILE *d=fopen(getenv("FIRESTAFF_THERON_DRAW_FLOW_TRACE"),"r");
    FILE *p=fopen(getenv("FIRESTAFF_THERON_CLIP_PREFIX_TRACE"),"r");
    FILE *row=fopen(getenv("FIRESTAFF_THERON_ROW_CALLBACK_TRACE"),"r");
    assert(c && g && d && p && row);
    char before[2048],after[2048],finish[2048],draw[2048],end[2048],discard[2048],prefix[2048];
    unsigned count=0,tiles=0,rows=0;
    while (fgets(before,sizeof before,c)) {
        assert(fgets(after,sizeof after,c) && fgets(finish,sizeof finish,g) &&
               fgets(discard,sizeof discard,g) && fgets(discard,sizeof discard,g) &&
               fgets(prefix,sizeof prefix,p) && fgets(discard,sizeof discard,p) &&
               fgets(discard,sizeof discard,p) && fgets(discard,sizeof discard,p));
        seek_pc(d,draw,0xc515);
        seek_pc(d,end,0xc522);
        assert(num(before,"pc=")==0xc200 && num(finish,"pc=")==0xc3f8);
        assert(num(before,"frame=")==num(finish,"frame=") &&
               num(before,"frame=")==num(draw,"frame="));
        memcpy(m,image,sizeof *m);
        static const char *keys[]={"m2=","m3=","m4=","m5="};
        m->mpr[1]=0xf8; m->mpr[6]=0x69;
        for (unsigned i=2;i<=5;++i) m->mpr[i]=(uint8_t)num(before,keys[i-2]);
        unhex(finish,"zp=",m->ram,256);
        unhex(before,"zp=",m->ram,0xa4);
        unhex(before,"bounds=",m->ram+0x71b,0x85);
        uint16_t caller=m->ram[1]|((unsigned)m->ram[2]<<8);
        uint8_t inline_bytes[32],desc[16];
        unhex(after,"inline=",inline_bytes,32);
        unhex(prefix,"desc=",desc,16);
        for (unsigned i=0;i<32;++i) wr(m,(uint16_t)(caller+i),inline_bytes[i]);
        uint8_t m3=m->mpr[3],m4=m->mpr[4];
        m->mpr[3]=(uint8_t)num(after,"m3="); m->mpr[4]=(uint8_t)num(after,"m4=");
        uint16_t ptr=(uint16_t)num(prefix,"ptr=");
        for (unsigned i=0;i<16;++i) wr(m,(uint16_t)(ptr+i),desc[i]);
        m->mpr[3]=m3; m->mpr[4]=m4;
        unsigned ix=(m->ram[7]<<3)&255u;
        wr(m,(uint16_t)(0x4842+ix),(uint8_t)num(before,"table="));
        m->ram[1]=0x34; m->ram[2]=0x12;
        wr(m,0xc39f,0x1d); wr(m,0xc3a0,0x41);
        uint8_t op[2]; unhex(prefix,"op411d=",op,2);
        wr(m,0x411d,op[0]); wr(m,0x411e,op[1]);
        TheronV1BitmapBlockBus bus={m,rd,wr,map5};
        TheronV1SceneObjectRender state={0}; uint16_t pc=0;
        assert(theron_v1_scene_object_render_begin(s,&bus,map,caller,m->mpr[5],
            false,&state,&pc)==THERON_OBJECT_RENDER_TILE);
        uint8_t expected[256],bounds[0x85],patch[8];
        static const unsigned dst[]={0xc715,0xc716,0xc874,0xc875,0xc718,0xc719,0xca0c,0xca0d};
        unhex(end,"zp=",expected,256); unhex(end,"bounds=",bounds,0x85);
        unhex(end,"codepatch=",patch,8);
        for (unsigned i=0;i<256;++i) if (expected[i]!=m->ram[i])
            fprintf(stderr,"sample %u zp %02x source %02x native %02x\n",
                    count,i,expected[i],m->ram[i]);
        assert(!memcmp(expected,m->ram,256) && !memcmp(bounds,m->ram+0x71b,0x85));
        for (unsigned i=0;i<8;++i) assert(rd(m,(uint16_t)dst[i])==patch[i]);
        assert(m->mpr[3]==num(end,"m3=") && m->mpr[5]==num(end,"m5="));
        theron_v1_vdc_device_init(vdc);
        for (;;) {
            seek_pc(d,draw,0xc618);
            do { assert(fgets(end,sizeof end,d)); }
            while (num(end,"pc=")!=0xc522 && num(end,"pc=")!=0xc529);
            /* CPU execution can cross a physical frame boundary. The
             * instruction sequence, rather than a fixed frame, joins tiles. */
            TheronV1SceneObjectRenderAction action=theron_v1_scene_object_render_tile(
                s,vdc,&bus,map,false,&state);
            assert(action==(num(end,"pc=")==0xc529 ? THERON_OBJECT_RENDER_ROW_CALL :
                                                       THERON_OBJECT_RENDER_TILE));
            unhex(end,"zp=",expected,256); unhex(end,"bounds=",bounds,0x85);
            unhex(end,"codepatch=",patch,8);
            for (unsigned i=0;i<256;++i) if (expected[i]!=m->ram[i])
                fprintf(stderr,"tile %u zp %02x source %02x native %02x\n",
                        tiles,i,expected[i],m->ram[i]);
            assert(!memcmp(expected,m->ram,256) && !memcmp(bounds,m->ram+0x71b,0x85));
            for (unsigned i=0;i<8;++i) assert(rd(m,(uint16_t)dst[i])==patch[i]);
            assert(m->mpr[3]==num(end,"m3=") && m->mpr[5]==num(end,"m5="));
            ++tiles;
            if (tiles==480) { ++count; goto trace_done; }
            if (action!=THERON_OBJECT_RENDER_ROW_CALL) continue;

            char row_before[8192],row_after[8192];
            do { assert(fgets(row_before,sizeof row_before,row)); }
            while (num(row_before,"pc=")!=0xc529);
            assert(num(row_before,"frame=")==num(end,"frame=") &&
                   num(row_before,"a=")==num(end,"a=") &&
                   num(row_before,"y=")==num(end,"y="));
            /* The callback owns the live stage state outside the bitmap
             * scratch. Restore its captured inputs at this boundary. */
            unhex(row_before,"state=",m->ram+0x900,0x600);
            uint16_t expected_pc=(uint16_t)(caller+m->ram[0x72b]);
            TheronV1SceneRowCallbackResult result;
            action=theron_v1_scene_object_render_row_callback(s,vdc,&bus,map,m->mpr[6],
                (uint8_t)num(end,"a="),(uint8_t)num(end,"y="),false,&state,&result,&pc);
            do { assert(fgets(row_after,sizeof row_after,row)); }
            while (num(row_after,"pc=")!=0xc530);
            assert(result.a==num(row_after,"a=") && result.x==num(row_after,"x=") &&
                   result.y==num(row_after,"y="));
            do { assert(fgets(end,sizeof end,d)); }
            while (num(end,"pc=")!=0xc522 && num(end,"pc=")!=0xc546);
            ++rows;
            if (num(end,"pc=")==0xc546) {
                assert(action==THERON_OBJECT_RENDER_RETURN && pc==expected_pc &&
                       m->mpr[5]==num(before,"m5=") && !state.object.pending);
                break;
            }
            assert(action==THERON_OBJECT_RENDER_TILE);
            unhex(end,"zp=",expected,256); unhex(end,"bounds=",bounds,0x85);
            assert(!memcmp(expected,m->ram,256) && !memcmp(bounds,m->ram+0x71b,0x85));
        }
        ++count;
        if (count==11) break;
    }
trace_done:
    assert(count==11 && tiles==480 && rows==40);
    fclose(c); fclose(g); fclose(d); fclose(p); fclose(row); free(vdc); free(m); free(image);
}

int main(int argc,char **argv)
{
    if (argc!=1 && (argc!=2 || strcmp(argv[1],"--trace"))) return 2;
    const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    if (!path || !getenv("FIRESTAFF_THERON_C200_TRACE") ||
        !getenv("FIRESTAFF_THERON_CLIP_FINISH_TRACE") ||
        !getenv("FIRESTAFF_THERON_DRAW_FLOW_TRACE") ||
        !getenv("FIRESTAFF_THERON_CLIP_PREFIX_TRACE") ||
        !getenv("FIRESTAFF_THERON_ROW_CALLBACK_TRACE")) return 77;
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *data=malloc((size_t)n); assert(data && fread(data,1,(size_t)n,f)==(size_t)n);
    fclose(f);
    TheronV1SceneObjectRenderSource s;
    assert(theron_v1_scene_object_render_read(data,(size_t)n,THERON_TRACK02_MD5_JP_BIN,&s));
    if (argc==2) trace(&s,data,(size_t)n,THERON_TRACK02_MD5_JP_BIN);
    free(data); puts("PASS: cold object render"); return 0;
}
