#ifndef THERON_V1_NATIVE_ZIP_H
#define THERON_V1_NATIVE_ZIP_H
#include "theron_v1_cd_toc.h"
/* Owns immutable original CloneCD members in anonymous mappings and two
 * authenticated MODE1 user-data projections. Close after the frontend. */
typedef struct {
    uint8_t *ccd,*img,*sub,*track02,*track19;
    size_t ccd_size,img_size,sub_size,size02,size19;
    TheronV1CdToc toc;
} TheronV1NativeZip;
bool theron_v1_native_zip_open_us(const char *,TheronV1NativeZip *);
void theron_v1_native_zip_close(TheronV1NativeZip *);
/* Extract the archive pathname from a catalogue virtual member locator. */
bool theron_v1_native_zip_path(const char *,char *,size_t);
#endif
