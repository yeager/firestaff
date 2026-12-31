#ifndef THERON_V1_NATIVE_JP_ZIP_H
#define THERON_V1_NATIVE_JP_ZIP_H
#include "theron_v1_jp_original_disc.h"
/* Original Japanese Rev 1 multi-bin archive members, held in anonymous
 * mappings until the native frontend closes. */
typedef struct {
    uint8_t *cue,*track02,*track19,*audio13,*audio17;
    size_t cue_size,size02,size19,size13,size17;
    TheronV1CdToc toc;
    char archive_path[512];
} TheronV1NativeJpZip;
bool theron_v1_native_jp_zip_open(const char *,TheronV1NativeJpZip *);
void theron_v1_native_jp_zip_close(TheronV1NativeJpZip *);
/* Extract one original audio member into a bounded anonymous mapping.
 * offset and length select INDEX 01 through the end of that member.
 * The caller releases *data with firestaff_zip_free_mapped(*data, *size).
 * Outputs are unchanged on failure. */
bool theron_v1_native_jp_zip_audio(const TheronV1NativeJpZip *zip, unsigned track,
    uint8_t **data, size_t *size, size_t *offset, size_t *length);
#endif
