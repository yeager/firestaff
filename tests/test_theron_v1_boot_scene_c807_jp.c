#include "theron_v1_boot_scene_c807_jp.h"
#include "theron_v1_scene_initial_draw.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned calls;
static bool accept;
bool theron_v1_scene_initial_draw_with_ram_jp(Theron_V1_VdcDevice *vdc,
    const TheronV1SceneAssets *assets,const TheronV1CompactFont *font,
    const TheronV1SceneStageTextSource *source,const TheronV1SceneStageTextRamJP *ram,
    const TheronV1SceneStageSlot slots[4],uint8_t count,uint8_t *previous,
    uint8_t stage,uint8_t flags[6],uint8_t direction,const uint8_t rows[16])
{
    assert(vdc && assets && font && source && ram && slots && count==1);
    assert(*previous==0xff && stage==0 && direction==2 && !rows[0]);
    ++calls;
    if (!accept) return false;
    *previous=stage; flags[0]&=0x7f;
    return true;
}
int main(void)
{
    Theron_V1_BootProfile *p=calloc(1,sizeof *p);
    Theron_V1_World *world=calloc(1,sizeof *world);
    TheronV1BootSceneRuntime *r=calloc(1,sizeof *r);
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(p && world && r && vdc);
    p->assets_verified=p->scene_assets.ready=p->compact_font.ready=
        p->scene_stage_text_source.ready=true;
    strcpy(p->graphics_md5,THERON_TRACK02_MD5_JP_BIN);
    strcpy(p->scene_assets.track02_md5,p->graphics_md5);
    strcpy(r->track02_md5,p->graphics_md5);
    r->region=1; r->owner.jp.enabled=1; r->owner.jp.active_count=1;
    r->owner.jp.slots[0].flags=4; r->owner.jp.slots[0].bound_297b=0xaf;
    uint8_t prev=0xff,flags[6]={0xff},rows[16]={0};
    assert(!theron_v1_boot_scene_draw_c807_jp(p,world,r,vdc,0,0,&prev,flags,2,rows));
    assert(!theron_v1_boot_scene_draw_c807_jp(p,world,r,vdc,1,1,&prev,flags,2,rows));
    rows[0]=1;
    assert(!theron_v1_boot_scene_draw_c807_jp(p,world,r,vdc,1,0,&prev,flags,2,rows));
    rows[0]=0;
    r->owner.jp.busy=1;
    assert(!theron_v1_boot_scene_draw_c807_jp(p,world,r,vdc,1,0,&prev,flags,2,rows));
    r->owner.jp.busy=0;
    world->party.leader_x=1;
    assert(!theron_v1_boot_scene_draw_c807_jp(p,world,r,vdc,1,0,&prev,flags,2,rows));
    world->party.leader_x=0;
    assert(!calls);
    accept=false;
    assert(!theron_v1_boot_scene_draw_c807_jp(p,world,r,vdc,1,0,&prev,flags,2,rows));
    assert(prev==0xff && flags[0]==0xff);
    accept=true;
    assert(theron_v1_boot_scene_draw_c807_jp(p,world,r,vdc,1,0,&prev,flags,2,rows));
    assert(prev==0 && flags[0]==0x7f && calls==2);
    assert(!theron_v1_boot_scene_draw_c807_jp(p,world,r,vdc,1,0,&prev,flags,2,rows));
    free(vdc);free(r);free(world);free(p);
    puts("PASS: cold C807 draw ownership");
    return 0;
}
