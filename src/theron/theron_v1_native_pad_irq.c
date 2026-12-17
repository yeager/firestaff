#include "theron_v1_native_pad_irq.h"
#include "theron_v1_scene_media_internal.h"

typedef struct {
    TheronV1NativeColdRuntime *runtime;
    TheronV1NativePadLastCycle sample;
    void *context;
    uint64_t budget;
    unsigned ratio;
    bool failed;
} PadBus;

static void advance(void *opaque,unsigned cycles)
{
    PadBus *b=opaque;
    if (b->failed) return;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        &b->runtime->audio,(uint64_t)cycles*b->ratio,b->budget,&used);
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) b->failed=true;
}
static TheronV1CpuIrqSample last_cycle(void *opaque,uint8_t p)
{
    PadBus *b=opaque; TheronV1CpuIrqSample s={0};
    advance(b,1);
    if (!b->failed && !b->sample(b->context,p,&s)) b->failed=true;
    return s;
}
static uint8_t read_byte(void *opaque,uint16_t address)
{
    PadBus *b=opaque; uint8_t value=0;
    if (!b->failed && !theron_v1_scene_cold_bus_read(&b->runtime->host.bus,address,&value))
        b->failed=true;
    return value;
}
static uint8_t peek_byte(void *opaque,uint16_t address)
{
    PadBus *b=opaque;
    unsigned bank=b->runtime->host.bus.mpr[address>>13];
    /* The source helper peeks only code and stack. Never acknowledge I/O. */
    if (bank>=0x40u && !(bank>=0x68u && bank<=0x87u) &&
        bank!=0xf7u && !(bank>=0xf8u && bank<=0xfbu)) {
        b->failed=true; return 0;
    }
    return read_byte(opaque,address);
}
static void write_byte(void *opaque,uint16_t address,uint8_t value)
{
    PadBus *b=opaque;
    if (!b->failed && !theron_v1_scene_cold_bus_write(&b->runtime->host.bus,address,value))
        b->failed=true;
}
TheronV1NativePadResult theron_v1_native_pad_irq_run(TheronV1NativeColdRuntime *r,
    const TheronV1HostPadSource *source,TheronV1ScenePhysicalPad *pad,
    TheronV1CpuClockSpeed speed,uint64_t budget,TheronV1NativePadLastCycle sample,
    void *context,TheronV1HostPadResult *out)
{
    if (!r || !r->bound || !r->host.bound || !r->host.bus.bound || !source || !source->ready ||
        !pad || !sample || !out || r->host.bus.mpr[0]!=0xff || r->host.bus.mpr[1]!=0xf8 ||
        r->video.fallback_context!=pad || r->video.read_fallback!=theron_v1_scene_physical_pad_read ||
        r->video.write_fallback!=theron_v1_scene_physical_pad_write ||
        r->video.cold!=&r->host.bus || r->line.display!=r->video.display ||
        r->host.bus.storage.read_other!=theron_v1_scene_physical_video_io_read ||
        r->host.bus.storage.write_other!=theron_v1_scene_physical_video_io_write ||
        r->host.bus.storage.other_context!=&r->video ||
        r->audio.line!=&r->line || !r->line.display || !r->audio.audio ||
        r->host.cpu.pc!=(source->jp ? 0x44b0u : 0x44b6u) || (r->host.cpu.p&0x24u)!=4u)
        return THERON_NATIVE_PAD_INVALID;
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : speed==THERON_CPU_CLOCK_LOW ? 12u : 0u;
    if (!ratio) return THERON_NATIVE_PAD_INVALID;
    if (r->line.faulted || r->audio.faulted) return THERON_NATIVE_PAD_FAILED;
    if (r->line.busy || r->audio.busy || r->cold.busy || r->cold.pending_master ||
        r->execution.busy || r->startup.busy || r->line.between_frames)
        return THERON_NATIVE_PAD_BLOCKED;
    /* The longest supported path is 92 cycles including RTS. Do not enter
     * a fragment that could cross a physical frame handoff. VCE bit 2 can
     * select either 262 or 263 lines, so use the smaller modulus. */
    uint64_t ticks=92u*ratio;
    if (!theron_v1_host_line_clock_can_advance(&r->line,ticks,budget))
        return THERON_NATIVE_PAD_BLOCKED;
    unsigned lines=(unsigned)((r->line.master.phase+ticks)/THERON_MASTER_TICKS_PER_LINE);
    if (r->line.display->scan.line+lines>=262u) return THERON_NATIVE_PAD_BLOCKED;
    TheronV1AdpcmSchedule probe=*r->audio.audio;
    TheronV1AdpcmAdvanceResult ar=theron_v1_adpcm_schedule_advance(&probe,ticks);
    if (ar==THERON_V1_ADPCM_ADVANCE_QUEUE_FULL) return THERON_NATIVE_PAD_BACKPRESSURE;
    if (ar!=THERON_V1_ADPCM_ADVANCE_OK) return THERON_NATIVE_PAD_INVALID;
    PadBus state={r,sample,context,budget,ratio,false};
    TheronV1HostCpuIrqBus bus={&state,advance,read_byte,peek_byte,write_byte,last_cycle};
    TheronV1ColdCpu c=r->host.cpu;
    TheronV1SystemIrq1Cpu cpu={{c.pc,c.p,c.sp},c.a,c.x,c.y};
    TheronV1HostPadResult result;
    TheronV1HostPadRoute route=theron_v1_host_pad_irq(source,&cpu,&bus,&result);
    if (state.failed) {
        r->line.faulted=true; r->audio.faulted=true;
        return THERON_NATIVE_PAD_FAILED;
    }
    if (route==THERON_HOST_PAD_INVALID) return THERON_NATIVE_PAD_INVALID;
    r->host.cpu=(TheronV1ColdCpu){cpu.core.pc,cpu.a,cpu.x,cpu.y,cpu.core.p,cpu.core.sp};
    *out=result;
    return route==THERON_HOST_PAD_RESET ? THERON_NATIVE_PAD_RESET : THERON_NATIVE_PAD_RETURN;
}

TheronV1NativeTailResult theron_v1_native_irq_tail_run(TheronV1NativeColdRuntime *r,
    const TheronV1HostIrqTailSource *source,TheronV1SceneClock *clock,
    TheronV1SceneSpriteIrq *sprites,TheronV1CpuClockSpeed speed,uint64_t budget,
    TheronV1NativePadLastCycle sample,void *context)
{
    if (!r || !r->bound || !r->host.bound || !r->host.bus.bound || !source || !source->ready ||
        !clock || !sprites || !sample || r->host.bus.mpr[0]!=0xff || r->host.bus.mpr[1]!=0xf8 ||
        r->video.cold!=&r->host.bus || r->line.display!=r->video.display ||
        r->host.bus.storage.read_other!=theron_v1_scene_physical_video_io_read ||
        r->host.bus.storage.write_other!=theron_v1_scene_physical_video_io_write ||
        r->host.bus.storage.other_context!=&r->video || r->audio.line!=&r->line ||
        !r->line.display || !r->audio.audio || r->host.cpu.pc!=(source->jp?0x4349u:0x434cu) ||
        (r->host.cpu.p&0x24u)!=4u) return THERON_NATIVE_TAIL_INVALID;
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH ? 3u : speed==THERON_CPU_CLOCK_LOW ? 12u : 0u;
    if (!ratio) return THERON_NATIVE_TAIL_INVALID;
    if (r->line.faulted || r->audio.faulted) return THERON_NATIVE_TAIL_FAILED;
    if (r->line.busy || r->audio.busy || r->cold.busy || r->cold.pending_master ||
        r->execution.busy || r->startup.busy || r->line.between_frames)
        return THERON_NATIVE_TAIL_BLOCKED;
    /* INC, JSR, LDA, branch and the longer INC/RTS path total 35 cycles. */
    uint64_t ticks=35u*ratio;
    if (!theron_v1_host_line_clock_can_advance(&r->line,ticks,budget))
        return THERON_NATIVE_TAIL_BLOCKED;
    unsigned lines=(unsigned)((r->line.master.phase+ticks)/THERON_MASTER_TICKS_PER_LINE);
    if (r->line.display->scan.line+lines>=262u) return THERON_NATIVE_TAIL_BLOCKED;
    TheronV1AdpcmSchedule probe=*r->audio.audio;
    TheronV1AdpcmAdvanceResult ar=theron_v1_adpcm_schedule_advance(&probe,ticks);
    if (ar==THERON_V1_ADPCM_ADVANCE_QUEUE_FULL) return THERON_NATIVE_TAIL_BACKPRESSURE;
    if (ar!=THERON_V1_ADPCM_ADVANCE_OK) return THERON_NATIVE_TAIL_INVALID;
    PadBus state={r,sample,context,budget,ratio,false};
    TheronV1HostCpuIrqBus bus={&state,advance,read_byte,peek_byte,write_byte,last_cycle};
    TheronV1ColdCpu c=r->host.cpu;
    TheronV1SystemIrq1Cpu cpu={{c.pc,c.p,c.sp},c.a,c.x,c.y};
    TheronV1SceneClock next_clock=*clock;
    TheronV1SceneSpriteIrq next_sprites=*sprites;
    TheronV1HostIrqTailRoute route=theron_v1_host_irq_tail(source,&cpu,&bus,&next_clock,&next_sprites);
    if (state.failed) {
        r->line.faulted=true; r->audio.faulted=true;
        return THERON_NATIVE_TAIL_FAILED;
    }
    if (route==THERON_IRQ_TAIL_INVALID) return THERON_NATIVE_TAIL_INVALID;
    r->host.cpu=(TheronV1ColdCpu){cpu.core.pc,cpu.a,cpu.x,cpu.y,cpu.core.p,cpu.core.sp};
    *clock=next_clock; *sprites=next_sprites;
    return route==THERON_IRQ_TAIL_GATE_RETURN ? THERON_NATIVE_TAIL_GATE_RETURN :
        THERON_NATIVE_TAIL_JOYPAD_CONTINUE;
}

static const uint8_t restore_code[]={0x68,0x53,0x40,0x68,0x53,0x08,0xfa,0x7a,0x68,0x40};

bool theron_v1_native_irq_restore_source_read(const uint8_t *t,size_t n,const char *md5,
    TheronV1NativeIrqRestoreSource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t code[sizeof restore_code];
    size_t base=jp?0x81800u:0x82000u;
    if (!t || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(t,n,md5) ||
        !scene_media_copy_user(t,n,md5,base+((jp?0x434fu:0x4352u)&8191u),code,sizeof code) ||
        memcmp(code,restore_code,sizeof code)) return false;
    *out=(TheronV1NativeIrqRestoreSource){true,jp};
    return true;
}

static void restore_finish(const TheronV1HostCpuIrqBus *b,uint8_t p,unsigned cycles)
{
    b->advance(b->context,cycles-1u); (void)b->last_cycle(b->context,p);
}
static uint8_t restore_pull(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    c->core.sp++;
    return b->read(b->context,(uint16_t)(0x2100u|c->core.sp));
}
static uint8_t restore_pop(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    restore_finish(b,c->core.p,4);
    uint8_t v=restore_pull(c,b);
    c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
    c->core.pc++;
    return v;
}

TheronV1NativeRestoreResult theron_v1_native_irq_restore_run(TheronV1NativeColdRuntime *r,
    const TheronV1NativeIrqRestoreSource *source,TheronV1CpuClockSpeed speed,
    uint64_t budget,TheronV1NativePadLastCycle sample,void *context,TheronV1CpuIrqSample *out)
{
    if (!r || !r->bound || !r->host.bound || !r->host.bus.bound || !source || !source->ready ||
        !sample || !out || r->host.bus.mpr[0]!=0xff || r->host.bus.mpr[1]!=0xf8 ||
        r->video.cold!=&r->host.bus || r->line.display!=r->video.display ||
        r->host.bus.storage.read_other!=theron_v1_scene_physical_video_io_read ||
        r->host.bus.storage.write_other!=theron_v1_scene_physical_video_io_write ||
        r->host.bus.storage.other_context!=&r->video || r->audio.line!=&r->line ||
        !r->line.display || !r->audio.audio ||
        r->host.cpu.pc!=(source->jp?0x434fu:0x4352u) || (r->host.cpu.p&0x24u)!=4u)
        return THERON_NATIVE_RESTORE_INVALID;
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:speed==THERON_CPU_CLOCK_LOW?12u:0u;
    if (!ratio) return THERON_NATIVE_RESTORE_INVALID;
    if (r->line.faulted || r->audio.faulted) return THERON_NATIVE_RESTORE_FAILED;
    if (r->line.busy || r->audio.busy || r->cold.busy || r->cold.pending_master ||
        r->execution.busy || r->startup.busy || r->line.between_frames)
        return THERON_NATIVE_RESTORE_BLOCKED;
    PadBus state={r,sample,context,budget,ratio,false};
    for (unsigned i=0;i<sizeof restore_code;i++)
        if (peek_byte(&state,(uint16_t)(r->host.cpu.pc+i))!=restore_code[i])
            return THERON_NATIVE_RESTORE_INVALID;
    if (state.failed) return THERON_NATIVE_RESTORE_INVALID;
    uint64_t ticks=37u*ratio;
    if (!theron_v1_host_line_clock_can_advance(&r->line,ticks,budget) ||
        r->line.display->scan.line+(r->line.master.phase+ticks)/THERON_MASTER_TICKS_PER_LINE>=262u)
        return THERON_NATIVE_RESTORE_BLOCKED;
    TheronV1AdpcmSchedule probe=*r->audio.audio;
    TheronV1AdpcmAdvanceResult ar=theron_v1_adpcm_schedule_advance(&probe,ticks);
    if (ar==THERON_V1_ADPCM_ADVANCE_QUEUE_FULL) return THERON_NATIVE_RESTORE_BACKPRESSURE;
    if (ar!=THERON_V1_ADPCM_ADVANCE_OK) return THERON_NATIVE_RESTORE_INVALID;
    TheronV1HostCpuIrqBus bus={&state,advance,read_byte,peek_byte,write_byte,last_cycle};
    TheronV1ColdCpu c=r->host.cpu;
    TheronV1SystemIrq1Cpu cpu={{c.pc,c.p,c.sp},c.a,c.x,c.y};
    cpu.a=restore_pop(&cpu,&bus);
    restore_finish(&bus,cpu.core.p,5); theron_v1_scene_cold_bus_set_mpr(&r->host.bus,6,cpu.a); cpu.core.pc+=2;
    cpu.a=restore_pop(&cpu,&bus);
    restore_finish(&bus,cpu.core.p,5); theron_v1_scene_cold_bus_set_mpr(&r->host.bus,3,cpu.a); cpu.core.pc+=2;
    cpu.x=restore_pop(&cpu,&bus);
    cpu.y=restore_pop(&cpu,&bus);
    cpu.a=restore_pop(&cpu,&bus);
    TheronV1CpuIrqSample irq={0};
    bool ok=theron_v1_host_cpu_rti(&cpu.core,&bus,&irq);
    if (!ok || state.failed) {
        r->line.faulted=true; r->audio.faulted=true;
        return THERON_NATIVE_RESTORE_FAILED;
    }
    r->host.cpu=(TheronV1ColdCpu){cpu.core.pc,cpu.a,cpu.x,cpu.y,cpu.core.p,cpu.core.sp};
    *out=irq;
    return THERON_NATIVE_RESTORE_RETURN;
}

static const uint8_t joypad_code[]={
    0xad,0x0d,0x29,0xc9,0x00,0xd0,0x07,0xad,0xb8,0x28,0x29,0x0f,0xd0,0x0a,
    0xa9,0x03,0x20,0x05,0x45,0x20,0x6b,0xd2,0x80,0x06,
    0x9c,0x20,0x29,0x9c,0x21,0x29
};
static void joy_source_code(bool jp,uint8_t *code)
{
    memcpy(code,joypad_code,sizeof joypad_code);
    if (!jp) { code[17]=0x0b; code[20]=0x79; }
}
static const uint8_t mapper_code[]={0x08,0x48,0x18,0x65,0x00,0x53,0x40,0x68,0x28,0x60};
bool theron_v1_native_joypad_source_read(const uint8_t *t,size_t n,const char *md5,
    TheronV1NativeJoypadSource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t code[sizeof joypad_code], mapper[sizeof mapper_code];
    uint8_t expected[sizeof joypad_code]; joy_source_code(jp,expected);
    size_t base=jp?0x81800u:0x82000u;
    if (!t || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(t,n,md5) ||
        !scene_media_copy_user(t,n,md5,base+((jp?0x470au:0x4710u)&8191u),code,sizeof code) ||
        !scene_media_copy_user(t,n,md5,base+((jp?0x4505u:0x450bu)&8191u),mapper,sizeof mapper) ||
        memcmp(code,expected,sizeof code) || memcmp(mapper,mapper_code,sizeof mapper)) return false;
    *out=(TheronV1NativeJoypadSource){true,jp};
    return true;
}

static void joy_nz(TheronV1SystemIrq1Cpu *c,uint8_t v)
{
    c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
}
static void joy_push(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint8_t v)
{
    b->write(b->context,(uint16_t)(0x2100u|c->core.sp),v); c->core.sp--;
}
static uint8_t joy_pull(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    c->core.sp++;
    return b->read(b->context,(uint16_t)(0x2100u|c->core.sp));
}
static void joy_jsr(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint16_t target)
{
    restore_finish(b,c->core.p,7);
    uint16_t ret=(uint16_t)(c->core.pc+2u);
    joy_push(c,b,(uint8_t)(ret>>8)); joy_push(c,b,(uint8_t)ret);
    c->core.pc=target;
}
static void joy_mapper(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,
    TheronV1SceneColdMappedBus *mapped)
{
    restore_finish(b,c->core.p,3); c->core.p&=(uint8_t)~0x20u;
    joy_push(c,b,(uint8_t)(c->core.p|0x10u));
    restore_finish(b,c->core.p,3); joy_push(c,b,c->a);
    restore_finish(b,c->core.p,2); c->core.p&=(uint8_t)~1u;
    restore_finish(b,c->core.p,4);
    uint8_t v=b->read(b->context,0x2000u),a=c->a;
    unsigned sum=(unsigned)a+v;
    c->a=(uint8_t)sum;
    c->core.p=(uint8_t)((c->core.p&~0x41u)|(sum>>8u)|
        ((~(a^v)&(a^c->a)&0x80u)?0x40u:0u));
    joy_nz(c,c->a);
    restore_finish(b,c->core.p,5); theron_v1_scene_cold_bus_set_mpr(mapped,6,c->a);
    restore_finish(b,c->core.p,4); c->a=joy_pull(c,b); joy_nz(c,c->a);
    restore_finish(b,c->core.p,4); c->core.p=joy_pull(c,b);
    restore_finish(b,c->core.p,7);
    uint16_t lo=joy_pull(c,b),hi=joy_pull(c,b);
    c->core.pc=(uint16_t)((lo|(hi<<8u))+1u);
}

TheronV1NativeJoypadResult theron_v1_native_joypad_prefix_run(
    TheronV1NativeColdRuntime *r,const TheronV1NativeJoypadSource *source,
    TheronV1CpuClockSpeed speed,uint64_t budget,TheronV1NativePadLastCycle sample,void *context)
{
    if (!r || !r->bound || !r->host.bound || !r->host.bus.bound || !source || !source->ready ||
        !sample || r->host.bus.mpr[0]!=0xff || r->host.bus.mpr[1]!=0xf8 ||
        r->video.cold!=&r->host.bus || r->line.display!=r->video.display ||
        r->host.bus.storage.read_other!=theron_v1_scene_physical_video_io_read ||
        r->host.bus.storage.write_other!=theron_v1_scene_physical_video_io_write ||
        r->host.bus.storage.other_context!=&r->video || r->audio.line!=&r->line ||
        !r->line.display || !r->audio.audio ||
        r->host.cpu.pc!=(source->jp?0x470au:0x4710u) || (r->host.cpu.p&0x2cu)!=4u)
        return THERON_NATIVE_JOYPAD_INVALID;
    unsigned ratio=speed==THERON_CPU_CLOCK_HIGH?3u:speed==THERON_CPU_CLOCK_LOW?12u:0u;
    if (!ratio) return THERON_NATIVE_JOYPAD_INVALID;
    if (r->line.faulted || r->audio.faulted) return THERON_NATIVE_JOYPAD_FAILED;
    if (r->line.busy || r->audio.busy || r->cold.busy || r->cold.pending_master ||
        r->execution.busy || r->startup.busy || r->line.between_frames)
        return THERON_NATIVE_JOYPAD_BLOCKED;
    PadBus state={r,sample,context,budget,ratio,false};
    uint16_t base=r->host.cpu.pc,mapper=source->jp?0x4505u:0x450bu;
    uint8_t expected[sizeof joypad_code]; joy_source_code(source->jp,expected);
    for (unsigned i=0;i<sizeof joypad_code;i++)
        if (peek_byte(&state,(uint16_t)(base+i))!=expected[i])
            return THERON_NATIVE_JOYPAD_INVALID;
    for (unsigned i=0;i<sizeof mapper_code;i++)
        if (peek_byte(&state,(uint16_t)(mapper+i))!=mapper_code[i])
            return THERON_NATIVE_JOYPAD_INVALID;
    if (state.failed || peek_byte(&state,0x2922u)!=0 || state.failed)
        return THERON_NATIVE_JOYPAD_INVALID;
    /* Longest path includes the mapper subroutine and both JSRs. */
    uint64_t ticks=64u*ratio;
    if (!theron_v1_host_line_clock_can_advance(&r->line,ticks,budget) ||
        r->line.display->scan.line+(r->line.master.phase+ticks)/THERON_MASTER_TICKS_PER_LINE>=262u)
        return THERON_NATIVE_JOYPAD_BLOCKED;
    TheronV1AdpcmSchedule probe=*r->audio.audio;
    TheronV1AdpcmAdvanceResult ar=theron_v1_adpcm_schedule_advance(&probe,ticks);
    if (ar==THERON_V1_ADPCM_ADVANCE_QUEUE_FULL) return THERON_NATIVE_JOYPAD_BACKPRESSURE;
    if (ar!=THERON_V1_ADPCM_ADVANCE_OK) return THERON_NATIVE_JOYPAD_INVALID;
    TheronV1HostCpuIrqBus bus={&state,advance,read_byte,peek_byte,write_byte,last_cycle};
    TheronV1ColdCpu c=r->host.cpu;
    TheronV1SystemIrq1Cpu cpu={{c.pc,c.p,c.sp},c.a,c.x,c.y};
    restore_finish(&bus,cpu.core.p,5);
    cpu.a=read_byte(&state,0x290d); joy_nz(&cpu,cpu.a); cpu.core.pc+=3;
    restore_finish(&bus,cpu.core.p,2);
    cpu.core.p=(uint8_t)((cpu.core.p&~0x83u)|1u|(cpu.a&0x80u)|(cpu.a?0u:2u));
    cpu.core.pc+=2;
    bool call=cpu.a!=0;
    restore_finish(&bus,cpu.core.p,call?4:2); cpu.core.pc=call?(uint16_t)(base+14u):(uint16_t)(base+7u);
    if (!call) {
        restore_finish(&bus,cpu.core.p,5);
        cpu.a=read_byte(&state,0x28b8); joy_nz(&cpu,cpu.a); cpu.core.pc+=3;
        restore_finish(&bus,cpu.core.p,2); cpu.a&=15u; joy_nz(&cpu,cpu.a); cpu.core.pc+=2;
        call=cpu.a==0;
        restore_finish(&bus,cpu.core.p,call?2:4);
        cpu.core.pc=call?(uint16_t)(base+14u):(uint16_t)(base+24u);
    }
    if (call) {
        restore_finish(&bus,cpu.core.p,2); cpu.a=3; joy_nz(&cpu,cpu.a); cpu.core.pc+=2;
        joy_jsr(&cpu,&bus,mapper); joy_mapper(&cpu,&bus,&r->host.bus);
        joy_jsr(&cpu,&bus,source->jp?0xd26bu:0xd279u);
    }
    else {
        restore_finish(&bus,cpu.core.p,5); write_byte(&state,0x2920u,0); cpu.core.pc+=3;
        restore_finish(&bus,cpu.core.p,5); write_byte(&state,0x2921u,0); cpu.core.pc+=3;
    }
    if (state.failed) {
        r->line.faulted=true; r->audio.faulted=true;
        return THERON_NATIVE_JOYPAD_FAILED;
    }
    r->host.cpu=(TheronV1ColdCpu){cpu.core.pc,cpu.a,cpu.x,cpu.y,cpu.core.p,cpu.core.sp};
    return call?THERON_NATIVE_JOYPAD_CALL:THERON_NATIVE_JOYPAD_POST;
}
