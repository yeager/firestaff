#ifndef THERON_V1_HOST_CPU_IRQ_H
#define THERON_V1_HOST_CPU_IRQ_H
#include "theron_v1_scene_host_irq.h"

/* PC, P and SP are the only CPU registers touched. A/X/Y remain owned by
 * the caller. Bus callbacks use the live logical mapping, including stack
 * page $2100 and the IRQ vector page. */
typedef struct { uint16_t pc; uint8_t p,sp; } TheronV1HostCpuIrq;
typedef struct {
    void *context;
    void (*advance)(void *context,unsigned cpu_cycles);
    uint8_t (*read)(void *context,uint16_t address);
    uint8_t (*peek)(void *context,uint16_t address);
    void (*write)(void *context,uint16_t address,uint8_t value);
    TheronV1CpuIrqSample (*last_cycle)(void *context,uint8_t p);
} TheronV1HostCpuIrqBus;

/* Execute the eight-cycle IRQ1 entry after the VDC has been reserved at
 * the instruction boundary. The mapped vector is read live. The reservation
 * remains active for the source handler's later status read. The caller
 * owns execution from the resulting PC. No handler is assumed. */
bool theron_v1_host_cpu_irq_enter(TheronV1SceneHostIrq *host,
    TheronV1HostCpuIrq *cpu,const TheronV1HostCpuIrqBus *bus,
    TheronV1CpuIrqSample *last_sample);

/* Execute a live RTI opcode at the caller's current PC. Stack RAM and
 * mapping must remain stable during this instruction. Reads follow the
 * source CPU core's logical pull order; exact bus subcycles for RTI are
 * outside this projection. The caller owns reaching RTI, the IRQ frame
 * provenance and any subsequent interrupt acceptance. */
bool theron_v1_host_cpu_rti(TheronV1HostCpuIrq *cpu,
    const TheronV1HostCpuIrqBus *bus,TheronV1CpuIrqSample *last_sample);
#endif
