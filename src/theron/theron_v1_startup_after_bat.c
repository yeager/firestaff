#include "theron_v1_startup_after_bat.h"
#include "theron_v1_syscard_vblank_wait.h"
#include "theron_v1_scene_media_internal.h"

#define AFTER_TAG UINT32_C(0x41424154)
#define START 0x41acu
static uint32_t fingerprint(const uint8_t *p,size_t n)
{
    uint32_t h=UINT32_C(2166136261);
    while(n--) h=(h^*p++)*UINT32_C(16777619);
    return h;
}

bool theron_v1_startup_after_bat_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1StartupAfterBatSource *out)
{
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    TheronV1StartupAfterBatSource s={.tag=AFTER_TAG,.jp=jp};
    size_t n=jp?0x37u:0x3au;
    if (!scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+
            (START&8191u),s.code,n) ||
        fingerprint(s.code,n)!=(jp?UINT32_C(0x8b462d8b):UINT32_C(0x9fc120ac)))
        return false;
    if (!scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+0x18fu,
            &s.scene_return,1) || s.scene_return!=0x60u ||
        !scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+
            ((jp?0x41e9u:0x41ecu)&8191u),s.scene_next_call,3) ||
        memcmp(s.scene_next_call,(const uint8_t[]){0x20,jp?0x79:0x7f,0x46},3))
        return false;
    if (!scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+
            ((jp?0x4205u:0x4208u)&8191u),s.scene_refresh_call,5) ||
        memcmp(s.scene_refresh_call,(const uint8_t[]){0x9c,jp?0xfbu:0xfcu,0x2e,0x44,0x06},5))
        return false;
    static const uint8_t clear[]={0xa0,0x03,0xa9,0x00,0x99,0x04,0x29,0x88,
        0x10,0xfa,0x9c,0x08,0x29,0xa9,0x01,0x8d,0x09,0x29,0x60};
    if (!scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+
            5u*8192u+(0xcc3au&8191u),s.finish_clear,sizeof s.finish_clear) ||
        memcmp(s.finish_clear,clear,sizeof clear)) return false;
    const uint8_t entry[]={0xad,0x7c,0x26,0x10,0x05,0x20,jp?0xddu:0xe3u,0x45,
        jp?0x60u:0x12u,jp?0xbcu:0xbeu,0xad,jp?0xb4u:0xb7u,0x42,
        0x8d,jp?0xfcu:0xfdu,0x2f};
    if (!scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+0x40u,
            s.game_entry,sizeof s.game_entry) || memcmp(s.game_entry,entry,sizeof entry))
        return false;
    const uint8_t target[]={0x20,jp?0x7b:0x81,0x44,0x78,0x64,0xf5,
        0x20,0x8d,0xe0,0x20,0x93,0xe0,0x20,0x7b,0xe0,0xad};
    const uint8_t tile[]={0xe6,0x08,0xad,jp?0xd6:0xd9,0x43,0xf0,0x16,
        0xc9,0x01,0xf0,0x12,0xc9,0x03,0xf0,0x0e,0xc9,0x05,0xf0,0x0a,
        0xa9,0x96,0x8d,jp?0xbb:0xbe,0x42,0xa9,0x0c,0x20,0x2d,0xe0,
        0xa9,0x06,0x8d,jp?0xd6:0xd9,0x43,0xc6,0x08,0xad,jp?0xbb:0xbe,0x42,
        0xd0,0xfb,0xe6,0x08,0x20,0x18,0xe0,0x62,0x20,0x2d,0xe0,0xc6,0x08,0x60};
    if (!scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+
            5u*8192u+((jp?0xdc60u:0xde12u)&8191u),s.game_target,sizeof s.game_target) ||
        memcmp(s.game_target,target,sizeof target) ||
        !scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+
            ((jp?0x447bu:0x4481u)&8191u),s.game_tile,sizeof s.game_tile) ||
        memcmp(s.game_tile,tile,sizeof tile)) return false;
    memcpy(s.track02_md5,md5,33u);
    *out=s;
    return true;
}

TheronV1StartupAfterBatResult theron_v1_startup_after_bat_step(
    const TheronV1StartupAfterBatSource *s,const Theron_V1_StartupDisplay *display,
    TheronV1SystemIrq1Cpu *cpu,const uint8_t mpr[8],
    const TheronV1HostCpuIrqBus *bus,TheronV1StartupAfterBatCall *call)
{
    if (!s || s->tag!=AFTER_TAG || !display || !cpu || !mpr || !bus ||
        !bus->peek || !bus->write || !call || mpr[2]!=0x68u ||
        display->phase!=THERON_STARTUP_DISPLAY_READY ||
        !memchr(s->track02_md5,0,sizeof s->track02_md5) ||
        !memchr(display->track02_md5,0,sizeof display->track02_md5) ||
        strcmp(s->track02_md5,display->track02_md5)) return THERON_AFTER_BAT_INVALID;
    uint16_t pc=cpu->core.pc;
    uint16_t end=s->jp?0x41deu:0x41e1u;
    if (pc<START || pc>end) return THERON_AFTER_BAT_INVALID;
    /* Admit only source instruction boundaries. */
    switch(pc) {
    case 0x41ac: case 0x41ae: case 0x41b0: case 0x41b3: case 0x41b5:
    case 0x41b7: case 0x41ba: case 0x41bd: case 0x41c0: case 0x41c2:
    case 0x41c5: case 0x41c7: case 0x41c9: case 0x41cc: case 0x41cf:
    case 0x41d2: case 0x41d5: case 0x41d8: case 0x41db: break;
    case 0x41de: break;
    case 0x41e1: if (s->jp) return THERON_AFTER_BAT_INVALID; break;
    default: return THERON_AFTER_BAT_INVALID;
    }
    unsigned offset=pc-START;
    uint8_t op=s->code[offset];
    unsigned len=(op==0x9cu || op==0x8du || op==0x20u)?3u:2u;
    if (pc==end) len=5u; /* JSR and inline descriptor */
    for(unsigned i=0;i<len;++i)
        if (bus->peek(bus->context,(uint16_t)(pc+i))!=s->code[offset+i])
            return THERON_AFTER_BAT_INVALID;
    if (pc==end) {
        if (op!=0x20u || bus->peek(bus->context,0x2000u)!=0x68u)
            return THERON_AFTER_BAT_INVALID;
        *call=(TheronV1StartupAfterBatCall){0xd5fau,0x6du,mpr[6]};
        return THERON_AFTER_BAT_FAR_CALL;
    }
    uint8_t v=s->code[offset+1u];
    switch(op) {
    case 0x64: bus->write(bus->context,(uint16_t)(0x2000u|v),0); break;
    case 0x9c: bus->write(bus->context,(uint16_t)(v|((uint16_t)s->code[offset+2u]<<8)),0); break;
    case 0x85: bus->write(bus->context,(uint16_t)(0x2000u|v),cpu->a); break;
    case 0x8d: bus->write(bus->context,(uint16_t)(v|((uint16_t)s->code[offset+2u]<<8)),cpu->a); break;
    case 0xa9:
        cpu->a=v;
        cpu->core.p=(uint8_t)((cpu->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
        break;
    default: return THERON_AFTER_BAT_INVALID;
    }
    cpu->core.pc=(uint16_t)(pc+len);
    return THERON_AFTER_BAT_STEP;
}

/* Only the authenticated straight-line RAM initialization is owned here.
 * The far JSR and its inline descriptor belong to startup_far_entry.
 * The caller owns clock debt and IRQ arbitration between instructions. */
TheronV1StartupAfterBatResult theron_v1_startup_after_bat_timed_step(
    const TheronV1StartupAfterBatSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=AFTER_TAG || !b || !b->bound || !cpu || !cycles ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        b->mpr[7]!=0 || (cpu->p&0x28u)) return THERON_AFTER_BAT_INVALID;
    *cycles=0;
    uint16_t end=s->jp?0x41deu:0x41e1u;
    if (cpu->pc<START || cpu->pc>end) return THERON_AFTER_BAT_INVALID;
    uint8_t v,lo,hi;
    /* The JSR $4190 caller's return survives the BAT far call. */
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
        !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
        lo!=0x3f || hi!=0x40) return THERON_AFTER_BAT_INVALID;
    size_t size=s->jp?0x37u:0x3au;
    for (size_t i=0;i<size;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(START+i),&v) || v!=s->code[i])
            return THERON_AFTER_BAT_INVALID;
    uint16_t pc=cpu->pc;
    switch(pc) {
    case 0x41ac: case 0x41ae: case 0x41b0: case 0x41b3: case 0x41b5:
    case 0x41b7: case 0x41ba: case 0x41bd: case 0x41c0: case 0x41c2:
    case 0x41c5: case 0x41c7: case 0x41c9: case 0x41cc: case 0x41cf:
    case 0x41d2: case 0x41d5: case 0x41d8: case 0x41db: break;
    case 0x41de: if (!s->jp) break; /* US has one more STZ. */
        /* fall through */
    case 0x41e1:
        if (pc!=end) return THERON_AFTER_BAT_INVALID;
        return THERON_AFTER_BAT_FAR_CALL;
    default: return THERON_AFTER_BAT_INVALID;
    }
    unsigned offset=pc-START;
    uint8_t op=s->code[offset],operand=s->code[offset+1u];
    unsigned len=(op==0x9c || op==0x8d)?3u:2u;
    uint16_t address=(uint16_t)(0x2000u|operand);
    TheronV1ColdCpu c=*cpu;
    switch(op) {
    case 0x64: case 0x85:
        if (!theron_v1_scene_cold_bus_write(b,address,op==0x64?0:c.a))
            return THERON_AFTER_BAT_INVALID;
        *cycles=4; break;
    case 0x9c: case 0x8d:
        address=(uint16_t)(operand|((uint16_t)s->code[offset+2u]<<8u));
        if (!theron_v1_scene_cold_bus_write(b,address,op==0x9c?0:c.a))
            return THERON_AFTER_BAT_INVALID;
        *cycles=5; break;
    case 0xa9:
        c.a=operand;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
        *cycles=2; break;
    default: return THERON_AFTER_BAT_INVALID;
    }
    c.pc=(uint16_t)(pc+len);
    *cpu=c;
    return THERON_AFTER_BAT_STEP;
}

bool theron_v1_startup_scene_return_step(const TheronV1StartupAfterBatSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=AFTER_TAG || !b || !b->bound || !cpu || !cycles ||
        cpu->pc!=0x418fu || (cpu->p&0x28u) || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x69u ||
        b->mpr[7]!=0) return false;
    const uint8_t frame[]={s->jp?0xe8u:0xebu,0x41,0x3f,0x40};
    uint16_t next=s->jp?0x41e9u:0x41ecu;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,0x418f,&v) || v!=s->scene_return)
        return false;
    for (unsigned i=0;i<sizeof s->scene_next_call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(next+i),&v) ||
            v!=s->scene_next_call[i]) return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u+i)),&v) || v!=frame[i])
            return false;
    cpu->sp=(uint8_t)(cpu->sp+2u);
    cpu->pc=next;
    *cycles=7;
    return true;
}

bool theron_v1_startup_scene_refresh_step(const TheronV1StartupAfterBatSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=AFTER_TAG || !b || !b->bound || !cpu || !cycles ||
        b->mpr[0]!=0xffu || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[6]!=0x69u || b->mpr[7]!=0 || (cpu->p&0x28u)) return false;
    uint16_t start=s->jp?0x4205u:0x4208u;
    if (cpu->pc!=start && cpu->pc!=start+3u) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof s->scene_refresh_call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(start+i),&v) ||
            v!=s->scene_refresh_call[i]) return false;
    const uint8_t frame[]={0x3f,0x40};
    for (unsigned i=0;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u+i)),&v) || v!=frame[i])
            return false;
    if (cpu->pc==start) {
        if (!theron_v1_scene_cold_bus_write(b,s->jp?0x2efbu:0x2efcu,0)) return false;
        cpu->pc+=3; *cycles=5;
    } else {
        /* BSR pushes the address of its final operand, high byte first. */
        uint16_t raw=(uint16_t)(start+4u);
        if (!theron_v1_scene_cold_bus_write(b,
            (uint16_t)(0x2100u|cpu->sp),(uint8_t)(raw>>8)) ||
            !theron_v1_scene_cold_bus_write(b,
            (uint16_t)(0x2100u|(uint8_t)(cpu->sp-1u)),(uint8_t)raw)) return false;
        cpu->sp-=2; cpu->pc=(uint16_t)(start+11u); *cycles=8;
    }
    return true;
}

bool theron_v1_startup_finish_clear_step(const TheronV1StartupAfterBatSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=AFTER_TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[6]!=0x6d || b->mpr[7]!=0 || cpu->sp!=0xf8)
        return false;
    const uint8_t frame[]={s->jp?0x21u:0x27u,0x46,0x69,
        s->jp?0x0eu:0x11u,0x42,0x3f,0x40};
    uint8_t v;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f9u+i),&v) ||
            v!=frame[i]) return false;
    for (unsigned i=0;i<sizeof s->finish_clear;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xcc3au+i),&v) ||
            v!=s->finish_clear[i]) return false;
    TheronV1ColdCpu c=*cpu;
    switch (c.pc) {
    case 0xcc3a: c.y=3; c.p=(uint8_t)((c.p&~0x82u)); c.pc+=2; *cycles=2; break;
    case 0xcc3c: c.a=0; c.p=(uint8_t)((c.p&~0x82u)|2u); c.pc+=2; *cycles=2; break;
    case 0xcc3e:
        if (c.y>3 || !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2904u+c.y),c.a))
            return false;
        c.pc+=3; *cycles=5; break;
    case 0xcc41:
        --c.y; c.p=(uint8_t)((c.p&~0x82u)|(c.y&0x80u)|(c.y?0u:2u));
        ++c.pc; *cycles=2; break;
    case 0xcc42:
        c.pc=(c.p&0x80u)?0xcc44u:0xcc3eu; *cycles=(c.p&0x80u)?2u:4u; break;
    case 0xcc44:
        if (!theron_v1_scene_cold_bus_write(b,0x2908u,0)) return false;
        c.pc+=3; *cycles=5; break;
    case 0xcc47: c.a=1; c.p=(uint8_t)(c.p&~0x82u); c.pc+=2; *cycles=2; break;
    case 0xcc49:
        if (!theron_v1_scene_cold_bus_write(b,0x2909u,c.a)) return false;
        c.pc+=3; *cycles=5; break;
    case 0xcc4c:
        c.sp+=2; c.pc=s->jp?0x4622u:0x4628u; *cycles=7; break;
    default: return false;
    }
    *cpu=c; return true;
}

bool theron_v1_startup_finish_return_step(const TheronV1StartupAfterBatSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=AFTER_TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || cpu->pc!=(s->jp?0x420fu:0x4212u) ||
        cpu->sp!=0xfdu || b->mpr[2]!=0x68 || b->mpr[6]!=0x69) return false;
    uint8_t v;
    if (!theron_v1_scene_cold_bus_read(b,cpu->pc,&v) || v!=0x60 ||
        !theron_v1_scene_cold_bus_read(b,0x21feu,&v) || v!=0x3f ||
        !theron_v1_scene_cold_bus_read(b,0x21ffu,&v) || v!=0x40) return false;
    cpu->sp=0xff; cpu->pc=0x4040; *cycles=7; return true;
}

/* The negative branch calls another far routine. Leave it unexecuted for
 * the caller rather than interpreting its inline descriptor as code. */
bool theron_v1_startup_game_entry_step(const TheronV1StartupAfterBatSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=AFTER_TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || cpu->sp!=0xffu || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[6]!=0x69 || b->mpr[7]!=0) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof s->game_entry;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4040u+i),&v) ||
            v!=s->game_entry[i]) return false;
    TheronV1ColdCpu c=*cpu;
    switch(c.pc) {
    case 0x4040:
        if (!theron_v1_scene_cold_bus_read(b,0x267c,&c.a)) return false;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
        c.pc+=3; *cycles=5; break;
    case 0x4043:
        c.pc=(c.p&0x80u)?0x4045u:0x404au; *cycles=(c.p&0x80u)?2u:4u; break;
    case 0x404a:
        if (!theron_v1_scene_cold_bus_read(b,s->jp?0x42b4u:0x42b7u,&c.a)) return false;
        c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
        c.pc+=3; *cycles=5; break;
    case 0x404d:
        if (!theron_v1_scene_cold_bus_write(b,s->jp?0x2ffcu:0x2ffdu,c.a)) return false;
        c.pc+=3; *cycles=5; break;
    default: return false;
    }
    *cpu=c; return true;
}

/* Bounded startup display helper. External hardware calls remain unexecuted.
 * The first child tests $43D6/$43D9 and may wait on $42BB/$42BE. */
bool theron_v1_startup_game_target_step(const TheronV1StartupAfterBatSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=AFTER_TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[6]!=0x6d || b->mpr[7]!=0) return false;
    uint16_t target=s->jp?0xdc60u:0xde12u, tile=s->jp?0x447bu:0x4481u;
    uint16_t wrapper=s->jp?0x4622u:0x4628u;
    uint8_t v;
    for (unsigned i=0;i<sizeof s->game_target;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(target+i),&v) ||
            v!=s->game_target[i]) return false;
    for (unsigned i=0;i<sizeof s->game_tile;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(tile+i),&v) ||
            v!=s->game_tile[i]) return false;
    /* The main loop also invokes this resident program at $4084.
     * Its inline descriptor is the same as the cold-entry call at $4045,
     * but the far wrapper leaves a different adjusted return word. */
    uint8_t caller_lo;
    if (!theron_v1_scene_cold_bus_read(b,0x21fe,&caller_lo)) return false;
    bool main_call=caller_lo==0x88u;
    if (main_call) {
        const uint8_t call[]={0x20,s->jp?0xddu:0xe3u,0x45,
            s->jp?0x60u:0x12u,s->jp?0xbcu:0xbeu};
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4084u+i),&v) ||
                v!=call[i]) return false;
    }
    const uint8_t frame[]={s->jp?0x62u:0x14u,s->jp?0xdcu:0xdeu,
        (uint8_t)(wrapper-1u),(uint8_t)((wrapper-1u)>>8),0x69,
        main_call?0x88u:0x49u,0x40};
    /* The game-entry prologue calls three System Card services before
     * falling through to the resident serializer. Keep their real JSR
     * frames and let the VBlank service execute its nested wait. */
    unsigned off=(uint16_t)(cpu->pc-target);
    bool hw=cpu->pc==0xe08d || cpu->pc==0xe093 || cpu->pc==0xe3e5 ||
        cpu->pc==0xe3e7 || cpu->pc==0xe3eb || cpu->pc==0xe3ed ||
        cpu->pc==0xe07b || (cpu->pc>=0xe3b5 && cpu->pc<=0xe3e1);
    if (hw || off==6u || off==9u || off==12u) {
        TheronV1ColdCpu c=*cpu;
        unsigned n=0, depth=(c.pc>=0xe3cf && c.pc<=0xe3e1) ? 2u : 0u;
        uint8_t lo,hi;
        if (hw) {
            if (b->storage.system_rom) {
                const uint8_t *rom=b->storage.system_rom;
                static const uint8_t v8[]={0x4c,0xe5,0xe3}, b8[]={0x77,0xf3,0x60};
                static const uint8_t v9[]={0x4c,0xeb,0xe3}, b9[]={0x67,0xf3,0x60};
                static const uint8_t vw[]={0x4c,0xb5,0xe3};
                if (memcmp(rom+0x8d,v8,3) || memcmp(rom+0x3e5,b8,3) ||
                    memcmp(rom+0x93,v9,3) || memcmp(rom+0x3eb,b9,3) ||
                    memcmp(rom+0x7b,vw,3)) return false;
            }
            uint16_t ret;
            if (c.sp!=(uint8_t)(0xf8u-depth) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+2u)),&hi))
                return false;
            ret=(uint16_t)(lo|((uint16_t)hi<<8));
            if (ret!=target+8u && ret!=target+11u && ret!=target+14u) return false;
            for (unsigned i=2;i<sizeof frame;i++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f9u+i),&v) ||
                    v!=frame[i]) return false;
            if (depth && (!theron_v1_scene_cold_bus_read(b,0x21f7,&lo) ||
                !theron_v1_scene_cold_bus_read(b,0x21f8,&hi) || lo!=0xbd || hi!=0xe3))
                return false;
            if (ret==target+14u) {
                if (!theron_v1_syscard_vblank_wait_step(b,&c,&n)) return false;
            } else {
                bool second=ret==target+11u;
                uint16_t expected=second ? 0xe093u : 0xe08du;
                uint16_t body=second ? 0xe3ebu : 0xe3e5u;
                if (c.pc==expected) { c.pc=body; n=4; }
                else if (c.pc==body) {
                    if (!theron_v1_scene_cold_bus_read(b,0x20f3,&v) ||
                        !theron_v1_scene_cold_bus_write(b,0x20f3,(uint8_t)(v&(second?0xbfu:0x7fu))))
                        return false;
                    c.pc+=2; n=7;
                } else if (c.pc==body+2u) { c.sp+=2; c.pc=ret+1u; n=7; }
                else return false;
            }
        } else {
            if (c.sp!=0xfa) return false;
            for (unsigned i=2;i<sizeof frame;i++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f9u+i),&v) ||
                    v!=frame[i]) return false;
            uint16_t ret=c.pc+2u;
            if (!theron_v1_scene_cold_bus_write(b,0x21fa,(uint8_t)(ret>>8)) ||
                !theron_v1_scene_cold_bus_write(b,0x21f9,(uint8_t)ret)) return false;
            c.sp-=2; c.pc=off==6u ? 0xe08d : off==9u ? 0xe093 : 0xe07b; n=7;
        }
        *cpu=c; *cycles=n; return true;
    }
    bool child=cpu->pc>=tile && cpu->pc<tile+sizeof s->game_tile;
    if (cpu->sp!=(child?0xf8u:0xfau)) return false;
    for (unsigned i=child?0u:2u;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f9u+i),&v) ||
            v!=frame[i]) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint16_t flag=s->jp?0x43d6u:0x43d9u, status=s->jp?0x42bbu:0x42beu;
    if (!child) {
        switch ((uint16_t)(c.pc-target)) {
        case 0:
            if (!theron_v1_scene_cold_bus_write(b,0x21fau,(uint8_t)((target+2u)>>8)) ||
                !theron_v1_scene_cold_bus_write(b,0x21f9u,(uint8_t)(target+2u))) return false;
            c.sp-=2; c.pc=tile; n=7; break;
        case 3: c.p|=4u; ++c.pc; n=2; break;
        case 4:
            if (!theron_v1_scene_cold_bus_write(b,0x20f5u,0)) return false;
            c.pc+=2; n=4; break;
        default: return false; /* JSR $E08D and subsequent hardware */
        }
    } else {
        unsigned off=(uint16_t)(c.pc-tile);
        switch (off) {
        case 0: case 34: case 41: case 50:
            if (!theron_v1_scene_cold_bus_read(b,0x2008,&v)) return false;
            v=(uint8_t)(v+((off==0||off==41)?1u:255u));
            if (!theron_v1_scene_cold_bus_write(b,0x2008,v)) return false;
            c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v?0u:2u));
            c.pc+=2; n=6; break;
        case 2: case 36:
            if (!theron_v1_scene_cold_bus_read(b,off==2?flag:status,&c.a)) return false;
            c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
            c.pc+=3; n=5; break;
        case 5: case 9: case 13: case 17: case 39: {
            bool take=off==39?!(c.p&2u):(c.p&2u)!=0;
            int8_t delta=(int8_t)s->game_tile[off+1u];
            c.pc=(uint16_t)(c.pc+2u+(take?delta:0)); n=take?4:2; break;
        }
        case 7: case 11: case 15: {
            uint8_t rhs=s->game_tile[off+1u], d=(uint8_t)(c.a-rhs);
            c.p=(uint8_t)((c.p&~0x83u)|(c.a>=rhs?1u:0u)|(d&0x80u)|(d?0u:2u));
            c.pc+=2; n=2; break;
        }
        case 19: case 24: case 29:
            c.a=s->game_tile[off+1u]; c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a?0u:2u));
            c.pc+=2; n=2; break;
        case 21: case 31:
            if (!theron_v1_scene_cold_bus_write(b,off==21?status:flag,c.a)) return false;
            c.pc+=3; n=5; break;
        case 26: case 43: case 47: {
            /* The hardware owner executes the callee and returns to the
             * next source instruction. Preserve the actual JSR frame. */
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(ret>>8)) ||
                !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)ret))
                return false;
            c.sp-=2; c.pc=off==43?0xe018u:0xe02du; n=7; break;
        }
        case 46: c.a=0; ++c.pc; n=2; break; /* CLA preserves P */
        case 52:
            c.sp+=2; c.pc=(uint16_t)(target+3u); n=7; break;
        default: return false; /* Unsupported source instruction. */
        }
    }
    *cpu=c; *cycles=n; return true;
}
