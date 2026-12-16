#include "theron_v1_scene_palette_initial.h"
#include "theron_v1_track02.h"

#include <string.h>

#define PALETTE_INITIAL_TAG UINT32_C(0x50494e31)

bool theron_v1_scene_palette_initial_bank_init(
    const TheronV1BitmapInitialBanks *initial, const char *expected_md5,
    TheronV1ScenePaletteInitialBank *out)
{
    if (!initial || !expected_md5 || !out) return false;
    uintptr_t a = (uintptr_t)initial, b = (uintptr_t)out;
    if ((a <= b && b - a < sizeof *initial) ||
        (b < a && a - b < sizeof *out)) return false;
    const uint8_t *bytes = theron_v1_bitmap_initial_bank(initial,0x76u);
    if (!bytes) return false;
    /* Compare fixed-size authenticated identity only after validating the
     * caller's string against the supported identities. */
    if (strcmp(expected_md5,THERON_TRACK02_MD5_JP_BIN) &&
        strcmp(expected_md5,THERON_TRACK02_MD5_JP_ISO)) return false;
    if (memcmp(initial->track02_md5,expected_md5,33u)) return false;
    memcpy(out->bytes,bytes,sizeof out->bytes);
    memcpy(out->track02_md5,initial->track02_md5,33u);
    out->tag = PALETTE_INITIAL_TAG;
    return true;
}

bool theron_v1_scene_palette_initial_bank_view(
    const TheronV1ScenePaletteInitialBank *bank, TheronV1ScenePaletteBank *view)
{
    if (!bank || !view || bank->tag != PALETTE_INITIAL_TAG ||
        (memcmp(bank->track02_md5,THERON_TRACK02_MD5_JP_BIN,33u) &&
         memcmp(bank->track02_md5,THERON_TRACK02_MD5_JP_ISO,33u))) return false;
    *view = (TheronV1ScenePaletteBank){0x76u,bank->bytes,sizeof bank->bytes};
    return true;
}
