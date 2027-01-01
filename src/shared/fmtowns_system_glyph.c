#include "fmtowns_system_glyph.h"

#include "fmtowns_bios_host.h"
#include "fmtowns_free_font.h"
#include "fmtowns_tbios_shim.h"

#include <stdio.h>
#include <stdlib.h>

static uint8_t *g_font;

int fmtowns_system_font_bind(void)
{
    const char *path;
    FILE *file;
    uint8_t *bytes;
    int loaded = 0;
    if (fmtowns_bios_host_current_pc34() != NULL) return 1;
    if (!fmtowns_tbios_shim_has_rom_pc34()) {
        bytes = (uint8_t *)malloc(FMTOWNS_FREE_FONT_BYTES);
        if (!bytes) return 0;
        path = getenv("FIRESTAFF_FMTOWNS_FONT_ROM");
        if (path && path[0] && (file = fopen(path, "rb")) != NULL) {
            loaded = fread(bytes, 1u, FMTOWNS_FREE_FONT_BYTES, file) ==
                         FMTOWNS_FREE_FONT_BYTES && fgetc(file) == EOF;
            fclose(file);
        }
        if ((!loaded && !fmtowns_free_font_build(bytes, FMTOWNS_FREE_FONT_BYTES)) ||
            !fmtowns_tbios_shim_load_rom_pc34(bytes, FMTOWNS_FREE_FONT_BYTES)) {
            free(bytes);
            return 0;
        }
        free(g_font);
        g_font = bytes;
    }
    fmtowns_bios_host_bind_pc34(fmtowns_tbios_shim_host_pc34());
    return 1;
}

int fmtowns_system_glyph(void *context, uint8_t lead, uint8_t trail,
                         uint8_t glyph[32])
{
    size_t bytes = 0u;
    uint8_t width = 0u, height = 0u;
    (void)context;
    /* F31J F0952 always uses EGB_sjisString. The embedded G2216
     * exception belongs to P31J GAME and P20JB, not FM Towns. */
    if (!fmtowns_system_font_bind()) return 0;
    if (!trail) {
        /* The native ANK table is available only through the ROM shim. */
        return fmtowns_bios_host_current_pc34() == fmtowns_tbios_shim_host_pc34() &&
               fmtowns_tbios_shim_fetch_ank_glyph_pc34(lead, glyph);
    }
    return fmtowns_bios_host_fetch_sjis_glyph_pc34(lead, trail, glyph, 32u,
        &bytes, &width, &height) == FMTOWNS_BIOS_HOST_OK &&
        bytes == 32u && width == 16u && height == 16u;
}
