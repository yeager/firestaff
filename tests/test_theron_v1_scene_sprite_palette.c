#include "theron_v1_scene_sprite_palette.h"
#include "theron_v1_scene_irq_display_source.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path, const char *md5, bool jp)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) return 1;
    long size=ftell(f);
    if (size<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *raw=malloc((size_t)size);
    if (!raw || fread(raw,1,(size_t)size,f)!=(size_t)size) return 1;
    fclose(f);
    TheronV1SceneSpritePaletteSource source;
    assert(theron_v1_scene_sprite_palette_read(raw,(size_t)size,md5,&source));
    uint8_t bank_bytes[8192]={0};
    size_t base=jp ? 0x81800u : 0x82000u;
    assert(scene_media_copy_user(raw,(size_t)size,md5,base+14u*8192u+0xbf7u,
                                 bank_bytes+0xbf7u,32u));
    raw[0]^=1u;
    TheronV1SceneSpritePaletteSource saved=source;
    assert(!theron_v1_scene_sprite_palette_read(raw,(size_t)size,md5,&source));
    assert(!memcmp(&source,&saved,sizeof source));
    free(raw);

    TheronV1ScenePaletteBank bank={0x76,bank_bytes,sizeof bank_bytes};
    TheronV1SceneSpritePalette state={0};
    TheronV1SceneIrqPalette queue={0};
    TheronV1VcePalettePorts vce;
    theron_v1_vce_palette_init(&vce);
    uint8_t scratch[64], tail[32], mpr3=0, redraw=255;
    memset(scratch,0x55,sizeof scratch);
    memcpy(tail,scratch+32,sizeof tail);
    TheronV1SceneIrqPalette original_queue=queue;
    TheronV1SceneSpritePaletteSource invalid_source={0};
    assert(theron_v1_scene_sprite_palette_begin(&state,&invalid_source,0x68,
        &bank,&mpr3,scratch,&queue)==THERON_SPRITE_PALETTE_INVALID);
    assert(state.phase==THERON_SPRITE_PALETTE_IDLE && !mpr3 &&
           !memcmp(&queue,&original_queue,sizeof queue));
    for (unsigned i=0;i<sizeof scratch;++i) assert(scratch[i]==0x55);
    assert(theron_v1_scene_sprite_palette_after_first(&state,NULL,scratch,&queue)
        ==THERON_SPRITE_PALETTE_INVALID);
    assert(theron_v1_scene_sprite_palette_begin(&state,&source,0x68,&bank,&mpr3,
        scratch,&queue)==THERON_SPRITE_PALETTE_WAIT_FIRST);
    assert(mpr3==0x76 && queue.source==0x28bc && queue.destination==0x100 &&
           queue.count==32 && !scratch[2] && !scratch[3]);
    assert(!memcmp(scratch,bank_bytes+0xbf7,2));
    assert(!memcmp(scratch+4,bank_bytes+0xbfb,28));
    assert(!memcmp(scratch+32,tail,32));
    assert(theron_v1_scene_irq_palette_flush(&queue,scratch,sizeof scratch,&vce));
    for (unsigned i=0;i<32;++i)
        assert(vce.colors[0x100+i]==((scratch[2*i]|scratch[2*i+1]<<8)&0x1ff));
    assert(!queue.count);
    /* A nonzero pair checks that the live source is used, not a hardcoded zero. */
    const uint8_t pair[2]={0x34,1};
    TheronV1SceneIrqPalette flushed_queue=queue;
    assert(theron_v1_scene_sprite_palette_after_first(&state,NULL,scratch,&queue)
        ==THERON_SPRITE_PALETTE_INVALID);
    assert(state.phase==THERON_SPRITE_PALETTE_WAIT_FIRST &&
           !memcmp(&queue,&flushed_queue,sizeof queue));
    assert(theron_v1_scene_sprite_palette_after_first(&state,pair,scratch,&queue)
        ==THERON_SPRITE_PALETTE_WAIT_SECOND);
    assert(queue.destination==0x120 && queue.count==16);
    for (unsigned i=0;i<32;i+=2) assert(scratch[i]==0x34 && scratch[i+1]==1);
    assert(!memcmp(scratch+32,tail,32));
    assert(theron_v1_scene_irq_palette_flush(&queue,scratch,sizeof scratch,&vce));
    for (unsigned i=0;i<16;++i) assert(vce.colors[0x120+i]==0x134);
    assert(theron_v1_scene_sprite_palette_after_second(&state,&redraw)
        ==THERON_SPRITE_PALETTE_DONE && redraw==0);
    assert(theron_v1_scene_sprite_palette_after_second(&state,&redraw)
        ==THERON_SPRITE_PALETTE_INVALID);
    bank.bank=0x75;
    assert(theron_v1_scene_sprite_palette_begin(&state,&source,0x68,&bank,&mpr3,
        scratch,&queue)==THERON_SPRITE_PALETTE_INVALID);
    return 0;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_US_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *md5[]={"b7afb338ad31be1025b53f9aff12d73a",
        "62a39bbf43415c9739c41c2481080a49","f23601102138f87c33025877767ebf76",
        "ceb02343868f80cec899e9b239aff2da"};
    bool ran=false;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        ran=true;
        if (run(paths[i],md5[i],i<2)) return 1;
    }
    if (!ran) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: authenticated sprite palette queue and IRQ flush");
    return 0;
}
