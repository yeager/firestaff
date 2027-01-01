/* The letters that stand in for the FM Towns font ROM. */
#include "fmtowns_bios_host.h"
#include "fmtowns_free_font.h"
#include "fmtowns_tbios_shim.h"
#include "theron_jp_font.h"
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(ok) do { if (!(ok)) { ++failures; \
    printf("FAIL line %d: %s\n", __LINE__, #ok); } } while (0)

static int ink(const uint8_t glyph[32])
{
    int i, count = 0;
    for (i = 0; i < 256; ++i) count += glyph[i >> 3] >> (7 - (i & 7)) & 1;
    return count;
}

int main(void)
{
    static uint8_t image[FMTOWNS_FREE_FONT_BYTES];
    unsigned lead, trail, code;
    int shown = 0;

    CHECK(!fmtowns_free_font_build(NULL, sizeof(image)));
    CHECK(!fmtowns_free_font_build(image, sizeof(image) - 1u));
    CHECK(fmtowns_free_font_build(image, sizeof(image)));
    CHECK(fmtowns_tbios_shim_load_rom_pc34(image, sizeof(image)));
    fmtowns_bios_host_bind_pc34(fmtowns_tbios_shim_host_pc34());

    /* Every character of the font is found again through the ROM's own slots,
     * so no two share one and none falls on the half-width letters. */
    for (lead = 0x81u; lead <= 0x9fu; ++lead)
        for (trail = 0x40u; trail <= 0xfcu; ++trail) {
            uint8_t expected[32], actual[32], width = 0, height = 0;
            size_t count = 0;
            if (!theron_jp_font_glyph((uint8_t)lead, (uint8_t)trail, expected) ||
                !ink(expected)) continue;
            ++shown;
            if (fmtowns_bios_host_fetch_sjis_glyph_pc34((uint8_t)lead,
                    (uint8_t)trail, actual, sizeof(actual), &count, &width,
                    &height) != FMTOWNS_BIOS_HOST_OK || count != 32u ||
                width != 16u || height != 16u || memcmp(actual, expected, 32u)) {
                ++failures;
                printf("FAIL character %02x%02x\n", lead, trail);
            }
        }
    CHECK(shown > 3400);

    for (code = 0u; code < 256u; ++code) {
        uint8_t glyph[32];
        const int letter = (code > 0x20u && code < 0x7fu) ||
                           (code > 0xa0u && code < 0xe0u);
        CHECK(fmtowns_tbios_shim_fetch_ank_glyph_pc34((uint8_t)code, glyph));
        CHECK((ink(glyph) > 0) == letter);
    }
    fmtowns_bios_host_bind_pc34(NULL);
    (void)fmtowns_tbios_shim_load_rom_pc34(NULL, 0u);
    printf("%s: %d characters\n", failures ? "FAIL" : "PASS", shown);
    return failures != 0;
}
