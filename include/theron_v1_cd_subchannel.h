#ifndef THERON_V1_CD_SUBCHANNEL_H
#define THERON_V1_CD_SUBCHANNEL_H
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
typedef struct TheronV1CdToc TheronV1CdToc;
typedef struct TheronV1CdSubchannel TheronV1CdSubchannel;
/* Original US CloneCD .sub, 96 deinterleaved P-W bytes per sector.
 * Only the pinned full image is accepted. No data is generated for other
 * editions. The owner copies the input and starts with reset Q state. */
TheronV1CdSubchannel *theron_v1_cd_subchannel_open(const uint8_t *,size_t);
/* Generate drive-protocol Q for the pinned JP Rev 1 CUE layout. This is
 * derived from its authenticated TOC, not a physical subchannel dump. */
TheronV1CdSubchannel *theron_v1_cd_subchannel_open_jp_original(const TheronV1CdToc *);
bool theron_v1_cd_subchannel_is_us_original(const TheronV1CdSubchannel *);
bool theron_v1_cd_subchannel_matches_jp_original(const TheronV1CdSubchannel *,const TheronV1CdToc *);
void theron_v1_cd_subchannel_close(TheronV1CdSubchannel *);
/* Read one interleaved symbol from the original US P-W record. No symbol
 * is available for a CUE-only disc or an out-of-range address. */
bool theron_v1_cd_subchannel_symbol(const TheronV1CdSubchannel *,uint32_t lba,
    unsigned index,uint8_t *value);
/* Record the last CRC-valid ADR=1 Q in the inclusive sector range.
 * Call only for sectors actually read by the drive, in time order. */
void theron_v1_cd_subchannel_observe(TheronV1CdSubchannel *,uint32_t first,uint32_t last);
/* PC Engine READ SUBCHANNEL Q ($DD) data-in bytes. mode is 0 playing,
 * 2 paused or 3 stopped. Q is the last observed valid time record. */
void theron_v1_cd_subchannel_reply(const TheronV1CdSubchannel *,uint8_t mode,uint8_t out[10]);
#endif
