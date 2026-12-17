#ifndef THERON_V1_SYSCARD_BM_WRITE_H
#define THERON_V1_SYSCARD_BM_WRITE_H
#include "theron_v1_scene_cold_mapped_bus.h"

/* System Card 3 BM_WRITE ($E051). This projection admits only an existing
 * valid record and a nonempty write ending at its current payload end.
 * The caller owns the live cold bus and all timing. No CPU is executed. */
typedef struct {
    uint8_t saved_a, return_a, return_x, flags_mask, flags_bits;
    uint16_t continuation;
    bool unwind_signature_failure;
} TheronV1BmWriteHandoff;

typedef enum {
    THERON_V1_BM_WRITE_UNSUPPORTED,
    THERON_V1_BM_WRITE_FAULT,
    THERON_V1_BM_WRITE_WAIT
} TheronV1BmWriteResult;

/* Read the live $20F8..$20FF parameters. On WAIT, the memory effects and
 * MPR restore have completed, and the caller must perform the BIOS VDC
 * wait/return at $FCAC. saved_a is restored by $FCD0 after the wait.
 * On signature failure the BIOS then unwinds to $FC44 and loads $FF.
 * return_a is the eventual caller-visible result.
 * Unsupported requests have no effects. FAULT can follow partial effects
 * and requires caller recovery. No CPU scratch or instruction timing is
 * projected except the saved-MPR work area and final count on success. */
/* Read-only preflight of the same live inputs used by begin. */
bool theron_v1_syscard_bm_write_supported(uint16_t vector,TheronV1SceneColdMappedBus *);
TheronV1BmWriteResult theron_v1_syscard_bm_write_begin(uint16_t vector,
    TheronV1SceneColdMappedBus *,TheronV1BmWriteHandoff *);
#endif
