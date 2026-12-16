#include "theron_v1_scene_initial_sprite.h"
#include "theron_v1_track02.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned count; uint16_t address[48], word[48]; } Writes;

static void observe(void *context, uint16_t address, uint16_t word)
{
    Writes *w=context;
    if (w->count<48u) {
        w->address[w->count]=address;
        w->word[w->count]=word;
    }
    ++w->count;
}

static uint8_t *load(const char *path, size_t *size)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) { if (f) fclose(f); return NULL; }
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return NULL; }
    uint8_t *p=malloc((size_t)n);
    if (!p || fread(p,1,(size_t)n,f)!=(size_t)n) { free(p); fclose(f); return NULL; }
    fclose(f); *size=(size_t)n; return p;
}

static int check(const char *path, const char *md5)
{
    size_t size=0;
    uint8_t *track=load(path,&size);
    TheronV1SceneInitialSprite sprite={0}, before;
    static const uint8_t masks[3][8]={
        {0x00,0x7f,0x7f,0x7e,0x7c,0x78,0x70,0x78},
        {0x0f,0xff,0xff,0xff,0xff,0x0f,0x0f,0x0f},
        {0x7c,0x7e,0xff,0xff,0xff,0xff,0xff,0xff}};
    static const uint8_t plane[3][8]={
        {0xff,0x80,0x80,0x81,0x83,0x87,0x8f,0x87},
        {0xf0,0x00,0x00,0x00,0x00,0xf0,0xf0,0xf0},
        {0x83,0x81,0x00,0x00,0x00,0x00,0x00,0x00}};
    if (!track || !theron_v1_scene_initial_sprite_read(track,size,md5,&sprite) ||
        memcmp(sprite.mask,masks,sizeof masks) || memcmp(sprite.plane3,plane,sizeof plane)) {
        free(track); return 1;
    }
    before=sprite;
    if (theron_v1_scene_initial_sprite_read(track,size,"invalid",&sprite) ||
        memcmp(&before,&sprite,sizeof sprite)) { free(track); return 1; }
    free(track);
    Theron_V1_VdcDevice *v=malloc(sizeof *v);
    if (!v) return 1;
    theron_v1_vdc_device_init(v);
    Writes w={0};
    const char *before_path=getenv("FIRESTAFF_THERON_COLD_BEFORE_VRAM");
    const char *trace_path=getenv("FIRESTAFF_THERON_COLD_VWR");
    uint8_t *trace=NULL;
    size_t before_size=0, trace_size=0;
    if (before_path || trace_path) {
        uint8_t *before_vram=NULL;
        if (!before_path || !trace_path || !(before_vram=load(before_path,&before_size)) ||
            !(trace=load(trace_path,&trace_size)) || before_size!=sizeof v->vram ||
            trace_size!=3664u*4u) {
            free(before_vram); free(trace); free(v); return 1;
        }
        memcpy(v->vram,before_vram,before_size);
        free(before_vram);
        /* Replay the source prefix to the precise sprite entry. */
        for (unsigned i=0;i<2528u;++i) {
            const uint8_t *r=trace+4u*i;
            unsigned a=r[0]|((unsigned)r[1]<<8);
            if (a>=0x8000u) { free(trace); free(v); return 1; }
            v->vram[2u*a]=r[2]; v->vram[2u*a+1u]=r[3];
        }
    }
    theron_v1_vdc_device_set_vwr_observer(v,observe,&w);
    const TheronV1RectSurface surface={0x5200,0xc0};
    if (!theron_v1_scene_initial_sprite_to_vdc(v,&surface,&sprite) || w.count!=48u ||
        w.address[0]!=0x5424 || w.address[4]!=0x542c ||
        w.word[4]!=0xff00 || w.word[7]!=0x8100 ||
        w.address[47]!=0x55ab) { free(trace); free(v); return 1; }
    if (trace) {
        for (unsigned i=0;i<48u;++i) {
            unsigned index=2528u+i+(i>=32u?8u:0u);
            const uint8_t *r=trace+4u*index;
            if (w.address[i]!=(uint16_t)(r[0]|((unsigned)r[1]<<8)) ||
                w.word[i]!=(uint16_t)(r[2]|((unsigned)r[3]<<8))) {
                free(trace); free(v); return 1;
            }
        }
        free(trace);
    }
    /* Reject unsupported destinations before any observable writes. */
    const TheronV1RectSurface invalid={0x5200,0xb0};
    if (theron_v1_scene_initial_sprite_to_vdc(v,&invalid,&sprite) || w.count!=48u)
        { free(v); return 1; }
    free(v); return 0;
}

int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    const char *ji=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    const char *ui=getenv("FIRESTAFF_THERON_TRACK02_US_ISO");
    if (!jp && !us && !ji && !ui) return 77;
    if ((jp && check(jp,THERON_TRACK02_MD5_JP_BIN)) ||
        (us && check(us,THERON_TRACK02_MD5_US_BIN)) ||
        (ji && check(ji,THERON_TRACK02_MD5_JP_ISO)) ||
        (ui && check(ui,THERON_TRACK02_MD5_US_ISO))) return 1;
    puts("PASS: authenticated initial sprite rows and VWR sequence");
    return 0;
}
