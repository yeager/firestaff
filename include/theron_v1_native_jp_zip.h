#ifndef THERON_V1_NATIVE_JP_ZIP_H
#define THERON_V1_NATIVE_JP_ZIP_H
#include "theron_v1_jp_original_disc.h"
/* Original Japanese Rev 1 multi-bin archive members, held in anonymous
 * mappings until the native frontend closes. */
typedef struct {
    uint8_t *cue,*track02,*track19,*audio13,*audio17;
    size_t cue_size,size02,size19,size13,size17;
    TheronV1CdToc toc;
} TheronV1NativeJpZip;
bool theron_v1_native_jp_zip_open(const char *,TheronV1NativeJpZip *);
void theron_v1_native_jp_zip_close(TheronV1NativeJpZip *);
#endif
