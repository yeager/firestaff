#ifndef THERON_V1_HOST_PAD_IRQ_H
#define THERON_V1_HOST_PAD_IRQ_H
#include "theron_v1_system_irq1_dispatch.h"
typedef struct { bool ready,jp; } TheronV1HostPadSource;
typedef enum { THERON_HOST_PAD_INVALID=-1, THERON_HOST_PAD_RETURN,
    THERON_HOST_PAD_RESET } TheronV1HostPadRoute;
typedef struct { uint8_t first,second,latched; } TheronV1HostPadResult;
bool theron_v1_host_pad_source_read(const uint8_t *,size_t,const char *,
    TheronV1HostPadSource *);
/* At the pad subroutine entry after the game JSR. Caller owns stable mapped
 * code and stack, live bus timing and the IRQ frame. A reset leaves the JSR
 * frame on the stack; return executes RTS. No subsequent caller work is run. */
TheronV1HostPadRoute theron_v1_host_pad_irq(const TheronV1HostPadSource *,
    TheronV1SystemIrq1Cpu *,const TheronV1HostCpuIrqBus *,TheronV1HostPadResult *);
/* At the game raster branch's PLX/PLY/PLA/RTI. Caller owns the
 * proven IRQ frame and stable stack mapping. Returns the RTI sample. */
bool theron_v1_host_game_irq_restore(const TheronV1HostPadSource *,
    TheronV1SystemIrq1Cpu *,const TheronV1HostCpuIrqBus *,TheronV1CpuIrqSample *);
#endif
