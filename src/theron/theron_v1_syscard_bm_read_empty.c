#include "theron_v1_syscard_bm_read_empty.h"
#include <string.h>

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,
    uint8_t lo,uint8_t hi)
{
    uint8_t x,y;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&x) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&y) && x==lo && y==hi;
}
static bool subcall(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t ret)
{ return push(b,c,(uint8_t)(ret>>8)) && push(b,c,(uint8_t)ret); }
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t ret)
{
    uint8_t lo,hi;
    return pop(b,c,&lo) && pop(b,c,&hi) && lo==(uint8_t)ret && hi==(uint8_t)(ret>>8);
}
static TheronV1BmReadResult begin(
    TheronV1BmReadEmpty *s,TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    TheronColdServiceSpeed speed,void *context,bool deleting)
{
    uint8_t lo,hi,cr,sel;
    if (!s || s->bus || !b || !b->bound || !cpu || !speed ||
        !b->storage.read_other || !b->storage.write_other || b->backup_enabled ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        cpu->pc!=(deleting ? 0xe054u : 0xe04eu) || (cpu->p&0x28u) ||
        !frame(b,cpu->sp,0,deleting ? 0x74 : 0x65,0x41) || !frame(b,cpu->sp,2,0xe5,0x40) ||
        !frame(b,cpu->sp,4,0x4f,0x40) ||
        !rd(b,0x20f8,&lo) || !rd(b,0x20f9,&hi) || lo!=0xac || hi!=0x41 ||
        !rd(b,0x20f3,&cr) || !rd(b,0x20f7,&sel))
        return THERON_BM_READ_UNSUPPORTED;
    (void)sel;
    /* Admit the actual stage-two length $0199 and zero offset only. */
    static const uint8_t request_tail[]={0x99,0x01,0x00,0x00};
    for (unsigned i=0;i<sizeof request_tail;i++) {
        uint8_t v;
        if (!rd(b,(uint16_t)(0x20fcu+i),&v) || v!=request_tail[i])
            return THERON_BM_READ_UNSUPPORTED;
    }
    const uint8_t *ram=b->storage.backup_ram;
    if (!ram || b->storage.backup_size<2048 || memcmp(ram,"HUBM",4)) return THERON_BM_READ_UNSUPPORTED;
    unsigned limit=ram[4]|((unsigned)ram[5]<<8);
    if (limit<0x8012u || limit>0x8800u || ram[6]!=0x10 || ram[7]!=0x80 ||
        ram[16] || ram[17]) return THERON_BM_READ_UNSUPPORTED;

    s->bus=b; s->sp=cpu->sp; s->phase=0xff;
    s->return_address=deleting ? 0x4174 : 0x4165;
    TheronV1ColdCpu c=*cpu;
    uint8_t saved[8],v;
    memcpy(saved,b->mpr,8);
    /* $F8E3/$FA1A JSR $FC32, $FC32 BSR $FC49, $FC49 PHA. */
    if (!subcall(b,&c,deleting ? 0xfa1c : 0xf8e5) || !subcall(b,&c,0xfc33) || !push(b,&c,c.a))
        return THERON_BM_READ_ERROR;
    for (unsigned i=0;i<8;i++)
        if (!wr(b,(uint16_t)(0x22b5u+i),saved[i])) return THERON_BM_READ_ERROR;
    if (!theron_v1_scene_cold_bus_set_mpr(b,4,0xf7) || !speed(context,false) ||
        !wr(b,0x1807,0x80) || !theron_v1_scene_cold_bus_set_backup(b,true) ||
        !pop(b,&c,&v) || v!=c.a || !rts(b,&c,0xfc33))
        return THERON_BM_READ_ERROR;
    for (int i=3;i>=0;i--)
        if (!rd(b,(uint16_t)(0x8000+i),&v) || v!=(uint8_t)"HUBM"[i])
            return THERON_BM_READ_ERROR;
    if (!rts(b,&c,deleting ? 0xfa1c : 0xf8e5) || !subcall(b,&c,deleting ? 0xfa1f : 0xf8e8) ||
        !wr(b,0x20ee,lo) || !wr(b,0x20ef,hi) ||
        !subcall(b,&c,0xfba0)) return THERON_BM_READ_ERROR;
    /* $FD7B maps the name's pages into MPR5/6 and projects its
     * logical pointer into $A000. Empty directory never reads the name. */
    c.x=(uint8_t)(hi>>5);
    if (!theron_v1_scene_cold_bus_set_mpr(b,5,saved[c.x]) ||
        !theron_v1_scene_cold_bus_set_mpr(b,6,saved[c.x+1]) ||
        !wr(b,0x20ef,(uint8_t)((hi&0x1fu)|0xa0u)) ||
        !rts(b,&c,0xfba0) || !wr(b,0x20f0,0x10) || !wr(b,0x20f1,0x80) ||
        !rts(b,&c,deleting ? 0xfa1f : 0xf8e8)) return THERON_BM_READ_ERROR;
    /* $FB96 sees the zero size, sets C, and returns to $F94B.
     * LDA #$01 at $F94B/$FA6D then JMP $FC7F. */
    c.y=1; c.a=1; c.p|=5u; nz(&c,c.a);
    if (!push(b,&c,1)) return THERON_BM_READ_ERROR;
    for (unsigned i=0;i<8;i++) {
        if (!rd(b,(uint16_t)(0x22b5u+i),&v) ||
            !theron_v1_scene_cold_bus_set_mpr(b,i,v)) return THERON_BM_READ_ERROR;
    }
    if (!rd(b,0x1803,&v) || !theron_v1_scene_cold_bus_set_backup(b,false) ||
        !speed(context,true) || !wr(b,0,5) || !wr(b,2,(uint8_t)(cr|8u)))
        return THERON_BM_READ_ERROR;
    c.a=(uint8_t)(cr|8u); nz(&c,c.a); c.pc=0xfcb8;
    *cpu=c; s->phase=0;
    return THERON_BM_READ_HIGH;
}

TheronV1BmReadResult theron_v1_syscard_bm_read_empty_begin(
    TheronV1BmReadEmpty *s,TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    TheronColdServiceSpeed speed,void *context)
{ return begin(s,b,cpu,speed,context,false); }

TheronV1BmReadResult theron_v1_syscard_bm_delete_empty_begin(
    TheronV1BmReadEmpty *s,TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    TheronColdServiceSpeed speed,void *context)
{ return begin(s,b,cpu,speed,context,true); }

TheronV1BmReadResult theron_v1_syscard_bm_read_empty_poll(
    TheronV1BmReadEmpty *s,TheronV1ColdCpu *cpu)
{
    if (!s || !s->bus || !cpu || s->phase>1 ||
        cpu->pc!=(s->phase ? 0xfcbfu : 0xfcb8u) ||
        cpu->sp!=(uint8_t)(s->sp-1u)) return THERON_BM_READ_ERROR;
    TheronV1SceneColdMappedBus *b=s->bus;
    uint8_t status,cr,sel,lo,hi;
    if (!rd(b,0,&status)) { s->phase=0xff; return THERON_BM_READ_ERROR; }
    cpu->a=(uint8_t)(status&0x20u); nz(cpu,cpu->a);
    if (!s->phase) {
        if (!(status&0x20u)) { s->phase=1; cpu->pc=0xfcbf; }
        return s->phase ? THERON_BM_READ_LOW : THERON_BM_READ_HIGH;
    }
    if (!(status&0x20u)) return THERON_BM_READ_LOW;
    s->phase=0xff;
    if (!rd(b,0x20f3,&cr) || !wr(b,2,cr) || !rd(b,0x20f7,&sel) ||
        !wr(b,0,sel) || !pop(b,cpu,&cpu->a) || cpu->a!=1 ||
        !pop(b,cpu,&lo) || !pop(b,cpu,&hi) || (uint16_t)(lo|((uint16_t)hi<<8))!=s->return_address)
        return THERON_BM_READ_ERROR;
    nz(cpu,cpu->a); cpu->p&=(uint8_t)~4u;
    cpu->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
    return THERON_BM_READ_RETURNED;
}
