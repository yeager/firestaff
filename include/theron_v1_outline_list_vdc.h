#ifndef THERON_V1_OUTLINE_LIST_VDC_H
#define THERON_V1_OUTLINE_LIST_VDC_H

#include "theron_v1_outline_vdc.h"

/* Process the inline $BA4A records through the native VDC. The input starts
 * at x1, with $FF terminating the list. At most 63 records fit the source
 * byte-indexed reader without wrapping. On failure neither the device nor
 * consumed is changed. consumed may be NULL. */
bool theron_v1_outline_list_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1RectSurface *surface, uint8_t color,
    const uint8_t *list, size_t length, size_t *consumed);

#endif
