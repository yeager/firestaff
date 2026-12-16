#include "theron_v1_boot_scene_draw_jp.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p);
    assert(fread(p,1,(size_t)n,f)==(size_t)n); fclose(f);
    *size=(size_t)n; return p;
}

static void check(const char *track_path,const char *md5,bool raw,const char *card_path)
{
    size_t size,card_size;
    uint8_t *track=read_file(track_path,&size), *card=read_file(card_path,&card_size);
    Theron_V1_BootProfile *profile=calloc(1,sizeof *profile);
    Theron_V1_BootProfile *copy=malloc(sizeof *copy);
    TheronV1SceneDrawJpSource borrowed;
    TheronV1SceneDrawRecordSource records;
    assert(profile && copy);
    profile->assets_verified=1; memcpy(profile->graphics_md5,md5,33u);
    assert(theron_v1_scene_draw_jp_read(track,size,md5,card,card_size,&borrowed));
    assert(theron_v1_scene_draw_record_read(track,size,md5,&records));
    assert(theron_v1_boot_scene_jp_load_font(profile,track,size,card_path));
    assert(profile->scene_draw_jp.glyphs.count>0);
    Theron_V1_BootStartupLaunch launch;
    assert(theron_v1_boot_startup_launch_alloc(".",track_path,md5,NULL,&launch));
    assert(launch.profile->scene_draw_jp.glyphs.count==profile->scene_draw_jp.glyphs.count);
    assert(!memcmp(&launch.profile->scene_draw_jp.glyphs,&profile->scene_draw_jp.glyphs,
                   sizeof profile->scene_draw_jp.glyphs));
    theron_v1_boot_startup_launch_cleanup(&launch);
    assert(!profile->scene_draw_jp.draw.bios.system_card);
    *copy=*profile;
    assert(!theron_v1_boot_scene_jp_load_font(profile,track,size,"/no/such/file"));
    assert(!memcmp(&profile->scene_draw_jp,&copy->scene_draw_jp,sizeof profile->scene_draw_jp));
    uint8_t page[8192];
    for (unsigned i=0;i<8192u;++i) {
        size_t off=0x81800u+11u*8192u+i;
        size_t pos=raw ? off/2048u*2352u+16u+off%2048u : off-224u*2048u;
        assert(pos<size); page[i]=track[pos];
    }
    Theron_V1_VdcDevice *a=malloc(sizeof *a),*b=malloc(sizeof *b);
    assert(a && b);
    unsigned count=0;
    for (unsigned selector=0;selector<THERON_SCENE_DRAW_DISPATCH_ENTRIES;++selector) {
        if (selector==0x40u) continue;
        uint8_t text[256]; TheronV1SceneDrawRecordResult prepared;
        assert(theron_v1_scene_draw_record_prepare(&records,(uint8_t)selector,page,
            sizeof page,0x68,false,text,sizeof text,&prepared)==THERON_DRAW_RECORD_RENDER);
        TheronV1SceneDrawJpLive live={7,5,(uint8_t)(selector&1u),0,0};
        theron_v1_vdc_device_init(a); theron_v1_vdc_device_init(b);
        for (unsigned i=0;i<THERON_V1_VDC_VRAM_BYTES;++i)
            a->vram[i]=b->vram[i]=(uint8_t)(i*37u+0xa5u);
        assert(theron_v1_scene_draw_jp_to_vdc(&borrowed,&prepared,text,sizeof text,
            borrowed.surface_0c,8u,&live,a));
        assert(theron_v1_boot_scene_draw_record_jp(copy,(uint8_t)selector,page,
            sizeof page,0x68,false,copy->scene_draw_jp.draw.surface_0c,8u,&live,b)
                ==THERON_DRAW_RECORD_RENDER);
        assert(!memcmp(a->vram,b->vram,THERON_V1_VDC_VRAM_BYTES)); ++count;
    }
    assert(count==88u);
    /* The copied profile is independent of the original media and firmware. */
    TheronV1SceneDrawJpLive live={0,0,0,0,1};
    uint8_t text[256]; TheronV1SceneDrawRecordResult prepared;
    assert(theron_v1_scene_draw_record_prepare(&records,0,page,sizeof page,0x68,
        false,text,sizeof text,&prepared)==THERON_DRAW_RECORD_RENDER);
    theron_v1_vdc_device_init(a); theron_v1_vdc_device_init(b);
    assert(theron_v1_scene_draw_jp_to_vdc(&borrowed,&prepared,text,sizeof text,
        borrowed.surface_0c,8u,&live,a));
    memset(card,0,card_size); free(card); free(track); free(profile);
    assert(theron_v1_boot_scene_draw_record_jp(copy,0,page,sizeof page,0x68,false,
        copy->scene_draw_jp.draw.surface_0c,8u,&live,b)==THERON_DRAW_RECORD_RENDER);
    assert(!memcmp(a->vram,b->vram,THERON_V1_VDC_VRAM_BYTES));
    assert(theron_v1_boot_scene_draw_record_jp(copy,0x40u,page,sizeof page,0x68,false,
        copy->scene_draw_jp.draw.surface_0c,8u,&live,b)==THERON_DRAW_RECORD_SPECIAL_40);
    copy->graphics_md5[0]^=1;
    assert(theron_v1_boot_scene_draw_record_jp(copy,0,page,sizeof page,0x68,false,
        copy->scene_draw_jp.draw.surface_0c,8u,&live,b)==THERON_DRAW_RECORD_INVALID);
    free(a); free(b); free(copy);
}

int main(int argc,char **argv)
{
    if (argc!=4) return 77;
    check(argv[1],THERON_TRACK02_MD5_JP_BIN,true,argv[3]);
    check(argv[2],THERON_TRACK02_MD5_JP_ISO,false,argv[3]);
    puts("PASS: JP owned profile glyphs, record dispatch and firmware lifetime");
    return 0;
}
