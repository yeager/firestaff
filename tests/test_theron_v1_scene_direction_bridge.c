#include "theron_v1_scene_direction_bridge.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len);
    assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneDirectionBridgeSource src={0};
    assert(theron_v1_scene_direction_bridge_read(raw,(size_t)len,md5,&src));
    raw[0]^=1;
    assert(!theron_v1_scene_direction_bridge_read(raw,(size_t)len,md5,&src));
    free(raw);

    TheronV1SceneJoypadIrq pad={.mode_290d=1,.byte_2920=2,.zp_c7=7,.zp_c9=9,
        .zp_cb=11,.zp_cd=12};
    TheronV1SceneSpriteIrq sprites={0};
    sprites.x_low[0]=0x70; sprites.y_low[0]=0xaa;
    TheronV1SceneLiveIrq irq={.pad=&pad,.sprites=&sprites};
    TheronV1SceneDirectionZeroState zero={.last_dirs_2912=0x20,.last_2911=0x50};
    TheronV1SceneDirectionSub312State sub={.gate={.aux_290e=0x21}};
    TheronV1SceneDirectionBridgeRam ram={&irq,&zero,&sub,8,10,0};
    TheronV1SceneDirectionBridge bridge={0};
    assert(theron_v1_scene_direction_bridge_begin(&src,&ram,&bridge)==THERON_BRIDGE_CALL_D4EC);
    /* The external check changes live canonical RAM. */
    pad.input_28b8=0x40; pad.zp_c7=0x17; ram.ca=3; zero.last_2911=0x55;
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,false)==
        THERON_BRIDGE_CALL_SEARCH);
    assert(pad.mode_290d==3 && zero.last_dirs_2912==0x40 &&
        sub.gate.saved_290f==1 && sub.gate.saved_2910==0x21);
    assert(bridge.live.input.c7==0x17 && bridge.live.input.ca==3 &&
        bridge.live.sprite.last_2911==0x55);
    pad.zp_c9=0x19; ram.c8=0x18; sprites.y_low[0]=0x44;
    TheronV1SceneDirectionBridgeRoute route=theron_v1_scene_direction_bridge_search(
        &src,&ram,&bridge,0x80,true);
    assert(route==THERON_BRIDGE_POST_LOOKUP || route==THERON_BRIDGE_POST_RECHECK);
    assert(bridge.live.input.c9==0x19 && bridge.live.input.c8==0x18 &&
        bridge.live.sprite.sprite_y_2e3a==0x44);
    assert(theron_v1_scene_direction_bridge_search(&src,&ram,&bridge,0,true)==
        THERON_BRIDGE_INVALID);
    assert(theron_v1_scene_direction_bridge_publish(&ram,&bridge));

    /* Low input nibble branches to D3BC. The check's Z selects D41A. */
    bridge=(TheronV1SceneDirectionBridge){0};
    pad=(TheronV1SceneJoypadIrq){.input_28b8=1,.mode_290d=1,.byte_2920=5};
    sprites=(TheronV1SceneSpriteIrq){0}; sprites.y_low[0]=0x80;
    sub=(TheronV1SceneDirectionSub312State){0};
    zero=(TheronV1SceneDirectionZeroState){.last_dirs_2912=0x20};
    ram.db=0;
    assert(theron_v1_scene_direction_bridge_begin(&src,&ram,&bridge)==THERON_BRIDGE_CALL_D4EC);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,true)==
        THERON_BRIDGE_CALL_D4EC);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,true)==
        THERON_BRIDGE_DONE);
    assert(pad.mode_290d==0 && pad.byte_2920==0 && sprites.x_low[0]==0x2e &&
        zero.x_2e7a==0x2e && bridge.return_a==0x80);

    /* D3BC's negative result requests search; Z enters post-search. */
    bridge=(TheronV1SceneDirectionBridge){0};
    pad=(TheronV1SceneJoypadIrq){.input_28b8=1,.mode_290d=1};
    sub=(TheronV1SceneDirectionSub312State){0};
    zero=(TheronV1SceneDirectionZeroState){0};
    assert(theron_v1_scene_direction_bridge_begin(&src,&ram,&bridge)==THERON_BRIDGE_CALL_D4EC);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,false)==
        THERON_BRIDGE_CALL_D4EC);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0x80,true,false)==
        THERON_BRIDGE_CALL_SEARCH);
    route=theron_v1_scene_direction_bridge_search(&src,&ram,&bridge,0,true);
    assert(route==THERON_BRIDGE_POST_LOOKUP || route==THERON_BRIDGE_POST_RECHECK);

    /* Idle's D588 call and tail search return directly, including Z. */
    bridge=(TheronV1SceneDirectionBridge){0};
    pad=(TheronV1SceneJoypadIrq){.input_28b8=1,.mode_290d=1};
    sub=(TheronV1SceneDirectionSub312State){0};
    zero=(TheronV1SceneDirectionZeroState){0};
    sprites.y_low[0]=0xde; ram.db=1;
    assert(theron_v1_scene_direction_bridge_begin(&src,&ram,&bridge)==THERON_BRIDGE_CALL_D4EC);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,true)==
        THERON_BRIDGE_CALL_D4EC);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,true)==
        THERON_BRIDGE_CALL_D588);
    assert(theron_v1_scene_direction_bridge_special(&src,&ram,&bridge,0x0d)==
        THERON_BRIDGE_CALL_TAIL_SEARCH && pad.mode_290d==0x0d);
    assert(theron_v1_scene_direction_bridge_search(&src,&ram,&bridge,0,true)==
        THERON_BRIDGE_DONE);

    /* D394's zero return restores the saved auxiliary byte and
     * selects mode 5, which clears Y before the search. */
    bridge=(TheronV1SceneDirectionBridge){0};
    pad=(TheronV1SceneJoypadIrq){.input_28b8=0x20,.mode_290d=1,.zp_c7=2};
    sprites=(TheronV1SceneSpriteIrq){0}; sprites.y_low[0]=0x70;
    sub=(TheronV1SceneDirectionSub312State){.gate={.aux_290e=0x10}};
    zero=(TheronV1SceneDirectionZeroState){0}; ram.c8=5;
    assert(theron_v1_scene_direction_bridge_begin(&src,&ram,&bridge)==THERON_BRIDGE_CALL_D4EC);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,false)==
        THERON_BRIDGE_CALL_D4EC);
    assert(sub.gate.aux_290e==0x11 && pad.zp_cb==0x11);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,true)==
        THERON_BRIDGE_CALL_SEARCH);
    assert(pad.mode_290d==5 && sub.gate.aux_290e==0x10 &&
        sprites.y_low[0]==0 && zero.y_2e3a==0);

    /* A negative check re-samples the input at D372. Bit 7 takes
     * precedence over bit 5, and a later neutral sample enters D3BC. */
    bridge=(TheronV1SceneDirectionBridge){0};
    pad=(TheronV1SceneJoypadIrq){.input_28b8=0x20,.mode_290d=1};
    sub=(TheronV1SceneDirectionSub312State){.gate={.aux_290e=0x10}};
    zero=(TheronV1SceneDirectionZeroState){0};
    assert(theron_v1_scene_direction_bridge_begin(&src,&ram,&bridge)==THERON_BRIDGE_CALL_D4EC);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,false)==
        THERON_BRIDGE_CALL_D4EC);
    pad.input_28b8=0xa0;
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0x80,true,false)==
        THERON_BRIDGE_CALL_D4EC && sub.gate.aux_290e==0x10 && pad.zp_cb==0x10);
    pad.input_28b8=0;
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0x80,true,false)==
        THERON_BRIDGE_CALL_D4EC);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,1,false,false)==
        THERON_BRIDGE_DONE && bridge.return_a==1);

    /* CB negative selects C7. $FF rechecks and zero enters idle. */
    bridge=(TheronV1SceneDirectionBridge){0};
    pad=(TheronV1SceneJoypadIrq){.input_28b8=0x80,.mode_290d=1,.zp_c7=0xff};
    sub=(TheronV1SceneDirectionSub312State){0}; zero=(TheronV1SceneDirectionZeroState){0};
    assert(theron_v1_scene_direction_bridge_begin(&src,&ram,&bridge)==THERON_BRIDGE_CALL_D4EC);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,false)==
        THERON_BRIDGE_CALL_D4EC && pad.zp_cb==0xff);
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,true)==
        THERON_BRIDGE_CALL_D4EC);
    ram.db=0; sprites.y_low[0]=0x40;
    assert(theron_v1_scene_direction_bridge_check(&src,&ram,&bridge,0,false,true)==
        THERON_BRIDGE_DONE && pad.mode_290d==0);

    /* A pending byte returns without an external call. */
    bridge=(TheronV1SceneDirectionBridge){0}; sub=(TheronV1SceneDirectionSub312State){.count_2925=1};
    assert(theron_v1_scene_direction_bridge_begin(&src,&ram,&bridge)==THERON_BRIDGE_DONE);
}
int main(void)
{
    static const struct { const char *env,*md5; } v[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (size_t i=0;i<sizeof v/sizeof v[0];i++) {
        const char *p=getenv(v[i].env);
        if (p) { check(p,v[i].md5); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authentic regional D312 alias bridge");
    return 0;
}
