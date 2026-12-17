#ifndef THERON_V1_SYSCARD_ADPCM_DISPATCH_H
#define THERON_V1_SYSCARD_ADPCM_DISPATCH_H
#include "theron_v1_adpcm_host.h"
#include "theron_v1_syscard_audio_source.h"

/* Stable register observations at the AD_STAT call boundary. These are
 * caller-owned hardware observations, not synthesized from decoder position.
 * If registers change during the BIOS reads, use the actual read values in
 * their respective fields. irq_1803 is used only when status_first bit 0 is
 * clear, and status_last only when control bit 5 is clear. */
typedef struct {
    uint8_t status_first_180c, irq_1803, control_180d, status_last_180c;
} TheronV1AdpcmStatReads;
typedef struct { uint8_t a, x; } TheronV1AdpcmStatRegisters;

/* Logical host outcomes, not BIOS error codes. */
typedef enum {
    THERON_V1_AD_DISPATCH_OK,
    THERON_V1_AD_DISPATCH_BUSY,
    THERON_V1_AD_DISPATCH_UNSUPPORTED,
    THERON_V1_AD_DISPATCH_NO_PARAMETERS,
    THERON_V1_AD_DISPATCH_UNLOADED
} TheronV1AdDispatchResult;

/* Dispatch only AD_PLAY, AD_STOP and AD_STAT. The caller owns all arguments,
 * hardware reads, clocking and host mixing on one thread. Initialize host to
 * zero before first use. PLAY requires zp_f8_ff and a nonzero host_rate.
 * STOP needs only device and host. STAT needs only reads and registers.
 * Unsupported requests and failed PLAY leave device and host unchanged.
 * STAT returns the exact A/X projection for the supplied ordered reads.
 * PLAY/STOP do not expose CPU registers or simulate BIOS timing. */
TheronV1AdDispatchResult theron_v1_syscard_adpcm_dispatch(
    uint16_t vector, const uint8_t zp_f8_ff[8],
    Theron_V1_AdpcmDevice *device, TheronV1AdpcmHost *host,
    uint32_t host_rate, const TheronV1AdpcmStatReads *reads,
    TheronV1AdpcmStatRegisters *registers);
#endif
