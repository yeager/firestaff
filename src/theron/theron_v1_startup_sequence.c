#include "theron_v1_startup_sequence.h"

bool theron_v1_startup_sequence_read(const uint8_t *raw,size_t size,const char *md5,
    TheronV1StartupSequenceSource *out)
{
    TheronV1StartupSequenceSource s={0};
    if (!out || !theron_v1_startup_far_source_read(raw,size,md5,&s.far) ||
        !theron_v1_startup_clear_source_read(raw,size,md5,&s.clear) ||
        !theron_v1_startup_mapper_source_read(raw,size,md5,&s.mapper) ||
        !theron_v1_startup_palette_entry_source_read(raw,size,md5,&s.palette) ||
        !theron_v1_startup_wait_source_read(raw,size,md5,&s.wait) ||
        !theron_v1_startup_palette_next_source_read(raw,size,md5,&s.palette_next) ||
        !theron_v1_startup_finish_source_read(raw,size,md5,&s.finish)) return false;
    s.ready=true; *out=s; return true;
}
TheronV1StartupSequenceResult theron_v1_startup_sequence_step(
    const TheronV1StartupSequenceSource *s,TheronV1StartupSequence *st,
    TheronV1SystemIrq1Cpu *cpu,uint8_t mpr[8],const TheronV1HostCpuIrqBus *bus,
    const TheronV1SceneClock *clock,TheronV1VdcDisplayClock *video,
    TheronV1SceneHostIrq *host,const TheronV1SceneWaitHardware *hw,uint16_t *vector)
{
    if (!s || !s->ready || !st || !cpu || !mpr || !bus || !clock ||
        !video || !host || !hw || !vector) return THERON_SEQUENCE_INVALID;
    switch (st->phase) {
    case 0: {
        uint8_t initial_mpr6=mpr[6];
        TheronV1StartupFarResult r=theron_v1_startup_far_entry_step(&s->far,&st->far,cpu,mpr,bus);
        if (r==THERON_START_FAR_INVALID) return THERON_SEQUENCE_INVALID;
        if (!st->started) { st->saved_mpr6=initial_mpr6; st->started=true; }
        if (r==THERON_START_FAR_CALLEE) st->phase=1;
        return THERON_SEQUENCE_STEP;
    }
    case 1: {
        TheronV1StartupClearResult r=theron_v1_startup_clear_step(&s->clear,&st->clear,cpu,mpr,bus);
        if (r==THERON_START_CLEAR_INVALID) return THERON_SEQUENCE_INVALID;
        if (r==THERON_START_CLEAR_MAPPER) st->phase=2;
        return THERON_SEQUENCE_STEP;
    }
    case 2: {
        TheronV1StartupMapperResult r=theron_v1_startup_mapper_step(&s->mapper,&st->mapper,cpu,mpr,bus);
        if (r==THERON_START_MAPPER_INVALID) return THERON_SEQUENCE_INVALID;
        if (r==THERON_START_MAPPER_RETURN) st->phase=3;
        return THERON_SEQUENCE_STEP;
    }
    case 3: {
        TheronV1StartupPaletteEntryResult r=theron_v1_startup_palette_entry_step(
            &s->palette,&st->palette,cpu,mpr,bus);
        if (r==THERON_START_PALETTE_INVALID) return THERON_SEQUENCE_INVALID;
        if (r==THERON_START_PALETTE_WAIT) st->phase=4;
        return THERON_SEQUENCE_STEP;
    }
    case 4: case 6: {
        bool timed=cpu->core.pc==(s->wait.wait.jp?0x452bu:0x4531u) ||
            cpu->core.pc==(s->wait.wait.jp?0x452eu:0x4534u);
        TheronV1StartupWaitResult r=theron_v1_startup_wait_step(&s->wait,&st->wait,cpu,mpr,
            bus,clock,video,host,hw,vector);
        if (r==THERON_START_WAIT_INVALID) return THERON_SEQUENCE_INVALID;
        if (r==THERON_START_WAIT_VDC_IRQ) return THERON_SEQUENCE_VDC_IRQ;
        if (r==THERON_START_WAIT_OTHER_IRQ) return THERON_SEQUENCE_OTHER_IRQ;
        if (r==THERON_START_WAIT_RETURN) {
            if (st->phase==4 && cpu->core.pc==0xd637u) st->phase=5;
            else if (st->phase==6 && cpu->core.pc==0xd649u) st->phase=7;
            else return THERON_SEQUENCE_INVALID;
            return THERON_SEQUENCE_STEP;
        }
        return timed ? THERON_SEQUENCE_TIMED_STEP : THERON_SEQUENCE_STEP;
    }
    case 5: {
        TheronV1StartupPaletteNextResult r=theron_v1_startup_palette_next_step(
            &s->palette_next,&st->palette_next,cpu,mpr,bus);
        if (r==THERON_START_PNEXT_INVALID) return THERON_SEQUENCE_INVALID;
        if (r==THERON_START_PNEXT_WAIT) st->phase=6;
        return THERON_SEQUENCE_STEP;
    }
    case 7: {
        TheronV1StartupFinishResult r=theron_v1_startup_finish_step(
            &s->finish,&st->finish,cpu,mpr,bus);
        if (r==THERON_START_FINISH_INVALID) return THERON_SEQUENCE_INVALID;
        if (r==THERON_START_FINISH_WRAPPER) st->phase=8;
        return THERON_SEQUENCE_STEP;
    }
    case 8: {
        TheronV1StartupFarReturn r=theron_v1_startup_far_return_step(
            &s->far,st->saved_mpr6,cpu,mpr,bus);
        if (r==THERON_START_FRET_INVALID) return THERON_SEQUENCE_INVALID;
        if (r==THERON_START_FRET_CALLER) {
            st->phase=9; return THERON_SEQUENCE_RETURN;
        }
        return THERON_SEQUENCE_STEP;
    }
    default: return THERON_SEQUENCE_INVALID;
    }
}
