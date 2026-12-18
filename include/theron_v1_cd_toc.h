#ifndef THERON_V1_CD_TOC_H
#define THERON_V1_CD_TOC_H
#include "theron_v1_cd_drive.h"
/* Resolve the supported per-track CUE layout using the actual local files.
 * Both authenticated data media must correspond to the same disc. Output is
 * unchanged on failure. WAV, raw CDDA and optional Vorbis are supported. */
bool theron_v1_cd_toc_resolve(const char *cue,const char *root,
    const TheronV1CdMedia *track02,const TheronV1CdMedia *track19,
    TheronV1CdToc *out);
/* Parse the authenticated US CloneCD descriptor. The IMG is authenticated
 * separately by the native CD-DA owner before it is used. */
bool theron_v1_cd_toc_resolve_us_clonecd(const char *ccd,TheronV1CdToc *out);
bool theron_v1_cd_toc_resolve_us_clonecd_bytes(const uint8_t *,size_t,TheronV1CdToc *);
#endif
