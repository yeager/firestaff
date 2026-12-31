#include "theron_v1_native_save_boot.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_syscard_bm_read_empty.h"
#include "theron_v1_syscard_bm_write.h"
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
/* The nonempty initializer can be called from the stage trampoline or
 * from the panel poll. Its saved stream pointer is live data. */
static bool panel_directory_parent(TheronV1SceneColdMappedBus *b,uint8_t sp,
    unsigned off,bool jp)
{
    if (frame(b,sp,off,jp ? 0x98 : 0x96,0x75)) off+=2u;
    return frame(b,sp,off,0x2a,0x43) &&
        frame(b,sp,off+4u,0xbc,0x42) && frame(b,sp,off+6u,0x9c,0x42) &&
        theron_v1_native_stage_root_frame(b,sp,off+4u);
}
/* The resident DMS-SG.001 dispatcher reads at $DE69 and writes at
 * $DEF8. The $86-byte body is one of three $88-byte file slots. */
static bool eligible_game_body(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu,bool writing)
{
    uint8_t v,ordinal;
    if (!b || !b->bound || !cpu || cpu->pc!=(writing ? 0xe051u : 0xe04eu) ||
        (cpu->p&0x28u) || b->backup_enabled || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]<0x68 || b->mpr[2]>0x87 ||
        b->mpr[6]!=0x6d || b->mpr[7]!=0) return false;
    bool jp=frame(b,cpu->sp,0,writing ? 0x48 : 0xb9,writing ? 0xdd : 0xdc);
    bool us=frame(b,cpu->sp,0,writing ? 0xfa : 0x6b,0xde);
    if ((!jp && !us) || !rd(b,jp ? 0x42b5 : 0x42b8,&ordinal) ||
        ordinal<1 || ordinal>3) return false;
    /* Each region has its own resident addresses and pointer operands.
     * Hash the complete original setup and JSR for the selected region. */
    uint32_t hash=2166136261u;
    uint16_t start=jp ? (writing ? 0xdd21u : 0xdc92u) :
        (writing ? 0xded3u : 0xde44u);
    for (unsigned i=0;i<0x28u;i++) {
        if (!rd(b,(uint16_t)(start+i),&v)) return false;
        hash=(hash^v)*16777619u;
    }
    uint32_t expected=jp ? (writing ? 0x5974fed1u : 0x4793a326u) :
        (writing ? 0xc8f56469u : 0xd73e708eu);
    if (hash!=expected) return false;
    unsigned offset=(unsigned)(ordinal-1u)*0x88u;
    const uint8_t args[]={jp ? 0x4d : 0xff,jp ? 0xdc : 0xdd,0x7c,0x26,0x86,0x00,
                          (uint8_t)offset,(uint8_t)(offset>>8)};
    for (unsigned i=0;i<sizeof args;i++)
        if (!rd(b,(uint16_t)(0x20f8u+i),&v) || v!=args[i]) return false;
    return !writing || theron_v1_syscard_bm_write_supported(0xe051,b);
}

static bool eligible(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,
    bool deleting,uint8_t *cr)
{
    uint8_t lo,hi,sel;
    if (!b || !b->bound || !cpu ||
        !b->storage.read_other || !b->storage.write_other || b->backup_enabled ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[7]!=0 ||
        cpu->pc!=(deleting ? 0xe054u : 0xe04eu) || (cpu->p&0x28u) ||
        !rd(b,0x20f8,&lo) || !rd(b,0x20f9,&hi) || !rd(b,0x20f3,cr) ||
        !rd(b,0x20f7,&sel)) return false;
    (void)sel;
    bool stage=frame(b,cpu->sp,0,deleting ? 0x74 : 0x65,0x41) &&
        frame(b,cpu->sp,2,0xe5,0x40) && frame(b,cpu->sp,4,0x4f,0x40) &&
        lo==0xac && hi==0x41;
    /* The directory initializer calls the same $7CE1 request used for
     * individual $88-byte records. The request's offset is computed from
     * $278C by $7DBD. Its caller differs from the panel's $0198 read. */
    bool directory_read=false;
    if (!deleting && b->mpr[2]==0x80 && b->mpr[3]==0x81 &&
        b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
        (lo==0x72 || lo==0x74) && hi==0x7c &&
        frame(b,cpu->sp,0,lo==0x74 ? 0x00 : 0xfe,lo==0x74 ? 0x7d : 0x7c) &&
        frame(b,cpu->sp,2,lo==0x74 ? 0x87 : 0x85,0x7c) &&
        panel_directory_parent(b,cpu->sp,4,lo==0x74)) {
        bool jp=lo==0x74;
        uint8_t v;
        uint16_t entry=jp ? 0x7c80 : 0x7c7e;
        uint16_t request=jp ? 0x7ce3 : 0x7ce1;
        uint16_t helper=jp ? 0x7dbf : 0x7dbd;
        uint8_t call[]={0xad,0x89,0x27,0xf0,0x53,0x20,
                        (uint8_t)request,0x7c};
        uint8_t setup[]={0xa9,(uint8_t)lo,0x85,0xf8,0xa9,0x7c,0x85,0xf9,
            0xa9,jp ? 0x4b : 0x49,0x85,0xfa,0xa9,0x7e,0x85,0xfb,
            0xa9,0x88,0x85,0xfc,0xa9,0x00,0x85,0xfd,
            0x20,(uint8_t)helper,0x7d,0x20,0x4e,0xe0};
        directory_read=true;
        for (unsigned i=0;i<sizeof call;i++)
            if (!rd(b,(uint16_t)(entry+i),&v) || v!=call[i]) directory_read=false;
        for (unsigned i=0;i<sizeof setup;i++)
            if (!rd(b,(uint16_t)(request+i),&v) || v!=setup[i]) directory_read=false;
        uint8_t index,offlo,offhi,dl,dh,szlo,szhi;
        if (!rd(b,0x278c,&index) || !rd(b,0x20fa,&dl) ||
            !rd(b,0x20fb,&dh) || !rd(b,0x20fc,&szlo) ||
            !rd(b,0x20fd,&szhi) || !rd(b,0x20fe,&offlo) ||
            !rd(b,0x20ff,&offhi) || dl!=(jp ? 0x4b : 0x49) ||
            dh!=0x7e || szlo!=0x88 || szhi!=0 ||
            (unsigned)(offlo|((unsigned)offhi<<8))!=(unsigned)index*0x88u)
            directory_read=false;
    }
    /* The later game call uses its own filename and destination. The
     * source's empty directory path never dereferences either buffer. */
    bool jp=lo==0x74;
    bool game=b->mpr[3]==0x81 && b->mpr[4]==0x69 && hi==0x7c &&
        (lo==0x72 || lo==0x74) &&
        frame(b,cpu->sp,0,deleting ? (jp ? 0x0f : 0x0d) : (jp ? 0x00 : 0xfe),
              deleting ? 0x7d : (jp ? 0x7d : 0x7c)) &&
        frame(b,cpu->sp,2,jp ? 0x3e : 0x3c,0x7e) &&
        frame(b,cpu->sp,4,0x2a,0x43) && frame(b,cpu->sp,6,0x6c,0xba) &&
        frame(b,cpu->sp,8,0xbc,0x42) && frame(b,cpu->sp,10,0x9c,0x42) &&
        frame(b,cpu->sp,12,0x60,0x4d);
    /* The panel's zero-state initializer calls BM_READ and BM_DELETE
     * from a separate BSR frame. Its outer stage frames remain live. */
    bool panel=b->mpr[3]==0x81 && b->mpr[4]==0x69 && hi==0x7c &&
        (lo==0x72 || lo==0x74) &&
        frame(b,cpu->sp,0,deleting ? (jp ? 0x4e : 0x4c) : (jp ? 0x43 : 0x41),0x7d) &&
        frame(b,cpu->sp,2,jp ? 0xd9 : 0xd7,0x7c) &&
        frame(b,cpu->sp,4,0x2a,0x43) && frame(b,cpu->sp,6,0x6d,0x14) &&
        frame(b,cpu->sp,8,0xbc,0x42) && frame(b,cpu->sp,10,0x9c,0x42) &&
        frame(b,cpu->sp,12,0x60,0x4d);
    bool nonempty=b->mpr[3]==0x81 && b->mpr[4]==0x69 && hi==0x7c &&
        (lo==0x72 || lo==0x74) &&
        frame(b,cpu->sp,0,deleting ? (jp ? 0x0f : 0x0d) : (jp ? 0x00 : 0xfe),
              deleting ? 0x7d : (jp ? 0x7d : 0x7c)) &&
        frame(b,cpu->sp,2,jp ? 0x87 : 0x85,0x7c) &&
        panel_directory_parent(b,cpu->sp,4,jp);
    /* $3883 in the freshly loaded stage-three bootstrap. The filename
     * descriptor is the live $3986 table entry, with destination $267C.
     * Both empty and populated backup directories use the same BM_READ. */
    uint8_t call0,call1,call2,d0,d1,d2,d3;
    bool reset=!deleting && b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
        b->mpr[5]==0x6a && b->mpr[6]==0x6b && lo==0x90 && hi==0x39 &&
        frame(b,cpu->sp,0,0x85,0x38) &&
        rd(b,0x3883,&call0) && call0==0x20 &&
        rd(b,0x3884,&call1) && call1==0x4e &&
        rd(b,0x3885,&call2) && call2==0xe0 &&
        rd(b,0x20fa,&d0) && d0==0x7c && rd(b,0x20fb,&d1) && d1==0x26 &&
        rd(b,0x20fc,&d2) && d2==0x86 && rd(b,0x20fd,&d3) && d3==0;
    bool save_read=!deleting && eligible_game_body(b,cpu,false);
    bool save_boot_call=theron_v1_native_save_boot_bm_caller(b,cpu);
    if (!save_read && !save_boot_call && (b->mpr[2]!=0x80 ||
        (!stage && !game && !panel && !nonempty && !reset && !directory_read))) return false;
    static const uint8_t stage_tail[]={0x99,0x01,0x00,0x00};
    static const uint8_t game_tail[]={0x88,0x00};
    if (save_read || save_boot_call || reset || directory_read) {
        /* Descriptor and live call frame were checked above. */
    } else if (panel || nonempty) {
        static const uint8_t tail[]={0x99,0x01,0x00,0x00};
        uint8_t v;
        if (!rd(b,0x20fa,&v) || v!=(jp ? 0x4b : 0x49) ||
            !rd(b,0x20fb,&v) || v!=0x7e) return false;
        for (unsigned i=0;i<sizeof tail;i++)
            if (!rd(b,(uint16_t)(0x20fcu+i),&v) || v!=tail[i]) return false;
    } else if (game) {
        uint8_t v;
        if (!rd(b,0x20fa,&v) || v!=(jp ? 0x4b : 0x49) ||
            !rd(b,0x20fb,&v) || v!=0x7e) return false;
        for (unsigned i=0;i<sizeof game_tail;i++)
            if (!rd(b,(uint16_t)(0x20fcu+i),&v) || v!=game_tail[i]) return false;
    } else for (unsigned i=0;i<sizeof stage_tail;i++) {
        uint8_t v;
        if (!rd(b,(uint16_t)(0x20fcu+i),&v) || v!=stage_tail[i]) return false;
    }
    const uint8_t *ram=b->storage.backup_ram;
    if (!ram || b->storage.backup_size<2048) return false;
    if (memcmp(ram,"HUBM",4)) return true;
    unsigned limit=ram[4]|((unsigned)ram[5]<<8);
    if (limit<0x8012u || limit>0x8800u) return false;
    /* Bound the firmware's directory traversal to the physical backup. */
    unsigned end=16u, used=(ram[6]|((unsigned)ram[7]<<8))-0x8000u;
    if (used<end || used>2046u || used+2u>limit-0x8000u) return false;
    if (deleting && (ram[16] || ram[17])) {
        /* $FD7B maps the caller's 12-byte name through two MPRs. Admit
         * only a name entirely within a backed memory page. */
        unsigned address=lo|((unsigned)hi<<8), offset=address&0x1fffu;
        unsigned bank=b->mpr[address>>13];
        if (offset+12u>0x2000u ||
            !((bank>=0x68u && bank<=0x87u) ||
              (bank>=0xf8u && bank<=0xfbu && offset>=0x300u))) return false;
    }
    while (end<used) {
        if (used-end<16u) return false;
        unsigned size=ram[end]|((unsigned)ram[end+1u]<<8);
        if (size<16u || size>used-end) return false;
        end+=size;
    }
    if (ram[used] || ram[used+1u]) return false;
    return true;
}

/* The panel writes its freshly prepared slot through $E051. Check the
 * source's own name, payload and caller before entering the live prefix. */
static bool eligible_panel_write(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu)
{
    uint8_t lo,hi,v;
    if (!b || !b->bound || !cpu || cpu->pc!=0xe051u || (cpu->p&0x28u) ||
        b->backup_enabled || !b->storage.backup_ram || b->storage.backup_size<2048u ||
        memcmp(b->storage.backup_ram,"HUBM",4) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x80 || b->mpr[3]!=0x81 || b->mpr[4]!=0x69 ||
        b->mpr[5]!=0x6a || b->mpr[6]!=0x6b || b->mpr[7]!=0 ||
        !rd(b,0x20f8,&lo) || !rd(b,0x20f9,&hi) || hi!=0x7c ||
        (lo!=0x72 && lo!=0x74)) return false;
    bool jp=lo==0x74;
    bool zero=frame(b,cpu->sp,2,jp ? 0xd9 : 0xd7,0x7c) &&
        frame(b,cpu->sp,4,0x2a,0x43) && frame(b,cpu->sp,6,0x6d,0x14) &&
        frame(b,cpu->sp,8,0xbc,0x42) && frame(b,cpu->sp,10,0x9c,0x42) &&
        frame(b,cpu->sp,12,0x60,0x4d);
    bool nonempty=frame(b,cpu->sp,2,jp ? 0x1c : 0x1a,0x7d) &&
        frame(b,cpu->sp,4,jp ? 0x87 : 0x85,0x7c) &&
        panel_directory_parent(b,cpu->sp,6,jp);
    bool panel_write=frame(b,cpu->sp,0,jp ? 0x0d : 0x0b,0x7e) &&
        frame(b,cpu->sp,2,0x2a,0x43) && frame(b,cpu->sp,4,0x6d,0x85) &&
        frame(b,cpu->sp,6,0xbc,0x42) && frame(b,cpu->sp,8,0x9c,0x42) &&
        frame(b,cpu->sp,10,0x60,0x4d);
    bool init=frame(b,cpu->sp,0,jp ? 0x74 : 0x72,0x7d) && (zero || nonempty);
    if (!init && !panel_write) return false;
    const uint8_t zp[]={jp ? 0x4b : 0x49,0x7e,0x99,0x01,0x00,0x00};
    const uint8_t nzp[]={jp ? 0x4b : 0x49,0x7e,0x01,0x00,0x98,0x01};
    for (unsigned i=0;i<sizeof zp;i++) {
        uint8_t expected=panel_write ? nzp[i] : zp[i];
        if (!rd(b,(uint16_t)(0x20fau+i),&v) || v!=expected) return false;
    }
    return theron_v1_syscard_bm_write_supported(0xe051,b);
}

static bool eligible_write(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu)
{ return eligible_panel_write(b,cpu) || eligible_game_body(b,cpu,true); }

static TheronV1BmReadResult begin(
    TheronV1BmReadEmpty *s,TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    TheronColdServiceSpeed speed,void *context,bool deleting,const TheronV1BmPrefix *prefix)
{
    uint8_t lo,hi,cr;
    if (!prefix && (!b || !b->storage.backup_ram || b->storage.backup_size<2048 ||
        memcmp(b->storage.backup_ram,"HUBM",4) ||
        b->storage.backup_ram[16] || b->storage.backup_ram[17]))
        return THERON_BM_READ_UNSUPPORTED;
    const TheronV1ColdCpu *initial=prefix ? &prefix->initial : cpu;
    if (!s || s->bus || !cpu || !speed || !eligible(b,initial,deleting,&cr) ||
        !rd(b,0x20f8,&lo) || !rd(b,0x20f9,&hi))
        return THERON_BM_READ_UNSUPPORTED;
    if (prefix && (!prefix->bound || prefix->remaining_master ||
        prefix->deleting!=deleting || prefix->speed!=THERON_CPU_CLOCK_LOW ||
        cpu->pc!=0xfc78 || cpu->sp!=(uint8_t)(initial->sp-5u) ||
        !(cpu->p&4u) || b->mpr[4]!=0xf7 || !prefix->ready ||
        !frame(b,cpu->sp,1,0x33,0xfc) ||
        !frame(b,cpu->sp,3,deleting ? 0x1c : 0xe5,deleting ? 0xfa : 0xf8)))
        return THERON_BM_READ_UNSUPPORTED;
    if (prefix) {
        uint8_t v;
        if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&v) || v!=initial->a)
            return THERON_BM_READ_UNSUPPORTED;
        for (unsigned i=0;i<8;i++)
            if (!rd(b,(uint16_t)(0x22b5u+i),&v) || v!=prefix->mpr[i] ||
                b->mpr[i]!=(i==4 ? 0xf7 : prefix->mpr[i]))
                return THERON_BM_READ_UNSUPPORTED;
    }
    s->bus=b; s->sp=initial->sp; s->phase=0xff; s->deleting=deleting;
    if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(initial->sp+1u)),&lo) ||
        !rd(b,(uint16_t)(0x2100u|(uint8_t)(initial->sp+2u)),&hi))
        return THERON_BM_READ_ERROR;
    s->return_address=(uint16_t)(lo|((uint16_t)hi<<8));
    if (!rd(b,0x20f8,&lo) || !rd(b,0x20f9,&hi)) return THERON_BM_READ_ERROR;
    TheronV1ColdCpu c=*cpu;
    uint8_t saved[8],v;
    memcpy(saved,b->mpr,8);
    /* $F8E3/$FA1A JSR $FC32, $FC32 BSR $FC49, $FC49 PHA. */
    if (!prefix) {
        if (!subcall(b,&c,deleting ? 0xfa1c : 0xf8e5) || !subcall(b,&c,0xfc33) || !push(b,&c,c.a))
            return THERON_BM_READ_ERROR;
        for (unsigned i=0;i<8;i++)
            if (!wr(b,(uint16_t)(0x22b5u+i),saved[i])) return THERON_BM_READ_ERROR;
        if (!theron_v1_scene_cold_bus_set_mpr(b,4,0xf7) || !speed(context,false))
            return THERON_BM_READ_ERROR;
    } else memcpy(saved,prefix->mpr,8);
    /* $FC78 LDA #$80 / STA $1807 / PLA / RTS. The live prefix
     * has already executed the JSR, BSR, PHA, MPR saves, TAM, CSL and SEI. */
    c.a=0x80; nz(&c,c.a);
    if (!wr(b,0x1807,0x80) || !theron_v1_scene_cold_bus_set_backup(b,true) ||
        !pop(b,&c,&v) || !rts(b,&c,0xfc33))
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
{ return begin(s,b,cpu,speed,context,false,NULL); }

TheronV1BmReadResult theron_v1_syscard_bm_delete_empty_begin(
    TheronV1BmReadEmpty *s,TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    TheronColdServiceSpeed speed,void *context)
{ return begin(s,b,cpu,speed,context,true,NULL); }

TheronV1BmReadResult theron_v1_syscard_bm_read_empty_poll(
    TheronV1BmReadEmpty *s,TheronV1ColdCpu *cpu)
{
    if (!s || !s->bus || !cpu || s->phase>1 ||
        cpu->pc!=(s->phase ? 0xfcbfu : 0xfcb8u) ||
        cpu->sp!=(uint8_t)(s->sp-(s->signature_unwind ? 5u : 1u))) return THERON_BM_READ_ERROR;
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
        !wr(b,0,sel) || !pop(b,cpu,&cpu->a)) return THERON_BM_READ_ERROR;
    nz(cpu,cpu->a); cpu->p&=(uint8_t)~4u;
    if (s->signature_unwind) {
        if (!pop(b,cpu,&lo) || !pop(b,cpu,&hi) || lo!=0x43 || hi!=0xfc ||
            !pop(b,cpu,&lo) || !pop(b,cpu,&hi) ||
            lo!=(s->deleting ? 0x1c : 0xe5) ||
            hi!=(s->deleting ? 0xfa : 0xf8))
            return THERON_BM_READ_ERROR;
        cpu->a=0xff; nz(cpu,cpu->a);
    } else if (s->read_result ? cpu->a>2 :
               (s->deleting || s->write_result) ? cpu->a>1 : cpu->a!=1)
        return THERON_BM_READ_ERROR;
    if (!pop(b,cpu,&lo) || !pop(b,cpu,&hi) ||
        (uint16_t)(lo|((uint16_t)hi<<8))!=s->return_address)
        return THERON_BM_READ_ERROR;
    cpu->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
    return THERON_BM_READ_RETURNED;
}

/* The source projection stops at $FC78, immediately after SEI. Every
 * instruction before it is separately clocked and arbitrated. */
bool theron_v1_syscard_bm_prefix_begin(TheronV1BmPrefix *s,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,bool deleting,
    TheronV1CpuClockSpeed speed)
{
    uint8_t cr;
    if (!s || s->bound || !cpu ||
        !(cpu->pc==0xe051u && !deleting ? eligible_write(b,cpu) :
          eligible(b,cpu,deleting,&cr)) ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW)) return false;
    *s=(TheronV1BmPrefix){.initial=*cpu,.bus=b,.pc=cpu->pc,.speed=speed,
                          .bound=true,.deleting=deleting};
    memcpy(s->mpr,b->mpr,8);
    return true;
}

/* $FA72 enumerates directory entries. The startup $42D1 caller requests
 * $FF, beyond every possible valid 2 KiB directory. Validate the complete
 * physical directory and its record checksums before admitting this path. */
static bool startup_directory_scan(const uint8_t *ram,size_t size)
{
    if (!ram || size<2048u || memcmp(ram,"HUBM",4)) return false;
    unsigned limit=ram[4]|((unsigned)ram[5]<<8);
    unsigned used=ram[6]|((unsigned)ram[7]<<8);
    if (limit<0x8012u || limit>0x8800u || used<0x8010u ||
        used+2u>limit) return false;
    unsigned end=used-0x8000u, count=0;
    for (unsigned pos=16;pos<end;) {
        if (end-pos<16u) return false;
        unsigned n=ram[pos]|((unsigned)ram[pos+1u]<<8);
        if (n<16u || n>end-pos) return false;
        unsigned sum=ram[pos+2u]|((unsigned)ram[pos+3u]<<8);
        for (unsigned j=4;j<n;j++) sum+=ram[pos+j];
        if (sum&0xffffu) return false;
        pos+=n; ++count;
    }
    return count<255u && !ram[end] && !ram[end+1u];
}

bool theron_v1_syscard_bm_startup_prefix_begin(TheronV1BmPrefix *s,
    TheronV1SceneColdHost *h,TheronV1CpuClockSpeed speed)
{
    uint8_t lo,hi;
    if (!s || s->bound || !h || !h->bound || !h->waiting || !h->bus.bound ||
        h->bus.backup_enabled || !h->bus.storage.read_other || !h->bus.storage.write_other ||
        h->bus.mpr[0]!=0xff || h->bus.mpr[1]!=0xf8 || h->bus.mpr[2]!=0x80 ||
        h->bus.mpr[7]!=0 || (h->cpu.p&0x28u) ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW) ||
        (h->cpu.pc!=0xe057 && h->cpu.pc!=0xe04b && h->cpu.pc!=0xe051 && h->cpu.pc!=0xe048) || h->cpu.pc!=h->external_target ||
        h->cpu.sp!=(uint8_t)(h->external_sp-2u) ||
        !rd(&h->bus,(uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+1u)),&lo) ||
        !rd(&h->bus,(uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+2u)),&hi) ||
        (uint16_t)(((uint16_t)hi<<8|lo)+1u)!=h->external_resume) return false;
    if (h->cpu.pc==0xe051 && !theron_v1_syscard_bm_write_supported(0xe051,&h->bus))
        return false;
    const uint8_t *ram=h->bus.storage.backup_ram;
    if (!ram || h->bus.storage.backup_size<2048) return false;
    if (h->cpu.pc==0xe048) {
        /* BM_FORMAT is destructive. Admit only genuinely blank backing and
         * the source's explicit confirmation string. Never erase a save. */
        uint8_t lo,hi,v;
        static const char confirm[]="!BM FORMAT!";
        if (!rd(&h->bus,0x20f8,&lo) || !rd(&h->bus,0x20f9,&hi) ||
            lo!=0x0c || hi!=0x43) return false;
        for (unsigned i=0;i<sizeof confirm-1u;i++)
            if (!rd(&h->bus,(uint16_t)(0x430cu+i),&v) || v!=(uint8_t)confirm[i])
                return false;
        /* The caller formats twice. The second call may repeat the exact
         * empty image produced by the first call. Preserve any save data. */
        static const uint8_t empty_header[]={ 'H','U','B','M',0,0x88,0x10,0x80 };
        bool empty=h->external_resume==0x430bu &&
            !memcmp(ram,empty_header,sizeof empty_header);
        for (unsigned i=empty ? sizeof empty_header : 0u;i<2048u;i++)
            if (ram[i]) return false;
    }
    /* BM_WRITE already validated the complete directory and request above.
     * Other startup services remain restricted to the empty layout. */
    if (!memcmp(ram,"HUBM",4)) {
        if (h->cpu.pc==0xe04bu && !startup_directory_scan(ram,h->bus.storage.backup_size))
            return false;
        if (h->cpu.pc!=0xe051u && h->cpu.pc!=0xe04bu &&
            (ram[6]!=0x10 || ram[7]!=0x80 || ram[16] || ram[17])) {
            uint8_t index;
            if (h->cpu.pc!=0xe057u || !rd(&h->bus,0x20f8,&index) ||
                !startup_directory_scan(ram,h->bus.storage.backup_size)) return false;
            if (index!=0xffu) {
                /* $4366 loads the regional directory index. Validate the
                 * complete source helper before reading its work byte. */
                static const uint8_t call[]={0x20,0x57,0xe0};
                uint8_t current,lo,hi,op,store,zp,rts;
                if (h->external_resume!=0x4343u ||
                    !rd(&h->bus,0x4366,&op) || op!=0xad ||
                    !rd(&h->bus,0x4367,&lo) || !rd(&h->bus,0x4368,&hi) ||
                    !((lo==0xbe && hi==0x4e) || (lo==0x79 && hi==0x51)) ||
                    !rd(&h->bus,0x4369,&store) || store!=0x85 ||
                    !rd(&h->bus,0x436a,&zp) || zp!=0xf8 ||
                    !rd(&h->bus,0x436b,&rts) || rts!=0x60 ||
                    !rd(&h->bus,(uint16_t)(lo|((uint16_t)hi<<8)),&current) ||
                    current!=index) return false;
                for (unsigned i=0;i<sizeof call;i++) {
                    uint8_t v;
                    if (!rd(&h->bus,(uint16_t)(0x4340u+i),&v) || v!=call[i]) return false;
                }
            }
        }
        unsigned end=ram[4]|((unsigned)ram[5]<<8);
        if (end<0x8022u || end>0x8800u) return false;
    }
    *s=(TheronV1BmPrefix){.initial=h->cpu,.bus=&h->bus,.pc=h->cpu.pc,
        .startup_target=h->cpu.pc,.speed=speed,.bound=true};
    memcpy(s->mpr,h->bus.mpr,8);
    return true;
}

TheronV1BmPrefixResult theron_v1_syscard_bm_prefix_step(TheronV1BmPrefix *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,TheronV1HostAudioClockBridge *audio,
    TheronColdServiceSpeed speed,void *context,TheronV1CpuIrqSample sample,uint64_t budget)
{
    if (!s || !s->bound || s->faulted || s->bus!=b || !b || !b->bound ||
        !cpu || !audio || !audio->line || !audio->audio || !speed ||
        cpu->pc!=s->pc) return THERON_BM_PREFIX_ERROR;
    if (audio->line->between_frames) return THERON_BM_PREFIX_FRAME;
    if (s->draining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            audio,s->remaining_master,budget,&used);
        if (used>s->remaining_master) { s->faulted=true; return THERON_BM_PREFIX_ERROR; }
        s->remaining_master-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_BM_PREFIX_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED || s->remaining_master) {
            s->faulted=true; return THERON_BM_PREFIX_ERROR;
        }
        s->draining=false;
        return THERON_BM_PREFIX_STEP;
    }
    if (theron_v1_cpu_irq_vector(sample)) return THERON_BM_PREFIX_IRQ;
    if (cpu->pc==0xfc78) {
        s->ready=true;
        return THERON_BM_PREFIX_READY;
    }
    uint16_t pc=cpu->pc;
    uint16_t entry=s->startup_target ? s->startup_target :
        s->initial.pc==0xe051u ? 0xe051u : s->deleting ? 0xe054u : 0xe04eu;
    uint16_t routine=entry==0xe051u ? 0xf955u : s->startup_target ? (entry==0xe057u ? 0xfa72u :
        entry==0xe051u ? 0xf955u : 0xf8b8u) :
        s->deleting ? 0xfa1au : 0xf8e3u;
    unsigned cycles=0;
    if (s->startup_target==0xe048 && pc==0xe048) cycles=4;
    else if (s->startup_target==0xe048 && pc==0xf858) cycles=2;
    else if (s->startup_target==0xe048 && pc==0xf85a) cycles=5;
    else if (s->startup_target==0xe048 && pc==0xf85d) cycles=7;
    else if (s->startup_target==0xe048 && pc==0xf85f) cycles=2; /* mismatch unsupported */
    else if (s->startup_target==0xe048 && pc==0xf861) cycles=2;
    else if (s->startup_target==0xe048 && pc==0xf862) cycles=(cpu->p&0x80u) ? 2 : 4;
    else if (s->startup_target==0xe048 && pc==0xf864) cycles=7;
    else if (pc==entry) cycles=4; /* JMP */
    else if (pc==routine) cycles=7; /* JSR */
    else if (pc==0xfc32) cycles=8; /* BSR */
    else if (pc==0xfc49) cycles=3; /* PHA */
    else if (pc>=0xfc4a && pc<0xfc72 && (pc-0xfc4a)%5==0) cycles=4; /* TMA */
    else if (pc>=0xfc4a && pc<0xfc72 && (pc-0xfc4a)%5==2) cycles=5; /* STA */
    else if (pc==0xfc72) cycles=2; /* LDA #$F7 */
    else if (pc==0xfc74) cycles=5; /* TAM #$10 */
    else if (pc==0xfc76) cycles=3; /* CSL */
    else if (pc==0xfc77) cycles=2; /* SEI */
    else return THERON_BM_PREFIX_ERROR;
    uint64_t ticks=(uint64_t)cycles*(s->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
    if (!theron_v1_host_line_clock_can_advance(audio->line,ticks,budget))
        return THERON_BM_PREFIX_ERROR;
    TheronV1AdpcmSchedule probe=*audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
        return THERON_BM_PREFIX_ERROR;
    TheronV1ColdCpu c=*cpu;
    if (s->startup_target==0xe048 && pc==0xe048) c.pc=0xf858;
    else if (s->startup_target==0xe048 && pc==0xf858) { c.y=10; nz(&c,c.y); c.pc+=2; }
    else if (s->startup_target==0xe048 && pc==0xf85a) {
        static const char confirm[]="!BM FORMAT!";
        if (c.y>=sizeof confirm-1u) goto fault;
        c.a=(uint8_t)confirm[c.y]; nz(&c,c.a); c.pc+=3;
    } else if (s->startup_target==0xe048 && pc==0xf85d) {
        uint8_t lo,hi,v;
        if (!rd(b,0x20f8,&lo) || !rd(b,0x20f9,&hi) ||
            !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&v)) goto fault;
        uint8_t diff=(uint8_t)(c.a-v);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u)); nz(&c,diff); c.pc+=2;
    } else if (s->startup_target==0xe048 && pc==0xf85f) {
        if (!(c.p&2u)) goto fault;
        c.pc+=2;
    } else if (s->startup_target==0xe048 && pc==0xf861) { --c.y; nz(&c,c.y); ++c.pc; }
    else if (s->startup_target==0xe048 && pc==0xf862) c.pc=(c.p&0x80u) ? 0xf864 : 0xf85a;
    else if (s->startup_target==0xe048 && pc==0xf864) {
        if (!subcall(b,&c,0xf866)) goto fault;
        c.pc=0xfc49;
    } else if (pc==entry) c.pc=routine;
    else if (pc==routine) {
        if (!subcall(b,&c,(uint16_t)(pc+2u))) goto fault;
        c.pc=0xfc32;
    } else if (pc==0xfc32) {
        if (!subcall(b,&c,0xfc33)) goto fault;
        c.pc=0xfc49;
    } else if (pc==0xfc49) {
        if (!push(b,&c,c.a)) goto fault;
        c.pc++;
    } else if (pc>=0xfc4a && pc<0xfc72) {
        unsigned index=(pc-0xfc4a)/5u;
        if ((pc-0xfc4a)%5u==0) c.a=b->mpr[index]; /* TMA leaves NZ unchanged */
        else if (!wr(b,(uint16_t)(0x22b5u+index),c.a)) goto fault;
        c.pc+=(pc-0xfc4a)%5u==0 ? 2 : 3;
    } else if (pc==0xfc72) { c.a=0xf7; nz(&c,c.a); c.pc+=2; }
    else if (pc==0xfc74) { b->mpr[4]=c.a; c.pc+=2; }
    else if (pc==0xfc76) {
        if (!speed(context,false)) goto fault;
        s->speed=THERON_CPU_CLOCK_LOW; c.pc++;
    } else { c.p|=4u; c.pc++; }
    *cpu=c; s->pc=c.pc;
    s->remaining_master=ticks; s->draining=true;
    {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(audio,ticks,budget,&used);
        if (used>ticks) goto fault;
        s->remaining_master-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_BM_PREFIX_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED || s->remaining_master) goto fault;
    }
    s->draining=false;
    return THERON_BM_PREFIX_STEP;
fault:
    s->faulted=true; return THERON_BM_PREFIX_ERROR;
}

TheronV1BmReadResult theron_v1_syscard_bm_after_prefix(TheronV1BmReadEmpty *s,
    const TheronV1BmPrefix *prefix,TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    TheronColdServiceSpeed speed,void *context)
{
    if (!prefix || !prefix->bound || prefix->faulted || prefix->draining ||
        prefix->bus!=b || prefix->pc!=0xfc78) return THERON_BM_READ_UNSUPPORTED;
    return begin(s,b,cpu,speed,context,prefix->deleting,prefix);
}
