#ifndef THERON_V1_JP_ORIGINAL_DISC_H
#define THERON_V1_JP_ORIGINAL_DISC_H
#include "theron_v1_native_cdda.h"

/* Original Japanese Rev 1 multi-bin CUE. Track lengths and INDEX 01 offsets
 * are from the pinned original archive. Both data tracks must be authenticated
 * by their media owners. The CUE is checked before publishing the TOC. */
bool theron_v1_jp_original_toc(const uint8_t *cue,size_t cue_size,
    const TheronV1CdMedia *track02,const TheronV1CdMedia *track19,TheronV1CdToc *out);
/* Original member length including any stored pregap. Zero for invalid track. */
size_t theron_v1_jp_original_track_size(unsigned track);
/* Compare all entries to the TOC derived from the pinned original CUE. */
bool theron_v1_jp_original_toc_matches(const TheronV1CdToc *);
/* Bind the two original PCM tracks used by the game. Copies verified bytes
 * into the CDDA owner; callers may release their buffers after return. */
bool theron_v1_native_cdda_bind_jp_original(TheronV1NativeCdda *,TheronV1CdDrive *,
    struct TheronV1AdpcmDma *,const uint8_t *track13,size_t size13,
    const uint8_t *track17,size_t size17);
#endif
