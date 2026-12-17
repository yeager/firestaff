#include "theron_v1_scene_gate_owner.h"
#include "theron_v1_scene_media_internal.h"

#define GATE_OWNER_TAG UINT32_C(0x474f5731)

bool theron_v1_scene_gate_owner_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneGateOwnerSource *out)
{
    static const uint8_t enter[]={
        0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,0x84,0x04,0xa6,
        0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,0x5a,0xda,
        0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20
    };
    static const uint8_t leave[]={
        0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,0xa5,0x02,
        0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20
    };
    TheronV1SceneGateOwnerSource s={0};
    uint8_t bytes[sizeof enter];
    if (!out || !theron_v1_scene_draw_gates_read(track,size,md5,&s.gates)) return false;
    s.jp=scene_media_jp(md5);
    size_t base=s.jp ? 0x81800u : 0x82000u;
    if (!scene_media_copy_user(track,size,md5,base+(s.jp ? 0x1981u : 0x1983u),
            bytes,sizeof enter) || memcmp(bytes,enter,sizeof enter) ||
        !scene_media_copy_user(track,size,md5,base+(s.jp ? 0x19a3u : 0x19a5u),
            bytes,sizeof leave) || memcmp(bytes,leave,sizeof leave)) return false;
    s.tag=GATE_OWNER_TAG; *out=s; return true;
}

static void pair(uint8_t *ram,unsigned offset,uint16_t value)
{
    ram[offset]=(uint8_t)value; ram[offset+1]=(uint8_t)(value>>8);
}

TheronV1SceneGateOwnerAction theron_v1_scene_gate_owner_begin(
    const TheronV1SceneGateOwnerSource *s,unsigned cursor,
    const Theron_V1_World *world,uint8_t *ram,size_t size,
    const TheronV1BitmapBlockBus *bus,uint8_t mpr2,uint8_t mpr5,uint8_t mpr6,
    bool decimal,TheronV1SceneGateOwner *out,uint16_t *next)
{
    if (!s || s->tag!=GATE_OWNER_TAG || !ram || size<8192u || !bus ||
        !bus->read || !bus->write || !world || !out || out->pending || !next ||
        decimal || mpr2!=0x68 || mpr5!=0x70 || mpr6!=0x69 ||
        world->party.leader_x!=ram[0x40] || world->party.leader_y!=ram[0x41] ||
        world->party.leader_dir!=ram[0x3f]) return THERON_GATE_OWNER_INVALID;
    TheronV1SceneDrawGate gate={0};
    TheronV1SceneDrawGateResult result=theron_v1_scene_draw_gate_next(&s->gates,
        cursor,ram+0x702,0x19,world,&gate);
    if (result==THERON_SCENE_DRAW_GATE_INVALID) return THERON_GATE_OWNER_INVALID;
    unsigned stop=result==THERON_SCENE_DRAW_GATE_READY ? gate.index :
                                                       THERON_SCENE_DRAW_GATE_COUNT-1u;
    if (cursor==THERON_SCENE_DRAW_GATE_COUNT) {
        *next=(uint16_t)((s->jp ? 0xa1dfu : 0xa1edu)+9u*cursor);
        return THERON_GATE_OWNER_END;
    }
    uint16_t first=s->jp ? 0xa1dfu : 0xa1edu;
    uint16_t dispatch=s->jp ? 0xafe8u : 0xb06bu;
    uint16_t patch=s->jp ? 0xaff2u : 0xb075u;
    /* Check every live inline command before modifying the source code. */
    for (unsigned i=cursor;i<=stop;++i) {
        uint16_t pc=(uint16_t)(first+9u*i);
        const uint8_t *cmd=s->gates.commands[i];
        if (bus->read(bus->context,pc)!=0x20 ||
            bus->read(bus->context,(uint16_t)(pc+1u))!=(uint8_t)dispatch ||
            bus->read(bus->context,(uint16_t)(pc+2u))!=(uint8_t)(dispatch>>8))
            return THERON_GATE_OWNER_INVALID;
        for (unsigned j=0;j<6u;++j)
            if (bus->read(bus->context,(uint16_t)(pc+3u+j))!=cmd[j])
                return THERON_GATE_OWNER_INVALID;
    }
    uint16_t saved=(uint16_t)(ram[1]|(unsigned)ram[2]<<8);
    for (unsigned i=cursor;i<=stop;++i) {
        uint16_t pc=(uint16_t)(first+9u*i), raw=(uint16_t)(pc+2u);
        const uint8_t *cmd=s->gates.commands[i];
        pair(ram,3,(uint16_t)(dispatch+3u)); pair(ram,1,raw);
        bus->write(bus->context,patch,cmd[0]);
        bus->write(bus->context,(uint16_t)(patch+1u),cmd[1]);
        if (result==THERON_SCENE_DRAW_GATE_READY && i==stop) {
            uint16_t entry=(uint16_t)(cmd[4]|(unsigned)cmd[5]<<8);
            bus->write(bus->context,(uint16_t)(patch+0x34u),cmd[4]);
            bus->write(bus->context,(uint16_t)(patch+0x35u),cmd[5]);
            ram[0x71d]=0; ram[0x71e]=0xdf;
            ram[0x2f]=cmd[2]; ram[0x30]=cmd[3];
            ram[0x31]=gate.target.final_direction;
            ram[0x32]=ram[0x42]=gate.target.x;
            ram[0x33]=ram[0x43]=gate.target.y;
            (void)entry;
            TheronV1SceneGateOwner owner={saved,raw,i,true,gate};
            *out=owner; *next=s->jp ? 0xb022u : 0xb0a5u;
            return THERON_GATE_OWNER_SETUP;
        }
        pair(ram,3,(uint16_t)(raw+7u)); pair(ram,1,saved);
    }
    *next=(uint16_t)(first+9u*(stop+1u));
    return THERON_GATE_OWNER_END;
}

bool theron_v1_scene_gate_owner_after_draw(TheronV1SceneGateOwner *s,
    uint8_t *ram,size_t size,unsigned *cursor,uint16_t *next)
{
    if (!s || !s->pending || !ram || size<8192u || !cursor || !next ||
        (uint16_t)(ram[1]|(unsigned)ram[2]<<8)!=s->raw_return) return false;
    uint16_t pc=(uint16_t)(s->raw_return+7u);
    pair(ram,3,pc); pair(ram,1,s->saved_pointer);
    *cursor=s->index+1u; *next=pc; s->pending=false;
    return true;
}
