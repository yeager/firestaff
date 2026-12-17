#include "theron_v1_scene_ground_owner.h"
#include "theron_v1_scene_world_source_internal.h"
#include <string.h>

#define OWNER_TAG UINT32_C(0x474f5732)
enum { SCANNING=1, WAIT_C1DF, FINISHED, DIRECT };

bool theron_v1_scene_ground_owner_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneGroundOwnerSource *out)
{
    TheronV1SceneGroundOwnerSource r={0};
    if (!out || !theron_v1_scene_ground_return_read(track,size,md5,&r.ret) ||
        !theron_v1_scene_ground_scan_read(track,size,md5,&r.scan)) return false;
    r.tag=OWNER_TAG; *out=r; return true;
}

bool theron_v1_scene_ground_owner_begin(const TheronV1SceneGroundOwnerSource *s,
    TheronV1SceneGroundOwner *state,const TheronV1SceneTileSetup *setup,
    const Theron_V1_World *world,const TheronV1SceneGateOwner *gate,
    const uint8_t saved[6],const uint8_t *ram,size_t size,uint8_t mpr3,bool decimal)
{
    if (!s || s->tag!=OWNER_TAG || !state || state->phase || !setup || !world ||
        !gate || !gate->pending || !saved || !ram || size<8192u || decimal ||
        gate->gate.draw_entry!=(s->ret.dispatch.jp?0xb09eu:0xb121u) ||
        setup->gate.draw_entry!=gate->gate.draw_entry ||
        (uint16_t)(ram[1]|(unsigned)ram[2]<<8)!=gate->raw_return) return false;
    TheronV1SceneGroundOwner next={0};
    uint16_t handle=(uint16_t)(ram[0x36]|(unsigned)ram[0x37]<<8);
    if (!theron_v1_scene_ground_scan_begin(&next.scan,&s->scan,setup,world,
        handle,ram[0],mpr3)) return false;
    next.setup=*setup; memcpy(next.saved_b6_bb,saved,6); next.phase=SCANNING;
    *state=next; return true;
}

TheronV1SceneGroundOwnerAction theron_v1_scene_ground_owner_step(
    const TheronV1SceneGroundOwnerSource *s,TheronV1SceneGroundOwner *state,
    const Theron_V1_World *world,const TheronV1SceneGateOwner *gate,
    uint8_t *ram,size_t size,const TheronV1BitmapBlockBus *bus,TheronV1SceneMapMpr map,
    TheronV1SceneGroundBankView view,void *ctx,uint8_t mpr5,uint8_t x,uint8_t y,
    bool decimal,TheronV1SceneGroundOwnerCall *out)
{
    if (!s || s->tag!=OWNER_TAG || !state || state->phase!=SCANNING || !world ||
        !gate || !gate->pending || !ram || size<8192u || !bus || !bus->read || !bus->write ||
        !map || !view || !out || decimal || mpr5!=0x70u ||
        !theron_scene_world_source_matches(world,s->ret.dispatch.track02_md5) ||
        gate->gate.draw_entry!=state->setup.gate.draw_entry ||
        gate->raw_return!=(uint16_t)(ram[1]|(unsigned)ram[2]<<8) ||
        state->scan.base!=ram[0] ||
        state->scan.handle!=(uint16_t)(ram[0x36]|(unsigned)ram[0x37]<<8))
        return THERON_GROUND_OWNER_INVALID;
    TheronV1SceneGroundScan scan=state->scan;
    TheronV1SceneGroundScanStep step;
    TheronV1SceneGroundScanResult result=theron_v1_scene_ground_scan_step(
        &scan,&s->scan,view,ctx,&step);
    if (result==THERON_GROUND_SCAN_INVALID) return THERON_GROUND_OWNER_INVALID;
    TheronV1SceneGroundOwnerCall call={0};
    if (result==THERON_GROUND_SCAN_FOLLOW) {
        /* $5142 maps the table then the record. Type 3 reaches it
         * once via $51A2 and again via $5179. */
        map(bus->context,3,(uint8_t)(scan.base+12u));
        map(bus->context,3,step.bank);
        if (step.type==3u) {
            map(bus->context,3,(uint8_t)(scan.base+12u));
            map(bus->context,3,step.bank);
        }
        ram[0x36]=(uint8_t)step.next_handle; ram[0x37]=(uint8_t)(step.next_handle>>8);
        if (step.write_4d) ram[0x4d]=step.value_4d;
        state->scan=scan; *out=call;
        return THERON_GROUND_OWNER_FOLLOW;
    }
    /* Prepare lookup before committing any return effects. The inline
     * command filter is recomputed after $C1DF using its live outputs. */
    if (ram[0x47] && !theron_v1_scene_ground_dispatch(&s->ret.dispatch,
        &state->setup,world,scan.base,ram[0x29],ram[0x4d],ram[0x47],ram[0x48],
        view,ctx,&call.dispatch)) return THERON_GROUND_OWNER_INVALID;
    TheronV1SceneGroundReturnCall ret;
    if (!theron_v1_scene_ground_return(&s->ret,world,gate,&scan,state->saved_b6_bb,
        ram,size,bus,mpr5,x,y,false,&ret)) return THERON_GROUND_OWNER_INVALID;
    if (ret.next_pc==0xc1dfu) {
        call.pc=ret.next_pc; call.return_pc=ret.return_pc;
        call.inline_address=ret.return_pc; call.a=ret.a; call.x=ret.x; call.y=ret.y;
        state->phase=DIRECT; state->scan=scan; *out=call;
        return THERON_GROUND_OWNER_DIRECT_C1DF;
    }
    if (!ram[0x4d]) {
        call.pc=s->ret.dispatch.jp?0xb02du:0xb0b0u;
        call.inline_address=s->ret.dispatch.jp?0xb0d9u:0xb15cu;
        state->phase=FINISHED; state->scan=scan; *out=call;
        return THERON_GROUND_OWNER_HANDLERS;
    }
    /* $AC24/$AC32 patches the four bytes following JSR $C1DF.
     * $4505/$450B maps $00+1 to MPR4 before that call. */
    map(bus->context,3,(uint8_t)(scan.base+12u));
    map(bus->context,3,(uint8_t)(scan.base+12u));
    uint16_t slot=s->ret.dispatch.jp?0xac78u:0xac86u;
    for (unsigned i=0;i<4u;++i)
        bus->write(bus->context,(uint16_t)(slot+i),call.dispatch.descriptor[i]);
    map(bus->context,4,(uint8_t)(scan.base+1u));
    call.pc=0xc1dfu; call.return_pc=s->ret.dispatch.jp?0xac7cu:0xac8au;
    call.inline_address=slot; call.a=1; call.x=0; call.y=(uint8_t)(ram[0x4d]-1u);
    state->phase=WAIT_C1DF; state->scan=scan; *out=call;
    return THERON_GROUND_OWNER_C1DF;
}

bool theron_v1_scene_ground_owner_resume(const TheronV1SceneGroundOwnerSource *s,
    TheronV1SceneGroundOwner *state,const Theron_V1_World *world,
    const uint8_t *ram,size_t size,TheronV1SceneGroundBankView view,void *ctx,
    TheronV1SceneGroundOwnerCall *out)
{
    if (!s || s->tag!=OWNER_TAG || !state || state->phase!=WAIT_C1DF ||
        !world || !ram || size<8192u || !view || !out) return false;
    TheronV1SceneGroundOwnerCall call={0};
    /* No second descriptor lookup: $C1DF may have changed live tables. */
    if (!theron_v1_scene_ground_dispatch(&s->ret.dispatch,&state->setup,world,
        state->scan.base,0,0,ram[0x47],ram[0x48],view,ctx,&call.dispatch))
        return false;
    call.pc=s->ret.dispatch.jp?0xb02du:0xb0b0u;
    call.inline_address=s->ret.dispatch.jp?0xb0d9u:0xb15cu;
    state->phase=FINISHED; *out=call; return true;
}
