#include "theron_v1_syscard_bm_read_empty.h"
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_native_bram_file.h"
#include "theron_v1_native_boot_pointer.h"
#include <string.h>

static bool usable(const TheronV1ColdStage2Timed *t)
{
    return t && t->bound && t->host && t->host->bound && t->host->bus.bound &&
        t->audio && t->audio->line && t->audio->audio && !t->faulted &&
        !t->audio->faulted && !t->audio->line->faulted;
}

bool theron_v1_native_bm_begin(TheronV1NativeBmCoordinator *c,
    TheronV1ColdStage2Timed *t,bool deleting,TheronV1CpuClockSpeed speed)
{
    if (!c || c->active || !usable(t) || !t->service_wait || t->busy ||
        t->audio->busy || t->audio->line->between_frames || t->pending_master ||
        t->bm_active || t->startup_call_active || t->cd_exec_active ||
        t->cd_prefix_phase) return false;
    TheronV1BmPrefix prefix={0};
    if (!theron_v1_syscard_bm_prefix_begin(&prefix,&t->host->bus,
            &t->host->cpu,deleting,speed)) return false;
    *c=(TheronV1NativeBmCoordinator){.stage=t,.prefix=prefix,.active=true};
    t->bm_entry=t->host->cpu;
    t->bm_active=true;
    return true;
}

bool theron_v1_native_startup_bm_begin(TheronV1NativeBmCoordinator *c,
    TheronV1ColdStage2Timed *t,TheronV1CpuClockSpeed speed)
{
    if (!c || c->active || !usable(t) || !t->service_wait || t->busy ||
        t->audio->busy || t->audio->line->between_frames || t->pending_master ||
        t->bm_active || !t->startup_call_active || t->startup_service_active ||
        t->cd_exec_active || t->cd_prefix_phase) return false;
    TheronV1BmPrefix prefix={0};
    if (!theron_v1_syscard_bm_startup_prefix_begin(&prefix,t->host,speed)) return false;
    *c=(TheronV1NativeBmCoordinator){.stage=t,.prefix=prefix,.active=true};
    t->bm_entry=t->host->cpu; t->bm_active=true;
    return true;
}

bool theron_v1_native_loaded_bm_free_begin(TheronV1NativeBmCoordinator *c,
    TheronV1ColdStage2Timed *t,TheronV1CpuClockSpeed speed)
{
    if (!c || c->active || !usable(t) || !t->service_wait || t->busy ||
        t->audio->busy || t->audio->line->between_frames || t->pending_master ||
        t->bm_active || t->startup_call_active || t->startup_service_active ||
        t->cd_exec_active || t->cd_prefix_phase) return false;
    TheronV1SceneColdHost *h=t->host;
    TheronV1SceneColdMappedBus *b=&h->bus;
    if (h->waiting || h->cpu.pc!=0xe04b || b->backup_enabled ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        !b->storage.backup_ram || b->storage.backup_size<2048) return false;
    bool empty;
    if (!theron_v1_native_bram_formatted(b->storage.backup_ram,&empty)) return false;
    static const uint8_t call[]={0x20,0x4b,0xe0,0xa5,0xfc,0xc9,0x9b,
        0xa5,0xfd,0xe9,0x01,0x60};
    static const uint8_t caller[]={0x20,0x12,0x45,0x10,0x06};
    uint8_t v;
    for (unsigned i=0;i<sizeof call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4512u+i),&v) || v!=call[i]) return false;
    for (unsigned i=0;i<sizeof caller;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x42b1u+i),&v) || v!=caller[i]) return false;
    const uint8_t frame[]={0x14,0x45,0xb3,0x42};
    for (unsigned i=0;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(b,
            (uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+1u+i)),&v) || v!=frame[i]) return false;
    if (!theron_v1_native_stage_root_frame(b,h->cpu.sp,4u)) return false;
    /* Borrow the cold host external-call receipt only while the live
     * System Card prefix/body and VBlank return own this JSR frame. */
    uint16_t old_target=h->external_target,old_resume=h->external_resume;
    uint8_t old_sp=h->external_sp;
    h->waiting=true; h->external_target=0xe04b; h->external_resume=0x4515;
    h->external_sp=(uint8_t)(h->cpu.sp+2u);
    TheronV1BmPrefix prefix={0};
    if (!theron_v1_syscard_bm_startup_prefix_begin(&prefix,h,speed)) {
        h->waiting=false; h->external_target=old_target;
        h->external_resume=old_resume; h->external_sp=old_sp; return false;
    }
    *c=(TheronV1NativeBmCoordinator){.stage=t,.prefix=prefix,.active=true};
    t->bm_entry=h->cpu; t->bm_active=true;
    return true;
}

static void interrupt_snapshot(TheronV1NativeBmCoordinator *c)
{
    c->interrupted=c->stage->host->cpu;
    memcpy(c->mpr,c->stage->host->bus.mpr,8);
}

static bool restored(const TheronV1NativeBmCoordinator *c)
{
    const TheronV1ColdCpu *a=&c->interrupted,*b=&c->stage->host->cpu;
    return a->pc==b->pc && a->a==b->a && a->x==b->x && a->y==b->y &&
        !((a->p^b->p)&~0x10u) && a->sp==b->sp && !memcmp(c->mpr,c->stage->host->bus.mpr,8);
}

bool theron_v1_native_bm_irq_resume(TheronV1NativeBmCoordinator *c,
    TheronV1CpuClockSpeed speed)
{
    if (!c || !c->active || !c->external || !usable(c->stage) ||
        c->stage->audio->line->between_frames || !restored(c) ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW)) return false;
    c->prefix.speed=speed;
    c->irq=(TheronV1NativeResetIrqEntry){0};
    c->external=false; c->irq_active=false;
    return true;
}

TheronV1NativeBmResult theron_v1_native_bm_step(TheronV1NativeBmCoordinator *c,
    TheronV1CpuIrqSample sample,TheronColdServiceSpeed speed,void *context,uint64_t budget)
{
    if (!c || !c->active || c->faulted || !usable(c->stage) || !speed)
        return THERON_NATIVE_BM_ERROR;
    TheronV1ColdStage2Timed *t=c->stage;
    if (t->busy || t->audio->busy || !t->service_wait || !t->bm_active)
        return THERON_NATIVE_BM_ERROR;
    if (t->audio->line->between_frames) return THERON_NATIVE_BM_FRAME;
    if (c->external) return THERON_NATIVE_BM_IRQ_EXTERNAL;
    t->busy=true;
    if (c->body.bound) {
        TheronV1BmBodyResult r=c->write_body ?
            (c->read_body ? theron_v1_syscard_bm_read_body_step(&c->body,t->audio,budget) :
                            theron_v1_syscard_bm_write_body_step(&c->body,t->audio,budget)) :
            theron_v1_syscard_bm_empty_body_step(&c->body,t->audio,speed,context,budget);
        t->busy=false;
        if (r==THERON_BM_BODY_FRAME) return THERON_NATIVE_BM_FRAME;
        if (r==THERON_BM_BODY_STEP) return THERON_NATIVE_BM_STEP;
        if (r==THERON_BM_BODY_WRITE) { c->write_body=true; return THERON_NATIVE_BM_STEP; }
        if (r==THERON_BM_BODY_READ) {
            c->write_body=true; c->read_body=true; return THERON_NATIVE_BM_STEP;
        }
        if (r==THERON_BM_BODY_READY && c->write_body) {
            c->write_body=false; c->body.pc=0xfc7f;
            return THERON_NATIVE_BM_STEP;
        }
        if (r!=THERON_BM_BODY_READY) goto fault;
        if (!c->prefix.startup_target) {
            uint8_t lo,hi;
            uint8_t sp=c->prefix.initial.sp;
            if (!theron_v1_scene_cold_bus_read(&t->host->bus,
                    (uint16_t)(0x2100u|(uint8_t)(sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(&t->host->bus,
                    (uint16_t)(0x2100u|(uint8_t)(sp+2u)),&hi)) goto fault;
            t->bm_read=(TheronV1BmReadEmpty){.bus=&t->host->bus,
                .sp=sp,.phase=0,
                .return_address=(uint16_t)(lo|((uint16_t)hi<<8)),
                .signature_unwind=c->body.signature_unwind,.read_result=c->read_body,
                .deleting=c->prefix.deleting,.write_result=c->prefix.initial.pc==0xe051};
            t->bm_active=true; c->active=false;
            return THERON_NATIVE_BM_WAIT;
        }
        t->startup_service=(TheronV1ColdService){.host=t->host,.speed=speed,
            .context=context,.phase=THERON_COLD_SERVICE_HIGH,
            .bm_signature_unwind=c->body.signature_unwind};
        t->bm_active=false; t->startup_service_active=true;
        c->active=false;
        return THERON_NATIVE_BM_WAIT;
    }
    if (c->irq_active) {
        int r=theron_v1_native_irq1_step_live(&t->host->bus,&t->host->cpu,
            t->audio,c->prefix.speed,&c->irq,budget);
        t->busy=false;
        if (r<0) goto fault;
        if (t->audio->line->between_frames) return THERON_NATIVE_BM_FRAME;
        if (r==0) return THERON_NATIVE_BM_STEP;
        if (!c->irq.completed) {
            c->external=true;
            return THERON_NATIVE_BM_IRQ_EXTERNAL;
        }
        if (!restored(c)) goto fault;
        c->irq_active=false;
        c->irq=(TheronV1NativeResetIrqEntry){0};
        return THERON_NATIVE_BM_STEP;
    }
    TheronV1BmPrefixResult r=theron_v1_syscard_bm_prefix_step(&c->prefix,
        &t->host->bus,&t->host->cpu,t->audio,speed,context,sample,budget);
    if (r==THERON_BM_PREFIX_IRQ) {
        interrupt_snapshot(c);
        if (theron_v1_cpu_irq_vector(sample)!=0xfff8u) {
            c->external=true; t->busy=false;
            return THERON_NATIVE_BM_IRQ_EXTERNAL;
        }
        if (!theron_v1_native_irq1_enter_live(&t->host->bus,&t->host->cpu,
                t->audio,c->prefix.speed,sample,&c->irq,budget)) {
            t->busy=false; goto fault;
        }
        c->irq_active=true; t->busy=false;
        return t->audio->line->between_frames ? THERON_NATIVE_BM_FRAME : THERON_NATIVE_BM_STEP;
    }
    if (r==THERON_BM_PREFIX_READY) {
        if (c->prefix.startup_target) {
            bool ok=theron_v1_syscard_bm_empty_body_begin(&c->body,&c->prefix,t->host);
            t->busy=false;
            if (!ok) goto fault;
            return THERON_NATIVE_BM_STEP;
        } else if (c->prefix.initial.pc==0xe051 ||
            (t->host->bus.storage.backup_ram &&
            t->host->bus.storage.backup_size>=2048u &&
            (memcmp(t->host->bus.storage.backup_ram,"HUBM",4) ||
             (t->host->bus.storage.backup_ram[16] ||
              t->host->bus.storage.backup_ram[17])))) {
            bool ok=theron_v1_syscard_bm_cold_body_begin(&c->body,&c->prefix,t->host);
            t->busy=false;
            if (!ok) goto fault;
            return THERON_NATIVE_BM_STEP;
        } else {
            TheronV1BmReadResult result=theron_v1_syscard_bm_after_prefix(&t->bm_read,
                &c->prefix,&t->host->bus,&t->host->cpu,speed,context);
            t->busy=false;
            if (result!=THERON_BM_READ_HIGH) goto fault;
        }
        c->active=false;
        return THERON_NATIVE_BM_WAIT;
    }
    t->busy=false;
    if (r==THERON_BM_PREFIX_FRAME) return THERON_NATIVE_BM_FRAME;
    if (r==THERON_BM_PREFIX_STEP) return THERON_NATIVE_BM_STEP;
fault:
    c->faulted=true;
    t->faulted=true;
    return THERON_NATIVE_BM_ERROR;
}
