#include "theron_v1_native_frontend.h"
#include "theron_v1_native_bram_file.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_host_pointer_pad.h"
#include "theron_v1_cd_toc.h"
#include "theron_v1_track19_inventory.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test-only open bus and unimplemented external peripheral registers. */
static bool capture_vdc_upload;
static uint8_t expected_vdc_upload[512];
static unsigned vdc_upload_count,vdc_upload_size;
static bool io_read(void *ctx,uint32_t a,uint8_t *v)
{ (void)ctx; if (a<0x1fe000u || a>0x1fffffu) return false; *v=0; return true; }
static bool io_write(void *ctx,uint32_t a,uint8_t v)
{
    (void)ctx;
    if (capture_vdc_upload && (a==0x1fe002u || a==0x1fe003u)) {
        assert(vdc_upload_count<vdc_upload_size &&
            a==0x1fe002u+(vdc_upload_count&1u) && v==expected_vdc_upload[vdc_upload_count]);
        ++vdc_upload_count;
    }
    return a>=0x1fe000u && a<=0x1fffffu;
}
static void step_list_probe(TheronV1NativeFrontend *s,unsigned *game_frames)
{
    TheronV1NativeFrontendResult result=theron_v1_native_frontend_step(s,200);
    if (result==THERON_FRONTEND_AUDIO || result==THERON_FRONTEND_FRAME) {
        int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
        while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
        if (result==THERON_FRONTEND_FRAME) {
            if (theron_v1_native_frontend_game_started(s)) ++*game_frames;
            uint8_t held=*game_frames && *game_frames<=240u ? THERON_PAD_RUN :
                *game_frames>270u && (*game_frames-271u)%60u<20u ? THERON_PAD_I : 0;
            assert(theron_v1_native_frontend_pad(s,held,true));
            assert(theron_v1_native_frontend_next_frame(s));
        }
        return;
    }
    if (result!=THERON_FRONTEND_STEP)
        fprintf(stderr,"List probe stopped result=%d pc=%04x\n",result,theron_v1_native_frontend_pc(s));
    assert(result==THERON_FRONTEND_STEP);
}
static uint8_t *load(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p && fread(p,1,(size_t)n,f)==(size_t)n);
    fclose(f); *size=(size_t)n; return p;
}
typedef struct {
    TheronV1ScenePhysicalPad *port;
    uint8_t (*sample)(void *,uint8_t);
    void *context;
    bool pressed, released;
} PointerProbe;
static uint8_t probe_pointer_sample(void *context,uint8_t held)
{
    PointerProbe *p=context;
    uint8_t value=p->sample(p->context,held);
    if (!(p->port->select&1u)) {
        if (value&THERON_PAD_I) p->pressed=true;
        else if (p->pressed) p->released=true;
    }
    return value;
}
/* Read only directly mapped RAM for diagnostics. Never sample device ports. */
static void world_probe_code_window(const TheronV1NativeSnapshot *snap,
    const uint8_t *ram,const uint8_t *cd)
{
    fprintf(stderr,"WORLD code pc=%04x a=%02x x=%02x y=%02x mpr=",
        snap->cpu.pc,snap->cpu.a,snap->cpu.x,snap->cpu.y);
    for (unsigned i=0;i<8;i++) fprintf(stderr,"%s%02x",i ? "," : "",snap->mpr[i]);
    fputs(" bytes=",stderr);
    for (unsigned i=0;i<24;i++) {
        uint16_t address=(uint16_t)(snap->cpu.pc+i);
        unsigned bank=snap->mpr[address>>13],offset=address&0x1fffu;
        if (i) fputc(',',stderr);
        if (bank>=0x68u && bank<=0x87u)
            fprintf(stderr,"%02x",cd[(bank-0x68u)*8192u+offset]);
        else if (bank>=0xf8u && bank<=0xfbu)
            fprintf(stderr,"%02x",ram[offset]);
        else fputs("??",stderr);
    }
    fputc('\n',stderr);
}
/* Snapshot must reflect the live owner without advancing the machine. */
static void check_live_snapshot(const TheronV1NativeFrontend *s,
    const TheronV1SceneColdBusStorage *storage)
{
    uint8_t mask,status,mask_again,status_again;
    assert(!theron_v1_native_frontend_debug_cd_irq(NULL,&mask,&status));
    assert(!theron_v1_native_frontend_debug_cd_irq(s,NULL,&status));
    assert(theron_v1_native_frontend_debug_cd_irq(s,&mask,&status));
    assert(theron_v1_native_frontend_debug_cd_irq(s,&mask_again,&status_again));
    assert(mask==mask_again && status==status_again);
    TheronV1NativeVdcDebug vd,vd_again;
    assert(!theron_v1_native_frontend_debug_vdc_state(NULL,&vd));
    assert(!theron_v1_native_frontend_debug_vdc_state(s,NULL));
    assert(theron_v1_native_frontend_debug_vdc_state(s,&vd));
    assert(theron_v1_native_frontend_debug_vdc_state(s,&vd_again));
    assert(vd.control==vd_again.control && vd.status==vd_again.status &&
        vd.vblank_phase==vd_again.vblank_phase && vd.irq_asserted==vd_again.irq_asserted);
    TheronV1NativeCdEvent event;
    assert(!theron_v1_native_frontend_cd_events(NULL,&event,1));
    assert(!theron_v1_native_frontend_cd_events(s,NULL,1));
    assert(!theron_v1_native_frontend_cd_events(s,&event,0));
    TheronV1NativeCdDebug cd,cd_again;
    assert(!theron_v1_native_frontend_debug_cd_state(NULL,&cd));
    assert(!theron_v1_native_frontend_debug_cd_state(s,NULL));
    assert(theron_v1_native_frontend_debug_cd_state(s,&cd));
    assert(theron_v1_native_frontend_debug_cd_state(s,&cd_again));
    assert(cd.now==cd_again.now && cd.phase==cd_again.phase &&
        cd.req==cd_again.req && cd.ack==cd_again.ack &&
        cd.sector_pos==cd_again.sector_pos && cd.dma_enable==cd_again.dma_enable &&
        cd.write_pending==cd_again.write_pending && cd.irq_flags==cd_again.irq_flags);
    assert(cd.irq_mask==mask && cd.phase<=THERON_CD_MESSAGE);
    TheronV1NativeSnapshot snap;
    uint16_t pc=theron_v1_native_frontend_pc(s);
    uint64_t master=theron_v1_native_frontend_master(s);
    assert(theron_v1_native_frontend_snapshot(s,&snap));
    assert(snap.phase_valid && snap.cpu_valid && snap.cpu.pc==pc);
    assert(theron_v1_native_frontend_pc(s)==pc);
    assert(theron_v1_native_frontend_master(s)==master);
    uint8_t bytes[THERON_NATIVE_DEBUG_STACK_MAX+1]; memset(bytes,0xa5,sizeof bytes);
    assert(!theron_v1_native_frontend_debug_stack(s,bytes,0));
    assert(!theron_v1_native_frontend_debug_stack(s,bytes,sizeof bytes));
    assert(bytes[0]==0xa5);
    if (theron_v1_native_frontend_debug_stack(s,bytes,THERON_NATIVE_DEBUG_STACK_MAX)) {
        assert(snap.mpr[1]>=0xf8u && snap.mpr[1]<=0xfbu);
        for (unsigned i=0;i<THERON_NATIVE_DEBUG_STACK_MAX;i++)
            assert(bytes[i]==storage->main_ram[0x100u+(uint8_t)(snap.cpu.sp+1u+i)]);
    }
    assert(theron_v1_native_frontend_master(s)==master);
}
/* Exercise both flag branches against copies of the live source state.
 * The original session remains untouched. */
static void check_list_choice_paths(const TheronV1NativeSnapshot *snap,
    const TheronV1SceneColdBusStorage *storage,bool jp)
{
    uint8_t *main=malloc(storage->main_size), *cd=malloc(storage->cd_size);
    assert(main && cd);
    for (unsigned flags=0;flags<4;flags++) {
        memcpy(main,storage->main_ram,storage->main_size);
        memcpy(cd,storage->cd_ram,storage->cd_size);
        TheronV1SceneColdBusStorage copy=*storage;
        copy.main_ram=main; copy.cd_ram=cd;
        TheronV1SceneColdMappedBus bus;
        assert(theron_v1_scene_cold_bus_bind(&bus,&copy,snap->mpr,false));
        main[8]=(uint8_t)((main[8]&~0x50u) | ((flags&1u) ? 0x10u : 0u) |
            ((flags&2u) ? 0x40u : 0u));
        TheronV1ColdCpu cpu=snap->cpu;
        bool returned=false, read=false;
        unsigned i;
        for (i=0;i<32u;i++) {
            if (cpu.pc==(jp ? 0x5adbu : 0x5a59u)) {
                assert(cpu.a==((flags&2u) ? 1u : (flags&1u) ? 0u : 0xffu));
                returned=true;
            }
            if (cpu.pc==(jp ? 0x59fau : 0x5978u) ||
                cpu.pc==(jp ? 0x5b86u : 0x5b04u)) break;
            if (cpu.pc==(jp ? 0x5b74u : 0x5af2u)) read=true;
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        }
        assert(i<32u && returned);
        assert(read==((flags&3u)!=0u));
        assert(cpu.pc==(read ? (jp ? 0x5b86u : 0x5b04u) : (jp ? 0x59fau : 0x5978u)));
        if (read) {
            uint8_t sp=cpu.sp;
            assert(main[0x100u+(uint8_t)(sp+1u)]==(jp ? 0xedu : 0x6bu));
            assert(main[0x100u+(uint8_t)(sp+2u)]==(jp ? 0x5au : 0x5au));
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cpu.pc==(jp ? 0x5b87u : 0x5b05u) && cycles==2u);
        }
    }
    free(main); free(cd);
}
/* Probe both outcomes using the live source bytes and stack. Only the
 * condition flag is varied, so the game data remains unchanged. */
static void check_list_branch(const TheronV1NativeSnapshot *snap,
    const TheronV1SceneColdBusStorage *storage,bool jp,unsigned kind)
{
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,storage,snap->mpr,false));
    uint8_t mask=(kind==2u || kind==4u) ? 2u : 1u;
    for (unsigned set=0;set<2;set++) {
        TheronV1ColdCpu cpu=snap->cpu;
        cpu.p=(uint8_t)((cpu.p&~mask)|(set ? mask : 0u));
        TheronV1ColdCpu before=cpu;
        unsigned cycles=0;
        uint16_t target=kind==0u ? (uint16_t)(cpu.pc+(set ? 2u : 11u)) :
            kind==1u ? (uint16_t)(cpu.pc+(set ? 2u : 4u)) :
            kind==2u ? (set ? (uint16_t)(cpu.pc+2u) : (jp ? 0x5d86u : 0x5d04u)) :
            kind==3u ? (uint16_t)(cpu.pc+(set ? 2u : 6u)) :
            (uint16_t)(cpu.pc+(set ? 0x24u : 2u));
        unsigned expected_cycles=kind==4u ? (set ? 4u : 2u) : (set ? 2u : 4u);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==target && cycles==expected_cycles && cpu.p==before.p &&
            cpu.sp==before.sp && cpu.a==before.a && cpu.x==before.x && cpu.y==before.y);
    }
}
static void check_list_caller_guard(const TheronV1NativeSnapshot *snap,
    const TheronV1SceneColdBusStorage *storage,bool jp)
{
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,storage,snap->mpr,false));
    uint16_t caller=jp ? 0x5c59u : 0x5bd7u;
    unsigned bank=snap->mpr[caller>>13];
    assert(bank>=0x68u && bank<=0x87u);
    unsigned offset=(bank-0x68u)*8192u+(caller&0x1fffu);
    for (unsigned i=0;i<2;i++) {
        unsigned at=offset+(i ? 10u : 4u);
        storage->cd_ram[at]^=1u;
        TheronV1ColdCpu cpu=snap->cpu,before=cpu;
        unsigned cycles=123;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
        storage->cd_ram[at]^=1u;
        assert(r==THERON_LOADED_ENTRY_INVALID && cycles==123u && cpu.pc==before.pc &&
            cpu.sp==before.sp && cpu.p==before.p && cpu.a==before.a &&
            cpu.x==before.x && cpu.y==before.y);
    }
}
/* Corrupt each checked return word in an authentic live list caller chain.
 * The direct step uses a copied CPU and the byte is restored before resuming
 * the frontend, so the real session never consumes the corrupted frame. */
static void check_list_frame_guards(const TheronV1NativeSnapshot *snap,
    const TheronV1SceneColdBusStorage *storage,uint8_t *ram,bool jp,unsigned depth)
{
    TheronV1SceneColdMappedBus bus;
    assert(snap->mpr[1]==0xf8u && snap->mpr[2]==0x80u && snap->mpr[3]==0x68u);
    assert(theron_v1_scene_cold_bus_bind(&bus,storage,snap->mpr,false));
    const unsigned offsets[]={0u,2u,5u,7u,13u};
    const uint16_t expected_jp[]={0x5cb5u,0x5c56u,0x59e2u,0x578au,0x4315u};
    const uint16_t expected_us[]={0x5c33u,0x5bd4u,0x5960u,0x5710u,0x4315u};
    const uint16_t *expected=jp ? expected_jp : expected_us;
    for (unsigned i=0;i<sizeof offsets/sizeof offsets[0];i++) {
        unsigned pos=(unsigned)(uint8_t)(snap->cpu.sp+depth+offsets[i]+1u);
        uint16_t actual=(uint16_t)(ram[0x100u+pos] |
            ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8));
        assert(actual==expected[i]);
        for (unsigned byte=0;byte<2;byte++) {
            unsigned at=0x100u+(uint8_t)(pos+byte);
            uint8_t saved=ram[at];
            ram[at]^=1u;
            TheronV1ColdCpu cpu=snap->cpu,before=cpu;
            unsigned cycles=123u;
            TheronV1LoadedEntryResult result=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
            ram[at]=saved;
            assert(result==THERON_LOADED_ENTRY_INVALID && cycles==123u &&
                cpu.pc==before.pc && cpu.sp==before.sp && cpu.p==before.p &&
                cpu.a==before.a && cpu.x==before.x && cpu.y==before.y);
        }
    }
}
/* Check the resumed item stride's live caller chain without changing the session. */
static void check_advance_resumed_guard(const TheronV1NativeSnapshot *snap,
    const TheronV1SceneColdBusStorage *storage,uint8_t *ram,bool jp)
{
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,storage,snap->mpr,false));
    const unsigned offsets[]={0,2,4,8,13};
    const uint16_t expected_jp[]={0x54ee,0x5567,0x590d,0x579c,0x4315};
    const uint16_t expected_us[]={0x5474,0x54ed,0x5893,0x5722,0x4315};
    for (unsigned i=0;i<sizeof offsets/sizeof offsets[0];i++) {
        unsigned pos=(uint8_t)(snap->cpu.sp+offsets[i]+1u);
        uint16_t word=(uint16_t)(ram[0x100u+pos] | ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8));
        assert(word==(jp ? expected_jp : expected_us)[i]);
        for (unsigned j=0;j<2;j++) {
            unsigned at=0x100u+(uint8_t)(pos+j);
            ram[at]^=1u;
            TheronV1ColdCpu cpu=snap->cpu,before=cpu;
            unsigned cycles=123u;
            TheronV1LoadedEntryResult result=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
            ram[at]^=1u;
            assert(result==THERON_LOADED_ENTRY_INVALID && cycles==123u &&
                cpu.pc==before.pc && cpu.sp==before.sp && cpu.p==before.p &&
                cpu.a==before.a && cpu.x==before.x && cpu.y==before.y);
        }
    }
}
/* Optional diagnostic replay. The native clock is the number of completed
 * frontend FRAME returns. Publication at N affects subsequent guest reads;
 * it is not the Mednafen INPUT_Frame clock. */
typedef struct { unsigned frame,hold; uint8_t mask; } WorldReplayEvent;
typedef struct { WorldReplayEvent event[32]; unsigned count,end; } WorldReplay;
static bool world_replay_parse(const char *text,WorldReplay *out)
{
    static const struct { const char *name; uint8_t mask; } keys[]={
        {"run",THERON_PAD_RUN},{"i",THERON_PAD_I},{"ii",THERON_PAD_II},
        {"select",THERON_PAD_SELECT},{"up",THERON_PAD_UP},
        {"down",THERON_PAD_DOWN},{"left",THERON_PAD_LEFT},{"right",THERON_PAD_RIGHT}};
    memset(out,0,sizeof *out);
    if (!text || !*text) return false;
    if (!strcmp(text,"none")) return true;
    const char *p=text;
    while (*p) {
        const char *at=strchr(p,'@');
        if (!at || out->count==32) return false;
        uint8_t mask=0;
        for (size_t i=0;i<sizeof keys/sizeof keys[0];++i)
            if ((size_t)(at-p)==strlen(keys[i].name) &&
                !memcmp(p,keys[i].name,(size_t)(at-p))) mask=keys[i].mask;
        if (!mask || at[1]<'1' || at[1]>'9') return false;
        char *end=NULL;
        unsigned long frame=strtoul(at+1,&end,10),hold=1;
        if (*end==':') {
            if (end[1]<'1' || end[1]>'9') return false;
            hold=strtoul(end+1,&end,10);
        }
        if (!frame || !hold || frame>10000 || hold>10000-frame ||
            (out->count && frame<=out->event[out->count-1].frame) ||
            (*end && *end!=',')) return false;
        out->event[out->count++]=(WorldReplayEvent){(unsigned)frame,(unsigned)hold,mask};
        if (frame+hold>out->end) out->end=(unsigned)(frame+hold);
        if (!*end) break;
        p=end+1;
        if (!*p) return false;
    }
    return out->count!=0;
}
static uint8_t world_replay_held(const WorldReplay *r,unsigned frame)
{
    uint8_t held=0;
    for (unsigned i=0;i<r->count;++i)
        if (frame>=r->event[i].frame && frame-r->event[i].frame<r->event[i].hold)
            held|=r->event[i].mask;
    return held;
}
/* Inspect only the current mapped source bytes in the captured RAM image.
 * No bus reads are made here, so device acknowledgements cannot occur.
 * Sites are observations at a frontend step boundary, not a CPU instruction
 * trace. A step may execute more than one instruction. */
static int world_pose_chain_site(const TheronV1NativeSnapshot *snap,
    bool jp,const uint8_t *cd,size_t size)
{
    static const uint16_t pcs[]={0xc22e,0xc295,0xc297,0xc1fc};
    const uint8_t code[][7]={{0x20,jp?0x32:0x37,0x53},{0x86,0xb4},
        {0x84,0xb5},{0x73,0xb4,0x20,0x40,0x20,0x02,0x00}};
    const size_t lengths[]={3,2,2,7};
    if (!snap || !snap->cpu_valid || snap->irq_active || !cd ||
        snap->mpr[1]!=0xf8 || snap->mpr[2]!=0x68 || snap->mpr[6]!=0x6e)
        return -1;
    for (unsigned i=0;i<4;i++) {
        if (snap->cpu.pc!=pcs[i]) continue;
        size_t off=(0x6eu-0x68u)*8192u+(pcs[i]&8191u);
        if (off>size || lengths[i]>size-off ||
            memcmp(cd+off,code[i],lengths[i])) return -1;
        return (int)i;
    }
    return -1;
}

static void check_world_pose_chain_site(void)
{
    /* Exercise only the observer's guards, without executing guest code. */
    size_t size=65536u;
    uint8_t *cd=calloc(1,size);
    assert(cd);
    TheronV1NativeSnapshot snap={0};
    snap.cpu_valid=true; snap.mpr[1]=0xf8; snap.mpr[2]=0x68; snap.mpr[6]=0x6e;
    const uint16_t pcs[]={0xc22e,0xc295,0xc297,0xc1fc};
    const uint8_t code[][7]={{0x20,0x32,0x53},{0x86,0xb4},{0x84,0xb5},
        {0x73,0xb4,0x20,0x40,0x20,0x02,0x00}};
    const size_t lens[]={3,2,2,7};
    for (unsigned i=0;i<4;i++) {
        size_t off=6u*8192u+(pcs[i]&8191u);
        snap.cpu.pc=pcs[i]; memcpy(cd+off,code[i],lens[i]);
        assert(world_pose_chain_site(&snap,true,cd,size)==(int)i);
        if (i==0u) {
            assert(world_pose_chain_site(&snap,false,cd,size)==-1);
            cd[off+1u]=0x37u;
        }
        assert(world_pose_chain_site(&snap,false,cd,size)==(int)i);
        if (i==0u) cd[off+1u]=0x32u;
        assert(world_pose_chain_site(&snap,true,cd,off+lens[i]-1u)==-1);
        snap.irq_active=true;
        assert(world_pose_chain_site(&snap,true,cd,size)==-1);
        snap.irq_active=false; snap.mpr[6]=0x69;
        assert(world_pose_chain_site(&snap,true,cd,size)==-1);
        snap.mpr[6]=0x6e; cd[off]^=1u;
        assert(world_pose_chain_site(&snap,true,cd,size)==-1);
    }
    free(cd);
}

static void world_pose_chain_log(unsigned frame,int site,
    const TheronV1NativeSnapshot *snap,const uint8_t *ram)
{
    fprintf(stderr,"WORLD pose-chain frame=%u site=%d pc=%04x "
        "a=%02x x=%02x y=%02x p=%02x sp=%02x mpr=%02x,%02x,%02x,%02x,%02x,%02x,%02x,%02x "
        "ptr203a=%02x%02x cmd20bb=%02x staged20b4=%02x,%02x active2040=%02x,%02x stack=",
        frame,site,snap->cpu.pc,snap->cpu.a,snap->cpu.x,snap->cpu.y,snap->cpu.p,
        snap->cpu.sp,snap->mpr[0],snap->mpr[1],snap->mpr[2],snap->mpr[3],
        snap->mpr[4],snap->mpr[5],snap->mpr[6],snap->mpr[7],
        ram[0x3b],ram[0x3a],ram[0xbb],ram[0xb4],ram[0xb5],ram[0x40],ram[0x41]);
    for (unsigned i=1;i<=16;i++)
        fprintf(stderr,"%s%02x",i==1?"":",",ram[0x100u|(uint8_t)(snap->cpu.sp+i)]);
    bool has_c230=false,has_c27c=false,has_far=false;
    for (unsigned i=1;i<16;i++) {
        unsigned lo=(uint8_t)(snap->cpu.sp+i), hi=(uint8_t)(lo+1u);
        uint16_t word=(uint16_t)(ram[0x100u|lo]|((unsigned)ram[0x100u|hi]<<8));
        has_c230|=word==0xc230u; has_c27c|=word==0xc27cu;
        has_far|=word==0x4577u || word==0x457du;
    }
    fprintf(stderr," stack_words_c230=%u c27c=%u far=%u\n",
        has_c230,has_c27c,has_far);
}

typedef struct {
    uint8_t (*original)(void *,uint8_t);
    void *context;
    TheronV1ScenePhysicalPad *port;
    TheronV1NativeSnapshot before;
    unsigned frame,start,logged,last_frame;
    uint8_t last_mask,last_select;
    bool valid,have_last;
    /* Optional strict replay checks observe the selected physical nibble,
     * independently of the bounded diagnostic log. */
    const WorldReplay *verify_replay;
    uint32_t observed_events;
    unsigned verified_reads, mismatched_reads;
    bool chain_enabled;
    unsigned chain_pad_logged;
    uint8_t chain_last_held,chain_last_select;
} WorldPadTrace;
static uint8_t world_pad_sample(void *context,uint8_t held)
{
    WorldPadTrace *t=context;
    uint8_t actual=t->original ? t->original(t->context,held) : held;
    uint8_t select=t->port ? t->port->select : 0;
    uint8_t nibble=(uint8_t)(~((select&1u) ? actual>>4 : actual)&15u);
    if (t->verify_replay && t->frame>=t->start) {
        uint8_t selected=(select&1u) ? 0xf0u : 0x0fu;
        uint8_t expected=world_replay_held(t->verify_replay,t->frame);
        ++t->verified_reads;
        if ((actual&selected)!=(expected&selected)) {
            if (!t->mismatched_reads)
                fprintf(stderr,"WORLD replay mismatch frame=%u select=%u "
                    "actual=%02x expected=%02x\n",t->frame,select,actual,expected);
            ++t->mismatched_reads;
        } else {
            for (unsigned i=0;i<t->verify_replay->count;i++) {
                const WorldReplayEvent *e=&t->verify_replay->event[i];
                if (t->frame>=e->frame && t->frame-e->frame<e->hold &&
                    (e->mask&selected) && (actual&e->mask)==e->mask)
                    t->observed_events|=UINT32_C(1)<<i;
            }
        }
    }
    if (t->chain_enabled && t->frame>=t->start && t->chain_pad_logged<16u &&
        (!t->chain_pad_logged || t->chain_last_held!=actual ||
         t->chain_last_select!=select)) {
        fprintf(stderr,"WORLD pose-chain-pad frame=%u held=%02x sel=%u index=%u "
            "prior_valid=%u prior_pc=%04x prior_bank=%02x\n",
            t->frame,actual,select,t->port?t->port->read_index:0,t->valid,
            t->valid?t->before.cpu.pc:0,t->valid?t->before.mpr[6]:0);
        ++t->chain_pad_logged;
        t->chain_last_held=actual; t->chain_last_select=select;
    }
    if (t->frame>=t->start && t->logged<256 &&
        (!t->have_last || t->last_frame!=t->frame || t->last_mask!=actual ||
         t->last_select!=select)) {
        fprintf(stderr,"WORLD pad-sample native_frame=%u held=%02x sel=%u index=%u nibble=%x "
            "prior_step_valid=%u prior_step_pc=%04x prior_step_mpr=%02x,%02x,%02x,%02x,%02x,%02x,%02x,%02x\n",
            t->frame,actual,select,t->port?t->port->read_index:0,nibble,
            t->valid,t->valid?t->before.cpu.pc:0,
            t->before.mpr[0],t->before.mpr[1],t->before.mpr[2],t->before.mpr[3],
            t->before.mpr[4],t->before.mpr[5],t->before.mpr[6],t->before.mpr[7]);
        ++t->logged;
        t->have_last=true; t->last_frame=t->frame; t->last_mask=actual; t->last_select=select;
    }
    return actual;
}
#ifdef THERON_ZIP_STAGE_PROBE
#include "theron_v1_native_jp_zip.h"
#include "theron_v1_native_zip.h"
static TheronV1NativeJpZip stage_jp_zip;
static TheronV1NativeZip stage_us_zip;
static void close_stage_zips(void)
{
    theron_v1_native_jp_zip_close(&stage_jp_zip);
    theron_v1_native_zip_close(&stage_us_zip);
}
#endif
#ifdef THERON_ZIP_STAGE_PROBE
extern const char *theron_native_build_sha256(void);
extern unsigned theron_native_build_schema(void);
#endif

int main(int argc,char **argv)
{
#ifdef THERON_ZIP_STAGE_PROBE
    if (argc==2 && !strcmp(argv[1],"--build-provenance")) {
        printf("{\"schema\":%u,\"sha256\":\"%s\"}\n",
            theron_native_build_schema(),theron_native_build_sha256());
        return 0;
    }
    /* Reuse the same source-ordered assertions with the actual archive
     * transport. All projections remain in memory until frontend close. */
    if(argc!=2 && argc!=3) return 2;
    bool zip_jp=!strcmp(argv[1],"jp");
    if(!zip_jp && strcmp(argv[1],"us")) return 2;
    const char *archive=argc==3 ? argv[2] :
        getenv(zip_jp ? "FIRESTAFF_THERON_JP_ZIP" : "FIRESTAFF_THERON_US_ZIP");
    if(!archive || !archive[0] ||
        (zip_jp && !getenv("FIRESTAFF_THERON_SYSCARD3_RAW"))) return 77;
    assert(zip_jp ? theron_v1_native_jp_zip_open(archive,&stage_jp_zip) :
                    theron_v1_native_zip_open_us(archive,&stage_us_zip));
    assert(!atexit(close_stage_zips));
    size_t n2=zip_jp ? stage_jp_zip.size02 : stage_us_zip.size02;
    size_t n19=zip_jp ? stage_jp_zip.size19 : stage_us_zip.size19;
    uint8_t *t2=malloc(n2),*t19=malloc(n19);
    assert(t2 && t19);
    memcpy(t2,zip_jp ? stage_jp_zip.track02 : stage_us_zip.track02,n2);
    memcpy(t19,zip_jp ? stage_jp_zip.track19 : stage_us_zip.track19,n19);
    TheronV1CdToc toc=zip_jp ? stage_jp_zip.toc : stage_us_zip.toc;
    char *zip_args[]={"native-zip-stage",NULL,
        zip_jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_ISO,
        NULL,zip_jp ? THERON_V1_TRACK19_JP_REV1_RAW_MD5 : "51b40a17b92a30339957ba564aa0015c",NULL};
    argv=zip_args; argc=6;
#else
    assert(argc==6);
    size_t n2,n19;
    uint8_t *t2=load(argv[1],&n2),*t19=load(argv[3],&n19);
    TheronV1CdToc toc={0}; FILE *f=fopen(argv[5],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count<=99);
    for (unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
#endif
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    Theron_V1_Viewport vp={0}; vp.initialized=1;
    vp.fb.data=malloc(1); assert(vp.fb.data);
    vp.fb.w=vp.fb.h=vp.fb.stride=1;
    TheronV1NativeFrontendConfig c={
        .track02=t2,.track19=t19,.size02=n2,.size19=n19,
        .md5_02=argv[2],.md5_19=argv[4],.toc=&toc,
        .storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,io_read,io_write,NULL},
        .viewport=&vp,.audio_rate=44100,.direct_start=true,.mouse=true,
        .debug_loaded_trace=getenv("FIRESTAFF_THERON_WORLD_DIAGNOSTICS")!=NULL
    };
#ifdef THERON_ZIP_STAGE_PROBE
    bool post_4a1b=getenv("FIRESTAFF_THERON_VERIFY_POST_4A1B")!=NULL;
    size_t post_4a1b_index=0;
    uint8_t post_4a1b_stream[4]={0};
    bool stage_record=false,stage_stream=false,font_bind=false,small_font_bind=false;
    bool list_service=false,panel_write=false,panel_probe=false,key_edges=false;
    bool pointer_short=getenv("FIRESTAFF_THERON_VERIFY_POINTER_SHORT_STAGE")!=NULL;
    bool pointer_stage=pointer_short;
    bool record_path=true,initializer_probe=true,run_stage=true;
    bool mapped_stream=getenv("FIRESTAFF_THERON_VERIFY_MAPPED_STREAM")!=NULL;
    bool idle_long=false,idle_extended=false,idle_stage=false;
    const char *corrupt_pad=NULL,*corrupt_stage=NULL;
#else
    bool post_4a1b=false;
    bool stage_record=getenv("FIRESTAFF_THERON_VERIFY_STAGE_RECORD")!=NULL;
    bool stage_stream=stage_record || getenv("FIRESTAFF_THERON_VERIFY_STAGE_STREAM")!=NULL;
    bool font_bind=getenv("FIRESTAFF_THERON_VERIFY_JP_FONT_BIND")!=NULL;
    bool small_font_bind=getenv("FIRESTAFF_THERON_VERIFY_JP_SMALL_FONT")!=NULL;
    bool list_service=getenv("FIRESTAFF_THERON_VERIFY_LIST_SERVICE")!=NULL;
    bool panel_write=getenv("FIRESTAFF_THERON_VERIFY_PANEL_WRITE")!=NULL;
    bool panel_probe=panel_write || getenv("FIRESTAFF_THERON_VERIFY_PANEL_STAGE")!=NULL;
    bool key_edges=getenv("FIRESTAFF_THERON_VERIFY_KEY_EDGES")!=NULL;
    bool pointer_short=getenv("FIRESTAFF_THERON_VERIFY_POINTER_SHORT_STAGE")!=NULL;
    bool pointer_stage=pointer_short || getenv("FIRESTAFF_THERON_VERIFY_POINTER_STAGE")!=NULL;
    bool mapped_stream=false;
    bool record_path=post_4a1b || getenv("FIRESTAFF_THERON_VERIFY_RECORD_PATH")!=NULL;
    bool initializer_probe=record_path || getenv("FIRESTAFF_THERON_VERIFY_STAGE_INITIALIZER")!=NULL;
    bool run_stage=key_edges || pointer_stage || initializer_probe ||
        getenv("FIRESTAFF_THERON_VERIFY_RUN_STAGE")!=NULL;
    bool idle_long=getenv("FIRESTAFF_THERON_VERIFY_IDLE_LONG")!=NULL;
    bool idle_extended=idle_long || getenv("FIRESTAFF_THERON_VERIFY_IDLE_EXTENDED")!=NULL;
    bool idle_stage=idle_extended || getenv("FIRESTAFF_THERON_VERIFY_IDLE_STAGE")!=NULL;
    const char *corrupt_pad=getenv("FIRESTAFF_THERON_VERIFY_PAD_CORRUPTION");
    const char *corrupt_stage=getenv("FIRESTAFF_THERON_VERIFY_STAGE_CORRUPTION");
#endif
    if (stage_stream || font_bind || small_font_bind || list_service || panel_probe || run_stage || idle_stage || corrupt_pad || corrupt_stage ||
        getenv("FIRESTAFF_THERON_WORLD_PROBE") ||
        getenv("FIRESTAFF_THERON_NATIVE_TITLE_PPM") ||
        getenv("FIRESTAFF_THERON_NATIVE_FRAME_PPM")) c.mouse=false;
    bool jp=!strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN);
    uint8_t *font_card=NULL;
    if ((jp && (stage_stream || run_stage || idle_stage)) || initializer_probe || font_bind || small_font_bind || (list_service && jp) || panel_probe ||
        getenv("FIRESTAFF_THERON_WORLD_PROBE")) {
        const char *card=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
        const char *world=getenv("FIRESTAFF_THERON_WORLD_PROBE");
        bool world_script=world && !strcmp(world,"script");
        if (!jp && !panel_probe && !world_script && !initializer_probe) return 77;
#ifndef THERON_ZIP_STAGE_PROBE
        if (!card) return 77;
#endif
        if (card) {
            size_t size=0;
            font_card=load(card,&size);
            assert(size==262656u);
            c.jp_font=font_card+512u+0x10000u;
            c.jp_font_size=THERON_V1_JP_FONT_BYTES;
            if (stage_stream || run_stage || idle_stage || initializer_probe || small_font_bind || list_service || panel_probe || getenv("FIRESTAFF_THERON_WORLD_PROBE")) {
                c.jp_font_small=font_card+512u+0x30000u;
                c.jp_font_small_size=THERON_V1_JP_SMALL_FONT_BYTES;
        }
        }
    }
#ifdef THERON_ZIP_STAGE_PROBE
    if (jp) {
        c.jp_audio13=stage_jp_zip.audio13; c.jp_size13=stage_jp_zip.size13;
        c.jp_audio17=stage_jp_zip.audio17; c.jp_size17=stage_jp_zip.size17;
        c.jp_zip_path=archive;
    } else {
        c.ccd_bytes=stage_us_zip.ccd; c.ccd_size=stage_us_zip.ccd_size;
        c.img_bytes=stage_us_zip.img; c.img_size=stage_us_zip.img_size;
        c.subchannel=stage_us_zip.sub; c.subchannel_size=stage_us_zip.sub_size;
    }
#else
    if (jp) c.cue=getenv("FIRESTAFF_THERON_JP_CUE");
    else {
        c.ccd=getenv("FIRESTAFF_THERON_US_CCD"); c.img=getenv("FIRESTAFF_THERON_US_IMG");
        if (c.ccd) assert(theron_v1_cd_toc_resolve_us_clonecd(c.ccd,&toc));
    }
#endif
    TheronV1NativeFrontendConfig invalid=c; invalid.md5_02="invalid";
    assert(!theron_v1_native_frontend_open(&invalid));
    uint8_t invalid_subchannel=0;
    invalid=c; invalid.jp_font=&invalid_subchannel; invalid.jp_font_size=1;
    assert(!theron_v1_native_frontend_open(&invalid));
    invalid=c; invalid.jp_font_small=&invalid_subchannel; invalid.jp_font_small_size=1;
    assert(!theron_v1_native_frontend_open(&invalid));
    invalid=c; invalid.subchannel=&invalid_subchannel; invalid.subchannel_size=1;
    assert(!theron_v1_native_frontend_open(&invalid));
    invalid.subchannel_size=0;
    assert(!theron_v1_native_frontend_open(&invalid));
    uint8_t *subchannel=NULL;
#ifndef THERON_ZIP_STAGE_PROBE
    const char *subpath=getenv("FIRESTAFF_THERON_US_SUB_RAW");
    if (!jp && subpath) {
        subchannel=load(subpath,&c.subchannel_size);
        c.subchannel=subchannel;
    }
#endif
    /* Optional authentic US save regression. The original BRAM image is
     * the only supplied game state; the CPU starts from power-on. */
    const bool verify_recursive=getenv("FIRESTAFF_THERON_VERIFY_RECURSIVE_STREAM")!=NULL;
    if (verify_recursive) {
        const char *path=getenv("FIRESTAFF_THERON_BRAM_RESTART_US");
        FILE *fixture=path ? fopen(path,"rb") : NULL;
        if (jp || !fixture) {
            if (fixture) fclose(fixture);
            free(subchannel); free(font_card); free(vp.fb.data);
            free(ram); free(cd); free(t2); free(t19);
            return 77;
        }
        size_t n=fread(backup,1,sizeof backup,fixture);
        int extra=fgetc(fixture);
        fclose(fixture);
        /* Require the populated first DMS-SG.001 record used by this test. */
        static const uint8_t name[]={0,0x0b,'D','M','S','-','S','G','.','0','0','1'};
        if (n!=sizeof backup || extra!=EOF ||
            !theron_v1_native_bram_game_valid(backup) ||
            memcmp(backup+20u,name,sizeof name) || !backup[32u]) {
            fprintf(stderr,"FAIL: recursive stream requires a populated US BRAM fixture\n");
            free(subchannel); free(font_card); free(vp.fb.data);
            free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        c.mouse=false;
    }
    bool title_click=getenv("FIRESTAFF_THERON_VERIFY_TITLE_CLICK")!=NULL;
    if (title_click) c.mouse=false;
    TheronV1NativeFrontend *s=theron_v1_native_frontend_open(&c); assert(s);
    if (title_click) {
        unsigned steps=0;
        while (!theron_v1_native_frontend_game_started(s) && steps++<50000000u) {
            TheronV1NativeFrontendResult r=theron_v1_native_frontend_step(s,200);
            assert(r!=THERON_FRONTEND_ERROR && r!=THERON_FRONTEND_BOUNDARY);
            if (r==THERON_FRONTEND_FRAME || r==THERON_FRONTEND_AUDIO) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
            }
            if (r==THERON_FRONTEND_FRAME)
                assert(theron_v1_native_frontend_next_frame(s));
        }
        assert(theron_v1_native_frontend_game_started(s));
        assert(!theron_v1_native_frontend_gameplay_ready(s));
        TheronV1ScenePhysicalPad *port=theron_v1_native_frontend_port(s);
        assert(port);
        port->select=0; port->read_index=0; port->held=0;
        uint8_t value=0;
        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,true,true));
        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,false,true));
        assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&value) && value==0x37);
        assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&value) && value==0x3f);
        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,true,true));
        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,false,true));
        assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&value) && value==0x3d);
        assert(theron_v1_native_frontend_pointer_button(s,-1,-1,false,true,true));
        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,true,false));
        assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&value) && value==0x3f);
        theron_v1_native_frontend_close(s);
        free(subchannel); free(font_card); free(vp.fb.data);
        free(ram); free(cd); free(t2); free(t19);
        puts("PASS: title click matches held pad mapping");
        return 0;
    }
    if (verify_recursive) {
        unsigned frames=0,steps=0;
        bool passed=false;
        while (steps++<600000000u && frames<1500u) {
            if (theron_v1_native_frontend_pc(s)==0x581bu) {
                TheronV1NativeSnapshot snap={0};
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                unsigned sp=snap.cpu.sp;
                if (snap.mpr[2]==0x80 && snap.mpr[3]==0x68 &&
                    ram[0x100u+((sp+3u)&255u)]==0xe3u &&
                    ram[0x100u+((sp+4u)&255u)]==0x57u) {
                    uint8_t test_ram[8192];
                    uint8_t *test_cd=malloc(262144);
                    assert(test_cd);
                    for (unsigned k=0;k<5;k++) {
                        memcpy(test_ram,ram,sizeof test_ram);
                        memcpy(test_cd,cd,262144);
                        TheronV1SceneColdBusStorage storage=c.storage;
                        storage.main_ram=test_ram; storage.cd_ram=test_cd;
                        TheronV1SceneColdMappedBus bus={0};
                        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,snap.mpr,false));
                        if (k<3u) {
                            const unsigned offsets[]={3u,5u,9u};
                            test_ram[0x100u+((sp+offsets[k])&255u)]^=1u;
                        } else if (k==3u) test_cd[24u*8192u+0x181bu]^=1u;
                        TheronV1ColdCpu cpu=snap.cpu;
                        unsigned cycles=0;
                        TheronV1LoadedEntryResult result=theron_v1_native_loaded_entry_step(
                            &bus,&cpu,&cycles);
                        assert(k==4u ? result==THERON_LOADED_ENTRY_STEP && cycles==2u &&
                            cpu.pc==0x581du : result==THERON_LOADED_ENTRY_INVALID && !cycles);
                    }
                    free(test_cd);
                    passed=true;
                    break;
                }
            }
            TheronV1NativeFrontendResult r=theron_v1_native_frontend_step(s,200);
            if (r==THERON_FRONTEND_AUDIO || r==THERON_FRONTEND_FRAME) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
            }
            if (r==THERON_FRONTEND_FRAME) {
                ++frames;
                uint8_t held=0;
                if (frames>=240u && frames<480u) held|=THERON_PAD_RUN;
                if ((frames>=660u && frames<900u) ||
                    (frames>=1020u && frames<1260u)) held|=THERON_PAD_I;
                for (unsigned n=0;n<16;n++)
                    if (frames>=1500u+120u*n && frames<1560u+120u*n)
                        held|=THERON_PAD_I;
                assert(theron_v1_native_frontend_pad(s,held,true));
                assert(theron_v1_native_frontend_next_frame(s));
            } else if (r!=THERON_FRONTEND_STEP && r!=THERON_FRONTEND_AUDIO) {
                fprintf(stderr,"FAIL: recursive stream result=%d pc=%04x frame=%u\n",
                    r,theron_v1_native_frontend_pc(s),frames);
                break;
            }
        }
        fprintf(stderr,"%s: authentic recursive stream guard\n",passed ? "PASS" : "FAIL");
        theron_v1_native_frontend_close(s);
        free(subchannel); free(font_card); free(vp.fb.data);
        free(ram); free(cd); free(t2); free(t19);
        return passed ? 0 : 1;
    }

    TheronV1NativeTraceEntry empty_trace={.cpu.pc=0xffff};
    assert(!theron_v1_native_frontend_debug_trace(s,&empty_trace,1));
    assert(empty_trace.cpu.pc==0xffff);
    assert(!theron_v1_native_frontend_set_debug_trace(NULL,true));
    assert(theron_v1_native_frontend_set_debug_trace(s,false));
    assert(theron_v1_native_frontend_set_debug_trace(s,true));
    assert(theron_v1_native_frontend_set_debug_trace(s,c.debug_loaded_trace));
    assert(!theron_v1_native_frontend_debug_trace(s,&empty_trace,1));
    assert(empty_trace.cpu.pc==0xffff);

    check_live_snapshot(s,&c.storage);
    /* Firmware owns a standard pad until handoff, even with mouse
     * selected. Complete title taps survive until their actual nibble
     * read, and a held key remains held after its pending make is spent. */
    {
        TheronV1ScenePhysicalPad *p=theron_v1_native_frontend_port(s);
        assert(p && !p->mouse_clock);
        TheronV1ScenePhysicalPad saved=*p;
        uint8_t value;
        p->select=0; p->read_index=0;
        assert(theron_v1_native_frontend_key_make(s,42,THERON_PAD_RUN));
        theron_v1_native_frontend_key_release(s,42);
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x37);
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x3f);
        assert(!theron_v1_native_frontend_mouse_button(s,false,true,true));
        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,true,true));
        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,false,true));
        p->select=1;
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x3f);
        p->select=0;
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x37);
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x3f);
        assert(theron_v1_native_frontend_pad(s,THERON_PAD_RUN,true));
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x37);
        assert(theron_v1_native_frontend_key_make(s,43,THERON_PAD_I));
        assert(theron_v1_native_frontend_pad(s,0,false));
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x3f);
        assert(theron_v1_native_frontend_pad(s,0,true));
        assert(!theron_v1_native_frontend_key_make(NULL,100,THERON_PAD_I));
        assert(!theron_v1_native_frontend_key_make(s,100,0));
        /* Duplicate host makes cannot re-arm a consumed button. */
        assert(theron_v1_native_frontend_key_make(s,100,THERON_PAD_I));
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x3e);
        assert(theron_v1_native_frontend_key_make(s,100,THERON_PAD_I));
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x3f);
        theron_v1_native_frontend_key_release(s,100);
        /* Capacity exhaustion must leave the guest input latch untouched. */
        for(unsigned i=0;i<32u;i++)
            assert(theron_v1_native_frontend_key_make(s,200u+i,THERON_PAD_I));
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x3e);
        assert(!theron_v1_native_frontend_key_make(s,999,THERON_PAD_II));
        assert(theron_v1_scene_physical_pad_read(p,0x1ff000u,&value) && value==0x3f);
        for(unsigned i=0;i<32u;i++) theron_v1_native_frontend_key_release(s,200u+i);
        *p=saved;
    }
    free(subchannel);
    if (stage_stream) {
        /* Follow the selected stage's live stream call, including the
         * VBlank wait and the RAM dispatch. The saved pointer is data. */
        static const uint16_t path[]={0x5732,0x5747,0x574c,0x49bb,0x49e1,
            0x49e7,0x49bd,0x49ce,0x4f5e,0x313f,0x35f6,
            0x385f,0x3861,0xe036,0x3864,0x3866,0x3868,0x361c,0x361e,
            0x3692,0x3695,0x3698,0x369b,0x369e,0x3621,0x3622,0x3142};
        const size_t path_count=stage_record ? sizeof path/sizeof path[0] : 11u;
        size_t index=0;
        unsigned frames=0,game_frames=0,steps=0;
        TheronV1NativeFrontendResult result=THERON_FRONTEND_STEP;
        while (steps++<50000000u && frames<850u && index<path_count) {
            if (theron_v1_native_frontend_pc(s)==path[index]) {
                TheronV1NativeSnapshot snap={0};
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                if (snap.mpr[2]==(index<3 ? 0x82 : 0x80) &&
                    snap.mpr[3]==(index<3 ? 0x68 : 0x81)) ++index;
            }
            if (index==path_count) break;
            result=theron_v1_native_frontend_step(s,200);
            assert(result!=THERON_FRONTEND_BOUNDARY && result!=THERON_FRONTEND_ERROR);
            if (result==THERON_FRONTEND_AUDIO || result==THERON_FRONTEND_FRAME) {
                if (result==THERON_FRONTEND_FRAME) {
                    ++frames;
                    if (theron_v1_native_frontend_game_started(s)) ++game_frames;
                }
                uint8_t held=game_frames && game_frames<=240u ? THERON_PAD_RUN :
                    game_frames>270u && (game_frames-271u)%60u<20u ? THERON_PAD_I : 0;
                assert(theron_v1_native_frontend_pad(s,held,true));
                if (result==THERON_FRONTEND_AUDIO) {
                    int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                    assert(theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX));
                } else {
                    int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                    while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
                    assert(theron_v1_native_frontend_next_frame(s));
                }
                result=THERON_FRONTEND_STEP;
            }
        }
        if (index<path_count)
            fprintf(stderr,"Stage stream milestone %zu pc=%04x\n",index,
                theron_v1_native_frontend_pc(s));
        assert(index==path_count);
        TheronV1NativeSnapshot snap={0};
        assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
        assert(snap.mpr[4]==0x69 && snap.mpr[5]==0x6a && snap.mpr[6]==0x6b);
        if (stage_record) {
            /* The AD_READ return restores the VDC coordinates before
             * returning through the live stage dispatcher. */
            assert(snap.cpu.pc==0x3142 && snap.cpu.sp==0xf1 &&
                snap.cpu.a==0xa0 && snap.cpu.x==0 && snap.cpu.y==0 &&
                snap.cpu.p==0x80 && snap.mpr[3]==0x81);
            static const uint8_t stack[]={0x80,0x00,0x17,0x31,0x64,0x4f,
                0xd0,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d};
            for (unsigned i=0;i<sizeof stack;i++)
                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+i+1u)]==stack[i]);
        } else {
            assert(snap.cpu.pc==0x35f6 && snap.cpu.x==0x0e);
            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x41 &&
                ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x31);
            static const uint8_t code[]={0xad,0x01,0x30,0x8d,0xcc,0x37};
            assert(!memcmp(ram+0x15f6,code,sizeof code));
        }
        theron_v1_native_frontend_close(s);
        free(vp.fb.data); free(ram); free(cd); free(t2); free(t19); free(font_card);
        return 0;
    }
    if (list_service) {
        /* Follow the actual selected-record caller through the pad wait and
         * list arithmetic. The endpoint must retain both live JSR frames. */
        const uint16_t path[]={
            jp ? 0x57a6u : 0x572cu, jp ? 0x5788u : 0x570eu,
            jp ? 0x599eu : 0x591cu, jp ? 0x5d32u : 0x5cb0u,
            0xe063u, jp ? 0x59a7u : 0x5925u,
            jp ? 0x57c5u : 0x574bu, jp ? 0x59aau : 0x5928u,
            jp ? 0x5d7au : 0x5cf8u
        };
        size_t index=0;
        unsigned frames=0,game_frames=0,steps=0;
        while (steps++<50000000u && frames<450u && index<sizeof path/sizeof path[0]) {
            if (theron_v1_native_frontend_pc(s)==path[index]) ++index;
            if (index==sizeof path/sizeof path[0]) break;
            TheronV1NativeFrontendResult result=theron_v1_native_frontend_step(s,200);
            assert(result!=THERON_FRONTEND_BOUNDARY && result!=THERON_FRONTEND_ERROR);
            if (result==THERON_FRONTEND_AUDIO || result==THERON_FRONTEND_FRAME) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
            }
            if (result==THERON_FRONTEND_FRAME) {
                ++frames;
                if (theron_v1_native_frontend_game_started(s)) ++game_frames;
                uint8_t held=game_frames && game_frames<=240u ? THERON_PAD_RUN :
                    game_frames>270u && (game_frames-271u)%60u<20u ? THERON_PAD_I : 0;
                assert(theron_v1_native_frontend_pad(s,held,true));
                assert(theron_v1_native_frontend_next_frame(s));
            }
        }
        if (index!=sizeof path/sizeof path[0])
            fprintf(stderr,"List service milestone %zu/%zu pc=%04x\n",
                index,sizeof path/sizeof path[0],theron_v1_native_frontend_pc(s));
        assert(index==sizeof path/sizeof path[0]);
        TheronV1NativeSnapshot snap={0};
        assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
        assert(snap.mpr[2]==0x80u && snap.mpr[3]==0x68u);
        uint8_t sp=snap.cpu.sp;
        uint16_t inner=(uint16_t)(ram[0x100u+(uint8_t)(sp+1u)] |
            ((uint16_t)ram[0x100u+(uint8_t)(sp+2u)]<<8));
        uint16_t outer=(uint16_t)(ram[0x100u+(uint8_t)(sp+3u)] |
            ((uint16_t)ram[0x100u+(uint8_t)(sp+4u)]<<8));
        assert(inner==(jp ? 0x59d4u : 0x5952u) && outer==(jp ? 0x578au : 0x5710u));
        uint8_t saved_fields[4];
        memcpy(saved_fields,ram+0x18u,sizeof saved_fields);
        /* The selected record dispatches through the live type-specific call. */
        steps=0;
        while (theron_v1_native_frontend_pc(s)!=(jp ? 0x5b86u : 0x5b04u) && steps++<1000u) {
            TheronV1NativeFrontendResult result=theron_v1_native_frontend_step(s,200);
            assert(result==THERON_FRONTEND_STEP);
        }
        assert(theron_v1_native_frontend_pc(s)==(jp ? 0x5b86u : 0x5b04u));
        assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
        sp=snap.cpu.sp;
        uint16_t dispatch=(uint16_t)(ram[0x100u+(uint8_t)(sp+1u)] |
            ((uint16_t)ram[0x100u+(uint8_t)(sp+2u)]<<8));
        inner=(uint16_t)(ram[0x100u+(uint8_t)(sp+7u)] |
            ((uint16_t)ram[0x100u+(uint8_t)(sp+8u)]<<8));
        outer=(uint16_t)(ram[0x100u+(uint8_t)(sp+9u)] |
            ((uint16_t)ram[0x100u+(uint8_t)(sp+10u)]<<8));
        assert(dispatch==(jp ? 0x5d97u : 0x5d15u));
        assert(inner==(jp ? 0x59d4u : 0x5952u) && outer==(jp ? 0x578au : 0x5710u));
        steps=0;
        bool byte_branch=false,carry_branch=false,loop_branch=false;
        while (theron_v1_native_frontend_pc(s)!=(jp ? 0x59d5u : 0x5953u) && steps++<10000u) {
            uint16_t pc=theron_v1_native_frontend_pc(s),expected=0;
            if (pc==(jp ? 0x5dceu : 0x5d4cu)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                check_list_branch(&snap,&c.storage,jp,0); byte_branch=true;
            }
            if (pc==(jp ? 0x5da3u : 0x5d21u) || pc==(jp ? 0x5daau : 0x5d28u)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                if (pc==(jp ? 0x5da3u : 0x5d21u)) {
                    check_list_branch(&snap,&c.storage,jp,1); carry_branch=true;
                    expected=(uint16_t)(pc+((snap.cpu.p&1u) ? 2u : 4u));
                } else {
                    check_list_branch(&snap,&c.storage,jp,2); loop_branch=true;
                    bool done=(snap.cpu.p&2u)!=0;
                    expected=done ? (uint16_t)(pc+2u) : (jp ? 0x5d86u : 0x5d04u);
                }
            }
            TheronV1NativeFrontendResult result=theron_v1_native_frontend_step(s,200);
            assert(result==THERON_FRONTEND_STEP);
            /* Clock debt may drain before the next instruction executes. */
            uint16_t after=theron_v1_native_frontend_pc(s);
            if (expected && after!=pc) assert(after==expected);
        }
        assert(byte_branch && carry_branch && loop_branch);
        assert(theron_v1_native_frontend_pc(s)==(jp ? 0x59d5u : 0x5953u));
        assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
        sp=snap.cpu.sp;
        outer=(uint16_t)(ram[0x100u+(uint8_t)(sp+1u)] |
            ((uint16_t)ram[0x100u+(uint8_t)(sp+2u)]<<8));
        assert(outer==(jp ? 0x578au : 0x5710u));
        assert(memcmp(saved_fields,ram+0x18u,sizeof saved_fields)==0);
        const uint16_t continuation[]={jp ? 0x5c32u : 0x5bb0u,
            jp ? 0x5b74u : 0x5af2u, jp ? 0x5df3u : 0x5d71u,
            jp ? 0x5c68u : 0x5be6u};
        size_t next=0;
        bool dispatch_branch=false,field_branch=false,caller_guard=false;
        for (steps=0;steps<30000u && next<sizeof continuation/sizeof continuation[0];steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==continuation[next]) ++next;
            if (next==sizeof continuation/sizeof continuation[0]) break;
            if (pc==(jp ? 0x5b74u : 0x5af2u) && !caller_guard) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                check_list_caller_guard(&snap,&c.storage,jp); caller_guard=true;
            }
            if (pc==(jp ? 0x59dau : 0x5958u) || pc==(jp ? 0x5c35u : 0x5bb3u)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                bool dispatch_test=pc==(jp ? 0x59dau : 0x5958u);
                check_list_branch(&snap,&c.storage,jp,dispatch_test ? 3u : 4u);
                if (dispatch_test) dispatch_branch=true; else field_branch=true;
            }
            assert(theron_v1_native_frontend_step(s,200)==THERON_FRONTEND_STEP);
        }
        if (next!=sizeof continuation/sizeof continuation[0])
            fprintf(stderr,"List continuation %zu/%zu pc=%04x\n",next,
                sizeof continuation/sizeof continuation[0],theron_v1_native_frontend_pc(s));
        assert(next==sizeof continuation/sizeof continuation[0] && dispatch_branch && field_branch && caller_guard);
        assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
        sp=snap.cpu.sp;
        inner=(uint16_t)(ram[0x100u+(uint8_t)(sp+4u)] |
            ((uint16_t)ram[0x100u+(uint8_t)(sp+5u)]<<8));
        outer=(uint16_t)(ram[0x100u+(uint8_t)(sp+6u)] |
            ((uint16_t)ram[0x100u+(uint8_t)(sp+7u)]<<8));
        assert(inner==(jp ? 0x59e2u : 0x5960u) && outer==(jp ? 0x578au : 0x5710u));
        uint8_t restored_hi=ram[0x100u+(uint8_t)(sp+1u)];
        uint8_t restored_lo=ram[0x100u+(uint8_t)(sp+2u)];
        uint8_t field_value=0;
        bool stored=false,restored=false;
        for (steps=0;steps<30000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==(jp ? 0x5c6cu : 0x5beau)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                field_value=snap.cpu.a; stored=true;
            }
            if (pc==(jp ? 0x5c75u : 0x5bf3u)) {
                unsigned field=jp ? 0x5ca3u : 0x5c21u;
                assert(stored && ram[0x1au]==restored_lo && ram[0x1bu]==restored_hi &&
                    cd[(0x80u-0x68u)*8192u+(field&0x1fffu)]==field_value);
                restored=true; break;
            }
            assert(theron_v1_native_frontend_step(s,200)==THERON_FRONTEND_STEP);
        }
        assert(restored);
        uint8_t fields[4]={0};
        bool copying=false,copied=false;
        unsigned cd_bank=(0x80u-0x68u)*8192u;
        for (steps=0;steps<30000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==(jp ? 0x5c77u : 0x5bf5u) && !copying) {
                unsigned field=jp ? 0x5ca2u : 0x5c20u;
                memcpy(fields,cd+cd_bank+(field&0x1fffu),sizeof fields);
                copying=true;
            }
            if (copying && pc==(jp ? 0x5c54u : 0x5bd2u)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.x==4u && snap.cpu.y==0u && (snap.cpu.p&0x82u)==2u);
                assert(!memcmp(cd+cd_bank+(0x4f8bu&0x1fffu),fields,sizeof fields));
                assert(cd[cd_bank+(0x4fd1u&0x1fffu)]==0u);
                copied=true; break;
            }
            assert(theron_v1_native_frontend_step(s,200)==THERON_FRONTEND_STEP);
        }
        assert(copied);
        bool service=false;
        for (steps=0;steps<30000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==(jp ? 0x53e8u : 0x536eu)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                sp=snap.cpu.sp;
                uint16_t call=(uint16_t)(ram[0x100u+(uint8_t)(sp+1u)] |
                    ((uint16_t)ram[0x100u+(uint8_t)(sp+2u)]<<8));
                uint16_t parent=(uint16_t)(ram[0x100u+(uint8_t)(sp+3u)] |
                    ((uint16_t)ram[0x100u+(uint8_t)(sp+4u)]<<8));
                unsigned operand=jp ? 0x5ca6u : 0x5c24u;
                assert(snap.cpu.a==0xefu && call==(jp ? 0x5cb5u : 0x5c33u) &&
                    parent==(jp ? 0x5c56u : 0x5bd4u) &&
                    cd[cd_bank+(operand&0x1fffu)]==0xefu);
                service=true; break;
            }
            assert(theron_v1_native_frontend_step(s,200)==THERON_FRONTEND_STEP);
        }
        assert(service);
        bool nested=false;
        unsigned checked_frames=0;
        const uint16_t guard_pc[]={jp ? 0x53e8u : 0x536eu,
            jp ? 0x5498u : 0x541eu, jp ? 0x5483u : 0x5409u,
            jp ? 0x550cu : 0x5492u, jp ? 0x5251u : 0x5213u,
            jp ? 0x5462u : 0x53e8u};
        const unsigned guard_depth[]={0u,7u,5u,6u,8u,0u};
        for (steps=0;steps<30000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            for (unsigned i=0;i<sizeof guard_pc/sizeof guard_pc[0];i++) {
                if (pc==guard_pc[i] && !(checked_frames&(1u<<i))) {
                    assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                    check_list_frame_guards(&snap,&c.storage,ram,jp,guard_depth[i]);
                    checked_frames|=1u<<i;
                }
            }
            if (pc==(jp ? 0x5471u : 0x53f7u)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==0xeau && snap.cpu.a==(jp ? 0x83u : 0x43u) &&
                    snap.cpu.x==(jp ? 0x0cu : 0x06u) && snap.cpu.y==0 &&
                    snap.cpu.p==(jp ? 0x42u : 0x02u));
                const uint8_t expected_jp[]={0xb5,0x5c,0x56,0x5c,0x00,0xe2,0x59};
                const uint8_t expected_us[]={0x33,0x5c,0xd4,0x5b,0x00,0x60,0x59};
                const uint8_t *expected=jp ? expected_jp : expected_us;
                for (unsigned i=0;i<sizeof expected_jp;i++)
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+i)]==expected[i]);
                nested=true; break;
            }
            assert(theron_v1_native_frontend_step(s,200)==THERON_FRONTEND_STEP);
        }
        assert(nested && checked_frames==0x3fu);
        bool streamed=false, graphics_call=false;
        for (steps=0;steps<100000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==(jp ? 0x5d0au : 0x5c88u) && !streamed) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==0xe8u && snap.cpu.p==1u && snap.cpu.x==0u &&
                    snap.cpu.a==(jp ? 0x0cu : 0x06u) && snap.cpu.y==(jp ? 0x18u : 0x0cu));
                assert(cd[cd_bank+((jp ? 0x5d00u : 0x5c7eu)&0x1fffu)]==0x2du);
                streamed=true;
            }
            if (pc==(jp ? 0x54b3u : 0x5439u)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==0xe9u && snap.cpu.a==1u &&
                    snap.cpu.x==(jp ? 0x0cu : 0x06u) && snap.cpu.y==0u &&
                    snap.cpu.p==(jp ? 0x01u : 0x40u));
                const uint8_t expected_jp[]={0xe5,0x5c,0x30,0x56,0x5c,0x00,0xe2,0x59};
                const uint8_t expected_us[]={0x63,0x5c,0x30,0xd4,0x5b,0x00,0x60,0x59};
                const uint8_t *expected=jp ? expected_jp : expected_us;
                for (unsigned i=0;i<sizeof expected_jp;i++)
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+i)]==expected[i]);
                graphics_call=true; break;
            }
            assert(theron_v1_native_frontend_step(s,200)==THERON_FRONTEND_STEP);
        }
        assert(streamed && graphics_call);
        bool record=false, delay=false, vdc=false;
        for (steps=0;steps<100000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==(jp ? 0x54edu : 0x5473u) && !record) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==0xe9u && snap.cpu.p==(jp ? 0x00u : 0x40u) &&
                    snap.cpu.a==(jp ? 0x02u : 0x01u) && snap.cpu.x==(jp ? 0x0cu : 0x06u) &&
                    snap.cpu.y==(jp ? 0x02u : 0x01u));
                record=true;
            }
            if (pc==(jp ? 0x54f4u : 0x547au) && !delay) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==0xe7u && snap.cpu.p==0u && snap.cpu.a==0x2au &&
                    snap.cpu.x==(jp ? 0x0cu : 0x06u) && snap.cpu.y==(jp ? 0x02u : 0x01u));
                delay=true;
            }
            if (pc==(jp ? 0x551au : 0x54a0u)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==0xe2u && snap.cpu.p==0x80u && snap.cpu.a==0x2au &&
                    snap.cpu.x==(jp ? 0x0cu : 0x06u) && snap.cpu.y==0u);
                const uint8_t expected_jp[]={0x02,0x55,0x0c,0xf5,0x54,0x0c,0x02,0xe5,0x5c};
                const uint8_t expected_us[]={0x88,0x54,0x06,0x7b,0x54,0x06,0x01,0x63,0x5c};
                const uint8_t *expected=jp ? expected_jp : expected_us;
                for (unsigned i=0;i<sizeof expected_jp;i++)
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+i)]==expected[i]);
                vdc=true; break;
            }
            assert(theron_v1_native_frontend_step(s,200)==THERON_FRONTEND_STEP);
        }
        assert(record && delay && vdc);
        bool upload=false, uploaded=false;
        for (steps=0;steps<100000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==(jp ? 0x53d8u : 0x535eu) && !upload) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                TheronV1SceneColdMappedBus bus;
                uint8_t lo,hi;
                assert(theron_v1_scene_cold_bus_bind(&bus,&c.storage,snap.mpr,false));
                assert(theron_v1_scene_cold_bus_read(&bus,0x2004,&lo) &&
                    theron_v1_scene_cold_bus_read(&bus,0x2005,&hi));
                uint16_t source=(uint16_t)(lo|((uint16_t)hi<<8));
                vdc_upload_size=2u*(snap.cpu.x ? snap.cpu.x : 256u);
                assert(vdc_upload_size<=sizeof expected_vdc_upload);
                for (unsigned i=0;i<vdc_upload_size;i++)
                    assert(theron_v1_scene_cold_bus_read(&bus,
                        (uint16_t)(source+(uint8_t)(snap.cpu.y+i)),&expected_vdc_upload[i]));
                /* The live frontend routes VDC writes directly to its device.
                 * Probe the same owner with a copied CPU and the live source
                 * bus so the test callback can observe each data-port write. */
                TheronV1ColdCpu probe=snap.cpu;
                vdc_upload_count=0; capture_vdc_upload=true;
                unsigned instructions=0;
                while (probe.pc!=(jp ? 0x5506u : 0x548cu) && instructions++<1024u) {
                    unsigned cycles=0;
                    assert(theron_v1_native_loaded_entry_step(&bus,&probe,&cycles)==THERON_LOADED_ENTRY_STEP);
                }
                capture_vdc_upload=false;
                assert(instructions<1024u && vdc_upload_count==vdc_upload_size);
                upload=true;
            }
            if (pc==(jp ? 0x5506u : 0x548cu)) {
                if (!upload || vdc_upload_count!=vdc_upload_size)
                    fprintf(stderr,"VDC upload observed=%u writes=%u expected=%u\n",
                        upload,vdc_upload_count,vdc_upload_size);
                assert(upload && vdc_upload_count==vdc_upload_size);
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==0xe4u && snap.cpu.p==2u && snap.cpu.x==0u &&
                    snap.cpu.a==(jp ? 0xe7u : 0xe6u) && snap.cpu.y==(jp ? 0x18u : 0x0cu));
                uploaded=true; break;
            }
            assert(theron_v1_native_frontend_step(s,200)==THERON_FRONTEND_STEP);
        }
        assert(uploaded);
        bool toggle_result=false;
        for (steps=0;steps<5000000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==(jp ? 0x5ca7u : 0x5964u)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==(jp ? 0xebu : 0xf1u) &&
                    snap.cpu.p==(jp ? 0x41u : 0x01u) && snap.cpu.a==1u &&
                    snap.cpu.x==(jp ? 0x0cu : 0x06u) && snap.cpu.y==5u);
                const uint8_t expected_jp[]={0x9a,0x5c,0x10,0x5d,0xe5,0x59,0x8a,0x57,0x60,0x12};
                const uint8_t expected_us[]={0x10,0x57,0x60,0x12,0x27,0x8a,0x15,0x43};
                const uint8_t *expected=jp ? expected_jp : expected_us;
                unsigned length=jp ? sizeof expected_jp : sizeof expected_us;
                for (unsigned i=0;i<length;i++)
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+i)]==expected[i]);
                toggle_result=true; break;
            }
            step_list_probe(s,&game_frames);
        }
        if (!toggle_result) fprintf(stderr,"Toggle probe exhausted pc=%04x frames=%u\n",
            theron_v1_native_frontend_pc(s),game_frames);
        assert(toggle_result);
        bool dispatch_reached=false;
        for (steps=0;steps<5000000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==(jp ? 0x5cd1u : 0x5a56u)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==(jp ? 0xebu : 0xf1u) &&
                    snap.cpu.p==(jp ? 0x00u : 0x03u) && snap.cpu.a==(jp ? 0x67u : 0x00u) &&
                    snap.cpu.x==(jp ? 0x0cu : 0x06u) && snap.cpu.y==(jp ? 0x02u : 0x01u));
                const uint8_t expected_jp[]={0x9a,0x5c,0x10,0x5d,0xe5,0x59,0x8a,0x57,0x60,0x12};
                const uint8_t expected_us[]={0x10,0x57,0x60,0x12};
                const uint8_t *expected=jp ? expected_jp : expected_us;
                unsigned length=jp ? sizeof expected_jp : sizeof expected_us;
                for (unsigned i=0;i<length;i++)
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+i)]==expected[i]);
                dispatch_reached=true; break;
            }
            step_list_probe(s,&game_frames);
        }
        if (!dispatch_reached) fprintf(stderr,"Dispatch probe exhausted pc=%04x frames=%u\n",
            theron_v1_native_frontend_pc(s),game_frames);
        assert(dispatch_reached);
        bool next_dispatch=false;
        for (steps=0;steps<5000000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==(jp ? 0x5ad8u : 0x5a56u)) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==0xf1u && snap.cpu.p==(jp ? 0x43u : 0x03u) &&
                    snap.cpu.a==0u && snap.cpu.x==(jp ? 0x0cu : 0x06u) && snap.cpu.y==1u);
                const uint8_t expected_jp[]={0x8a,0x57,0x60,0x12,0x27,0x8a,0x15,0x43};
                const uint8_t expected_us[]={0x10,0x57,0x60,0x12,0x27,0x8a,0x15,0x43};
                const uint8_t *expected=jp ? expected_jp : expected_us;
                for (unsigned i=0;i<sizeof expected_jp;i++)
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+i)]==expected[i]);
                next_dispatch=true; break;
            }
            step_list_probe(s,&game_frames);
        }
        assert(next_dispatch);
        bool flag_test=false, flag_return=false, skipped=false;
        for (steps=0;steps<5000000u;steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==(jp ? 0x5b9du : 0x5b1bu) && !flag_test) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.sp==0xefu && (ram[8]&0x50u)==0u);
                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==(jp ? 0xdau : 0x58u));
                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x5au);
                check_list_choice_paths(&snap,&c.storage,jp);
                flag_test=true;
            }
            if (pc==(jp ? 0x5adbu : 0x5a59u) && !flag_return) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert(snap.cpu.a==0xffu && snap.cpu.sp==0xf1u);
                flag_return=true;
            }
            if (pc==(jp ? 0x59fau : 0x5978u)) { skipped=true; break; }
            step_list_probe(s,&game_frames);
        }
        assert(flag_test && flag_return && skipped);
        const uint16_t selected_path[]={jp ? 0x5a6du : 0x59ebu,
            jp ? 0x5a95u : 0x5a13u, jp ? 0x5aaeu : 0x5a2cu,
            jp ? 0x5b86u : 0x5b04u, jp ? 0x5ab5u : 0x5a33u,
            jp ? 0x5a7au : 0x59f8u};
        unsigned selected_index=0;
        for (steps=0;steps<5000000u && selected_index<sizeof selected_path/sizeof selected_path[0];steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==selected_path[selected_index]) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                const uint8_t expected_sp[]={0xf1,0xef,0xeb,0xe9,0xed,0xf1};
                const uint8_t expected_p_jp[]={0x40,0x43,0x41,0x41,0x80,0x81};
                const uint8_t expected_p_us[]={0x00,0x03,0x01,0x01,0x80,0x81};
                const uint8_t expected_a[]={0x30,0x00,0x60,0x60,0x00,0xff};
                const uint8_t expected_y[]={0x00,0x01,0x01,0x01,0xa5,0xa5};
                const uint8_t stack_jp[][6]={{0x8a,0x57},{0x79,0x5a},
                    {0x9d,0x5a,0x60,0xa5},{0xb0,0x5a,0x9d,0x5a,0x60,0xa5},
                    {0xac,0x5a,0x79,0x5a},{0x8a,0x57}};
                const uint8_t stack_us[][6]={{0x10,0x57},{0xf7,0x59},
                    {0x1b,0x5a,0x60,0xa5},{0x2e,0x5a,0x1b,0x5a,0x60,0xa5},
                    {0x2a,0x5a,0xf7,0x59},{0x10,0x57}};
                const unsigned stack_size[]={2,2,4,6,4,2};
                assert(snap.mpr[2]==0x80u && snap.mpr[3]==0x68u &&
                    snap.cpu.sp==expected_sp[selected_index] &&
                    snap.cpu.p==(jp ? expected_p_jp[selected_index] : expected_p_us[selected_index]) &&
                    snap.cpu.a==expected_a[selected_index] &&
                    snap.cpu.x==(selected_index>=4u ? 0x60u : jp ? 0x0cu : 0x06u) &&
                    snap.cpu.y==expected_y[selected_index]);
                for (unsigned j=0;j<stack_size[selected_index];j++)
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+j)]==
                        (jp ? stack_jp : stack_us)[selected_index][j]);
                ++selected_index;
                if (selected_index==sizeof selected_path/sizeof selected_path[0]) break;
            }
            step_list_probe(s,&game_frames);
        }
        assert(selected_index==sizeof selected_path/sizeof selected_path[0]);
        const uint16_t path85[]={jp ? 0x578bu : 0x5711u,
            jp ? 0x57b9u : 0x573fu, jp ? 0x57f8u : 0x577eu,
            jp ? 0x58dcu : 0x5862u, jp ? 0x553fu : 0x54c5u,
            jp ? 0x582cu : 0x57b2u, jp ? 0x590bu : 0x5891u,
            jp ? 0x555du : 0x54e3u, jp ? 0x54b3u : 0x5439u,
            jp ? 0x54a7u : 0x542du, jp ? 0x54efu : 0x5475u,
            jp ? 0x54f4u : 0x547au, jp ? 0x54fcu : 0x5482u,
            jp ? 0x551au : 0x54a0u, jp ? 0x53d8u : 0x535eu, jp ? 0x550cu : 0x5492u,
            jp ? 0x5251u : 0x5213u, 0x4316u, jp ? 0x7e39u : 0x7e37u,
            jp ? 0x7cfeu : 0x7cfcu};
        unsigned k85=0;
        for (steps=0;steps<50000000u && k85<sizeof path85/sizeof path85[0];steps++) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==path85[k85]) {
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                if (k85==10) {
                    assert(snap.mpr[2]==0x80u && snap.mpr[3]==0x68u &&
                        snap.cpu.sp==0xecu && snap.cpu.p==0x80u && snap.cpu.a==0x90u &&
                        snap.cpu.x==0x1eu && snap.cpu.y==0x0bu);
                    const uint8_t expected_jp[]={0x67,0x55,0x0d,0x59};
                    const uint8_t expected_us[]={0xed,0x54,0x93,0x58};
                    for (unsigned j=0;j<4;j++)
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+j)]==
                            (jp ? expected_jp : expected_us)[j]);
                    ++k85;
                    step_list_probe(s,&game_frames);
                    continue;
                }
                if (k85>=16) {
                    const uint16_t jp_words[][5]={{0x5518,0x550a,0x54f5,0x0b1e,0x5567},
                        {0x42bc,0x429c,0x4d60,0,0},
                        {0x432a,0xba6c,0x42bc,0x429c,0x4d60},
                        {0x7e3e,0x432a,0xba6c,0x42bc,0x429c}};
                    const uint16_t us_words[][5]={{0x549e,0x5490,0x547b,0x0b1e,0x54ed},
                        {0x42bc,0x429c,0x4d60,0,0},
                        {0x432a,0xba6c,0x42bc,0x429c,0x4d60},
                        {0x7e3c,0x432a,0xba6c,0x42bc,0x429c}};
                    unsigned n=k85-16u;
                    const uint16_t *words=jp ? jp_words[n] : us_words[n];
                    assert(snap.mpr[2]==0x80u && snap.mpr[3]==(n>=2 ? 0x81u : 0x68u));
                    if (n>=2) assert(snap.mpr[4]==0x69u);
                    if (n==3) assert(snap.cpu.sp==0xf3u && snap.cpu.p==2u &&
                        snap.cpu.a==0u && snap.cpu.x==0u && snap.cpu.y==2u);
                    unsigned count=n==1 ? 3u : 5u;
                    for (unsigned j=0;j<count;j++) {
                        unsigned pos=(uint8_t)(snap.cpu.sp+1u+2u*j);
                        uint16_t word=(uint16_t)(ram[0x100u+pos] |
                            ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8));
                        assert(word==words[j]);
                    }
                    ++k85;
                    if (k85==sizeof path85/sizeof path85[0]) break;
                    step_list_probe(s,&game_frames);
                    continue;
                }
                if (k85>=13) {
                    assert(snap.mpr[2]==0x80u && snap.mpr[3]==0x68u);
                    const uint8_t expected_jp[][11]={{0x02,0x55,0x1e,0xf5,0x54,0x1e,0x0b,0x67,0x55,0x0d,0x59},
                        {0x05,0x55,0x1e,0xf5,0x54,0x1e,0x0b,0x67,0x55,0x0d,0x59},
                        {0x0a,0x55,0xf5,0x54,0x1e,0x0b,0x67,0x55,0x0d,0x59}};
                    const uint8_t expected_us[][11]={{0x88,0x54,0x1e,0x7b,0x54,0x1e,0x0b,0xed,0x54,0x93,0x58},
                        {0x8b,0x54,0x1e,0x7b,0x54,0x1e,0x0b,0xed,0x54,0x93,0x58},
                        {0x90,0x54,0x7b,0x54,0x1e,0x0b,0xed,0x54,0x93,0x58}};
                    assert(snap.cpu.sp==(k85==15 ? 0xe6u : 0xe5u));
                    if (k85==15)
                        assert(snap.cpu.p==0u && snap.cpu.a==0x1eu &&
                            snap.cpu.x==0u && snap.cpu.y==0x3cu);
                    for (unsigned j=0;j<(k85==15 ? 10u : 11u);j++)
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+j)]==
                            (jp ? expected_jp : expected_us)[k85-13u][j]);
                    ++k85;
                    if (k85==sizeof path85/sizeof path85[0]) break;
                    step_list_probe(s,&game_frames);
                    continue;
                }
                if (k85>=11) {
                    assert(snap.mpr[2]==0x80u && snap.mpr[3]==0x68u &&
                        snap.cpu.sp==(k85==11 ? 0xeau : 0xe8u) && snap.cpu.p==0u &&
                        snap.cpu.a==0x90u && snap.cpu.x==0x1eu && snap.cpu.y==0x0bu);
                    const uint8_t expected_jp[]={0xf5,0x54,0x1e,0x0b,0x67,0x55,0x0d,0x59};
                    const uint8_t expected_us[]={0x7b,0x54,0x1e,0x0b,0xed,0x54,0x93,0x58};
                    const uint8_t *expected=(jp ? expected_jp : expected_us)+(k85==11 ? 2 : 0);
                    unsigned count=k85==11 ? 6u : 8u;
                    for (unsigned j=0;j<count;j++)
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+j)]==expected[j]);
                    ++k85;
                    if (k85==sizeof path85/sizeof path85[0]) break;
                    step_list_probe(s,&game_frames);
                    continue;
                }
                const uint8_t expected_sp[]={0xf3,0xf2,0xf2,0xf0,0xee,0xf0,0xf0,0xee,0xec,0xea,0xec};
                const uint8_t expected_p[]={0x81,0x81,0,0,0,0,0,0,0,0,0x80};
                const uint8_t expected_a[]={0xff,0xff,0x60,0x60,0x60,1,0x60,0x60,0x60,0x0b,0x90};
                const uint8_t expected_x[]={0x60,0xff,0x60,0x0e,0x0e,5,0x10,0x10,1,0x1e,0x1e};
                const uint8_t expected_y[]={0xa5,0xa5,1,1,1,1,1,1,1,0x0b,0x0b};
                const uint8_t stack_jp[][4]={{0x60,0x12},{0x95,0x57,0xff,0x27},
                    {0x9c,0x57,0xff,0x27},{0x60,0xcb,0x9c,0x57},
                    {0xde,0x58,0x60,0xcb},{0x60,0xcb,0x9c,0x57},
                    {0x60,0xcd,0x9c,0x57},{0x0d,0x59,0x60,0xcd},
                    {0x67,0x55,0x0d,0x59},{0xee,0x54,0x67,0x55},{0x67,0x55,0x0d,0x59}};
                const uint8_t stack_us[][4]={{0x60,0x12},{0x1b,0x57,0xff,0x27},
                    {0x22,0x57,0xff,0x27},{0x60,0xcb,0x22,0x57},
                    {0x64,0x58,0x60,0xcb},{0x60,0xcb,0x22,0x57},
                    {0x60,0xcd,0x22,0x57},{0x93,0x58,0x60,0xcd},
                    {0xed,0x54,0x93,0x58},{0x74,0x54,0xed,0x54},{0xed,0x54,0x93,0x58}};
                assert(snap.mpr[2]==0x80u && snap.mpr[3]==0x68u &&
                    snap.cpu.sp==expected_sp[k85] && snap.cpu.p==expected_p[k85] &&
                    snap.cpu.a==expected_a[k85] && snap.cpu.x==expected_x[k85] &&
                    snap.cpu.y==expected_y[k85]);
                for (unsigned j=0;j<(k85==0 ? 2u : 4u);j++)
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+j)]==
                        (jp ? stack_jp : stack_us)[k85][j]);
                if (k85==9) check_advance_resumed_guard(&snap,&c.storage,ram,jp);
                ++k85;
                if (k85==sizeof path85/sizeof path85[0]) break;
            }
            step_list_probe(s,&game_frames);
        }
        assert(k85==sizeof path85/sizeof path85[0]);
        theron_v1_native_frontend_close(s);
        free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
        return 0;
    }
    if (small_font_bind) {
        unsigned frames=0,game_frames=0,steps=0,ordinal=0,dest=0;
        bool entered=false,checked=false;
        TheronV1NativeFrontendResult result=THERON_FRONTEND_STEP;
        while (steps++<50000000u && frames<380u && !checked) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (!entered && pc==0xf1c5u) {
                ordinal=ram[0xf8u]|((unsigned)ram[0xf9u]<<8);
                dest=ram[0xfau]|((unsigned)ram[0xfbu]<<8);
                assert(ordinal<THERON_V1_JP_FONT_GLYPHS && dest+32u<=0x10000u);
                entered=true;
            } else if (entered && pc==0xf1c8u) {
                TheronV1NativeSnapshot snap={0};
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                assert((ram[0xfau]|((unsigned)ram[0xfbu]<<8))==dest+24u);
                const uint8_t *input=c.jp_font_small+ordinal*THERON_V1_JP_SMALL_FONT_STRIDE;
                for (unsigned i=0;i<32u;i++) {
                    uint8_t expected=0;
                    if (i<24u) {
                        unsigned j=(i/4u)*3u, part=i%4u;
                        expected=part==0 ? input[j] : part==1 ? (input[j+1u]&0xf0u) :
                            part==2 ? (uint8_t)((input[j+1u]<<4)|(input[j+2u]>>4)) :
                            (uint8_t)(input[j+2u]<<4);
                    }
                    unsigned address=dest+i,bank=snap.mpr[address>>13],offset=address&0x1fffu;
                    uint8_t actual;
                    if (bank>=0x68u && bank<=0x87u) actual=cd[(bank-0x68u)*8192u+offset];
                    else { assert(bank>=0xf8u && bank<=0xfbu); actual=ram[offset]; }
                    assert(actual==expected);
                }
                checked=true; break;
            }
            result=theron_v1_native_frontend_step(s,200);
            assert(result!=THERON_FRONTEND_BOUNDARY && result!=THERON_FRONTEND_ERROR);
            if (result==THERON_FRONTEND_AUDIO || result==THERON_FRONTEND_FRAME) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
            }
            if (result==THERON_FRONTEND_FRAME) {
                ++frames;
                if (theron_v1_native_frontend_game_started(s)) ++game_frames;
                uint8_t held=game_frames && game_frames<=240 ? THERON_PAD_RUN :
                    game_frames>270 && (game_frames-271)%60<20 ? THERON_PAD_I : 0;
                assert(theron_v1_native_frontend_pad(s,held,true));
                assert(theron_v1_native_frontend_next_frame(s));
            }
        }
        assert(checked);
        theron_v1_native_frontend_close(s);
        free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
        return 0;
    }
    if (font_bind) {
        const uint16_t path[]={0xf12c,0xf1ba,0xf1c8,0xf1e2,0x52ff};
        size_t index=0;
        unsigned frames=0,game_frames=0,steps=0;
        TheronV1NativeFrontendResult result=THERON_FRONTEND_STEP;
        while (steps++<50000000u && frames<360u && index<sizeof path/sizeof path[0]) {
            if (theron_v1_native_frontend_pc(s)==path[index] &&
                ++index==sizeof path/sizeof path[0]) break;
            result=theron_v1_native_frontend_step(s,200);
            assert(result!=THERON_FRONTEND_BOUNDARY && result!=THERON_FRONTEND_ERROR);
            if (result==THERON_FRONTEND_AUDIO || result==THERON_FRONTEND_FRAME) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
            }
            if (result==THERON_FRONTEND_FRAME) {
                ++frames;
                if (theron_v1_native_frontend_game_started(s)) ++game_frames;
                uint8_t held=game_frames && game_frames<=240 ? THERON_PAD_RUN :
                    game_frames>270 && (game_frames-271)%60<20 ? THERON_PAD_I : 0;
                assert(theron_v1_native_frontend_pad(s,held,true));
                assert(theron_v1_native_frontend_next_frame(s));
                result=THERON_FRONTEND_STEP;
            }
        }
        assert(index==sizeof path/sizeof path[0]);
        TheronV1NativeSnapshot snap={0};
        assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
        assert(snap.cpu.pc==0x52ffu && snap.mpr[3]==0x68u &&
            snap.mpr[4]==0x69u && snap.mpr[5]==0x6au && snap.mpr[6]==0x6bu);
        unsigned ordinal=ram[0xf8u]|((unsigned)ram[0xf9u]<<8);
        unsigned dest=ram[0xfau]|((unsigned)ram[0xfbu]<<8);
        assert(ordinal<THERON_V1_JP_FONT_GLYPHS && dest+32u<=0x10000u);
        for (unsigned i=0;i<32u;i++) {
            unsigned address=dest+i, bank=snap.mpr[address>>13], offset=address&0x1fffu;
            uint8_t actual;
            if (bank>=0x68u && bank<=0x87u) actual=cd[(bank-0x68u)*8192u+offset];
            else { assert(bank>=0xf8u && bank<=0xfbu); actual=ram[offset]; }
            assert(actual==c.jp_font[ordinal*32u+i]);
        }
        /* Follow the returned glyph into the caller's geometry setup. */
        const uint16_t post[]={0x52ff,0x5303,0x5318,0x5305,0x5307,0x533e,
            0x5377,0x53b2,0x534f,0x527d,0x52c6,0x5285,0x529b,0x529e,0x52a3,
            0x5669,0x52a6,0x52a7,0x52a0,0x52a9,0x5251,0x5104,0x505d};
        size_t post_index=0;
        for (unsigned n=0;n<1000000u && post_index<sizeof post/sizeof post[0];n++) {
            if (theron_v1_native_frontend_pc(s)==post[post_index]) {
                ++post_index;
                if (post_index==sizeof post/sizeof post[0]) break;
            }
            result=theron_v1_native_frontend_step(s,200);
            assert(result==THERON_FRONTEND_STEP);
        }
        assert(post_index==sizeof post/sizeof post[0]);
        theron_v1_native_frontend_close(s);
        free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
        return 0;
    }
    /* Optional private title export. The normal live frontend owns all pixels.
     * This mode is never enabled by the test suite. */
    const char *title_path=getenv("FIRESTAFF_THERON_NATIVE_TITLE_PPM");
    const char *frame_path=getenv("FIRESTAFF_THERON_NATIVE_FRAME_PPM");
    assert(!title_path || !frame_path);
    if (frame_path) title_path=frame_path;
    if (title_path) {
        assert(*title_path && !run_stage && !idle_stage && !corrupt_pad && !corrupt_stage && !c.mouse);
        const char *stage=getenv("FIRESTAFF_THERON_NATIVE_TITLE_STAGE");
        assert(!stage || !strcmp(stage,"title") || !strcmp(stage,"selected"));
        bool selected=frame_path || (stage && !strcmp(stage,"selected"));
        unsigned target=selected ? 301u : 270u;
        if (frame_path) {
            const char *number=getenv("FIRESTAFF_THERON_NATIVE_FRAME");
            assert(!stage && number && *number);
            char *end=NULL;
            unsigned long value=strtoul(number,&end,10);
            assert(end && !*end && value>=1u && value<=450u);
            target=(unsigned)value;
        }
        unsigned frames=0,game_frames=0,steps=0;
        while (steps++<50000000u && frames<target) {
            TheronV1NativeFrontendResult result=theron_v1_native_frontend_step(s,200);
            if (result==THERON_FRONTEND_AUDIO || result==THERON_FRONTEND_FRAME) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
            }
            if (result==THERON_FRONTEND_FRAME) {
                ++frames;
                if (theron_v1_native_frontend_game_started(s)) ++game_frames;
                if (frames==target) break;
                uint8_t held=game_frames && game_frames<=240u ? THERON_PAD_RUN : 0;
                if (selected && game_frames>270u && (game_frames-271u)%60u<20u)
                    held=THERON_PAD_I;
                assert(theron_v1_native_frontend_pad(s,held,true));
                assert(theron_v1_native_frontend_next_frame(s));
            } else if (frame_path && result==THERON_FRONTEND_BOUNDARY) {
                fprintf(stderr,"Native frame capture stopped at frame=%u pc=%04x\n",
                    frames,theron_v1_native_frontend_pc(s));
                theron_v1_native_frontend_close(s);
                free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
                return 1;
            } else assert(result==THERON_FRONTEND_STEP || result==THERON_FRONTEND_AUDIO);
        }
        const uint32_t *raster=NULL;
        size_t raster_stride=0;
        unsigned raster_width=0,raster_height=0;
        assert(frames==target && theron_v1_native_frontend_debug_active_raster(s,
            &raster,&raster_stride,&raster_width,&raster_height));
        assert(raster_width==256 && raster_height==240 && raster_stride>=raster_width);
        FILE *out=fopen(title_path,"wbx"); assert(out);
        assert(fprintf(out,"P6\n%u %u\n255\n",raster_width,raster_height)>0);
        for (unsigned y=0;y<raster_height;y++) for (unsigned x=0;x<raster_width;x++) {
            uint32_t color=raster[(size_t)y*raster_stride+x];
            uint8_t rgb[3]={(uint8_t)(color>>16),(uint8_t)(color>>8),(uint8_t)color};
            assert(fwrite(rgb,1,3,out)==3);
        }
        assert(!fclose(out));
        if (frame_path) {
            size_t size=strlen(frame_path)+sizeof ".receipt";
            char *path=malloc(size); assert(path);
            assert(snprintf(path,size,"%s.receipt",frame_path)>0);
            FILE *receipt=fopen(path,"wbx"); assert(receipt);
            assert(fprintf(receipt,"FIRESTAFF_THERON_NATIVE_FRAME_RECEIPT_V1\n"
                "region=%s\nnative_frame=%u\ngame_frame=%u\n"
                "input_profile=run240_then_accept20_every60\n",
                jp ? "JP" : "US",frames,game_frames)>0);
            assert(!fclose(receipt)); free(path);
        }
        fprintf(stderr,"native frame export: frame=%u game_frame=%u\n",frames,game_frames);
        theron_v1_native_frontend_close(s);
        free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
        return 0;
    }
    if (corrupt_pad) {
        /* Corrupt only the live RAM copy after authenticated boot. The
         * source media remains untouched. Both regional signatures and
         * the wait helper must reject a changed byte before execution. */
        assert(!strcmp(corrupt_pad,"6e40") || !strcmp(corrupt_pad,"7550"));
        unsigned address=(unsigned)strtoul(corrupt_pad,NULL,16);
        bool corrupted=false;
        unsigned frames=0,game_frames=0,steps=0,after=0;
        TheronV1NativeFrontendResult result=THERON_FRONTEND_STEP;
        while (steps++<50000000u && frames<360u) {
            if (!corrupted && theron_v1_native_frontend_pc(s)==0x6e3eu) {
                TheronV1NativeSnapshot snap={0};
                assert(theron_v1_native_frontend_snapshot(s,&snap));
                if (snap.phase==THERON_NATIVE_PHASE_LOADED &&
                    snap.cpu_valid && snap.mpr[3]==0x81u) {
                    cd[(0x81u-0x68u)*8192u+(address&0x1fffu)]^=1u;
                    corrupted=true;
                }
            }
            if (corrupted) assert(++after<10000u);
            result=theron_v1_native_frontend_step(s,200);
            if (result==THERON_FRONTEND_BOUNDARY) break;
            if (result==THERON_FRONTEND_AUDIO || result==THERON_FRONTEND_FRAME) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
            }
            if (result==THERON_FRONTEND_FRAME) {
                ++frames;
                if (theron_v1_native_frontend_game_started(s)) ++game_frames;
                uint8_t held=game_frames && game_frames<=240 ? THERON_PAD_RUN :
                    game_frames>270 && (game_frames-271)%60<20 ? THERON_PAD_I : 0;
                assert(theron_v1_native_frontend_pad(s,held,true));
                assert(theron_v1_native_frontend_next_frame(s));
            } else assert(result==THERON_FRONTEND_STEP || result==THERON_FRONTEND_AUDIO);
        }
        assert(corrupted && result==THERON_FRONTEND_BOUNDARY);
        assert(theron_v1_native_frontend_pc(s)==0x6e3eu);
        theron_v1_native_frontend_close(s);
        free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
        return 0;
    }
    if (corrupt_stage) {
        /* Change the final byte of a live source span. Its owner must
         * reject the span before executing the first instruction. */
        bool service=!strcmp(corrupt_stage,"service");
        bool vdc=!strcmp(corrupt_stage,"vdc");
        bool plane=!strcmp(corrupt_stage,"plane");
        bool row=!strcmp(corrupt_stage,"row");
        bool item=!strcmp(corrupt_stage,"item");
        bool prepare=!strcmp(corrupt_stage,"record_prepare");
        bool work=!strcmp(corrupt_stage,"record_work");
        bool output=!strcmp(corrupt_stage,"record_output"),corrupted=false;
        assert(service || vdc || plane || row || item || prepare || work || output);
        uint16_t entry=prepare ? (jp ? 0x50f5u : 0x50c3u) :
            work ? (jp ? 0x525eu : 0x5220u) :
            output ? (jp ? 0x52d9u : 0x5280u) :
            service ? (jp ? 0x5419u : 0x539fu) :
            vdc ? (jp ? 0x5498u : 0x541eu) :
            plane ? (jp ? 0x537cu : 0x5302u) :
            item ? (jp ? 0x5599u : 0x551fu) : (jp ? 0x53b2u : 0x5338u);
        unsigned last=prepare ? 26u : work ? 30u : output ? (jp ? 36u : 12u) :
            service ? 36u : vdc ? 14u : item ? 18u : 53u;
        unsigned frames=0,game_frames=0,steps=0,after=0;
        TheronV1NativeFrontendResult result=THERON_FRONTEND_STEP;
        while (steps++<50000000u && frames<360u) {
            if (!corrupted && theron_v1_native_frontend_pc(s)==entry) {
                TheronV1NativeSnapshot snap={0};
                assert(theron_v1_native_frontend_snapshot(s,&snap));
                if (snap.phase==THERON_NATIVE_PHASE_LOADED &&
                    snap.cpu_valid && snap.mpr[2]==0x80u && snap.mpr[3]==0x68u) {
                    cd[(0x80u-0x68u)*8192u+((entry+last)&0x1fffu)]^=1u;
                    corrupted=true;
                }
            }
            if (corrupted) assert(++after<10000u);
            result=theron_v1_native_frontend_step(s,200);
            if (result==THERON_FRONTEND_BOUNDARY) break;
            if (result==THERON_FRONTEND_AUDIO || result==THERON_FRONTEND_FRAME) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
            }
            if (result==THERON_FRONTEND_FRAME) {
                ++frames;
                if (theron_v1_native_frontend_game_started(s)) ++game_frames;
                uint8_t held=game_frames && game_frames<=240 ? THERON_PAD_RUN :
                    game_frames>270 && (game_frames-271)%60<20 ? THERON_PAD_I : 0;
                assert(theron_v1_native_frontend_pad(s,held,true));
                assert(theron_v1_native_frontend_next_frame(s));
            } else assert(result==THERON_FRONTEND_STEP || result==THERON_FRONTEND_AUDIO);
        }
        assert(corrupted && result==THERON_FRONTEND_BOUNDARY);
        assert(theron_v1_native_frontend_pc(s)==entry);
        theron_v1_native_frontend_close(s);
        free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
        return 0;
    }
    /* Optional diagnostic. These are live owner boundaries, not instruction
     * hooks. A collapsed source service can hide an intermediate PC. */
    const char *world_probe=getenv("FIRESTAFF_THERON_WORLD_PROBE");
    check_world_pose_chain_site();
    if (world_probe) {
        assert(!strcmp(world_probe,"script") ||
            (jp && (!strcmp(world_probe,"iiup") || !strcmp(world_probe,"control"))));
        WorldReplay replay={0};
        bool scripted=!strcmp(world_probe,"script");
        const char *plan=getenv("FIRESTAFF_THERON_WORLD_PROBE_SCRIPT");
        if (scripted) {
            if (!world_replay_parse(plan,&replay)) {
                fprintf(stderr,"WORLD invalid replay script\n");
                theron_v1_native_frontend_close(s);
                free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
                return 1;
            }
        } else assert(!plan);
        const char *when=getenv("FIRESTAFF_THERON_WORLD_PROBE_FRAME");
        assert(when && *when);
        char *end=NULL;
        unsigned long stimulus=strtoul(when,&end,10);
        assert(end && !*end && stimulus>=300u && stimulus<=10000u);
        static const uint16_t pcs[]={0xcc99,0xd395,0xd3cb,0xcd8d,0xcda0,0xc1fc};
        static const uint8_t banks[]={0x6d,0x6d,0x6d,0x6d,0x6d,0x6e};
        bool seen[sizeof pcs/sizeof pcs[0]]={false};
        unsigned frames=0,steps=0,position_changes=0;
        bool diagnostics=getenv("FIRESTAFF_THERON_WORLD_DIAGNOSTICS")!=NULL;
        unsigned stop=stimulus+30u;
        if (scripted && replay.end+30u>stop) stop=replay.end+30u;
        /* Optional paired cold12 movement receipt. The original JP trace
         * establishes the stationary pose and the II+UP transition. */
        const char *motion=getenv("FIRESTAFF_THERON_WORLD_VERIFY_MOTION");
        bool motion_move=motion && !strcmp(motion,"move");
        if (motion) {
            bool plan_ok=scripted && jp && stimulus==4399u &&
                (motion_move || !strcmp(motion,"control")) &&
                getenv("FIRESTAFF_THERON_WORLD_VERIFY_REPLAY");
            for (unsigned f=0;plan_ok && f<=4500u;f++) {
                uint8_t expected=0;
                if (f>=240u && f<480u) expected=THERON_PAD_RUN;
                if ((f>=660u && f<900u) || (f>=1020u && f<1260u))
                    expected=THERON_PAD_I;
                for (unsigned n=0;n<16;n++)
                    if (f>=1500u+120u*n && f<1560u+120u*n) expected=THERON_PAD_I;
                if (f>=4399u && f<4460u) expected|=THERON_PAD_II;
                if (motion_move && f>=4400u && f<4460u) expected|=THERON_PAD_UP;
                if (world_replay_held(&replay,f)!=expected) plan_ok=false;
            }
            if (!plan_ok || replay.end>4460u) {
                fprintf(stderr,"WORLD motion requires the cold12 JP replay and strict pad verification\n");
                theron_v1_native_frontend_close(s);
                free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
                return 1;
            }
            stop=4500u;
        }
        bool motion_baseline=false,motion_copy=false,motion_bad=false;
        /* Optional paired US witness. The private cold PCE Fast pair
         * establishes level 02, facing 01, and the 02,03 -> 03,03 commit.
         * This gate checks live native ownership, never injects guest RAM. */
        const char *us_pair=getenv("FIRESTAFF_THERON_WORLD_VERIFY_US_PAIR");
        bool us_pair_move=us_pair && !strcmp(us_pair,"move");
        bool us_pair_baseline=false,us_pair_bad=false;
        unsigned us_pair_copies=0;
        if (us_pair) {
            bool plan_ok=scripted && !jp && stimulus==3505u &&
                (us_pair_move || !strcmp(us_pair,"control")) &&
                getenv("FIRESTAFF_THERON_WORLD_VERIFY_REPLAY") &&
                !motion && !getenv("FIRESTAFF_THERON_WORLD_VERIFY_US_MOTION");
            for (unsigned f=0;plan_ok && f<=3600u;f++) {
                uint8_t expected=0;
                if (f>=240u && f<480u) expected=THERON_PAD_RUN;
                if ((f>=660u && f<900u) || (f>=1020u && f<1260u))
                    expected=THERON_PAD_I;
                for (unsigned n=0;n<16;n++)
                    if (f>=1500u+120u*n && f<1560u+120u*n) expected=THERON_PAD_I;
                if (f>=3480u && f<3570u) expected|=THERON_PAD_II;
                if (us_pair_move && f>=3510u && f<3570u) expected|=THERON_PAD_UP;
                if (world_replay_held(&replay,f)!=expected) plan_ok=false;
            }
            if (!plan_ok || replay.end>3570u) {
                fprintf(stderr,"WORLD US pair requires the authenticated cold US plan\n");
                theron_v1_native_frontend_close(s);
                free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
                return 1;
            }
            stop=3600u;
        }
        bool us_copy_bad=false;
        unsigned us_copies=0;
        bool us_motion=getenv("FIRESTAFF_THERON_WORLD_VERIFY_US_MOTION")!=NULL;
        if (us_motion && (!scripted || jp ||
            !getenv("FIRESTAFF_THERON_WORLD_VERIFY_REPLAY"))) {
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        bool motion_store[4]={false,false,false,false};
        static const uint16_t motion_pc[]={0xc490,0xc495,0xc49a,0xc4a0};
        const char *choice_check=getenv("FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_OUTPUT");
        if (choice_check && (!scripted || strcmp(choice_check,"1"))) {
            fprintf(stderr,"WORLD choice output verification requires script mode and value 1\n");
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        const char *service_check=getenv("FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_SERVICE");
        if (service_check && (!choice_check || strcmp(service_check,"1"))) {
            fprintf(stderr,"WORLD choice service requires choice output and value 1\n");
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        const char *resume_check=getenv("FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_RESUME");
        if (resume_check && (!service_check || strcmp(resume_check,"1"))) {
            fprintf(stderr,"WORLD choice resume requires choice service and value 1\n");
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        const char *graphics_check=getenv("FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_GRAPHICS");
        if (graphics_check && (!resume_check || strcmp(graphics_check,"1"))) {
            fprintf(stderr,"WORLD choice graphics requires choice resume and value 1\n");
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        const char *fields_check=getenv("FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_FIELDS");
        if (fields_check && (!graphics_check || strcmp(fields_check,"1"))) {
            fprintf(stderr,"WORLD choice fields requires choice graphics and value 1\n");
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        const char *tail_check=getenv("FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_SERVICE_TAIL");
        if (tail_check && (!fields_check || strcmp(tail_check,"1"))) {
            fprintf(stderr,"WORLD choice service tail requires choice fields and value 1\n");
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        const char *item_check=getenv("FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_ITEM");
        if (item_check && (!tail_check || strcmp(item_check,"1"))) {
            fprintf(stderr,"WORLD choice item requires choice service tail and value 1\n");
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        const char *return_check=getenv("FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_RETURN");
        if (return_check && (!item_check || strcmp(return_check,"1"))) {
            fprintf(stderr,"WORLD choice return requires choice item and value 1\n");
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        const char *delay_check=getenv("FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_DELAY");
        if (delay_check && (!return_check || strcmp(delay_check,"1"))) {
            fprintf(stderr,"WORLD choice delay requires choice return and value 1\n");
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        const char *toggle_check=getenv("FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_TOGGLE");
        if (toggle_check && (!delay_check || strcmp(toggle_check,"1"))) {
            fprintf(stderr,"WORLD choice toggle requires choice delay and value 1\n");
            theron_v1_native_frontend_close(s);
            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 1;
        }
        const uint16_t choice_jp[]={0x5b44,0x5b53,0x5b55,0x5b57,0x5b58,0x5b5a,0x5b5c,
            0x5ca7,0x5ca9,0x5cac,0x5cb3,0x53e8,0x53eb,0x5cb6,0x5cd1,0x5ceb,0x5cda,0x54b3,
            0x54b6,0x54b9,0x54ba,0x54bb,0x5b5f,0x5b63,0x5b6a,0x5b6d,0x5c77,0x5b70,0x5cae,0x5cb0,0x5cb3,0x53e8,0x53eb,0x53fa,0x5402,0x5405,0x5419,0x5b73,0x5b47,0x5b48,0x5b4a,0x5b4b,0x5b4d,0x4f7a,0x4f7c,0x4f7f,0x4f86,0x4f88,0x5b50,0x59e3,0x5d0e};
        const uint16_t choice_us[]={0x5ac2,0x5ad1,0x5ad3,0x5ad5,0x5ad6,0x5ad8,0x5ada,
            0x5c25,0x5c27,0x5c2a,0x5c31,0x536e,0x5371,0x5c34,0x5c4f,0x5c69,0x5c58,0x5439,
            0x543c,0x543f,0x5440,0x5441,0x5add,0x5ae1,0x5ae8,0x5aeb,0x5bf5,0x5aee,0x5c2c,0x5c2e,0x5c31,0x536e,0x5371,0x5380,0x5388,0x538b,0x539f,0x5af1,0x5ac5,0x5ac6,0x5ac8,0x5ac9,0x5acb,0x4f7a,0x4f7c,0x4f7f,0x4f86,0x4f88,0x5ace,0x5961,0x5c8c};
        unsigned choice_index=0;
        const unsigned choice_limit=toggle_check ? sizeof choice_jp/sizeof choice_jp[0] : delay_check ? 50u : return_check ? 43u : item_check ? 37u : tail_check ? 32u : fields_check ? 28u :
            graphics_check ? 22u : resume_check ? 18u : service_check ? 13u : 8u;
        bool choice_done=false;
        const bool trace_main=getenv("FIRESTAFF_THERON_WORLD_TRACE_COLD_MAIN")!=NULL;
        const uint16_t main_path[]={0x4050,0x405a,0x405d,0x4210,0x5d7b,0x5d85,0x45dd,0x4064,0x47d3,0x4077,0x4dbd};
        const uint16_t main_us[]={0x4050,0x405a,0x405d,0x4213,0x5d7d,0x5d87,0x45e3,0x4064,0x47d9,0x4077,0x4dbc};
        bool main_seen[sizeof main_path/sizeof main_path[0]]={false};
        WorldPadTrace trace={0};
        trace.start=stimulus;
        const char *chain_option=getenv("FIRESTAFF_THERON_WORLD_TRACE_POSE_CHAIN");
        const bool trace_chain=chain_option && !strcmp(chain_option,"1");
        trace.chain_enabled=trace_chain;
        unsigned chain_count[4]={0};
        unsigned b501_count[3]={0};
        int previous_b501_site=-1;
        int previous_chain_site=-1;
        const char *strict=getenv("FIRESTAFF_THERON_WORLD_VERIFY_REPLAY");
        if (strict) {
            if (!scripted || strcmp(strict,"1")) {
                fprintf(stderr,"WORLD replay verification requires script mode and value 1\n");
                theron_v1_native_frontend_close(s);
                free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
                return 1;
            }
            trace.verify_replay=&replay;
        }
        /* Optional bounded observation of frontend owner boundaries.
         * A single frontend step can hide a source-owned subroutine, so the
         * previous observed PC is not necessarily the previous instruction. */
        const bool trace_pose_gate=getenv("FIRESTAFF_THERON_WORLD_TRACE_POSE_GATE")!=NULL;
        bool have_observed=false;
        uint16_t observed_pc=0;
        uint8_t observed_bank=0,pose_events=0;
        TheronV1NativeFrontendResult result=THERON_FRONTEND_STEP;
        while (steps++<500000000u && frames<stop) {
            TheronV1NativeSnapshot snap={0};
            bool valid=theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid;
            if (trace_chain) {
                int site=-1;
                if (jp && valid && frames>=stimulus && !snap.irq_active &&
                    snap.mpr[2]==0x68u && snap.mpr[5]==0x70u && snap.mpr[6]==0x69u) {
                    if (snap.cpu.pc==0xb511u && snap.cpu.sp==0xf7u) site=0;
                    else if (snap.cpu.pc==0xac24u && snap.cpu.sp==0xf5u) site=1;
                    else if (snap.cpu.pc==0xb52du && snap.cpu.sp==0xf7u) site=2;
                }
                if (site>=0 && site!=previous_b501_site && b501_count[site]<8u) {
                    fprintf(stderr,"WORLD JP B501 frame=%u pc=%04x sp=%02x p=%02x "
                        "a=%02x x=%02x y=%02x mpr3=%02x mpr4=%02x "
                        "4d=%02x 4e=%02x 47=%02x 48=%02x cursor=%02x,%02x,%02x,%02x stack=",
                        frames,snap.cpu.pc,snap.cpu.sp,snap.cpu.p,snap.cpu.a,
                        snap.cpu.x,snap.cpu.y,snap.mpr[3],snap.mpr[4],
                        ram[0x4d],ram[0x4e],ram[0x47],ram[0x48],
                        ram[1],ram[2],ram[3],ram[4]);
                    for (unsigned j=1;j<=12u;j++)
                        fprintf(stderr,"%s%02x",j==1u?"":",",
                            ram[0x100u|(uint8_t)(snap.cpu.sp+j)]);
                    fputc('\n',stderr);
                    ++b501_count[site];
                }
                previous_b501_site=site;
            }
            if (trace_chain) {
                int site=valid && frames>=stimulus ?
                    world_pose_chain_site(&snap,jp,cd,262144u) : -1;
                if (site>=0 && site!=previous_chain_site && chain_count[site]<8u) {
                    world_pose_chain_log(frames,site,&snap,ram);
                    ++chain_count[site];
                }
                previous_chain_site=site;
            }
            if (trace_pose_gate && valid &&
                (!have_observed || observed_pc!=snap.cpu.pc || observed_bank!=snap.mpr[6])) {
                if (!snap.irq_active && snap.mpr[6]==0x6eu &&
                    snap.cpu.pc==0xc1fcu && pose_events<8u) {
                    fprintf(stderr,"WORLD pose-gate frame=%u previous-observed=%s%04x/%02x "
                        "pc=%04x a=%02x x=%02x y=%02x p=%02x sp=%02x phase=%u "
                        "mpr=%02x,%02x,%02x,%02x,%02x,%02x,%02x,%02x "
                        "20bb=%02x 20b4=%02x,%02x 2040=%02x,%02x stack=",
                        frames,have_observed?"":"unknown/",observed_pc,observed_bank,
                        snap.cpu.pc,snap.cpu.a,snap.cpu.x,snap.cpu.y,snap.cpu.p,
                        snap.cpu.sp,(unsigned)snap.phase,snap.mpr[0],snap.mpr[1],
                        snap.mpr[2],snap.mpr[3],snap.mpr[4],snap.mpr[5],
                        snap.mpr[6],snap.mpr[7],ram[0xbb],ram[0xb4],ram[0xb5],
                        ram[0x40],ram[0x41]);
                    for (unsigned j=1;j<=8u;j++)
                        fprintf(stderr,"%s%02x",j==1u?"":",",
                            ram[0x100u|(uint8_t)(snap.cpu.sp+j)]);
                    fputc('\n',stderr);
                    ++pose_events;
                }
                have_observed=true;
                observed_pc=snap.cpu.pc;
                observed_bank=snap.mpr[6];
            }
            if (trace_main && valid && snap.mpr[2]==0x68) {
                for (unsigned i=0;i<sizeof main_path/sizeof main_path[0];i++) {
                    if (!main_seen[i] && snap.cpu.pc==(jp ? main_path : main_us)[i]) {
                        main_seen[i]=true;
                        fprintf(stderr,"WORLD cold-main pc=%04x frame=%u sp=%02x phase=%u\n",
                            snap.cpu.pc,frames,snap.cpu.sp,(unsigned)snap.phase);
                    }
                }
            }
            if (choice_check && valid && snap.mpr[2]==0x80 && snap.mpr[3]==0x68 &&
                choice_index<choice_limit && snap.cpu.pc==(jp ? choice_jp : choice_us)[choice_index]) {
                if (choice_index==0u || choice_index==1u || choice_index==7u) {
                    unsigned depth=choice_index==0u ? 2u : choice_index==1u ? 4u : 6u;
                    const uint8_t expected[]={(uint8_t)(jp ? 0x8a : 0x10),0x57};
                    for (unsigned j=0;j<2u;j++)
                        assert(ram[0x100u|(uint8_t)(snap.cpu.sp+1u+depth+j)]==expected[j]);
                    if (choice_index==7u) {
                        assert(ram[0x100u|(uint8_t)(snap.cpu.sp+1u)]==(jp ? 0x5e : 0xdc));
                        assert(ram[0x100u|(uint8_t)(snap.cpu.sp+2u)]==(jp ? 0x5b : 0x5a));
                        assert(ram[0x100u|(uint8_t)(snap.cpu.sp+3u)]==(jp ? 0x46 : 0xc4));
                        assert(ram[0x100u|(uint8_t)(snap.cpu.sp+4u)]==(jp ? 0x5b : 0x5a));
                    }
                }
                if (choice_index>=8u && choice_index<=10u) {
                    unsigned field=jp ? 0x5ca6u : 0x5c24u;
                    assert(snap.cpu.a==0xf0u);
                    if (choice_index>=9u)
                        assert(cd[(0x80u-0x68u)*8192u+(field&0x1fffu)]==0xf0u);
                }
                if (choice_index>=11u && choice_index<=12u) {
                    const uint16_t expected[]={jp ? 0x5cb5u : 0x5c33u,
                        jp ? 0x5b5eu : 0x5adcu,jp ? 0x5b46u : 0x5ac4u};
                    const unsigned offsets[]={0u,2u,4u};
                    for (unsigned i=0;i<3u;i++) {
                        unsigned pos=(unsigned)(uint8_t)(snap.cpu.sp+1u+offsets[i]);
                        uint16_t actual=(uint16_t)(ram[0x100u+pos] |
                            ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8));
                        assert(actual==expected[i]);
                    }
                    if (choice_index==12u)
                        assert(snap.cpu.a==cd[(0x80u-0x68u)*8192u+(0x4fb8u&0x1fffu)]);
                }
                if (choice_index>=13u && choice_index<=17u) {
                    const unsigned offset=choice_index==15u ? 4u : 0u;
                    const uint16_t expected=choice_index==17u ? (jp ? 0x5ce5 : 0x5c63) :
                        (jp ? 0x5b5e : 0x5adc);
                    unsigned pos=(unsigned)(uint8_t)(snap.cpu.sp+1u+offset);
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==expected);
                    if (choice_index==17u) {
                        unsigned q=(unsigned)(uint8_t)(snap.cpu.sp+4u);
                        assert((uint16_t)(ram[0x100u+q] |
                            ((uint16_t)ram[0x100u+(uint8_t)(q+1u)]<<8))==
                            (jp ? 0x5b5e : 0x5adc));
                        assert(snap.cpu.a==1u);
                    }
                }
                if (choice_index>=18u && choice_index<=21u) {
                    unsigned pos=(unsigned)(uint8_t)(snap.cpu.sp+1u);
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==
                        (jp ? 0x5ce5 : 0x5c63));
                    unsigned q=(unsigned)(uint8_t)(snap.cpu.sp+4u);
                    assert((uint16_t)(ram[0x100u+q] |
                        ((uint16_t)ram[0x100u+(uint8_t)(q+1u)]<<8))==
                        (jp ? 0x5b5e : 0x5adc));
                }
                if (choice_index>=22u && choice_index<=27u) {
                    const unsigned offset=choice_index==26u ? 6u : 0u;
                    const uint16_t expected=choice_index==26u ? (jp ? 0x578a : 0x5710) :
                        (jp ? 0x5b46 : 0x5ac4);
                    unsigned pos=(unsigned)(uint8_t)(snap.cpu.sp+1u+offset);
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==expected);
                    if (choice_index==26u) {
                        pos=(unsigned)(uint8_t)(snap.cpu.sp+1u);
                        assert((uint16_t)(ram[0x100u+pos] |
                            ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==
                            (jp ? 0x5b6f : 0x5aed));
                    }
                }
                if (choice_index>=28u && choice_index<=31u) {
                    const bool service=choice_index==31u;
                    const uint16_t top=service ? (jp ? 0x5cb5 : 0x5c33) :
                        (jp ? 0x5b72 : 0x5af0);
                    unsigned pos=(unsigned)(uint8_t)(snap.cpu.sp+1u);
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==top);
                    if (service) {
                        pos=(unsigned)(uint8_t)(snap.cpu.sp+3u);
                        assert((uint16_t)(ram[0x100u+pos] |
                            ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==
                            (jp ? 0x5b72 : 0x5af0));
                    }
                    pos=(unsigned)(uint8_t)(snap.cpu.sp+(service ? 5u : 3u));
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==
                        (jp ? 0x5b46 : 0x5ac4));
                }
                if (choice_index>=32u && choice_index<=36u) {
                    const unsigned depth=choice_index>=34u && choice_index<=35u ? 1u : 0u;
                    unsigned pos=(unsigned)(uint8_t)(snap.cpu.sp+1u+depth);
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==
                        (jp ? 0x5cb5 : 0x5c33));
                    pos=(unsigned)(uint8_t)(snap.cpu.sp+3u+depth);
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==
                        (jp ? 0x5b72 : 0x5af0));
                }
                if (choice_index>=37u && choice_index<=42u) {
                    unsigned depth=choice_index==37u ? 4u :
                        (choice_index==38u ? 2u : choice_index<=40u ? 1u : 0u);
                    unsigned pos=(unsigned)(uint8_t)(snap.cpu.sp+1u+depth);
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==
                        (jp ? 0x578a : 0x5710));
                }
                if (choice_index>=43u && choice_index<=47u) {
                    unsigned depth=choice_index==44u || choice_index==45u || choice_index==46u ? 2u : 0u;
                    unsigned pos=(unsigned)(uint8_t)(snap.cpu.sp+1u+depth);
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==
                        (jp ? 0x5b4f : 0x5acd));
                }
                if (choice_index==50u) {
                    unsigned pos=(unsigned)(uint8_t)(snap.cpu.sp+1u);
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==
                        (jp ? 0x59e5 : 0x5963));
                    pos=(unsigned)(uint8_t)(snap.cpu.sp+3u);
                    assert((uint16_t)(ram[0x100u+pos] |
                        ((uint16_t)ram[0x100u+(uint8_t)(pos+1u)]<<8))==
                        (jp ? 0x578a : 0x5710));
                }
                ++choice_index;
                if (choice_index==choice_limit) { choice_done=true; break; }
            }
            if (scripted && theron_v1_native_frontend_game_started(s)) {
                TheronV1ScenePhysicalPad *port=theron_v1_native_frontend_port(s);
                if (port && port->sample_held!=world_pad_sample) {
                    trace.original=port->sample_held; trace.context=port->sample_context;
                    trace.port=port;
                    port->sample_held=world_pad_sample; port->sample_context=&trace;
                }
                trace.frame=frames; trace.valid=valid; trace.before=snap;
            }
            uint8_t x=ram[0x40], y=ram[0x41];
            if (jp && frames>=stimulus && valid) {
                for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
                    if (!seen[i] && snap.cpu.pc==pcs[i] && snap.mpr[6]==banks[i]) {
                        seen[i]=true;
                        fprintf(stderr,"WORLD boundary frame=%u bank=%02x pc=%04x "
                            "phase=%u irq=%u active=%02x,%02x,%02x staged=%02x,%02x "
                            "command=%02x\n",frames,snap.mpr[6],snap.cpu.pc,
                            (unsigned)snap.phase,snap.irq_active,ram[0x40],ram[0x41],
                            ram[0x3f],ram[0xb4],ram[0xb5],ram[0xbb]);
                    }
                }
            }
            uint8_t pose_before[4]={0};
            if (motion && frames>=4399u) {
                memcpy(pose_before,ram+0x7eeu,4);
                if (valid && !snap.irq_active && snap.mpr[6]==0x6eu) {
                    size_t bank=(0x6eu-0x68u)*8192u;
                    const uint8_t copy[]={0x73,0xb4,0x20,0x40,0x20,0x02,0x00};
                    if (snap.cpu.pc==0xc1fcu && memcmp(cd+bank+0x1fcu,copy,sizeof copy))
                        motion_bad=true;
                    for (unsigned i=0;i<4;i++) {
                        uint16_t dest=(uint16_t)(0x27eeu+i);
                        const uint8_t sta[]={0x8d,(uint8_t)dest,(uint8_t)(dest>>8)};
                        if (snap.cpu.pc==motion_pc[i] &&
                            memcmp(cd+bank+(motion_pc[i]&8191u),sta,sizeof sta))
                            motion_bad=true;
                    }
                }
            }
            result=theron_v1_native_frontend_step(s,200);
            if (us_pair && frames>=3505u && (ram[0x40]!=x || ram[0x41]!=y)) {
                const uint8_t copy[]={0x73,0xb4,0x20,0x40,0x20,0x02,0x00};
                size_t bank=(0x6eu-0x68u)*8192u;
                bool owned=us_pair_move && us_pair_baseline && valid && !snap.irq_active &&
                    snap.cpu.pc==0xc1fcu && snap.cpu.sp==0xebu &&
                    snap.mpr[0]==0xffu && snap.mpr[1]==0xf8u &&
                    snap.mpr[2]==0x68u && snap.mpr[3]==0x74u &&
                    snap.mpr[4]==0x79u && snap.mpr[5]==0x70u &&
                    snap.mpr[6]==0x6eu && snap.mpr[7]==0u &&
                    !memcmp(cd+bank+0x1fcu,copy,sizeof copy) &&
                    ram[0x31]==2u && ram[0x3f]==1u &&
                    x==2u && y==3u && ram[0x40]==3u && ram[0x41]==3u &&
                    ram[0xb4]==3u && ram[0xb5]==3u;
                if (!owned || us_pair_copies) us_pair_bad=true;
                else ++us_pair_copies;
            }
            if (us_motion && frames>=stimulus &&
                (ram[0x40]!=x || ram[0x41]!=y)) {
                const uint8_t copy[]={0x73,0xb4,0x20,0x40,0x20,0x02,0x00};
                size_t bank=(0x6eu-0x68u)*8192u;
                bool source_copy=valid && !snap.irq_active && snap.mpr[6]==0x6eu &&
                    snap.cpu.pc==0xc1fcu &&
                    !memcmp(cd+bank+0x1fcu,copy,sizeof copy) &&
                    ram[0x40]==ram[0xb4] && ram[0x41]==ram[0xb5];
                if (source_copy) ++us_copies;
                else us_copy_bad=true;
            }
            if (motion && frames>=4399u) {
                if (ram[0x40]!=x || ram[0x41]!=y) {
                    if (!valid || snap.irq_active || snap.mpr[6]!=0x6eu || snap.cpu.pc!=0xc1fcu ||
                        x!=2u || y!=3u || ram[0x40]!=3u || ram[0x41]!=3u ||
                        ram[0xb4]!=3u || ram[0xb5]!=3u || motion_copy)
                        motion_bad=true;
                    else motion_copy=true;
                }
                for (unsigned i=0;i<4;i++) {
                    if (valid && !snap.irq_active && snap.mpr[6]==0x6eu && snap.cpu.pc==motion_pc[i] &&
                        result==THERON_FRONTEND_STEP &&
                        theron_v1_native_frontend_pc(s)!=snap.cpu.pc) {
                        if ((motion_move && (!motion_copy || (i && !motion_store[i-1]))) ||
                            ram[0x7eeu+i]!=snap.cpu.a ||
                            snap.cpu.a!=(i==2u ? 0u : (i==0u && !motion_move) ? 2u : 3u))
                            motion_bad=true;
                        motion_store[i]=true;
                    } else if (pose_before[i]!=ram[0x7eeu+i] &&
                        (!valid || snap.irq_active || snap.mpr[6]!=0x6eu || snap.cpu.pc!=motion_pc[i]))
                        motion_bad=true;
                }
            }
            if (frames>=stimulus && (ram[0x40]!=x || ram[0x41]!=y)) {
                ++position_changes;
                fprintf(stderr,"WORLD position-change frame=%u before=%02x,%02x "
                    "after=%02x,%02x prior_pc=%04x bank=%02x\n",
                    frames,x,y,ram[0x40],ram[0x41],valid?snap.cpu.pc:0,
                    valid?snap.mpr[6]:0);
            }
            if (result==THERON_FRONTEND_BOUNDARY || result==THERON_FRONTEND_ERROR) {
                if (diagnostics) {
                    TheronV1NativeSnapshot stopped={0};
                    uint8_t stack[32];
                    if (theron_v1_native_frontend_snapshot(s,&stopped) && stopped.cpu_valid) {
                        fprintf(stderr,"WORLD stopped frame=%u result=%d pc=%04x "
                            "sp=%02x p=%02x mpr3=%02x mpr6=%02x vector=%04x stack=",
                            frames,result,stopped.cpu.pc,stopped.cpu.sp,stopped.cpu.p,
                            stopped.mpr[3],stopped.mpr[6],theron_v1_native_frontend_vector(s));
                        if (theron_v1_native_frontend_debug_stack(s,stack,sizeof stack))
                            for (unsigned i=0;i<sizeof stack;i++)
                                fprintf(stderr,"%s%02x",i ? "," : "",stack[i]);
                        fputc('\n',stderr);
                        fprintf(stderr,"WORLD stopped registers a=%02x x=%02x y=%02x\n",
                            stopped.cpu.a,stopped.cpu.x,stopped.cpu.y);
                        if (trace_chain && !jp) {
                            unsigned bank=stopped.mpr[stopped.cpu.pc>>13];
                            unsigned offset=(stopped.cpu.pc&0x1fffu);
                            if (bank>=0x68u && bank<=0x87u) {
                                unsigned index=(bank-0x68u)*8192u+offset;
                                if (index+8u<=262144u) {
                                    fprintf(stderr,"WORLD stopped mapped bank=%02x code=",bank);
                                    for (unsigned j=0;j<8u;j++)
                                        fprintf(stderr,"%s%02x",j ? "," : "",cd[index+j]);
                                    fputc(10,stderr);
                                }
                            }
                        }
                        fprintf(stderr,"WORLD stopped direct-page 2001-2004=%02x,%02x,%02x,%02x\n",
                            ram[1],ram[2],ram[3],ram[4]);
                        fprintf(stderr,"WORLD stopped ram d6=%02x d8=%02x d9=%02x "
                            "2313=%02x frame=",ram[0xd6],ram[0xd8],ram[0xd9],ram[0x313]);
                        for (unsigned i=0x1e0u;i<0x200u;i++)
                            fprintf(stderr,"%s%02x",i==0x1e0u ? "" : ",",ram[i]);
                        fputc('\n',stderr);
                        uint8_t irq_mask,irq_status;
                        if (theron_v1_native_frontend_debug_cd_irq(s,&irq_mask,&irq_status))
                            fprintf(stderr,"WORLD cd-irq mask=%02x status=%02x latch=%02x "
                                "service=%02x,%02x,%02x\n",irq_mask,irq_status,ram[0xf2],
                                ram[0x29e],ram[0x29f],ram[0x2a0]);
                        world_probe_code_window(&stopped,ram,cd);
                        TheronV1NativeTraceEntry history[THERON_NATIVE_LOADED_TRACE_MAX];
                        size_t n=theron_v1_native_frontend_debug_trace(s,history,
                            THERON_NATIVE_LOADED_TRACE_MAX);
                        for (size_t i=0;i<n;i++) {
                            const TheronV1NativeTraceEntry *e=&history[i];
                            fprintf(stderr,"WORLD loaded trace %zu pc=%04x sp=%02x p=%02x "
                                "a=%02x x=%02x y=%02x mpr2=%02x mpr3=%02x "
                                "mpr4=%02x mpr5=%02x mpr6=%02x irq=%u\n",
                                i,e->cpu.pc,e->cpu.sp,e->cpu.p,e->cpu.a,e->cpu.x,e->cpu.y,
                                e->mpr[2],e->mpr[3],e->mpr[4],e->mpr[5],e->mpr[6],e->irq);
                        }
                        if (n) {
                            TheronV1NativeTraceEntry last;
                            assert(n<=THERON_NATIVE_LOADED_TRACE_MAX);
                            assert(theron_v1_native_frontend_debug_trace(s,&last,1)==1);
                            assert(last.cpu.pc==history[n-1].cpu.pc &&
                                last.cpu.sp==history[n-1].cpu.sp &&
                                !memcmp(last.mpr,history[n-1].mpr,sizeof last.mpr));
                            assert(theron_v1_native_frontend_set_debug_trace(s,false));
                            assert(!theron_v1_native_frontend_debug_trace(s,&last,1));
                            assert(theron_v1_native_frontend_set_debug_trace(s,true));
                            assert(!theron_v1_native_frontend_debug_trace(s,&last,1));
                        }
                    }
                }
                break;
            }
            if (result==THERON_FRONTEND_AUDIO || result==THERON_FRONTEND_FRAME) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
            }
            if (result==THERON_FRONTEND_FRAME) {
                ++frames;
                if (us_pair && frames==3505u)
                    us_pair_baseline=ram[0x31]==2u && ram[0x3f]==1u &&
                        ram[0x40]==2u && ram[0x41]==3u;
                if (motion && frames==4399u) {
                    const uint8_t pose[]={2,3,0,3};
                    motion_baseline=ram[0x40]==2u && ram[0x41]==3u &&
                        !memcmp(ram+0x7eeu,pose,sizeof pose);
                }
                /* Match the existing native startup exercise. The optional
                 * stimulus uses the absolute native frame count. */
                uint8_t held=frames<=240u ? THERON_PAD_RUN :
                    frames>270u && (frames-271u)%60u<20u ? THERON_PAD_I : 0;
                if (scripted) held=world_replay_held(&replay,frames);
                else if (frames>=stimulus) held=frames<stimulus+8u &&
                    !strcmp(world_probe,"iiup") ? THERON_PAD_II|THERON_PAD_UP : 0;
                assert(theron_v1_native_frontend_pad(s,held,true));
                if (diagnostics && frames>=stimulus-2u && frames<=stimulus+10u) {
                    TheronV1NativeSnapshot end_snap={0};
                    if (theron_v1_native_frontend_snapshot(s,&end_snap) && end_snap.cpu_valid) {
                        unsigned bank=end_snap.mpr[end_snap.cpu.pc>>13];
                        unsigned physical=bank*8192u+(end_snap.cpu.pc&8191u);
                        unsigned bank6=end_snap.mpr[6];
                        bool dispatch=bank6==0x6du &&
                            !memcmp(cd+(0x6du-0x68u)*8192u+0x1395u,
                                (const uint8_t[]){0x20,0xb0,0xd3},3);
                        bool copy=bank6==0x6eu &&
                            !memcmp(cd+(0x6eu-0x68u)*8192u+0x1fcu,
                                (const uint8_t[]){0x73,0xb4,0x20,0x40,0x20,0x02,0x00},7);
                        fprintf(stderr,"WORLD frame-end=%u next-held=%02x master=%llu "
                            "phase=%u irq=%u pc=%04x physical=%06x mpr="
                            "%02x,%02x,%02x,%02x,%02x,%02x,%02x,%02x "
                            "dispatch-code=%u copy-code=%u active=%02x,%02x,%02x "
                            "pad-latch=%02x command=%02x\n",
                            frames,held,(unsigned long long)theron_v1_native_frontend_master(s),
                            (unsigned)end_snap.phase,end_snap.irq_active,end_snap.cpu.pc,physical,
                            end_snap.mpr[0],end_snap.mpr[1],end_snap.mpr[2],end_snap.mpr[3],
                            end_snap.mpr[4],end_snap.mpr[5],end_snap.mpr[6],end_snap.mpr[7],
                            dispatch,copy,ram[0x40],ram[0x41],ram[0x3f],ram[0x8b8],ram[0xbb]);
                    }
                }
                assert(theron_v1_native_frontend_next_frame(s));
            }
        }
        if (trace_main) {
            fprintf(stderr,"WORLD cold-main seen=");
            for (unsigned i=0;i<sizeof main_seen/sizeof main_seen[0];i++)
                fputc(main_seen[i] ? '1' : '0',stderr);
            fputc('\n',stderr);
        }
        bool complete=true;
        for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) complete=complete && seen[i];
        fprintf(stderr,"WORLD probe=%s frames=%u result=%d pc=%04x "
            "bank-qualified-boundaries=%u%u%u%u%u%u position-changes=%u\n",
            world_probe,frames,result,theron_v1_native_frontend_pc(s),
            seen[0],seen[1],seen[2],seen[3],seen[4],seen[5],position_changes);
        if (trace_chain && jp) {
            fprintf(stderr,"WORLD JP live-scene pc=%04x 20be=%02x,%02x "
                "20c0=%02x,%02x,%02x 209e=%02x\n",
                theron_v1_native_frontend_pc(s),ram[0xbe],ram[0xbf],
                ram[0xc0],ram[0xc1],ram[0xc2],ram[0x9e]);
        }
        if (trace_chain && !jp) {
            fprintf(stderr,"WORLD US live-scene pc=%04x 2928=%02x 2923=%02x "
                "2e7b=%02x 2ebb=%02x 2e3b=%02x\n",
                theron_v1_native_frontend_pc(s),ram[0x928],ram[0x923],
                ram[0xe7b],ram[0xebb],ram[0xe3b]);
        }
        if (trace_chain && !jp && (theron_v1_native_frontend_pc(s)==0xb00bu ||
            theron_v1_native_frontend_pc(s)==0xb0b0u ||
            theron_v1_native_frontend_pc(s)==0xb5cfu ||
            theron_v1_native_frontend_pc(s)==0xb0a8u)) {
            fprintf(stderr,"WORLD US %04X frame=%u bank=%02x data=%02x,%02x "
                "slot=%02x cursor=%02x,%02x,%02x,%02x ground=%02x,%02x "
                "post=%02x,%02x,%02x stack=",
                (unsigned)theron_v1_native_frontend_pc(s),frames,ram[0x29],ram[0x42],ram[0x43],
                ram[0xda],ram[1],ram[2],ram[3],ram[4],ram[0x47],ram[0x48],
                ram[0x4b],ram[0x4c],ram[0x71c]);
            for (unsigned i=0xf0;i<=0xff;i++)
                fprintf(stderr,"%s%02x",i==0xf0?"":",",ram[0x100u+i]);
            fputc(10,stderr);
        }
        if (diagnostics && result==THERON_FRONTEND_FRAME) {
            uint8_t mask,status;
            if (theron_v1_native_frontend_debug_cd_irq(s,&mask,&status))
                fprintf(stderr,"WORLD cd-irq mask=%02x status=%02x latch=%02x "
                    "service=%02x,%02x,%02x\n",mask,status,ram[0xf2],
                    ram[0x29e],ram[0x29f],ram[0x2a0]);
            TheronV1NativeVdcDebug vd;
            if (theron_v1_native_frontend_debug_vdc_state(s,&vd))
                fprintf(stderr,"WORLD irq-counters vblank-count=%02x irq-control=%02x "
                    "irq-status=%02x vdc-cr=%04x vdc-status=%02x vdc-irq=%u vblank-phase=%u\n",
                    ram[0x241],ram[0xf5],ram[0xf6],vd.control,vd.status,
                    vd.irq_asserted,vd.vblank_phase);
            TheronV1NativeCdEvent events[THERON_NATIVE_CD_EVENTS_MAX];
            size_t count=theron_v1_native_frontend_cd_events(s,events,
                THERON_NATIVE_CD_EVENTS_MAX);
            for (size_t i=0;i<count;i++) {
                const TheronV1NativeCdEvent *e=&events[i];
                fprintf(stderr,"WORLD cd-event tick=%llu pc=%04x p=%02x "
                    "a=%02x x=%02x y=%02x sp=%02x irq=%u nested=%u phase=%u flags=%02x mask=%02x dma=%02x "
                    "req=%u ack=%u sector=%u left=%u lba=%u write=%u\n",
                    (unsigned long long)e->now,e->cpu.pc,e->cpu.p,e->cpu.a,e->cpu.x,e->cpu.y,e->cpu.sp,
                    e->irq,e->nested,
                    e->phase,e->flags,e->mask,e->dma,e->req,e->ack,e->sector_pos,
                    e->sectors_left,e->next_lba,e->write_pending);
            }
            TheronV1NativeCdDebug cd;
            if (theron_v1_native_frontend_debug_cd_state(s,&cd))
                fprintf(stderr,"WORLD cd-state now=%llu phase=%u command=%02x bus=%02x req=%u ack=%u "
                    "sector=%u/%u left=%u next-lba=%u sector-pending=%u "
                    "ack-pending=%u sector-due=%llu ack-due=%llu flags=%02x "
                    "dma=%02x write-pending=%u write-due=%llu data=%02x "
                    "read-pending=%u read-due=%llu dma-ack-pending=%u\n",
                    (unsigned long long)cd.now,cd.phase,cd.command,cd.data_bus,cd.req,cd.ack,cd.sector_pos,
                    cd.sector_len,cd.sectors_left,cd.next_lba,cd.sector_pending,
                    cd.ack_pending,(unsigned long long)cd.sector_due,
                    (unsigned long long)cd.ack_due,cd.irq_flags,cd.dma_enable,
                    cd.write_pending,(unsigned long long)cd.write_due,cd.write_data,
                    cd.read_pending,(unsigned long long)cd.read_due,cd.dma_ack_pending);
            fprintf(stderr,"WORLD wait-state ad-trans=%02x cd-mode=%02x "
                "count=%02x,%02x,%02x address=%02x,%02x,%02x\n",
                ram[0x273],ram[0x24c],ram[0x29e],ram[0x29f],ram[0x2a0],
                ram[0x2a1],ram[0x2a2],ram[0x2a3]);
        }
        /* Control measures spontaneous changes. A shared TII or position
         * change alone is not proof of movement. */
        bool ok=choice_check ? choice_done :
            frames>=stop && (scripted || !strcmp(world_probe,"control") ||
                (complete && position_changes));
        if (motion) {
            const uint8_t pose_move[]={3,3,0,3},pose_control[]={2,3,0,3};
            bool stores=true;
            for (unsigned i=0;i<4;i++) stores=stores && (!motion_move || motion_store[i]);
            bool matched=frames==4500u && motion_baseline && !motion_bad &&
                motion_copy==motion_move && stores &&
                ram[0x40]==(motion_move ? 3u : 2u) && ram[0x41]==3u &&
                !memcmp(ram+0x7eeu,motion_move ? pose_move : pose_control,4);
            fprintf(stderr,"WORLD motion=%s baseline=%u copy=%u stores=%u%u%u%u "
                "bad=%u final=%02x,%02x pose=%02x,%02x,%02x,%02x matched=%u\n",
                motion,motion_baseline,motion_copy,motion_store[0],motion_store[1],
                motion_store[2],motion_store[3],motion_bad,ram[0x40],ram[0x41],
                ram[0x7ee],ram[0x7ef],ram[0x7f0],ram[0x7f1],matched);
            ok=ok && matched;
        }
        if (us_pair) {
            bool matched=frames==3600u && us_pair_baseline && !us_pair_bad &&
                us_pair_copies==(us_pair_move ? 1u : 0u) &&
                ram[0x31]==2u && ram[0x3f]==1u &&
                ram[0x40]==(us_pair_move ? 3u : 2u) && ram[0x41]==3u;
            fprintf(stderr,"WORLD us-pair=%s baseline=%u copies=%u bad=%u "
                "level=%02x facing=%02x final=%02x,%02x matched=%u\n",
                us_pair,us_pair_baseline,us_pair_copies,us_pair_bad,
                ram[0x31],ram[0x3f],ram[0x40],ram[0x41],matched);
            ok=ok && matched;
        }
        if (us_motion) {
            bool matched=frames>=stop && us_copies>0 && !us_copy_bad;
            fprintf(stderr,"WORLD us-motion copies=%u bad=%u matched=%u\n",
                us_copies,us_copy_bad,matched);
            ok=ok && matched;
        }
        if (choice_check)
            fprintf(stderr,"WORLD choice-output ordered=%u/%u\n",choice_index,choice_limit);
        if (trace.verify_replay) {
            uint32_t required=0;
            for (unsigned i=0;i<replay.count;i++) {
                const WorldReplayEvent *e=&replay.event[i];
                /* Earlier events may be firmware/menu input, before the
                 * gameplay port is observable. */
                if (e->frame+e->hold>stimulus) required|=UINT32_C(1)<<i;
            }
            fprintf(stderr,"WORLD replay reads=%u mismatches=%u "
                "observed=%08x required=%08x\n",trace.verified_reads,
                trace.mismatched_reads,(unsigned)trace.observed_events,(unsigned)required);
            ok=ok && required && trace.verified_reads && !trace.mismatched_reads &&
                (trace.observed_events&required)==required;
        }
        theron_v1_native_frontend_close(s);
        free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
        return ok ? 0 : 1;
    }
    if (panel_probe) {
        /* Use the same physical input cadence as the native source probe.
         * The directory entry is the expected checkpoint. */
        const uint16_t endpoint=jp ? 0x7c80u : 0x7c7eu;
        bool dispatch=false, directory=false, read=false, deleted=false;
        bool transfer=false, transferred=false, write=false;
        unsigned frames=0,game_frames=0,steps=0;
        TheronV1NativeFrontendResult result=THERON_FRONTEND_STEP;
        while (frames<1200u && steps++<200000000u) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
            if (pc==0x4316u || pc==endpoint) {
                TheronV1NativeSnapshot snap={0};
                if (theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid &&
                    snap.mpr[2]==0x80u && snap.mpr[3]==(pc==0x4316u ? 0x68u : 0x81u) &&
                    snap.mpr[4]==0x69u) {
                    if (pc==0x4316u) dispatch=true;
                    else {
                        if (panel_write && directory) goto panel_continue;
                        const uint8_t expected[]={0x2a,0x43,0x6d,0x14,0xbc,0x42,0x9c,0x42,0x60,0x4d};
                        assert(dispatch && snap.cpu.sp==0xf5u && snap.cpu.p==0u &&
                            snap.cpu.a==0x2au && snap.cpu.x==(jp ? 0x80u : 0x7eu) &&
                            snap.cpu.y==2u);
                        for (unsigned j=0;j<sizeof expected;j++)
                            assert(ram[0x100u|(uint8_t)(snap.cpu.sp+1u+j)]==expected[j]);
                        if (panel_write) { directory=true; }
                        else {
                            theron_v1_native_frontend_close(s);
                            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
                            puts("PASS: live source panel directory boundary");
                            return 0;
                        }
                    }
                }
            }
panel_continue:
            if (panel_write && directory) {
                TheronV1NativeSnapshot snap={0};
                if (theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid &&
                    snap.mpr[2]==0x80 && snap.mpr[3]==0x81 && snap.mpr[4]==0x69) {
                    unsigned sub=jp ? 0x7d21u : 0x7d1fu;
                    unsigned slots=jp ? 0x7d76u : 0x7d74u;
                    unsigned sp=snap.cpu.sp;
                    unsigned ret=ram[0x100u|((sp+1u)&255u)] |
                        ((unsigned)ram[0x100u|((sp+2u)&255u)]<<8);
                    if (snap.cpu.pc==0xe04e && ret==sub+34u) read=true;
                    if (snap.cpu.pc==0xe054 && ret==sub+45u) { assert(read); deleted=true; }
                    if (snap.cpu.pc==slots+56u && ret==(jp ? 0x7d51u : 0x7d4fu)) {
                        unsigned at=0x32000u+((slots+57u)&0x1fffu);
                        unsigned src=cd[at]|((unsigned)cd[at+1]<<8);
                        unsigned dst=cd[at+2]|((unsigned)cd[at+3]<<8);
                        assert(read && deleted && src==(jp ? 0x7e4bu : 0x7e49u) &&
                            dst==src+1u && cd[at+4]==0x87 && !cd[at+5]);
                        transfer=true;
                    }
                    if (snap.cpu.pc==slots+63u && transfer) {
                        unsigned at=0x32000u+((jp ? 0x7e4bu : 0x7e49u)&0x1fffu);
                        for (unsigned j=1;j<0x88u;j++) assert(cd[at+j]==cd[at]);
                        transferred=true;
                    }
                    if (snap.cpu.pc==0xe051 && ret==sub+83u) {
                        assert(transferred); write=true;
                    }
                    if (snap.cpu.pc==sub+84u && write) {
                        unsigned used=backup[6]|((unsigned)backup[7]<<8);
                        unsigned pos=16,record=0;
                        unsigned name=0x32000u+((jp ? 0x7c74u : 0x7c72u)&0x1fffu);
                        unsigned data=0x32000u+((jp ? 0x7e4bu : 0x7e49u)&0x1fffu);
                        assert(used>=0x8010u && used<=0x87feu);
                        while (pos<used-0x8000u) {
                            unsigned len=backup[pos]|((unsigned)backup[pos+1]<<8);
                            assert(len>=16u && len<=used-0x8000u-pos);
                            if (!memcmp(backup+pos+4,cd+name,12)) record=pos;
                            pos+=len;
                        }
                        assert(record && (backup[record]|((unsigned)backup[record+1]<<8))==0x199u+16u);
                        assert(!memcmp(backup+record+16,cd+data,0x199));
                        unsigned sum=backup[record+2]|((unsigned)backup[record+3]<<8);
                        for (unsigned j=4;j<0x199u+16u;j++) sum+=backup[record+j];
                        assert(!(sum&65535u));
                        theron_v1_native_frontend_close(s);
                        free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
                        puts("PASS: live panel read/delete, self-modifying TII and BM_WRITE");
                        return 0;
                    }
                }
            }
            result=theron_v1_native_frontend_step(s,200);
            if (result==THERON_FRONTEND_AUDIO) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                assert(theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX));
            } else if (result==THERON_FRONTEND_FRAME) {
                ++frames;
                if (theron_v1_native_frontend_game_started(s)) ++game_frames;
                uint8_t held=game_frames && game_frames<=240u ? THERON_PAD_RUN :
                    game_frames>270u && (game_frames-271u)%60u<20u ? THERON_PAD_I : 0;
                assert(theron_v1_native_frontend_pad(s,held,true));
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
                assert(theron_v1_native_frontend_next_frame(s));
            } else if (result!=THERON_FRONTEND_STEP) break;
        }
        fprintf(stderr,"Panel probe stopped pc=%04x result=%d frames=%u dispatch=%d\n",
            theron_v1_native_frontend_pc(s),result,frames,dispatch);
        return 1;
    }
    if (run_stage || idle_stage) {
        /* Follow the live source dispatch with Run held or released. */
        bool selected=false, cleared=false, trampoline=false, graphics=false, work=false, next_stage=false, flags_done=false, flags_advance=false;
        bool command=false, indexed=false, stage_service=false, stage_transfer=false, stage_return=false, stage_copy=false, stage_bit_loop=false, stage_copy_return=false, stage_cd=false, stage_cd_return=false, stage_result=false, stage_next=false, stage_lookup=false, stage_append=false, stage_append_return=false, stage_wait=false, stage_wait_return=false, stage_record=false, stage_record_return=false, stage_far=false, stage_bank=false, stage_initializer=false, stage_init_call=false, stage_init_return=false, stage_setup=false, stage_shift_return=false, stage_next_call=false, stage_nested_call=false, stage_palette_return=false, stage_dynamic_return=false, stage_record_end=false;
        bool stage_product_end=false,stage_row=false,stage_bank80=false;
        bool stage_stream=false,stage_object=false,stage_object_return=false;
        bool stage_next_object=false,stage_next_return=false,stage_third_object=false;
        bool stage_control_done=false,stage_control_return=false,stage_graphics_return=false,stage_next_logic=false,stage_sprite_return=false,stage_list_return=false,stage_sprite_record_return=false,stage_pointer_return=false,stage_scene_call=false,stage_scene_return=false,stage_scene_sub=false,stage_sprite_palette=false,stage_sprite_palette_return=false,stage_scroll_call=false,stage_scroll_return=false,stage_bank_dispatch=false,stage_slot_call=false,stage_slot_return=false,stage_record_dispatch=false,stage_pad_far=false,stage_pad_slot=false,stage_sprite_search=false,stage_sprite_clear=false,stage_vblank=false,stage_next_bank=false,stage_bank_clear=false,stage_bank_return=false,stage_parameters=false,stage_parameter_lookup=false,stage_parameter_return=false,stage_parameter_palette_call=false,stage_parameter_palette_return=false,stage_parameter_scene_return=false,stage_compare_return=false;
        bool stage_dispatch_call=false,stage_dispatch_region=false,stage_region_return=false;
        bool stage_region_next=false,stage_region_indexed=false,stage_region_nested_call=false;
        bool stage_region_nested_indexed=false,stage_region_nested_fields=false;
        bool stage_region_nested_service=false,stage_region_service_target=false;
        bool stage_region_service_prefix=false;
        bool stage_region_service_loop=false;
        bool stage_region_scale=false;
        bool stage_region_vdc=false;
        bool stage_region_address=false,stage_region_returned=false;
        bool stage_region_guard=false,stage_region_index=false,stage_region_next_call=false;
        bool stage_item_geometry=false,stage_item_row=false,stage_item_row_call=false;
        bool stage_item_fill=false,stage_item_plane=false,stage_item_vdc=false;
        bool stage_item_row_return=false,stage_item_advance=false,stage_item_branch=false,stage_item_done=false;
        bool stage_item_inner=false,stage_item_service=false,stage_item_scale=false;
        bool stage_item_service_return=false,stage_item_callback=false;
        unsigned initializer_phase=0;
        #ifdef THERON_ZIP_STAGE_PROBE
        enum { RECORD_PATH_COUNT=174 };
#else
        enum { RECORD_PATH_COUNT=141 };
#endif
        size_t record_index=0;
        unsigned mapped_phase=0;
        unsigned mapped_return_phase=0;
        unsigned mapped_signal_phase=0;
        unsigned mapped_pad_phase=0;
        const bool mapped_input=getenv("FIRESTAFF_THERON_VERIFY_MAPPED_INPUT")!=NULL;
        uint16_t mapped_pad_saved=0;
        uint8_t mapped_counter=0,mapped_values[4]={0};
        uint8_t initializer_sp=0;
        unsigned stage_callback_index=0;
        const uint16_t callback_path[]={jp ? 0x55ad : 0x5533,0x4f7a,
            jp ? 0x55d0 : 0x5556,jp ? 0x5609 : 0x558f,
            jp ? 0x5630 : 0x55b6,jp ? 0x5670 : 0x55f6,
            jp ? 0x551a : 0x54a0,jp ? 0x5675 : 0x55fb,
            jp ? 0x563e : 0x55c4,
            jp ? 0x5669 : 0x55ef,jp ? 0x5662 : 0x55e8,
            jp ? 0x5647 : 0x55cd,jp ? 0x565a : 0x55e0,
            jp ? 0x565c : 0x55e2,jp ? 0x5670 : 0x55f6,
            jp ? 0x551a : 0x54a0,jp ? 0x5675 : 0x55fb,
            jp ? 0x5649 : 0x55cf,jp ? 0x5669 : 0x55ef,
            jp ? 0x5670 : 0x55f6,jp ? 0x551a : 0x54a0,
            jp ? 0x5675 : 0x55fb,jp ? 0x560b : 0x5591,
            jp ? 0x5251 : 0x5213,jp ? 0x55d2 : 0x5558,
            jp ? 0x5609 : 0x558f,jp ? 0x5630 : 0x55b6,
            jp ? 0x559b : 0x5521,jp ? 0x58f2 : 0x5878,
            jp ? 0x582c : 0x57b2,jp ? 0x5895 : 0x581b,
            jp ? 0x58cf : 0x5855,jp ? 0x5529 : 0x54af,
            jp ? 0x58d2 : 0x5858,jp ? 0x4fea : 0x4fe4,
            jp ? 0x5023 : 0x501c,0x4fdf,jp ? 0x5025 : 0x501e,
            jp ? 0x50b7 : 0x5097,jp ? 0x5097 : 0x5085,
            jp ? 0x502d : 0x5026,jp ? 0x5030 : 0x5029,
            jp ? 0x50a2 : 0x5088,jp ? 0x5033 : 0x502c,
            jp ? 0x5035 : 0x502e,jp ? 0x50cc : 0x50a6,
            jp ? 0x50db : 0x50af,jp ? 0x508b : 0x507e,
            jp ? 0x50dd : 0x50b1,jp ? 0x50de : 0x50b2,
            jp ? 0x5038 : 0x5031,jp ? 0x503a : 0x5033,
            jp ? 0x50df : 0x50b3,jp ? 0x50ca : 0x50a4,
            jp ? 0x503d : 0x5036,jp ? 0x503f : 0x5038,
            jp ? 0x5042 : 0x503b,jp ? 0x505a : 0x5050,
            jp ? 0x50f5 : 0x50c3,jp ? 0x5101 : 0x50cf,
            jp ? 0x525e : 0x5220,jp ? 0x5263 : 0x5225,
            jp ? 0x526c : 0x522e,jp ? 0x526e : 0x5230,
            jp ? 0x5271 : 0x5233,jp ? 0x5275 : 0x5237,
            jp ? 0x527b : 0x523d,jp ? 0x52d9 : 0x5280,
            jp ? 0x52e5 : 0x5285,jp ? 0x52fc : 0x528a,jp ? 0xe060 : 0x5dd5,
            jp ? 0xf124 : 0x5dfa,jp ? 0xf1e3 : 0x5dfd,
            jp ? 0xf270 : 0x5e01,jp ? 0xf12c : 0x528d,
            jp ? 0xf1b9 : 0x52c8,
            jp ? 0xf1ba : 0x52fd,
            jp ? 0xf1ba : 0x5338,jp ? 0xf1ba : 0x52d9,
            jp ? 0xf1ba : 0x523f,jp ? 0xf1ba : 0x526d,
            jp ? 0xf1ba : 0x5247,jp ? 0xf1ba : 0x524f,jp ? 0xf1ba : 0x5252,
            jp ? 0xf1ba : 0x5255,jp ? 0xf1ba : 0x524b,
            jp ? 0xf1ba : 0x524d,jp ? 0xf1ba : 0x524e,jp ? 0xf1ba : 0x50d2,
            jp ? 0xf1ba : 0x5053};
        const size_t callback_count=sizeof callback_path/sizeof callback_path[0]-(jp ? 13u : 0u);
        bool idle_call=false, nested=false, scanned=false, descriptor=false, service=false, transfer=false, cd_call=false, cd_return=false, tail_clear=false, tail_return=false, caller_return=false;
        static const uint16_t idle_return_path[]={
            0x3142,0x314f,0x3150,0x3118,0x311a,0x4f65,0x40c4,0x40cc,
            0x40cf,0x40e4,0x313f,0x36cc,0x37d8,0xe009
        };
        size_t idle_return_index=0;
        bool idle_scene_tail=false, idle_scene_count=false, idle_scene_call=false, idle_scene_return=false, idle_scene_sub=false, idle_sprite_palette=false, idle_sprite_return=false,idle_repeat_transfer=false,idle_repeat_return=false,idle_repeat_cd=false,idle_repeat_cd_return=false,idle_repeat_done=false;
        bool idle_bank_call=false,idle_indexed=false,idle_next_cd=false;
        bool idle_later_stage=false;
        bool idle_dispatch=false,idle_indexed_transfer=false,idle_transfer_return=false;
        bool idle_ad_call=false,idle_ad_return=false;
        bool idle_next_index=false,idle_next_return=false,idle_dispatch_target=false;
        bool idle_far_call=false,idle_far_target=false;
        unsigned idle_wait_index=0;
        const uint16_t idle_wait_path[]={0x5732,0x5747,0x5756,0x576c,0x5823,0x576f,
            0x5785,0x57a4,0x49d2,0x574c,0x44e4,0x3ad2,0x48af,0x48fc,
            0x40bb,0x4409,0x440a,0xe02d,0x440d,0x4415,0x440f,0xe012,0x4412,
            0x40f5,0x40e4,0x40cc,0xe063,0xe49a,0x40d2,0x4647,0x3ab7,0x3ad2,0x4860};
        unsigned idle_wait_limit=idle_extended ?
            sizeof idle_wait_path/sizeof idle_wait_path[0] : 9u;
        unsigned idle_windows=0;
        uint8_t idle_count_before=0;
        /* Observe the live alternate caller, including the regional glyph
         * call. The same addresses also occur in other bank mappings. */
        const uint16_t idle_long_path[]={0x3ad2,0x40f5,
            jp ? 0x50df : 0x50b3,jp ? 0x505a : 0x5050,
            jp ? 0x52fc : 0x528a,jp ? 0xe060 : 0x5dd5,
            jp ? 0xf270 : 0x5dfa,jp ? 0xf12c : 0x528d,
            jp ? 0xf1b9 : 0x52c8,
            jp ? 0xf1ba : 0x52fd,
            jp ? 0xf1ba : 0x5338,jp ? 0xf1ba : 0x52d9,
            jp ? 0xf1ba : 0x523f,jp ? 0xf1ba : 0x526d,
            jp ? 0xf1ba : 0x5247,jp ? 0xf1ba : 0x524f,jp ? 0xf1ba : 0x5252,
            jp ? 0xf1ba : 0x5255,jp ? 0xf1ba : 0x524b,
            jp ? 0xf1ba : 0x524d,jp ? 0xf1ba : 0x524e,jp ? 0xf1ba : 0x50d2,
            jp ? 0xf1ba : 0x5053};
        const size_t idle_long_count=sizeof idle_long_path/sizeof idle_long_path[0]-(jp ? 13u : 0u);
        size_t idle_long_index=0;
        bool idle_long_irq_record=false;
        uint8_t rejected_mpr2=0,rejected_mpr3=0;
        PointerProbe pointer_probe={0};
        unsigned frames=0,game_frames=0,steps=0;
        TheronV1NativeFrontendResult result=THERON_FRONTEND_STEP;
        while (steps++<(idle_long || initializer_probe ? 500000000u : 50000000u) &&
            frames<(record_path ? 1800u : initializer_probe ? 850u : idle_long ? 1100u : idle_extended ? 650u : 450u) &&
            result==THERON_FRONTEND_STEP) {
            uint16_t pc=theron_v1_native_frontend_pc(s);
#ifdef THERON_ZIP_STAGE_PROBE
            if (post_4a1b) {
                /* Ordered live ID $50, shared $4F5E dispatch and nonzero
                 * $3607 branch. The stream and stack come from the game. */
                static const uint16_t path[]={0x4a1b,0x49e1,0x49e7,0x4a1d,
                    0x4a36,0x4f5e,0x4f62,0x3114,0x313f,0x35f6,0x3607,0x3625,
                    0x329b,0x362c,0x3630,0x3644,0x3650,0x3583,
                    0x358c,0x3592,0x3598,0x359e,0x35a0,0x3653,0x354e,0x3558,0x3c59,0x3c6d,0x355b,0x385f,0x3861,0xe036,0x3864,0x3868,0x355e,0x3b86,0x3b90,0x3bad,0x3bdc,0x3ba4,0x3bac,0x3bde,0x3bf3,0x3c2a,0x3bf5,0x3c03,0x3c07,0x3c09,0x3c83};
                if (post_4a1b_index<sizeof path/sizeof path[0] &&
                    pc==path[post_4a1b_index]) {
                    TheronV1NativeSnapshot snap={0};
                    assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                    if (snap.mpr[2]==0x80) {
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 && snap.mpr[7]==0);
                        uint8_t stack[2];
                        assert(theron_v1_native_frontend_debug_stack(s,stack,sizeof stack));
                        assert(stack[0]==ram[0x100u+(uint8_t)(snap.cpu.sp+1u)] &&
                            stack[1]==ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]);
                        if (post_4a1b_index<=12)
                            assert(snap.mpr[3]==0x81 && snap.mpr[4]==0x69 &&
                                snap.mpr[5]==0x6a && snap.mpr[6]==0x6b);
                        TheronV1SceneColdMappedBus bus;
                        assert(theron_v1_scene_cold_bus_bind(&bus,&c.storage,snap.mpr,false));
                        if (post_4a1b_index==0) {
                            uint8_t lo,hi;
                            assert(theron_v1_scene_cold_bus_read(&bus,0x201c,&lo) &&
                                theron_v1_scene_cold_bus_read(&bus,0x201d,&hi));
                            for (unsigned n=0;n<4;n++)
                                assert(theron_v1_scene_cold_bus_read(&bus,
                                    (uint16_t)((lo|((uint16_t)hi<<8))+(uint8_t)(snap.cpu.y+n+1u)),
                                    &post_4a1b_stream[n]));
                        }
                        if (post_4a1b_index==1)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x1c &&
                                ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x4a);
                        if (post_4a1b_index==4) {
                            static const uint16_t dst[]={0x4ec2,0x4ec1,0x4ec3,0x4ec4};
                            for (unsigned n=0;n<4;n++) {
                                uint8_t v;
                                assert(theron_v1_scene_cold_bus_read(&bus,dst[n],&v) &&
                                    v==post_4a1b_stream[n]);
                            }
                            uint8_t v;
                            assert(theron_v1_scene_cold_bus_read(&bus,0x4ec5,&v) && v==1);
                        }
                        if (post_4a1b_index==8) {
                            static const uint8_t stack[]={0x41,0x31,0x80,0x00,0x17,0x31,
                                0x64,0x4f,0x38,0x4a,0xbc,0x42,0x9c,0x42};
                            for (unsigned n=0;n<sizeof stack;n++)
                                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==stack[n]);
                        }
                        if (post_4a1b_index==10) assert(!(snap.cpu.p&2u));
                        if (pc==0x329b) {
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x2b &&
                                ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x36);
                        }
                        if (pc==0x3650) {
                            for (unsigned n=0;n<4;n++) {
                                uint8_t v;
                                assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x3b7eu+n),&v)
                                    && v==snap.mpr[3+n]);
                            }
                        }
                        if (pc==0x3583) {
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x52 &&
                                ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x36);
                        }
                        if (pc==0x3653 || pc==0x354e) {
                            for (unsigned n=0;n<4;n++) {
                                uint8_t v;
                                assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x3b82u+n),&v)
                                    && v==snap.mpr[3+n]);
                            }
                        }
                        if (pc==0x354e || pc==0x3558 || pc==0x355b)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x55 &&
                                ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x36);
                        if (pc==0x3c6d) {
                            for (unsigned n=0;n<4;n++) {
                                uint8_t v;
                                assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x3b7eu+n),&v)
                                    && v==snap.mpr[3+n]);
                            }
                        }
                        if (pc==0xe036) {
                            static const uint8_t stack[]={0x63,0x38,0x5d,0x35,0x55,0x36,0x41,0x31};
                            for (unsigned n=0;n<sizeof stack;n++)
                                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==stack[n]);
                        }
                        if (pc==0x355e)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x55 &&
                                ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x36);
                        if (pc==0x3bad) {
                            static const uint8_t stack[]={0x91,0x3b,0x60,0x35,0x55,0x36,0x41,0x31};
                            for (unsigned n=0;n<sizeof stack;n++)
                                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==stack[n]);
                        }
                        if (pc==0x3bde) {
                            static const uint8_t stack[]={0x91,0x3b,0x60,0x35,0x55,0x36,0x41,0x31};
                            for (unsigned n=0;n<sizeof stack;n++)
                                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==stack[n]);
                        }
                        if (pc==0x3c2a) {
                            static const uint8_t stack[]={0xf4,0x3b,0x91,0x3b,0x60,0x35,0x55,0x36,0x41,0x31};
                            for (unsigned n=0;n<sizeof stack;n++)
                                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==stack[n]);
                        }
                        if (pc==0x3c07) {
                            static const uint8_t stack[]={0x91,0x3b,0x60,0x35,0x55,0x36,0x41,0x31};
                            for (unsigned n=0;n<sizeof stack;n++)
                                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==stack[n]);
                        }
                        if (pc==0x3c83) {
                            static const uint8_t stack[]={0x0a,0x3c,0x91,0x3b,0x60,0x35,0x55,0x36,0x41,0x31};
                            for (unsigned n=0;n<sizeof stack;n++)
                                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==stack[n]);
                        }
                        if (pc==0x3c83) {
                            static const uint8_t stack[]={0x0a,0x3c,0x91,0x3b,0x60,0x35,0x55,0x36,0x41,0x31};
                            for (unsigned n=0;n<sizeof stack;n++)
                                assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==stack[n]);
                        }
                        if (++post_4a1b_index==sizeof path/sizeof path[0]) {
                            static const uint8_t code[]={0xad,0x7a,0x30,0x48,0x20,0x9b,0x32};
                            for (unsigned n=0;n<sizeof code;n++) {
                                uint8_t v;
                                assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x3625u+n),&v)
                                    && v==code[n]);
                            }
                            fprintf(stderr,"Post-panel $4A1B cursor decoder reached $3C83 at frame %u\n",frames);
                            theron_v1_native_frontend_close(s);
                            free(font_card); free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
                            return 0;
                        }
                    }
                }
            }
#endif

            if (record_path && !post_4a1b) {
                static const uint16_t path[]={0x3518,0x352b,0x352d,0x3530,
                    0x3545,0x3558,0x3c59,0x355b,0x385f,0x3836,0x3861,0xe036,
                    0x355e,0x3bad,0x3bde,0x3c2a,0x3bf5,0x3c83,0x3c0b,0x3c0f,0x3c23,0x3c83,0x3c25,0x3bde,0x3c96,0x3c59,0x3cbc,0x3cdf,0x3ce1,0x3d02,
                    0x3d1d,0x3d24,0x3d2a,0x3561,0x367f,0x3688,0x3691,0x3564,
                    0x3549,0x329b,0x354c,0x354d,0x3142,0x4c2a,0x4ef4,0x4f31,0x3879,0x4a19,0x49b4,
                    0x34f4,0x3300,0x34ff,0x3502,0x350e,0x385f,0x3836,0x3861,
                    0xe036,0x3511,0x3692,0x3514,0x3142,0x4c11,
                    0x4c13,0x4ef4,0x4f31,0x4c16,0x49b9,0x447f,0x4483,0x4484,
                    0x4486,0x4489,0x4ec9,0x4ed1,0x4f31,0x4ed4,0x3a2e,0x448c,
                    0x448f,0x4491,0x4494,0x4496,0x4481,0x443f,0x45eb,
                    0x4483,0x4484,0x4486,0x4489,0x4ec9,0x4ed1,0x4f31,0x4ed4,0x3a2e,
                    0x448c,0x448f,0x4491,0x4494,0x4496,0x45ee,0x45d7,
                    0x75c8,0x432b,0x6da4,0x6dab,0x6dad,0x6db0,0x6db2,0x6e80,0x3ab7,0x6e87,0x6db5,0x6db7,0x6e88,0x3ab7,0x6e8f,0x6dba,0xe063,0x6dbd,0x6dc0,0x6dc2,0x6dc4,0x6dc6,0x6dc8,0x6dca,0x6df5,0x6df8,0x6df9,0x6dfc,0x6dfd,0x6e00,0x6e02,0x6e09,0x432b,0x6d89,0x6d8b,0xe02d,0x6d8e,0x432b,0x4328
#ifdef THERON_ZIP_STAGE_PROBE
                    ,0x7de5,0xe051,0x432b,0x4253,0x42bd,0x429d,0x429e,
                    0x42a0,0x42a1,0x42a3,0x40f5,
                    0x615b,0x615d,0x6160,0x6162,0x6165,0x6167,0x616a,
                    0x432b,0x432c,0x432e,0x432f,0x4331,0x40f9,0x40fb,
                    0x48a6,0x48a9,0x48ac,0xe870,0x3b36,0x4943,0x49ea,0x48ae
#endif
                };
                _Static_assert(sizeof path/sizeof path[0]==RECORD_PATH_COUNT,
                    "record path count");
                for (unsigned j=0;j<sizeof path/sizeof path[0];j++) {
                    if (pc!=(j==102 && !jp ? 0x75c6u : j==141 && !jp ? 0x7de3u : path[j]) || j!=record_index) continue;
                    TheronV1NativeSnapshot snap={0};
                    assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                    if (snap.mpr[2]!=(j>=166 ? 0x82u : 0x80u)) continue;
                    if (j==0 || j==1 || j==2) {
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[3]==0x81 && snap.mpr[4]==0x69 &&
                            snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x41 &&
                            ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x31 &&
                            ram[0x100u+(uint8_t)(snap.cpu.sp+3u)]==0x80);
                    }
                    if (j==1) assert(snap.cpu.p&1u);
                    if (j==5 || j==6) {
                        unsigned off=j==5 ? 2u : 4u;
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+off+1u)]==0x41 &&
                            ram[0x100u+(uint8_t)(snap.cpu.sp+off+2u)]==0x31 &&
                            ram[0x100u+(uint8_t)(snap.cpu.sp+off+3u)]==0x80);
                    }
                    if (j>=7 && j<=11) {
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[7]==0);
                        for (unsigned k=0;k<4;k++)
                            assert(snap.mpr[3+k]==ram[0x1b7eu+k]);
                        static const uint8_t frames[][10]={
                            {0x48,0x35,0x41,0x31,0x80},
                            {0x5d,0x35,0x48,0x35,0x41,0x31,0x80},
                            {0x74,0x38,0x60,0x38,0x5d,0x35,0x48,0x35,0x41,0x31},
                            {0x5d,0x35,0x48,0x35,0x41,0x31,0x80},
                            {0x63,0x38,0x5d,0x35,0x48,0x35,0x41,0x31,0x80}};
                        unsigned lengths[]={5,7,10,7,9};
                        for (unsigned k=0;k<lengths[j-7];k++)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+k)]==frames[j-7][k]);
                    }
                    if (j>=12 && j<=19) {
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 && snap.mpr[7]==0);
                        for (unsigned k=0;k<4;k++)
                            assert(snap.mpr[3+k]==ram[(j==18 ? 0x1b82u : 0x1b7eu)+k]);
                        static const uint16_t frames[][6]={
                            {0x3548,0x3141,0x0080,0x3117},
                            {0x3b91,0x3560,0x3548,0x3141,0x0080},
                            {0x3b91,0x3560,0x3548,0x3141,0x0080},
                            {0x3bf4,0x3b91,0x3560,0x3548,0x3141,0x0080},
                            {0x3b91,0x3560,0x3548,0x3141,0x0080},
                            {0x3c0a,0x3b91,0x3560,0x3548,0x3141,0x0080},
                            {0x3b91,0x3560,0x3548,0x3141,0x0080},
                            {0x3b91,0x3560,0x3548,0x3141,0x0080}};
                        static const unsigned lengths[]={4,5,5,6,5,6,5,5};
                        if (j==19) {
                            assert(snap.cpu.a==0x34 && snap.cpu.x==8 &&
                                snap.cpu.y==0 && snap.cpu.p==2 && snap.cpu.sp==0xe7);
                        }
                        for (unsigned k=0;k<lengths[j-12];k++) {
                            unsigned off=(uint8_t)(snap.cpu.sp+1u+2u*k);
                            uint16_t raw=(uint16_t)(ram[0x100u+off] |
                                ((uint16_t)ram[0x100u+(uint8_t)(off+1u)]<<8));
                            assert(raw==frames[j-12][k]);
                        }
                    }
                    if (j>=20 && j<=24) {
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 && snap.mpr[7]==0);
                        for (unsigned k=0;k<4;k++)
                            assert(snap.mpr[3+k]==ram[(j==22 ? 0x1b82u : 0x1b7eu)+k]);
                        static const uint16_t frames[][6]={
                            {0x3b91,0x3560,0x3548,0x3141,0x0080},
                            {0x3c24,0x3b91,0x3560,0x3548,0x3141,0x0080},
                            {0x3b91,0x3560,0x3548,0x3141,0x0080},
                            {0x3b91,0x3560,0x3548,0x3141,0x0080},
                            {0x3c0a,0x3b91,0x3560,0x3548,0x3141,0x0080}};
                        unsigned lengths[]={5,6,5,5,6};
                        for (unsigned k=0;k<lengths[j-20];k++) {
                            unsigned off=(uint8_t)(snap.cpu.sp+1u+2u*k);
                            uint16_t raw=(uint16_t)(ram[0x100u+off] |
                                ((uint16_t)ram[0x100u+(uint8_t)(off+1u)]<<8));
                            assert(raw==frames[j-20][k]);
                        }
                        if (j==24) assert(snap.cpu.a==1 && snap.cpu.x==8 &&
                            snap.cpu.y==0 && snap.cpu.p==0 && snap.cpu.sp==0xe5);
                    }
                    if (j>=25 && j<=32) {
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 && snap.mpr[7]==0);
                        for (unsigned k=0;k<4;k++)
                            assert(snap.mpr[3+k]==ram[(j>=27 ? 0x1b82u : 0x1b7eu)+k]);
                        static const uint16_t frames[]={0x3c0a,0x3b91,0x3560,0x3548,0x3141,0x0080};
                        for (unsigned k=0;k<6;k++) {
                            unsigned off=(uint8_t)(snap.cpu.sp+1u+2u*k);
                            uint16_t raw=(uint16_t)(ram[0x100u+off] |
                                ((uint16_t)ram[0x100u+(uint8_t)(off+1u)]<<8));
                            if (j==25) {
                                if (k==0) { assert(raw==0x3cbb); continue; }
                                if (k==1) { assert(raw==0x3c0a || raw==0x3c24); continue; }
                                assert(raw==frames[k-1]); continue;
                            }
                            if (k==0 && raw==0x3c24) continue;
                            assert(raw==frames[k]);
                        }
                        if (j==29) assert(snap.cpu.a==0x0c && snap.cpu.x==0 &&
                            snap.cpu.y==2 && snap.cpu.p==0 && snap.cpu.sp==0xe5);
                    }
                    if (j>=33 && j<=37) {
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 && snap.mpr[7]==0);
                        for (unsigned k=0;k<4;k++) assert(snap.mpr[3+k]==ram[0x1b7eu+k]);
                        static const uint16_t frames[]={0x3548,0x3141,0x0080,0x3117,
                            0x4f64,0x4c29,0x4a18,0x42bc,0x429c};
                        unsigned extra=(j>=34 && j<=36) ? 1u : 0u;
                        for (unsigned k=0;k<9u+extra;k++) {
                            unsigned off=(uint8_t)(snap.cpu.sp+1u+2u*k);
                            uint16_t raw=(uint16_t)(ram[0x100u+off] |
                                ((uint16_t)ram[0x100u+(uint8_t)(off+1u)]<<8));
                            if (extra && !k) assert(raw==0x3563);
                            else assert(raw==frames[k-extra]);
                        }
                        if (j==37) assert(snap.cpu.a==0x13 && snap.cpu.x==8 &&
                            snap.cpu.y==0x0a && snap.cpu.p==1 && snap.cpu.sp==0xeb);
                    }
                    if (j>=38 && j<=48) {
                        /* The record initializer restores the stream windows
                         * before returning to the stage's far-call path. */
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 && snap.mpr[7]==0);
                        if (j<=39) {
                            for (unsigned k=0;k<4;k++) assert(snap.mpr[3+k]==ram[0x1b7eu+k]);
                        } else {
                            assert(snap.mpr[3]==(j==48 ? 0x81 : 0x68) &&
                                snap.mpr[4]==0x69 && snap.mpr[5]==0x6a && snap.mpr[6]==0x6b);
                        }
                        static const uint8_t frames[][20]={
                            {0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x29,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d},
                            {0x4b,0x35,0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x29,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d},
                            {0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x29,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d},
                            {0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x29,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d},
                            {0x80,0x00,0x17,0x31,0x64,0x4f,0x29,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d},
                            {0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d},
                            {0x2e,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d},
                            {0x0a,0x4f,0x2e,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d},
                            {0x0d,0x4f,0x2e,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42,0x60,0x4d},
                            {0xbc,0x42,0x9c,0x42,0x60,0x4d},
                            {0xbc,0x42,0x9c,0x42,0x60,0x4d}};
                        static const unsigned lengths[]={18,20,18,18,16,8,10,12,12,6,6};
                        for (unsigned k=0;k<lengths[j-38];k++)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+k)]==frames[j-38][k]);
                        if (j==48) assert(snap.cpu.a==0x8c && snap.cpu.x==0x8c &&
                            snap.cpu.y==0 && snap.cpu.p==0x80 && snap.cpu.sp==0xf9);
                    }
                    if (j>=49 && j<=62) {
                        /* The live $4C0E record call changes the stream windows.
                         * Check the nested frames before and after the CD read. */
                        static const struct {
                            uint8_t a,x,y,p,sp,mpr3,length,stack[20];
                        } expected[]={
                            {0x00,0x02,0x05,0x02,0xed,0x81,18 ,{0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x02,0x05,0x02,0xeb,0x81,20 ,{0xfc,0x34,0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xe0,0xff,0x04,0x01,0xed,0x81,18 ,{0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x6b,0xff,0x03,0x00,0xed,0x68,18 ,{0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x73,0xff,0x03,0x00,0xed,0x68,18 ,{0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x73,0xff,0x03,0x00,0xeb,0x68,20 ,{0x10,0x35,0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x20,0xff,0x03,0x00,0xe7,0x68,20 ,{0x74,0x38,0x60,0x38,0x10,0x35,0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42}},
                            {0x20,0xff,0x03,0x00,0xeb,0x68,20 ,{0x10,0x35,0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x20,0xff,0x03,0x00,0xe9,0x68,20 ,{0x63,0x38,0x10,0x35,0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42}},
                            {0x00,0x3b,0xaa,0x03,0xed,0x68,18 ,{0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x3b,0xaa,0x03,0xeb,0x68,20 ,{0x13,0x35,0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x06,0x3b,0xaa,0x01,0xed,0x68,18 ,{0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x06,0x3b,0xaa,0x00,0xef,0x68,16 ,{0x80,0x00,0x17,0x31,0x64,0x4f,0x10,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xaa,0x3b,0xaa,0x80,0xf7,0x68,6 ,{0xb8,0x49,0xbc,0x42,0x9c,0x42}},
                        };
                        const unsigned k=j-49;
                        assert(k<sizeof expected/sizeof expected[0]);
                        assert(snap.cpu.a==expected[k].a && snap.cpu.x==expected[k].x &&
                            snap.cpu.y==expected[k].y && snap.cpu.p==expected[k].p &&
                            snap.cpu.sp==expected[k].sp);
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[3]==expected[k].mpr3 && snap.mpr[4]==0x69 &&
                            snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        for (unsigned n=0;n<expected[k].length;n++)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==expected[k].stack[n]);
                    }
                    if (j>=63 && j<=85) {
                        /* The selected record returns through $4C11, then the
                         * reader's BSR and nested $4EC9/$3A2E calls. */
                        static const struct {
                            uint8_t a,x,y,p,sp,mpr3,length,stack[12];
                        } expected[]={
                            {0xaa,0x3b,0xaa,0x80,0xf7,0x68,8 ,{0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xaa,0x3b,0xaa,0x80,0xf5,0x68,10 ,{0x15,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x06,0x3b,0xaa,0x00,0xf3,0x68,12 ,{0x0a,0x4f,0x15,0x4c,0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x02,0x02,0x02,0x00,0xf7,0x68,8 ,{0xb8,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x02,0x02,0x02,0x00,0xf9,0x68,6 ,{0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x76,0x76,0x00,0x00,0xf9,0x81,6 ,{0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x76,0x76,0x00,0x00,0xf7,0x81,8 ,{0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x76,0x76,0x01,0x00,0xf7,0x81,8 ,{0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xaf,0x76,0x01,0x80,0xf7,0x81,8 ,{0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xaf,0x76,0x01,0x80,0xf7,0x81,8 ,{0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xaf,0x76,0x01,0x80,0xf5,0x81,10 ,{0x8b,0x44,0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xaf,0x76,0x01,0x80,0xf5,0x81,10 ,{0x8b,0x44,0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xaf,0x76,0x01,0x80,0xf3,0x81,12 ,{0xd3,0x4e,0x8b,0x44,0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x4d,0x76,0x01,0x00,0xf5,0x81,10 ,{0x8b,0x44,0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x4d,0x76,0x01,0x00,0xf3,0x81,12 ,{0xd6,0x4e,0x8b,0x44,0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x13,0x03,0x05,0x00,0xf7,0x81,8 ,{0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x03,0x05,0x02,0xf7,0x81,8 ,{0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x03,0x05,0x02,0xf7,0x81,8 ,{0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x60,0x03,0x05,0x00,0xf7,0x81,8 ,{0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x60,0x03,0x05,0x00,0xf7,0x81,8 ,{0x80,0x44,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x60,0x03,0x05,0x00,0xf9,0x81,6 ,{0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x60,0x03,0x05,0x00,0xf9,0x81,6 ,{0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x88,0x88,0x00,0x80,0xf9,0x81,6 ,{0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                        };
                        const unsigned k=j-63;
                        assert(k<sizeof expected/sizeof expected[0]);
                        assert(snap.cpu.a==expected[k].a && snap.cpu.x==expected[k].x &&
                            snap.cpu.y==expected[k].y && snap.cpu.p==expected[k].p &&
                            snap.cpu.sp==expected[k].sp);
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[3]==expected[k].mpr3 && snap.mpr[4]==0x69 &&
                            snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        for (unsigned n=0;n<expected[k].length;n++)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==expected[k].stack[n]);
                    }
                    if (j>=86 && j<=102) {
                        /* The direct $45EB reader call returns to the panel initializer. */
                        static const struct {
                            uint8_t a,x,y,p,sp,length,stack[12];
                        } expected[]={
                            {0x88,0x88,0x00,0x80,0xf7,8 ,{0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x88,0x88,0x01,0x00,0xf7,8 ,{0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xb0,0x88,0x01,0x80,0xf7,8 ,{0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xb0,0x88,0x01,0x80,0xf7,8 ,{0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xb0,0x88,0x01,0x80,0xf5,10 ,{0x8b,0x44,0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xb0,0x88,0x01,0x80,0xf5,10 ,{0x8b,0x44,0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xb0,0x88,0x01,0x80,0xf3,12 ,{0xd3,0x4e,0x8b,0x44,0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x4d,0x88,0x01,0x00,0xf5,10 ,{0x8b,0x44,0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x4d,0x88,0x01,0x00,0xf3,12 ,{0xd6,0x4e,0x8b,0x44,0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x06,0x02,0x05,0x00,0xf7,8 ,{0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xc8,0x02,0x05,0x80,0xf7,8 ,{0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0xc8,0x02,0x05,0x80,0xf7,8 ,{0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x73,0x02,0x05,0x00,0xf7,8 ,{0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x73,0x02,0x05,0x00,0xf7,8 ,{0xed,0x45,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x73,0x02,0x05,0x00,0xf9,6 ,{0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x73,0x02,0x05,0x00,0xf9,6 ,{0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x2a,0xc8,0x02,0x00,0xf5,10 ,{0x2a,0x43,0x6d,0x5a,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                        };
                        const unsigned k=j-86;
                        assert(k<sizeof expected/sizeof expected[0]);
                        assert(snap.cpu.a==expected[k].a &&
                            snap.cpu.x==(j==102 && !jp ? 0xc6 : expected[k].x) &&
                            snap.cpu.y==expected[k].y && snap.cpu.p==expected[k].p &&
                            snap.cpu.sp==expected[k].sp);
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[3]==0x81 && snap.mpr[4]==0x69 &&
                            snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        for (unsigned n=0;n<expected[k].length;n++)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==expected[k].stack[n]);
                    }
                    if (j>=103 && j<=117) {
                        /* The panel scan returns to the live slot dispatcher.
                         * The two pad calls preserve the outer game frame. */
                        static const struct {
                            uint8_t a,x,y,p,sp,length,stack[12];
                        } expected[]={
                            {0x00,0x08,0x02,0x03,0xf7,8,{0x6d,0x5a,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x2a,0xa4,0x02,0x00,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x2a,0xa4,0x02,0x00,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x03,0xa4,0x02,0x00,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x03,0xa4,0x02,0x00,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0xa4,0x02,0x00,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0xa4,0x02,0x00,0xf3,12,{0xb4,0x6d,0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x0c,0xa4,0x02,0x00,0xf1,12,{0x86,0x6e,0xb4,0x6d,0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42}},
                            {0x80,0x18,0x01,0x80,0xf3,12,{0xb4,0x6d,0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x80,0x18,0x01,0x80,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0x18,0x01,0x00,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0x18,0x01,0x00,0xf3,12,{0xb9,0x6d,0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x0e,0x18,0x01,0x00,0xf1,12,{0x8e,0x6e,0xb9,0x6d,0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42}},
                            {0x80,0x1c,0x01,0x80,0xf3,12,{0xb9,0x6d,0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x80,0x1c,0x01,0x80,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                        };
                        const unsigned k=j-103;
                        assert(k<sizeof expected/sizeof expected[0]);
                        assert(snap.cpu.a==expected[k].a && snap.cpu.x==expected[k].x &&
                            snap.cpu.y==expected[k].y && snap.cpu.p==expected[k].p &&
                            snap.cpu.sp==expected[k].sp);
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[3]==0x81 && snap.mpr[4]==0x69 &&
                            snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        for (unsigned n=0;n<expected[k].length;n++)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==expected[k].stack[n]);
                    }
                    if (j>=118 && j<=140) {
                        /* The live pad edge selects a slot. The indexed lookup
                         * returns before the next dispatch and CDDA fade. */
                        static const struct {
                            uint8_t a,x,y,p,sp,length,stack[12];
                        } expected[]={
                            {0x80,0x1c,0x01,0x80,0xf3,12,{0xbc,0x6d,0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x1c,0x05,0x03,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x1c,0x05,0x03,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x1c,0x05,0x80,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x1c,0x05,0x80,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x1c,0x05,0x80,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x1c,0x05,0x80,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x1c,0x05,0x80,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0x1c,0x05,0x03,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x1c,0x05,0x03,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x00,0x05,0x03,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0x00,0x05,0x01,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0x01,0x05,0x01,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0x01,0x05,0x01,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0x01,0x05,0x03,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0x01,0x05,0x03,0xf5,10,{0x2a,0x43,0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0x01,0x05,0x03,0xf7,8,{0x6d,0x74,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x2a,0x89,0x02,0x00,0xf5,10,{0x2a,0x43,0x6d,0x77,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x0c,0x89,0x02,0x00,0xf5,10,{0x2a,0x43,0x6d,0x77,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x0c,0x89,0x02,0x00,0xf3,12,{0x8d,0x6d,0x2a,0x43,0x6d,0x77,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x0c,0x89,0x02,0x00,0xf5,10,{0x2a,0x43,0x6d,0x77,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x0c,0x89,0x02,0x00,0xf7,8,{0x6d,0x77,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x2a,0x18,0x02,0x00,0xf5,10,{0x2a,0x43,0x6d,0x82,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                        };
                        const unsigned k=j-118;
                        assert(k<sizeof expected/sizeof expected[0]);
                        assert(snap.cpu.a==expected[k].a && snap.cpu.x==expected[k].x &&
                            snap.cpu.y==expected[k].y && snap.cpu.p==expected[k].p &&
                            snap.cpu.sp==expected[k].sp);
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[3]==0x81 && snap.mpr[4]==0x69 &&
                            snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        for (unsigned n=0;n<expected[k].length;n++)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==expected[k].stack[n]);
                    }
#ifdef THERON_ZIP_STAGE_PROBE
                    if (j>=141 && j<=144) {
                        /* The nonempty panel updates the final byte of the
                         * existing slot before the stage returns. */
                        static const struct {
                            uint8_t a,x,y,p,sp,length,stack[12];
                        } expected[]={
                            {0x2a,0xe5,0x02,0x00,0xf5,10,{0x2a,0x43,0x6d,0x85,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x01,0xe5,0x02,0x00,0xf3,12,{0x0d,0x7e,0x2a,0x43,0x6d,0x85,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x00,0x03,0x03,0x02,0xf7,8,{0x6d,0x85,0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                            {0x12,0x12,0x00,0x00,0xf9,6,{0xbc,0x42,0x9c,0x42,0x60,0x4d}},
                        };
                        const unsigned k=j-141;
                        assert(k<sizeof expected/sizeof expected[0]);
                        assert(snap.cpu.a==expected[k].a &&
                            snap.cpu.x==(jp || k>=2 ? expected[k].x : 0xe3) &&
                            snap.cpu.y==expected[k].y && snap.cpu.p==expected[k].p &&
                            snap.cpu.sp==expected[k].sp);
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[3]==0x81 && snap.mpr[4]==0x69 &&
                            snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        for (unsigned n=0;n<expected[k].length;n++)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==
                                (j==142 && n==0 && !jp ? 0x0b : expected[k].stack[n]));
                        if (j==142) {
                            const uint8_t zp[]={jp ? 0x74 : 0x72,0x7c,jp ? 0x4b : 0x49,
                                0x7e,0x01,0x00,0x98,0x01};
                            assert(!memcmp(ram+0xf8,zp,sizeof zp));
                        }
                    }
                    if (j>=145 && j<=151) {
                        /* The panel RTS unwinds two source calls, then restores
                         * the saved stream pointer. These are live stack bytes. */
                        static const struct {
                            uint8_t a,sp,length,stack[6];
                        } expected[]={
                            {0x12,0xfb,4,{0x9c,0x42,0x60,0x4d}},
                            {0x12,0xfd,2,{0x60,0x4d}},
                            {0x60,0xfe,1,{0x4d}},
                            {0x60,0xfe,1,{0x4d}},
                            {0x4d,0xff,0,{0}},
                            {0x4d,0xff,0,{0}},
                            {0x4d,0xff,0,{0}},
                        };
                        const unsigned k=j-145;
                        assert(k<sizeof expected/sizeof expected[0]);
                        assert(snap.cpu.a==expected[k].a && snap.cpu.x==0x12 &&
                            snap.cpu.y==0 && snap.cpu.p==0 && snap.cpu.sp==expected[k].sp);
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[3]==0x81 && snap.mpr[4]==0x69 &&
                            snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        for (unsigned n=0;n<expected[k].length;n++)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u+n)]==expected[k].stack[n]);
                        if (j>=148) assert(ram[0x1d]==0x60);
                        if (j>=150) assert(ram[0x1c]==0x4d);
                    }
                    if (j>=152 && j<=165) {
                        /* The source installs JMP $616B, restores the live
                         * stream pointer and advances it. The vector is in
                         * the mapped bank $80, not a host-side callback. */
                        static const struct {
                            uint8_t a,sp,zp0,zp1,vector[3];
                        } expected[]={
                            {0x2a,0xfb,0x5b,0x61,{0xea,0xea,0xea}},
                            {0x4c,0xfb,0x5b,0x61,{0xea,0xea,0xea}},
                            {0x4c,0xfb,0x5b,0x61,{0x4c,0xea,0xea}},
                            {0x6b,0xfb,0x5b,0x61,{0x4c,0xea,0xea}},
                            {0x6b,0xfb,0x5b,0x61,{0x4c,0x6b,0xea}},
                            {0x61,0xfb,0x5b,0x61,{0x4c,0x6b,0xea}},
                            {0x61,0xfb,0x5b,0x61,{0x4c,0x6b,0x61}},
                            {0x61,0xfd,0x5b,0x61,{0x4c,0x6b,0x61}},
                            {0x60,0xfe,0x5b,0x61,{0x4c,0x6b,0x61}},
                            {0x60,0xfe,0x5b,0x60,{0x4c,0x6b,0x61}},
                            {0x5a,0xff,0x5b,0x60,{0x4c,0x6b,0x61}},
                            {0x5a,0xff,0x5a,0x60,{0x4c,0x6b,0x61}},
                            {0x5a,0xff,0x5a,0x60,{0x4c,0x6b,0x61}},
                            {0x03,0xff,0x5a,0x60,{0x4c,0x6b,0x61}},
                        };
                        const unsigned k=j-152;
                        assert(k<sizeof expected/sizeof expected[0]);
                        assert(snap.cpu.a==expected[k].a && snap.cpu.x==0x5b &&
                            snap.cpu.y==2 && snap.cpu.p==0 && snap.cpu.sp==expected[k].sp);
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[3]==0x81 && snap.mpr[4]==0x69 &&
                            snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        assert(ram[0x1c]==expected[k].zp0 && ram[0x1d]==expected[k].zp1);
                        if (k<=6) {
                            const uint8_t frame[]={0x2a,0x43,0x60,0x5a};
                            assert(!memcmp(ram+0x1fc,frame,sizeof frame));
                        } else if (k==7) {
                            assert(ram[0x1fe]==0x60 && ram[0x1ff]==0x5a);
                        } else if (k==8 || k==9) assert(ram[0x1ff]==0x5a);
                        /* Read the executable bytes through the actual mapping. */
                        TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
                            .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
                        TheronV1SceneColdMappedBus bus;
                        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,snap.mpr,false));
                        for (unsigned n=0;n<3;n++) {
                            uint8_t v=0;
                            assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x40d9u+n),&v));
                            assert(v==expected[k].vector[n]);
                        }
                    }
                    if (j>=166) {
                        /* The game's wait clears $3B33, then the live VBlank
                         * IRQ increments it before the polling branch exits. */
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[3]==0x68 && snap.mpr[4]==0x69 &&
                            snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        if (j>=167 && j<=171) assert(ram[0x1b33]==0);
                        if (j>=172) assert(ram[0x1b33]==1);
                        if (j==167 || j==168 || j==173) assert(snap.cpu.sp==0xee);
                        if (j==169 || j==170) assert(snap.cpu.sp==0xeb && (snap.cpu.p&4u));
                        if (j==171) assert(snap.cpu.sp==0xe5 && (snap.cpu.p&4u));
                        if (j==172) assert(snap.cpu.sp==0xe1 && (snap.cpu.p&4u));
                    }
#endif
                    ++record_index;
                }
                if (record_index==RECORD_PATH_COUNT && !mapped_stream) break;
            }
            if (mapped_stream && record_index==RECORD_PATH_COUNT &&
                ((mapped_phase==0 && pc==0x3badu) ||
                 (mapped_phase==1 && pc==0x3561u) ||
                 (mapped_phase==2 && pc==0x367fu) ||
                 (mapped_phase==3 && pc==0x3656u) ||
                 (mapped_phase==4 && pc==0x3c6eu) ||
                 (mapped_phase==5 && pc==0x3659u) ||
                 (mapped_phase==6 && pc==0x366fu) ||
                 (mapped_phase==7 && pc==0x36fcu) ||
                 (mapped_phase==8 && pc==0x3719u) ||
                 (mapped_phase==9 && pc==0x371cu) ||
                 (mapped_phase==10 && pc==0x371eu) ||
                 (mapped_phase==11 && pc==0x372eu) ||
                 (mapped_phase==12 && pc==0x3735u) ||
                 (mapped_phase==13 && pc==0x3738u) ||
                 (mapped_phase==14 && pc==0x3672u) ||
                 (mapped_phase==15 && pc==0x3678u) ||
                 (mapped_phase==16 && pc==0x329bu) ||
                 (mapped_phase==17 && pc==0x367bu) ||
                 (mapped_phase==18 && pc==0x367cu) ||
                 (mapped_phase==19 && pc==0x3142u))) {
                TheronV1NativeSnapshot snap={0};
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                if (mapped_phase>=15) {
                    const uint8_t outer[]={0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,
                        0x38,0x4a,0xbc,0x42,0x9c,0x42};
                    unsigned off=mapped_phase==16 ? 2u : 0u;
                    assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                        snap.mpr[2]==0x80 && snap.mpr[7]==0);
                    if (mapped_phase<19) {
                        for (unsigned j=0;j<sizeof outer;j++)
                            assert(ram[0x100u+(uint8_t)(snap.cpu.sp+off+1u+j)]==outer[j]);
                    } else {
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x80 &&
                            ram[0x100u+(uint8_t)(snap.cpu.sp+3u)]==0x17 &&
                            ram[0x100u+(uint8_t)(snap.cpu.sp+4u)]==0x31);
                    }
                    if (mapped_phase==15) assert(ram[0x1000]==ram[0x107a]);
                    if (mapped_phase==16)
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x7a &&
                            ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x36);
                } else if (mapped_phase>=9) {
                    const uint8_t outer[]={0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,
                        0x38,0x4a,0xbc,0x42,0x9c,0x42};
                    unsigned off=mapped_phase==14 ? 0u : 2u;
                    assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                        snap.mpr[2]==0x80 && snap.mpr[7]==0);
                    if (off) assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x71 &&
                        ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x36);
                    for (unsigned j=0;j<sizeof outer;j++)
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+off+1u+j)]==outer[j]);
                    for (unsigned j=0;j<4;j++) assert(snap.mpr[3+j]==ram[0x1b82u+j]);
                } else if (mapped_phase<3) {
                unsigned off=mapped_phase==0 ? 4u : mapped_phase==1 ? 0u : 2u;
                const uint8_t chain[]={0x55,0x36,0x41,0x31,0x80,0x00,0x17,0x31,
                    0x64,0x4f,0x38,0x4a,0xbc,0x42,0x9c,0x42};
                assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 && snap.mpr[2]==0x80 &&
                    snap.mpr[3]==0x68 && snap.mpr[4]==0x69 && snap.mpr[5]==0x6a &&
                    snap.mpr[6]==0x6b && snap.mpr[7]==0);
                for (unsigned j=0;j<sizeof chain;j++)
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+off+1u+j)]==chain[j]);
                if (mapped_phase==0) {
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x91 &&
                        ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x3b &&
                        ram[0x100u+(uint8_t)(snap.cpu.sp+3u)]==0x60 &&
                        ram[0x100u+(uint8_t)(snap.cpu.sp+4u)]==0x35);
                } else if (mapped_phase==2) {
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x63 &&
                        ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x35);
                }

                } else {
                    unsigned off=mapped_phase==4 || mapped_phase>=7 ? 2u : 0u;
                    const uint8_t outer[]={0x41,0x31,0x80,0x00,0x17,0x31,0x64,0x4f,
                        0x38,0x4a,0xbc,0x42,0x9c,0x42};
                    assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                        snap.mpr[2]==0x80 && snap.mpr[7]==0);
                    for (unsigned j=0;j<sizeof outer;j++)
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+off+1u+j)]==outer[j]);
                    if (mapped_phase==4)
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x58 &&
                            ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x36);
                    for (unsigned j=0;j<4;j++)
                        assert(snap.mpr[3+j]==ram[0x1b7eu+j+
                            (mapped_phase>=5 ? 4u : 0u)]);
                    if (mapped_phase==6)
                        assert(ram[0x1002]==0 && ram[0x1003]==0x60);
                    if (mapped_phase>=7)
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0x71 &&
                            ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x36);
                    if (mapped_phase==7) {
                        mapped_counter=ram[0x5a];
                        mapped_values[0]=ram[0x1002]; mapped_values[1]=ram[0x1003];
                        mapped_values[2]=ram[0x1006]; mapped_values[3]=ram[0x1007];
                    }
                    if (mapped_phase==8) {
                        assert(ram[0x5a]==(uint8_t)(mapped_counter-1u));
                        assert(!memcmp(ram+0x172f,mapped_values,2) &&
                            !memcmp(ram+0x1733,mapped_values+2,2) && ram[0x1b33]==0);
                    }
                }
                ++mapped_phase;

            }
            if (mapped_stream && mapped_phase==20) {
                static const uint16_t returns[]={0x3118,0x311a,0x4f65,0x4a39,0x49de,0x4101};
                if (mapped_return_phase<sizeof returns/sizeof returns[0] &&
                    pc==returns[mapped_return_phase]) {
                    TheronV1NativeSnapshot snap={0};
                    assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                    const uint8_t expected[]={0x17,0x31,0x64,0x4f,0x38,0x4a,0xbc,0x42,
                        0x9c,0x42};
                    static const unsigned offsets[]={2,2,4,6,6,6};
                    unsigned off=offsets[mapped_return_phase];
                    assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                        snap.mpr[2]==0x80 && snap.mpr[3]==0x68 && snap.mpr[4]==0x69 &&
                        snap.mpr[5]==0x6a && snap.mpr[6]==0x6b && snap.mpr[7]==0);
                    for (unsigned j=off;j<sizeof expected;j++)
                        assert(ram[0x100u|(uint8_t)(snap.cpu.sp+1u+j-off)]==expected[j]);
                    ++mapped_return_phase;

                }
            }
            if (mapped_stream && mapped_return_phase==6) {
                const uint16_t signal[]={0x46b8,0x46b9,0x46bb,0x46c4,
                    jp ? 0x5e7d : 0x5e4d,0x46c7};
                if (mapped_signal_phase<sizeof signal/sizeof signal[0] &&
                    pc==signal[mapped_signal_phase]) {
                    TheronV1NativeSnapshot snap={0};
                    assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                    if (snap.mpr[2]==0x80 && snap.mpr[3]==0x81) {
                        const uint8_t root[]={0xbc,0x42,0x9c,0x42};
                        unsigned off=mapped_signal_phase==4 ? 2u : 0u;
                        assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                            snap.mpr[4]==0x69 && snap.mpr[5]==0x6a &&
                            snap.mpr[6]==0x6b && snap.mpr[7]==0);
                        if (off) {
                            assert(ram[0x100u|(uint8_t)(snap.cpu.sp+1u)]==0xc6 &&
                                ram[0x100u|(uint8_t)(snap.cpu.sp+2u)]==0x46);
                        }
                        for (unsigned j=0;j<sizeof root;j++)
                            assert(ram[0x100u|(uint8_t)(snap.cpu.sp+1u+off+j)]==root[j]);
                        if (mapped_signal_phase==0)
                            assert(snap.cpu.a==0x6a && snap.cpu.x==0x6a &&
                                snap.cpu.y==0 && snap.cpu.sp==0xf9);
                        if (mapped_signal_phase==2 || mapped_signal_phase==3)
                            assert(snap.cpu.a==1 && snap.cpu.y==1 && !(snap.cpu.p&2u));
                        ++mapped_signal_phase;

                    }
                }
            }
            if (mapped_stream && mapped_signal_phase==6) {
                const uint16_t entry=jp ? 0x7554 : 0x7552;
                const uint16_t wait=entry-9u;
                const uint16_t path[]={entry,wait,wait+8u,entry+2u,0xe063,entry+5u,entry+8u,
                    entry,wait,wait+8u,entry+2u,0xe063,entry+5u,entry+8u,entry+10u,0x432b};
                unsigned limit=mapped_input ? sizeof path/sizeof path[0] : 7u;
                if (mapped_pad_phase<limit && pc==path[mapped_pad_phase]) {
                    TheronV1NativeSnapshot snap={0};
                    assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                    if (snap.mpr[2]==0x80 && snap.mpr[3]==0x81) {
                        unsigned i=mapped_pad_phase;
                        uint16_t raw=(uint16_t)(ram[0x100u|(uint8_t)(snap.cpu.sp+1u)] |
                            ((uint16_t)ram[0x100u|(uint8_t)(snap.cpu.sp+2u)]<<8));
                        uint16_t expected=i==15 ? mapped_pad_saved :
                            (i==1 || i==2 || i==8 || i==9) ? entry+1u :
                            (i==4 || i==11) ? entry+4u : 0x432a;
                        if (raw==expected) {
                            unsigned off=(i==1 || i==2 || i==4 || i==8 || i==9 || i==11) ? 2u : 0u;
                            const uint8_t root[]={0xbc,0x42,0x9c,0x42};
                            assert(snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                                snap.mpr[4]==0x69 && snap.mpr[5]==0x6a &&
                                snap.mpr[6]==0x6b && snap.mpr[7]==0);
                            if (i==0)
                                mapped_pad_saved=(uint16_t)(ram[0x100u|(uint8_t)(snap.cpu.sp+3u)] |
                                    ((uint16_t)ram[0x100u|(uint8_t)(snap.cpu.sp+4u)]<<8));
                            unsigned root_offset=i==15 ? 3u : 5u+off;
                            for (unsigned j=0;j<sizeof root;j++)
                                assert(ram[0x100u|(uint8_t)(snap.cpu.sp+root_offset+j)]==root[j]);
                            if (i==5 || i==6) assert(snap.cpu.a==0 && (snap.cpu.p&2u));
                            if (i==6 && mapped_input)
                                assert(theron_v1_native_frontend_key_press(s,THERON_PAD_I));
                            if (i==12) assert(ram[0x22du]==THERON_PAD_I);
                            if (i==13 || i==14) assert(snap.cpu.a==THERON_PAD_I && !(snap.cpu.p&2u));
                            ++mapped_pad_phase;
                            if (mapped_pad_phase==limit) break;
                        }
                    }
                }
            }
            if (initializer_probe && !record_path &&
                ((initializer_phase==0 && pc==0x34e1u) ||
                 (initializer_phase==1 && pc==0x3a2cu) ||
                 (initializer_phase==2 && pc==0x3a1au) ||
                 (initializer_phase==3 && pc==0x3a2eu) ||
                 (initializer_phase==4 && pc==0x34eau))) {
                TheronV1NativeSnapshot snap={0};
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                if (snap.mpr[0]==0xff && snap.mpr[1]==0xf8 &&
                    snap.mpr[2]==0x80 && snap.mpr[3]==0x81) {
                    assert(snap.mpr[4]==0x69 && snap.mpr[5]==0x6a &&
                        snap.mpr[6]==0x6b && snap.mpr[7]==0);
                    if (initializer_phase==0) initializer_sp=snap.cpu.sp;
                    unsigned delta=initializer_phase==2 ? 4u :
                        (initializer_phase==1 || initializer_phase==3) ? 2u : 0u;
                    assert(snap.cpu.sp==(uint8_t)(initializer_sp-delta));
                    const uint8_t fixed[]={0x41,0x31,0x80,0x00,0x17,0x31,
                        0x64,0x4f,0x29,0x4c,0x18,0x4a,0xbc,0x42,0x9c,0x42};
                    for (unsigned j=0;j<sizeof fixed;j++) {
                        if (j==3) continue; /* saved A is live */
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+delta+1u+j)]==fixed[j]);
                    }
                    if (initializer_phase==1 || initializer_phase==2 ||
                        initializer_phase==3) {
                        uint16_t ret=initializer_phase==2 ? 0x3a2d : 0x34e9;
                        assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==(uint8_t)ret &&
                            ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==(uint8_t)(ret>>8));
                    }
                    ++initializer_phase;
                    if (initializer_phase==5) break;
                }
            }
            if (idle_long && game_frames>=940u &&
                idle_long_index<idle_long_count &&
                pc==idle_long_path[idle_long_index]) {
                TheronV1NativeSnapshot snap={0};
                assert(theron_v1_native_frontend_snapshot(s,&snap));
                bool match=idle_long_index==0 ? snap.mpr[2]==0x82u :
                    snap.mpr[2]==0x80u && (idle_long_index==1 ?
                    snap.mpr[3]==0x81u : snap.mpr[3]==0x68u);
                if (match) ++idle_long_index;
                else { rejected_mpr2=snap.mpr[2]; rejected_mpr3=snap.mpr[3]; }
            }
            if (idle_long && idle_long_index==idle_long_count && pc==0x511bu) {
                TheronV1NativeSnapshot snap={0};
                assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                if (snap.mpr[2]==0x82 && snap.mpr[3]==0x68) {
                    assert(snap.mpr[4]==0x69 && snap.mpr[5]==0x6a && snap.mpr[6]==0x6b);
                    assert(ram[0x100u+(uint8_t)(snap.cpu.sp+1u)]==0xce &&
                           ram[0x100u+(uint8_t)(snap.cpu.sp+2u)]==0x49);
                    static const uint8_t code[]={0xad,0xda,0x4d,0xf0,0xf0};
                    size_t bank=(0x82u-0x68u)*8192u;
                    assert(!memcmp(cd+bank+0x111bu,code,sizeof code));
                    idle_long_irq_record=true;
                    break;
                }
            }
            if (idle_stage) {
                if (pc==0x4291u) idle_call=true;
                if (idle_call && pc==0x40ccu) nested=true;
                if (nested && pc==0x40e1u) scanned=true;
                if (scanned && pc==0x445fu) descriptor=true;
                if (descriptor && pc==0x313fu) service=true;
                if (service && pc==0x37d8u) transfer=true;
                if (transfer && pc==0xe009u) cd_call=true;
                if (cd_call && pc==0x3843u) cd_return=true;
                if (cd_return && pc==0x36f8u) tail_clear=true;
                if (tail_clear && pc==0x36fbu) tail_return=true;
                if (tail_return && !caller_return && pc==0x3142u) {
                    size_t bank=(0x80u-0x68u)*8192u;
                    assert(cd[bank+0x0ec3u]==cd[bank+0x0431u]);
                    assert(cd[bank+0x0ec4u]==cd[bank+0x0432u]);
                    caller_return=true;
                }
                if (idle_return_index<sizeof idle_return_path/sizeof idle_return_path[0] &&
                    pc==idle_return_path[idle_return_index]) ++idle_return_index;
                if (caller_return && pc==0x5d1cu && !idle_scene_tail) {
                    idle_scene_tail=true;
                    idle_count_before=cd[(0x82u-0x68u)*8192u+0x1e27u];
                }
                if (idle_scene_tail && !idle_scene_count && pc==0x5d24u) {
                    assert(cd[(0x82u-0x68u)*8192u+0x1e27u]==(uint8_t)(idle_count_before-1u));
                    idle_scene_count=true;
                }
                if (idle_scene_count && pc==0x5ddbu) idle_scene_call=true;
                if (idle_scene_call && pc==0x5d4fu) idle_scene_return=true;
                if (idle_scene_return && pc==0x5d93u) idle_scene_sub=true;
                if (idle_scene_sub && pc==0x5e0eu) idle_sprite_palette=true;
                if (idle_sprite_palette && pc==0x5d68u) idle_sprite_return=true;
                if (idle_sprite_return && pc==0x37d8u) idle_repeat_transfer=true;
                if (idle_repeat_transfer && pc==0x32f4u) idle_repeat_return=true;
                if (idle_repeat_return && pc==0xe009u) idle_repeat_cd=true;
                if (idle_repeat_cd && pc==0x32fbu) idle_repeat_cd_return=true;
                if (idle_repeat_cd_return && pc==0x3142u) idle_repeat_done=true;
                if (idle_repeat_done && pc==0x4ef4u) idle_bank_call=true;
                if (idle_bank_call && pc==0x3879u) idle_indexed=true;
                if (idle_indexed && pc==0xe009u) {
                    TheronV1NativeSnapshot snap={0};
                    assert(theron_v1_native_frontend_snapshot(s,&snap) && snap.cpu_valid);
                    unsigned bank=snap.mpr[3];
                    if (bank>=0x6cu && bank<=0x84u && !(bank&3u))
                        idle_windows|=1u<<((bank-0x6cu)/4u);
                    idle_next_cd=true;
                }
                if (idle_next_cd && pc==0x49abu) idle_dispatch=true;
                if (idle_dispatch && pc==0x369fu) idle_indexed_transfer=true;
                if (idle_indexed_transfer && pc==0x36a8u) idle_transfer_return=true;
                if (idle_transfer_return && pc==0x36bcu) idle_ad_call=true;
                if (idle_ad_call && pc==0x36bfu) idle_ad_return=true;
                if (idle_ad_return && pc==0x36c3u) idle_later_stage=true;
                if (idle_later_stage && pc==0x3876u) idle_next_index=true;
                if (idle_next_index && pc==0x3692u) idle_next_return=true;
                if (idle_next_return && pc==0x44bdu) idle_dispatch_target=true;
                if (idle_dispatch_target && pc==0x3ad2u) idle_far_call=true;
                if (idle_far_call && pc==0x5732u) idle_far_target=true;
                if (idle_far_target && idle_wait_index<idle_wait_limit &&
                    pc==idle_wait_path[idle_wait_index]) {
                    ++idle_wait_index;
                    if (!idle_long && idle_wait_index==idle_wait_limit) break;
                }
            }
            if (pc==0x4910u) selected=true;
            if (selected && pc==0x40e4u) cleared=true;
            if (cleared && pc==0x464fu) trampoline=true;
            if (!idle_stage && trampoline && pc==0x4875u) graphics=true;
            if (graphics && pc==0x4ce3u) work=true;
            if (work && pc==0x4973u) next_stage=true;
            if (next_stage && pc==0x4991u) flags_done=true;
            if (flags_done && pc==0x40fdu) flags_advance=true;
            if (flags_advance && pc==0x49d3u) command=true;
            if (command && pc==0x313fu) indexed=true;
            if (indexed && pc==0x32e7u) stage_service=true;
            if (stage_service && pc==0x37d8u) stage_transfer=true;
            if (stage_transfer && pc==0x32f4u) stage_return=true;
            if (stage_return && pc==0x3300u) stage_copy=true;
            if (stage_copy && pc==0x32ddu) stage_bit_loop=true;
            if (stage_bit_loop && pc==0x32f8u) stage_copy_return=true;
            if (stage_copy_return && pc==0xe009u) stage_cd=true;
            if (stage_cd && pc==0x32fbu) stage_cd_return=true;
            if (stage_cd_return && pc==0x3692u) stage_result=true;
            if (stage_result && pc==0x4ef4u) stage_next=true;
            if (stage_next && pc==0x4f31u) stage_lookup=true;
            if (stage_lookup && pc==0x3879u) stage_append=true;
            if (stage_append && pc==0x48acu) stage_append_return=true;
            if (stage_append_return && pc==0x48deu) stage_wait=true;
            if (stage_wait && pc==0x4433u) stage_wait_return=true;
            if (stage_wait_return && pc==0x4446u) stage_record=true;
            if (stage_record && pc==0x4440u) stage_record_return=true;
            if (stage_record_return && pc==0x3ab7u) stage_far=true;
            if (stage_far && pc==0x4000u) stage_bank=true;
            if (stage_bank && pc==0x401cu) stage_initializer=true;
            if (stage_initializer && pc==0x45a6u) stage_init_call=true;
            if (stage_init_call && pc==0x401fu) stage_init_return=true;
            if (stage_init_return && pc==0x4696u) stage_setup=true;
            if (stage_setup && pc==0x406du) stage_shift_return=true;
            if (stage_shift_return && pc==0x45cau) stage_next_call=true;
            if (stage_next_call && pc==0x4c16u) stage_nested_call=true;
            if (stage_nested_call && pc==0x4259u) stage_palette_return=true;
            if (stage_palette_return && pc==0x3a2eu) stage_dynamic_return=true;
            if (stage_dynamic_return && pc==0x4497u) stage_record_end=true;
            if (stage_record_end && pc==0x466bu) stage_product_end=true;
            if (stage_product_end && pc==0x463bu) stage_row=true;
            if (stage_row && pc==0x4105u) stage_bank80=true;
            if (stage_bank80 && pc==0x45f8u) stage_stream=true;
            if (stage_stream && pc==0x4cfeu) stage_object=true;
            if (stage_object && pc==0x45feu) stage_object_return=true;
            if (stage_object_return && pc==0x4d55u) stage_next_object=true;
            if (stage_next_object && pc==0x45f0u) stage_next_return=true;
            if (stage_next_return && pc==0x4cbfu) stage_third_object=true;
            if (stage_third_object && pc==0x4ce2u) stage_control_done=true;
            if (stage_control_done && pc==0x4860u) stage_control_return=true;
            if (stage_control_return && pc==0x4874u) stage_graphics_return=true;
            if (stage_graphics_return && pc==0x5ce4u) stage_next_logic=true;
            if (stage_next_logic && pc==0x5280u) stage_sprite_return=true;
            if (stage_sprite_return && pc==0x5246u) stage_list_return=true;
            if (stage_list_return && pc==0x5214u) stage_sprite_record_return=true;
            if (stage_sprite_record_return && pc==0x5d1cu) stage_pointer_return=true;
            if (stage_pointer_return && pc==0x5ddbu) stage_scene_call=true;
            if (stage_scene_call && pc==0x5d4fu) stage_scene_return=true;
            if (stage_scene_return && pc==0x5d93u) stage_scene_sub=true;
            if (stage_scene_sub && pc==0x5e0eu) stage_sprite_palette=true;
            if (stage_sprite_palette && pc==0x5d68u) stage_sprite_palette_return=true;
            if (stage_sprite_palette_return && pc==0x4984u) stage_scroll_call=true;
            if (stage_scroll_call && pc==0x4629u) stage_scroll_return=true;
            if (stage_scroll_return && pc==0x4dbbu) stage_bank_dispatch=true;
            if (stage_bank_dispatch && pc==0x6e3eu) stage_slot_call=true;
            if (stage_slot_call && pc==0x528eu) stage_slot_return=true;
            if (stage_slot_return && pc==0x6e80u) stage_record_dispatch=true;
            if (stage_record_dispatch && pc==0x3ab7u) stage_pad_far=true;
            if (stage_pad_far && pc==0x52f2u) stage_pad_slot=true;
            if (stage_pad_slot && pc==0x52f4u) stage_sprite_search=true;
            if (stage_sprite_search && pc==0x5316u) stage_sprite_clear=true;
            if (stage_sprite_clear && pc==0x468fu) stage_vblank=true;
            if (stage_vblank && pc==0x532bu) stage_next_bank=true;
            if (stage_next_bank && pc==(jp ? 0x74f4u : 0x74f2u)) stage_bank_clear=true;
            if (stage_bank_clear && pc==0x42d3u) stage_bank_return=true;
            if (stage_bank_return && pc==0x42f2u) stage_parameters=true;
            if (stage_parameters && pc==0x3879u) stage_parameter_lookup=true;
            if (stage_parameter_lookup && pc==0x42f5u) stage_parameter_return=true;
            if (stage_parameter_return && pc==(jp ? 0x5e57u : 0x5e27u)) stage_parameter_palette_call=true;
            if (stage_parameter_palette_call && pc==0x42f8u) stage_parameter_palette_return=true;
            if (stage_parameter_palette_return && pc==0x41d8u) stage_parameter_scene_return=true;
            if (stage_parameter_scene_return && pc==0x42fbu) stage_compare_return=true;
            if (stage_compare_return && pc==0x4313u) stage_dispatch_call=true;
            if (stage_dispatch_call && pc==(jp ? 0x5729u : 0x56afu)) {
                stage_dispatch_region=true;
            }
            if (stage_dispatch_region && pc==(jp ? 0x574eu : 0x56d4u)) {
                stage_region_return=true;
            }
            if (stage_region_return && pc==(jp ? 0x5758u : 0x56deu)) {
                stage_region_next=true;
            }
            if (stage_region_next && pc==(jp ? 0x583fu : 0x57c5u)) {
                stage_region_indexed=true;
            }
            if (stage_region_indexed && pc==(jp ? 0x5800u : 0x5786u)) {
                stage_region_nested_call=true;
            }
            if (stage_region_nested_call && pc==(jp ? 0x58ebu : 0x5871u)) {
                stage_region_nested_indexed=true;
            }
            if (stage_region_nested_indexed && pc==(jp ? 0x5888u : 0x580eu)) {
                stage_region_nested_fields=true;
            }
            if (stage_region_nested_fields && pc==(jp ? 0x5555u : 0x54dbu)) {
                stage_region_nested_service=true;
            }
            if (stage_region_nested_service && pc==(jp ? 0x53e8u : 0x536eu))
                stage_region_service_target=true;
            if (stage_region_service_target && pc==(jp ? 0x5405u : 0x538bu))
                stage_region_service_prefix=true;
            if (stage_region_service_prefix && pc==(jp ? 0x5419u : 0x539fu)) {
                stage_region_service_loop=true;
            }
            if (stage_region_service_loop && pc==(jp ? 0x5498u : 0x541eu))
                stage_region_scale=true;
            if (stage_region_scale && pc==(jp ? 0x550cu : 0x5492u))
                stage_region_vdc=true;
            if (stage_region_vdc && pc==(jp ? 0x5251u : 0x5213u))
                stage_region_address=true;
            if (stage_region_address && pc==(jp ? 0x5471u : 0x53f7u))
                stage_region_returned=true;
            if (stage_region_returned && pc==(jp ? 0x5569u : 0x54efu))
                stage_region_guard=true;
            if (stage_region_guard && pc==(jp ? 0x5529u : 0x54afu))
                stage_region_index=true;
            if (stage_region_index && pc==(jp ? 0x5685u : 0x560bu))
                stage_region_next_call=true;
            if (stage_region_next_call && pc==(jp ? 0x5318u : 0x52a2u))
                stage_item_geometry=true;
            if (stage_item_geometry && pc==(jp ? 0x533eu : 0x52c8u))
                stage_item_row=true;
            if (stage_item_row && pc==(jp ? 0x5377u : 0x52fdu))
                stage_item_row_call=true;
            if (stage_item_row_call && pc==(jp ? 0x5354u : 0x52dau))
                stage_item_fill=true;
            if (stage_item_fill && pc==(jp ? 0x537cu : 0x5302u))
                stage_item_plane=true;
            if (stage_item_plane && pc==(jp ? 0x53b2u : 0x5338u))
                stage_item_vdc=true;
            if (stage_item_vdc && pc==(jp ? 0x534fu : 0x52d9u))
                stage_item_row_return=true;
            if (stage_item_row_return && pc==(jp ? 0x56adu : 0x5633u))
                stage_item_advance=true;
            if (stage_item_advance && pc==(jp ? 0x56ceu : 0x5654u))
                stage_item_branch=true;
            if (stage_item_branch && pc==(jp ? 0x5599u : 0x551fu))
                stage_item_done=true;
            if (stage_item_done && pc==(jp ? 0x559du : 0x5523u))
                stage_item_inner=true;
            if (stage_item_inner && pc==(jp ? 0x52c6u : 0x526du))
                stage_item_service=true;
            if (stage_item_service && pc==(jp ? 0x5237u : 0x51f9u))
                stage_item_scale=true;
            if (stage_item_scale && pc==(jp ? 0x52d8u : 0x527fu))
                stage_item_service_return=true;
            if (stage_item_service_return &&
                stage_callback_index<callback_count &&
                pc==callback_path[stage_callback_index]) {
                stage_item_callback=true;
                ++stage_callback_index;
                if (run_stage && !initializer_probe && stage_callback_index==callback_count) break;
            }
            result=theron_v1_native_frontend_step(s,200);
            if (result==THERON_FRONTEND_AUDIO) {
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                assert(theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX));
                result=THERON_FRONTEND_STEP;
            } else if (result==THERON_FRONTEND_FRAME) {
                check_live_snapshot(s,&c.storage);
                ++frames;
                uint8_t held=0;
                bool pointer_click=false;
                if (theron_v1_native_frontend_game_started(s)) {
                    ++game_frames;
                    if (key_edges && game_frames==1u) {
                        /* The source pad port reads the two nibbles separately.
                         * A complete host tap is retained until its own read. */
                        TheronV1ScenePhysicalPad *port=theron_v1_native_frontend_port(s);
                        assert(port);
                        uint8_t select=port->select,index=port->read_index,v;
                        port->read_index=0;
                        assert(theron_v1_native_frontend_pad(s,0,true));
                        assert(theron_v1_native_frontend_key_press(s,THERON_PAD_UP|THERON_PAD_I));
                        port->select=1;
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v));
                        assert(v==(uint8_t)(0x30u|((~(THERON_PAD_UP>>4u))&15u)));
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3f);
                        port->select=0;
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3e);
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3f);
                        /* SDL gamepad makes use a separate identity range.
                         * A complete button tap can precede both source reads,
                         * and a direction + II overlap can end before either
                         * nibble is polled. Release must not erase the make. */
                        const unsigned gamepad_button=0x10000u+1u;
                        assert(theron_v1_native_frontend_key_make(s,gamepad_button,THERON_PAD_I));
                        theron_v1_native_frontend_key_release(s,gamepad_button);
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3e);
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3f);
                        assert(theron_v1_native_frontend_key_make(s,gamepad_button,THERON_PAD_UP));
                        assert(theron_v1_native_frontend_key_make(s,1,THERON_PAD_II));
                        theron_v1_native_frontend_key_release(s,gamepad_button);
                        theron_v1_native_frontend_key_release(s,1);
                        port->select=1;
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) &&
                            v==(uint8_t)(0x30u|((~(THERON_PAD_UP>>4u))&15u)));
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3f);
                        port->select=0;
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3d);
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3f);
                        /* A held key remains down after the make is consumed. */
                        assert(theron_v1_native_frontend_key_press(s,THERON_PAD_II));
                        assert(theron_v1_native_frontend_pad(s,THERON_PAD_II,true));
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3d);
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3d);
                        assert(theron_v1_native_frontend_key_press(s,THERON_PAD_I));
                        assert(theron_v1_native_frontend_pad(s,0,false));
                        assert(theron_v1_scene_physical_pad_read(port,0x1ff000,&v) && v==0x3f);
                        assert(theron_v1_native_frontend_pad(s,0,true));
                        port->select=select; port->read_index=index;
                    }
                    if (pointer_stage && !pointer_probe.port) {
                        pointer_probe.port=theron_v1_native_frontend_port(s);
                        assert(pointer_probe.port && pointer_probe.port->sample_held);
                        pointer_probe.sample=pointer_probe.port->sample_held;
                        pointer_probe.context=pointer_probe.port->sample_context;
                        pointer_probe.port->sample_held=probe_pointer_sample;
                        pointer_probe.port->sample_context=&pointer_probe;
                        /* Exercise independent pending edges against the live
                         * standard pad before the game cursor is active. */
                    }
                    if (pointer_short && game_frames==1u) {
                        TheronV1ScenePhysicalPad *port=theron_v1_native_frontend_port(s);
                        TheronV1HostPointerCursor cursor=
                            theron_v1_host_pointer_cursor(ram,8192u,jp,true);
                        assert(port && port->sample_held && !cursor.valid);
                        uint8_t select=port->select;
                        port->select=1; /* Observe without consuming button edges. */
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,true,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,false,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,true,true));
                        uint8_t both=pointer_probe.sample(pointer_probe.context,0);
                        assert((both&(THERON_PAD_I|THERON_PAD_II))==(THERON_PAD_I|THERON_PAD_II));
                        theron_v1_native_frontend_pointer(s,101,100,false,true,true);
                        uint8_t moved=pointer_probe.sample(pointer_probe.context,0);
                        assert((moved&(THERON_PAD_I|THERON_PAD_II))==THERON_PAD_II);
                        theron_v1_native_frontend_pointer(s,-1,-1,false,false,false);
                        /* Construct only the presentation status. The actual
                         * standard pad still samples the frontend owner. */
                        int ready=vp.native_vdc_frame_ready, current=vp.native_vdc_frame_current;
                        vp.native_vdc_frame_ready=1; vp.native_vdc_frame_current=0;
                        port->select=0;
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,true,true));
                        uint8_t stale=pointer_probe.sample(pointer_probe.context,0);
                        assert(!(stale&(THERON_PAD_I|THERON_PAD_II)));
                        vp.native_vdc_frame_current=1;
                        stale=pointer_probe.sample(pointer_probe.context,0);
                        assert(!(stale&(THERON_PAD_I|THERON_PAD_II)));
                        /* A second click while the stale gesture is
                         * blocked must not become a direction chord. */
                        assert(theron_v1_native_frontend_pad(s,THERON_PAD_UP,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,true,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,false,true));
                        assert(theron_v1_native_frontend_pad(s,0,true));
                        stale=pointer_probe.sample(pointer_probe.context,0);
                        assert(!(stale&0xf0u));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,false,true));
                        stale=pointer_probe.sample(pointer_probe.context,0);
                        assert(!(stale&(THERON_PAD_I|THERON_PAD_II)));
                        theron_v1_native_frontend_pointer(s,-1,-1,false,false,false);
                        /* A completed click survives a later mouse leave
                         * and reentry before the source reads the pad. */
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,true,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,false,true));
                        assert(theron_v1_native_frontend_pointer_motion(s,-1,-1,true));
                        assert(theron_v1_native_frontend_pointer_motion(s,110,100,true));
                        port->select=0;
                        uint8_t completed=pointer_probe.sample(pointer_probe.context,0);
                        assert(completed&THERON_PAD_I);
                        completed=pointer_probe.sample(pointer_probe.context,0);
                        assert(!(completed&(THERON_PAD_I|THERON_PAD_II)));
                        /* Keyboard focus loss still cancels a completed click. */
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,true,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,false,true));
                        assert(theron_v1_native_frontend_pointer_motion(s,-1,-1,true));
                        assert(theron_v1_native_frontend_pad(s,0,false));
                        assert(theron_v1_native_frontend_pad(s,0,true));
                        completed=pointer_probe.sample(pointer_probe.context,0);
                        assert(!(completed&(THERON_PAD_I|THERON_PAD_II)));
                        /* Focus loss reported by motion also releases the
                         * detached target and permits a later make. */
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,true,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,false,true));
                        assert(theron_v1_native_frontend_pointer_motion(s,-1,-1,true));
                        assert(theron_v1_native_frontend_pointer_motion(s,-1,-1,false));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,true,true));
                        completed=pointer_probe.sample(pointer_probe.context,0);
                        assert(completed&THERON_PAD_II);
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,false,true));
                        (void)pointer_probe.sample(pointer_probe.context,0);
                        theron_v1_native_frontend_pointer(s,-1,-1,false,false,false);
                        /* Ordered leave and reentry must not deliver a held
                         * click at the new location before its break. */
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,true,true));
                        assert(theron_v1_native_frontend_pointer_motion(s,-1,-1,true));
                        assert(theron_v1_native_frontend_pointer_motion(s,110,100,true));
                        port->select=0;
                        uint8_t leave=pointer_probe.sample(pointer_probe.context,0);
                        assert(!(leave&(THERON_PAD_I|THERON_PAD_II)));
                        assert(theron_v1_native_frontend_pointer_button(s,110,100,false,false,true));
                        leave=pointer_probe.sample(pointer_probe.context,0);
                        assert(!(leave&(THERON_PAD_I|THERON_PAD_II)));
                        assert(theron_v1_native_frontend_pointer_button(s,110,100,false,true,true));
                        leave=pointer_probe.sample(pointer_probe.context,0);
                        assert(leave&THERON_PAD_I);
                        assert(theron_v1_native_frontend_pointer_button(s,110,100,false,false,true));
                        theron_v1_native_frontend_pointer(s,-1,-1,false,false,false);
                        /* A gamepad direction and a short mouse click can
                         * both be released before the next physical read. */
                        assert(theron_v1_native_frontend_pad(s,THERON_PAD_UP,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,true,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,false,true));
                        assert(theron_v1_native_frontend_pad(s,0,true));
                        port->select=1;
                        uint8_t chord=pointer_probe.sample(pointer_probe.context,0);
                        assert((chord&0xf0u)==THERON_PAD_UP);
                        port->select=0;
                        chord=pointer_probe.sample(pointer_probe.context,0);
                        assert((chord&0x0fu)==THERON_PAD_I);
                        chord=pointer_probe.sample(pointer_probe.context,0);
                        assert(!(chord&0x0fu));
                        theron_v1_native_frontend_pointer(s,-1,-1,false,false,false);
                        /* A focus loss cancels the accepted pointer chord.
                         * A direction after refocus must not resurrect a
                         * button whose make occurred outside the game. */
                        assert(theron_v1_native_frontend_pad(s,THERON_PAD_UP,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,true,true));
                        assert(theron_v1_native_frontend_pad(s,0,false));
                        assert(theron_v1_native_frontend_pad(s,THERON_PAD_UP,true));
                        port->select=0;
                        chord=pointer_probe.sample(pointer_probe.context,THERON_PAD_UP);
                        assert((chord&0x0fu)==0);
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,true,true));
                        chord=pointer_probe.sample(pointer_probe.context,THERON_PAD_UP);
                        assert((chord&0x0fu)==THERON_PAD_II);
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,false,true));
                        assert(theron_v1_native_frontend_pad(s,0,true));
                        (void)pointer_probe.sample(pointer_probe.context,0);
                        theron_v1_native_frontend_pointer(s,-1,-1,false,false,false);
                        /* A held mouse button remains combined with a
                         * physical direction after the first button read. */
                        assert(theron_v1_native_frontend_pad(s,THERON_PAD_UP,true));
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,true,true));
                        port->select=1;
                        chord=pointer_probe.sample(pointer_probe.context,THERON_PAD_UP);
                        assert((chord&0xf0u)==THERON_PAD_UP);
                        port->select=0;
                        for(unsigned i=0;i<3;i++) {
                            chord=pointer_probe.sample(pointer_probe.context,THERON_PAD_UP);
                            assert((chord&15u)==THERON_PAD_II);
                        }
                        assert(theron_v1_native_frontend_pad(s,0,true));
                        chord=pointer_probe.sample(pointer_probe.context,0);
                        assert(!(chord&15u)); /* No retargeted click. */
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,false,true));
                        theron_v1_native_frontend_pointer(s,-1,-1,false,false,false);
                        /* The opposite order is also a held chord. */
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,true,true));
                        assert(theron_v1_native_frontend_key_make(s,321,THERON_PAD_LEFT));
                        port->select=0;
                        for(unsigned i=0;i<3;i++) {
                            chord=pointer_probe.sample(pointer_probe.context,THERON_PAD_LEFT);
                            assert((chord&15u)==THERON_PAD_I);
                        }
                        theron_v1_native_frontend_key_release(s,321);
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,false,false,true));
                        (void)pointer_probe.sample(pointer_probe.context,0);
                        theron_v1_native_frontend_pointer(s,-1,-1,false,false,false);
                        /* The SDL held-state sampler may publish the
                         * gamepad direction before frontend_pad is called. */
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,true,true));
                        port->held=THERON_PAD_UP;
                        assert(theron_v1_native_frontend_pad(s,THERON_PAD_UP,true));
                        port->select=0;
                        for(unsigned i=0;i<3;i++) {
                            chord=pointer_probe.sample(pointer_probe.context,THERON_PAD_UP);
                            assert((chord&15u)==THERON_PAD_II);
                        }
                        assert(theron_v1_native_frontend_pointer_button(s,100,100,true,false,true));
                        assert(theron_v1_native_frontend_pad(s,0,true));
                        (void)pointer_probe.sample(pointer_probe.context,0);
                        theron_v1_native_frontend_pointer(s,-1,-1,false,false,false);
                        vp.native_vdc_frame_ready=ready; vp.native_vdc_frame_current=current;
                        port->select=select;
                    }
                    if (run_stage) {
                        if (game_frames<=240) held=THERON_PAD_RUN;
                        else if (game_frames>270 && (game_frames-271)%60<20) {
                            if (pointer_stage) pointer_click=!pointer_short || (game_frames-271)%60==0;
                            else held=THERON_PAD_I;
                        }
                    }
                }
                if (idle_extended && game_frames>460u) {
                    static const uint8_t input[]={THERON_PAD_I,THERON_PAD_UP,
                        THERON_PAD_RIGHT,THERON_PAD_I,THERON_PAD_DOWN,
                        THERON_PAD_LEFT,THERON_PAD_RUN};
                    unsigned tick=game_frames-461u;
                    if (tick%12u<6u) held=input[(tick/12u)%sizeof input];
                }
                if (idle_long && game_frames>700u) {
                    unsigned tick=game_frames-701u;
                    held=tick<240u ? THERON_PAD_RUN :
                        (tick-240u)%60u<20u ? THERON_PAD_I : 0;
                }
                if (record_path && game_frames) {
                    unsigned tick=game_frames>240u ? game_frames-241u : 0u;
                    held=game_frames<=240u ? THERON_PAD_RUN :
                        tick/84u<18u && tick%84u<48u ? THERON_PAD_I : 0;
                }
                if (pointer_stage) {
                    if (pointer_short && pointer_click) {
                        /* Both host edges arrive before the next pad sample. */
                        assert(theron_v1_native_frontend_pointer_button(s,160,100,false,true,true));
                        assert(theron_v1_native_frontend_pointer_button(s,160,100,false,false,true));
                    } else {
                        theron_v1_native_frontend_pointer(s,160,100,pointer_click,false,true);
                    }
                }
                assert(theron_v1_native_frontend_pad(s,held,true));
                int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
                while (theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX)) {}
                assert(theron_v1_native_frontend_next_frame(s));
                result=THERON_FRONTEND_STEP;
            }
        }
        if (run_stage && stage_callback_index<callback_count)
            fprintf(stderr,"Callback milestone %u/%zu expected=%04x\n",
                stage_callback_index,callback_count,
                callback_path[stage_callback_index]);
        if (pointer_stage) {
            assert(pointer_probe.pressed && pointer_probe.released);
            pointer_probe.port->sample_held=pointer_probe.sample;
            pointer_probe.port->sample_context=pointer_probe.context;
        }
        fprintf(stderr,"Run stage frames=%u pc=%04x result=%d\n",
            frames,theron_v1_native_frontend_pc(s),result);
        if (result==THERON_FRONTEND_ERROR) {
            TheronV1NativeSnapshot fault={0};
            if (theron_v1_native_frontend_snapshot(s,&fault))
                fprintf(stderr,"Native fault phase=%u irq=%u failed=%u vector=%04x "
                    "PC=%04x SP=%02x A=%02x X=%02x Y=%02x P=%02x MPR=%02x/%02x/%02x/%02x\n",
                    (unsigned)fault.phase,fault.irq_active,fault.failed,fault.vector,
                    fault.cpu.pc,fault.cpu.sp,fault.cpu.a,fault.cpu.x,fault.cpu.y,
                    fault.cpu.p,fault.mpr[2],fault.mpr[3],fault.mpr[4],fault.mpr[5]);
        }
        if (run_stage && !stage_parameter_return)
            fprintf(stderr,"Stage handoffs scroll=%d bank=%d slot=%d record=%d far=%d slot2=%d search=%d clear=%d vblank=%d next=%d clear2=%d return=%d parameters=%d lookup=%d return2=%d\n",
                stage_scroll_return,stage_bank_dispatch,stage_slot_call,stage_slot_return,stage_pad_far,stage_pad_slot,stage_sprite_search,stage_sprite_clear,stage_vblank,stage_next_bank,stage_bank_clear,stage_bank_return,stage_parameters,stage_parameter_lookup,stage_parameter_return);
        if (record_path) {
            fprintf(stderr,"Record path index=%zu pc=%04x frames=%u result=%d\n",
                record_index,theron_v1_native_frontend_pc(s),frames,result);
            assert(record_index==RECORD_PATH_COUNT && result==THERON_FRONTEND_STEP &&
#ifdef THERON_ZIP_STAGE_PROBE
                (mapped_stream ? mapped_phase==20 && mapped_return_phase==6 &&
                    mapped_signal_phase==6 && (mapped_input ?
                    mapped_pad_phase==16 && theron_v1_native_frontend_pc(s)==0x432bu :
                    mapped_pad_phase==7 && theron_v1_native_frontend_pc(s)==(jp ? 0x755cu : 0x755au)) :
                    theron_v1_native_frontend_pc(s)==0x48aeu));
#else
                theron_v1_native_frontend_pc(s)==0x4328u);
#endif
            theron_v1_native_frontend_close(s);
            free(font_card);
            free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 0;
        }
        if (initializer_probe) {
            fprintf(stderr,"Stage initializer phase=%u pc=%04x frames=%u\n",
                initializer_phase,theron_v1_native_frontend_pc(s),frames);
            assert(initializer_phase==5 && result==THERON_FRONTEND_STEP &&
                theron_v1_native_frontend_pc(s)==0x34eau);
            theron_v1_native_frontend_close(s);
            free(font_card);
            free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
            return 0;
        }
        if (idle_long) {
            if (idle_long_index<idle_long_count)
                fprintf(stderr,"Idle milestone %zu/%zu expected=%04x rejected MPR2=%02x MPR3=%02x\n",
                    idle_long_index,idle_long_count,idle_long_path[idle_long_index],
                    rejected_mpr2,rejected_mpr3);
            assert(idle_long_index==idle_long_count);
            assert(idle_long_irq_record && result==THERON_FRONTEND_STEP &&
                theron_v1_native_frontend_pc(s)==0x511bu);
        }
        if (idle_stage) {

            assert(frames && idle_call && nested && scanned && descriptor && service &&
                transfer && cd_call && cd_return && tail_clear && tail_return &&
                caller_return && idle_scene_tail && idle_scene_count && idle_scene_call &&
                idle_scene_return && idle_scene_sub && idle_sprite_palette && idle_sprite_return &&
                idle_repeat_transfer && idle_repeat_return && idle_repeat_cd &&
                idle_repeat_cd_return && idle_repeat_done && idle_bank_call &&
                idle_indexed && idle_next_cd && idle_dispatch && idle_indexed_transfer && idle_transfer_return && idle_ad_call && idle_ad_return && idle_later_stage &&
                idle_next_index && idle_next_return && idle_dispatch_target && idle_far_call && idle_far_target && idle_wait_index==idle_wait_limit);
            assert((idle_windows&7u)==7u);
            if (!idle_extended) assert(ram[0x5a]==0);
            assert(idle_return_index==sizeof idle_return_path/sizeof idle_return_path[0]);
        }
        else assert(frames && selected && cleared && trampoline && graphics && work && next_stage &&
            flags_done && flags_advance && command && indexed && stage_service && stage_transfer && stage_return && stage_copy && stage_bit_loop && stage_copy_return && stage_cd && stage_cd_return && stage_result && stage_next && stage_lookup && stage_append && stage_append_return && stage_wait && stage_wait_return && stage_record && stage_record_return &&
            stage_far && stage_bank && stage_initializer && stage_init_call && stage_init_return && stage_setup && stage_shift_return && stage_next_call && stage_nested_call && stage_palette_return && stage_dynamic_return && stage_record_end && stage_product_end && stage_row && stage_bank80 && stage_stream && stage_object && stage_object_return && stage_next_object && stage_next_return && stage_third_object && stage_control_done && stage_control_return && stage_graphics_return && stage_next_logic && stage_sprite_return && stage_list_return && stage_sprite_record_return && stage_pointer_return && stage_scene_call && stage_scene_return && stage_scene_sub && stage_sprite_palette && stage_sprite_palette_return && stage_scroll_call && stage_scroll_return && stage_bank_dispatch && stage_slot_call && stage_slot_return && stage_record_dispatch && stage_pad_far && stage_pad_slot && stage_sprite_search && stage_sprite_clear && stage_vblank && stage_next_bank && stage_bank_clear && stage_bank_return && stage_parameters && stage_parameter_lookup && stage_parameter_return && stage_parameter_palette_call && stage_parameter_palette_return && stage_parameter_scene_return && stage_compare_return && stage_dispatch_call && stage_dispatch_region && stage_region_return && stage_region_next && stage_region_indexed && stage_region_nested_call && stage_region_nested_indexed && stage_region_nested_fields && stage_region_nested_service && stage_region_service_target && stage_region_service_prefix && stage_region_service_loop && stage_region_scale && stage_region_vdc && stage_region_address && stage_region_returned && stage_region_guard && stage_region_index && stage_region_next_call &&
            stage_item_geometry && stage_item_row && stage_item_row_call && stage_item_fill &&
            stage_item_plane && stage_item_vdc && stage_item_row_return && stage_item_advance &&
            stage_item_branch && stage_item_done && stage_item_inner && stage_item_service &&
            stage_item_scale && stage_item_service_return && stage_item_callback &&
            stage_callback_index==callback_count);
        theron_v1_native_frontend_close(s);
        free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
        return 0;
    }
    assert(theron_v1_native_frontend_pad(s,0,true));
    assert(theron_v1_native_frontend_mouse(s,1,-1,0,true));
    unsigned frames=0,game_frames=0,ready_frames=0,steps=0;
    bool loaded_bank_return=false,boot_pointer_call=false,transfer_return=false;
    TheronV1NativeFrontendResult r=THERON_FRONTEND_STEP;
    while (steps++<600000000 && r==THERON_FRONTEND_STEP) {
        r=theron_v1_native_frontend_step(s,200);
        if (theron_v1_native_frontend_pc(s)==0x40b7u) loaded_bank_return=true;
        if (theron_v1_native_frontend_pc(s)==0x383eu) boot_pointer_call=true;
        if (theron_v1_native_frontend_pc(s)==0x4841u) transfer_return=true;
        if (r==THERON_FRONTEND_AUDIO) {
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2]={0};
            assert(theron_v1_native_frontend_mix(s,stereo,THERON_V1_ADPCM_MIX_MAX));
            r=THERON_FRONTEND_STEP;
        }
        if (r==THERON_FRONTEND_FRAME) {
            check_live_snapshot(s,&c.storage);
            frames++;
            if (theron_v1_native_frontend_game_started(s)) {
                game_frames++;
                if (game_frames==1u) {
                    TheronV1ScenePhysicalPad *port=theron_v1_native_frontend_port(s);
                    assert(port && port->mouse_clock);
                    uint8_t select=port->select,index=port->read_index,v;
                    uint8_t pending=port->mouse_pending,key_pending=port->mouse_key_pending;
                    uint8_t held=port->held;
                    TheronV1PceMousePort mouse=port->mouse;
                    port->select=0; port->read_index=0;
                    port->mouse.sel=false; port->mouse.buttons=0;
                    port->mouse_pending=0; port->mouse_key_pending=0;
                    /* PCE mouse wire bits are right=0 and left=1.
                     * A complete SDL click survives until the button read. */
                    assert(theron_v1_native_frontend_mouse_button(s,false,true,true));
                    assert(theron_v1_native_frontend_mouse_button(s,false,false,true));
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3d);
                    assert(theron_v1_native_frontend_mouse_button(s,true,true,true));
                    assert(theron_v1_native_frontend_mouse_button(s,true,false,true));
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3e);
                    assert(theron_v1_native_frontend_key_make(s,1,THERON_PAD_I));
                    theron_v1_native_frontend_key_release(s,1);
                    assert(theron_v1_native_frontend_key_make(s,2,THERON_PAD_II));
                    theron_v1_native_frontend_key_release(s,2);
                    /* A held keyboard binding survives repeated mouse
                     * button reads, including two keys for the same bit. */
                    assert(theron_v1_native_frontend_key_make(s,11,THERON_PAD_I));
                    assert(theron_v1_native_frontend_key_make(s,12,THERON_PAD_I));
                    assert(theron_v1_native_frontend_key_make(s,13,THERON_PAD_II));
                    assert(theron_v1_native_frontend_pad(s,THERON_PAD_I|THERON_PAD_II,true));
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3c);
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3c);
                    theron_v1_native_frontend_key_release(s,11);
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3c);
                    theron_v1_native_frontend_key_release(s,12);
                    assert(theron_v1_native_frontend_pad(s,THERON_PAD_II,true));
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3d);
                    theron_v1_native_frontend_key_release(s,13);
                    assert(theron_v1_native_frontend_pad(s,0,true));
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3f);
                    /* A held key can acquire a different binding when the
                     * host enters the dungeon. Do not retain its title Run
                     * mapping alongside the newly published Button I. */
                    assert(theron_v1_native_frontend_key_make(s,16,THERON_PAD_RUN));
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x37);
                    assert(theron_v1_native_frontend_pad(s,THERON_PAD_I,true));
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3e);
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3e);
                    theron_v1_native_frontend_key_release(s,16);
                    assert(theron_v1_native_frontend_pad(s,0,true));
                    /* Run and Select are also present in the low nibble
                     * forwarded by the host while held. Preserve short
                     * keyboard taps in mouse mode until a guest read. */
                    assert(theron_v1_native_frontend_key_make(s,14,THERON_PAD_RUN));
                    theron_v1_native_frontend_key_release(s,14);
                    assert(theron_v1_native_frontend_key_make(s,15,THERON_PAD_SELECT));
                    theron_v1_native_frontend_key_release(s,15);
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x33);
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3f);
                    assert(!theron_v1_native_frontend_key_make(s,3,THERON_PAD_UP));
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3f);
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3f);
                    assert(theron_v1_native_frontend_key_make(s,1,THERON_PAD_I));
                    assert(theron_v1_native_frontend_pad(s,0,false));
                    assert(theron_v1_scene_physical_pad_read(port,0x1ff000u,&v) && v==0x3f);
                    assert(theron_v1_native_frontend_pad(s,0,true));
                    port->select=select; port->read_index=index; port->held=held;
                    port->mouse=mouse; port->mouse_pending=pending; port->mouse_key_pending=key_pending;
                }
                if (vp.native_vdc_frame_ready) {
                    assert(vp.fb.data && vp.fb.w>0 && vp.fb.h>0 &&
                        vp.fb.stride>=vp.fb.w);
                    assert(vp.host_palette_source_count>0 &&
                        vp.host_palette_source_count<=THERON_V1_HOST_PALETTE_COLORS);
                    for (int y=0;y<vp.fb.h;y++) for (int x=0;x<vp.fb.w;x++)
                        assert(vp.fb.data[(size_t)y*vp.fb.stride+x]<
                            vp.host_palette_source_count);
                    if (vp.native_vdc_frame_current) {
                        const uint32_t *raster=NULL;
                        size_t stride=0;
                        unsigned width=0,height=0;
                        assert(theron_v1_native_frontend_debug_active_raster(s,
                            &raster,&stride,&width,&height));
                        assert(raster && width>0 && width<=stride && height>0 && height<=512);
                        assert(vp.fb.h==232 && vp.native_projection.width==vp.fb.w);
                    }
                    ready_frames++;
                }
                assert(theron_v1_native_frontend_mouse(s,1,-1,0,true));
            }
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2]={0};
            while (theron_v1_native_frontend_mix(s,stereo,THERON_V1_ADPCM_MIX_MAX)) {}
            if (ready_frames>=2 && frames>=100) break;
            assert(theron_v1_native_frontend_next_frame(s));
            const uint32_t *raster=NULL;
            size_t stride=0;
            unsigned width=0,height=0;
            assert(!theron_v1_native_frontend_debug_active_raster(s,
                &raster,&stride,&width,&height));
            r=THERON_FRONTEND_STEP;
        }
    }
    assert(theron_v1_native_frontend_psg_writes(s)>0);
    fprintf(stderr,"native frontend result=%d frames=%u ready=%u steps=%u pc=%04x vector=%04x\n",
        r,frames,ready_frames,steps,theron_v1_native_frontend_pc(s),
        theron_v1_native_frontend_vector(s));
    fprintf(stderr,"game_frames=%u started=%d loaded_return=%d pointer_call=%d transfer_return=%d backup=%02x%02x%02x%02x\n",
        game_frames,theron_v1_native_frontend_game_started(s),loaded_bank_return,
        boot_pointer_call,transfer_return,backup[0],backup[1],backup[2],backup[3]);
    assert(game_frames>=2 && ready_frames>=2 && !memcmp(backup,"HUBM",4) &&
        theron_v1_native_frontend_game_started(s) && loaded_bank_return && boot_pointer_call &&
        transfer_return);
    /* Optional pre-existing Mednafen JP .sav reference. The native cold
     * source path writes backup RAM in place. Compare the complete image
     * before closing the session, without modifying the reference file. */
    const char *reference=jp ? getenv("FIRESTAFF_THERON_BRAM_REFERENCE_JP") : NULL;
    if (reference) {
        size_t size=0;
        uint8_t *expected=load(reference,&size);
        assert(size==sizeof backup);
        size_t differences=0,first=sizeof backup;
        for (size_t i=0;i<sizeof backup;i++) {
            if (backup[i]!=expected[i]) {
                if (!differences) first=i;
                ++differences;
            }
        }
        free(expected);
        if (differences)
            fprintf(stderr,"JP BRAM differs from Mednafen reference at offset %zu (%zu bytes)\n",
                first,differences);
        assert(!differences);
        fprintf(stderr,"PASS: native JP cold BRAM matches all 2048 Mednafen reference bytes\n");
    }
    theron_v1_native_frontend_close(s);
    free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
    return 0;
}
