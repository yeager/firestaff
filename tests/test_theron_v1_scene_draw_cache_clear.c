#include "theron_v1_scene_draw_cache_clear.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned count,base; } Observer;
static void observe(void *ctx,uint16_t address,uint16_t word)
{
    Observer *o=ctx;
    assert(address==o->base+o->count && word==0);
    ++o->count;
}

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1SceneDrawCacheClearSource source,unused;
    assert(theron_v1_scene_draw_cache_clear_read(media,(size_t)length,md5,&source));
    assert(!theron_v1_scene_draw_cache_clear_read(media,(size_t)length,"wrong",&unused));
    TheronV1RectSurface surface;
    assert(theron_v1_rect_surface_decode(source.surface_0c,&surface));
    assert(surface.base_word==(jp ? 0x6580u : 0x6800u) &&
           surface.row_stride_words==448u);
    Theron_V1_VdcDevice *device=malloc(sizeof *device); assert(device);
    theron_v1_vdc_device_init(device);
    memset(device->vram,0xa5,sizeof device->vram);
    Observer observer={0,surface.base_word};
    theron_v1_vdc_device_set_vwr_observer(device,observe,&observer);
    TheronV1SceneDrawCacheClearResult out,saved;
    assert(theron_v1_scene_draw_cache_clear_to_vdc(&source,NULL,7,7,9,255,NULL,0,0,false,&out)==
        THERON_DRAW_CACHE_UNCHANGED_DC2B);
    assert(out.selector_2df6==9 && out.redraw_count_2923==255 && observer.count==0);
    memset(&out,0x55,sizeof out); saved=out;
    assert(theron_v1_scene_draw_cache_clear_to_vdc(&source,device,7,8,7,255,source.surface_0c,8,0x68,true,
        &out)==THERON_DRAW_CACHE_INVALID && !memcmp(&out,&saved,sizeof out));
    device->ports.registers[5]=0x0800;
    assert(theron_v1_scene_draw_cache_clear_to_vdc(&source,device,7,8,7,255,source.surface_0c,8,0x68,false,
        &out)==THERON_DRAW_CACHE_INVALID && !memcmp(&out,&saved,sizeof out));
    assert(observer.count==0);
    device->ports.registers[5]=0;
    uint8_t changed[8]; memcpy(changed,source.surface_0c,8); changed[0]^=1;
    assert(theron_v1_scene_draw_cache_clear_to_vdc(&source,device,7,8,7,255,changed,8,
        0x68,false,&out)==THERON_DRAW_CACHE_INVALID && !memcmp(&out,&saved,sizeof out));
    device->ports.registers[5]=0;
    assert(theron_v1_scene_draw_cache_clear_to_vdc(&source,device,7,8,7,255,source.surface_0c,8,0x68,false,
        &out)==THERON_DRAW_CACHE_CLEARED_5C76);
    assert(out.selector_2df6==8 && out.redraw_count_2923==0 &&
           out.surface_07==0x0c && out.mpr5==0x70 && observer.count==896);
    for (unsigned i=0;i<THERON_V1_VDC_VRAM_WORDS;++i) {
        uint8_t expected=(i>=surface.base_word && i<surface.base_word+896u) ? 0 : 0xa5;
        assert(device->vram[2u*i]==expected && device->vram[2u*i+1u]==expected);
    }
    free(device); free(media);
}

int main(void)
{
    static const struct { const char *env,*md5; bool jp; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        check(path,variants[i].md5,variants[i].jp);
        ran=true;
    }
    if (!ran) return 77;
    puts("PASS: authenticated draw-cache surface clear to VDC");
    return 0;
}
