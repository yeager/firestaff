#ifndef FIRESTAFF_M11_CSB_HDR_DISPLAY_H
#define FIRESTAFF_M11_CSB_HDR_DISPLAY_H

#include "m11_dm1_hdr_display.h"

/* A successful SDL renderer creation does not guarantee the requested
 * colorspace or a native floating-point texture format. Keep trying drivers
 * when either is missing. HDR headroom is checked separately at submission:
 * a window can move between SDR and HDR displays after creation. */
static inline int m11_csb_hdr_renderer_supported(SDL_PropertiesID props)
{
    return props &&
        SDL_GetNumberProperty(props, SDL_PROP_RENDERER_OUTPUT_COLORSPACE_NUMBER, 0)
            == SDL_COLORSPACE_SRGB_LINEAR &&
        m11_hdr_native_fp16(props);
}

#endif
