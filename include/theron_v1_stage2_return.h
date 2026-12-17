#ifndef THERON_V1_STAGE2_RETURN_H
#define THERON_V1_STAGE2_RETURN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    THERON_STAGE2_RETURN_INVALID = -1,
    THERON_STAGE2_RETURN_RETRY,
    THERON_STAGE2_RETURN_STAGE3
} TheronV1Stage2ReturnRoute;

/* Register projection immediately before executing the stage-three BRK.
 * This is not a full CPU context. The caller owns CPU flags, stack, IRQ
 * vector mapping, and the actual BRK execution. */
typedef struct {
    uint8_t a, x, y;
    uint16_t pc;
    bool negative, zero;
} TheronV1Stage2ReturnRegisters;

/* At the return from stage-two CD_READ. work_ram is the live CPU-visible
 * $2000..$3FFF window, including the $278A..$278C bytes. The caller supplies
 * the completed read's status and logical record, and retains ownership of
 * CD timing. The track and its MD5 must already be verified by the media
 * owner. On success, copy the verified sector to $3800, execute the
 * source's register loads, INY, STZ and forward overlapping TII, then stop
 * before the instruction at $3800. No System Card code is executed.
 *
 * Nonzero status takes the retry path without changing work_ram or output.
 * On invalid input both remain unchanged. The caller must provide disjoint
 * media, RAM and output buffers. Only the listed memory writes are modeled;
 * transient CPU stack accesses are outside this projection. */
TheronV1Stage2ReturnRoute theron_v1_stage2_return_from_media(
    const uint8_t *track,size_t track_size,const char *md5,
    uint32_t completed_record,uint8_t read_status,
    uint8_t *work_ram,size_t ram_size,TheronV1Stage2ReturnRegisters *out);
#endif
