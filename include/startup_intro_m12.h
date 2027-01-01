#ifndef FIRESTAFF_STARTUP_INTRO_M12_H
#define FIRESTAFF_STARTUP_INTRO_M12_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    M12_STARTUP_INTRO_WIDTH = 480,
    M12_STARTUP_INTRO_HEIGHT = 270,
    M12_STARTUP_INTRO_DURATION_MS = 3000
};

/* Load a packaged P6 PPM background. Failure leaves the procedural fallback
 * active, so a development build remains self-contained. */
int M12_StartupIntro_LoadBackground(const char* path);

/* The loaded background as M12_STARTUP_INTRO_WIDTH x M12_STARTUP_INTRO_HEIGHT
 * RGB bytes, or NULL. The launcher shows the same picture behind its menus. */
const unsigned char* M12_StartupIntro_Background(void);

/* Draw the standalone Firestaff product intro into a caller-owned RGBA frame. */
void M12_StartupIntro_Render(unsigned char* rgba,
                             int width,
                             int height,
                             uint32_t elapsedMs,
                             uint32_t durationMs,
                             const char* version);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_STARTUP_INTRO_M12_H */
