#ifndef THERON_V1_SYSCARD_BM_WRITE_BODY_H
#define THERON_V1_SYSCARD_BM_WRITE_BODY_H
#include "theron_v1_syscard_bm_empty_body.h"
/* Execute the supported formatted startup BM_WRITE path from $F958 to
 * $FC7F. The prefix has enabled backup RAM and selected low speed.
 * The caller resumes the common $FC7F restoration and VBlank wait. */
TheronV1BmBodyResult theron_v1_syscard_bm_write_body_step(TheronV1BmEmptyBody *,
    TheronV1HostAudioClockBridge *,uint64_t budget);
/* The read path shares the live directory, checksum and mapping helpers. */
TheronV1BmBodyResult theron_v1_syscard_bm_read_body_step(TheronV1BmEmptyBody *,
    TheronV1HostAudioClockBridge *,uint64_t budget);
#endif
