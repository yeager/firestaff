#include "nexus_v1_dgn_active_texture.h"
#include "nexus_v1_launcher.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    Nexus_V1_Engine *engine;
    Nexus_V1_DgnActiveTextureReceipt active;
    Nexus_V1_DgnTextureDecodeReceipt raw;
    uint8_t *pixels, *reference;
    uint16_t palette[16], reference_palette[16];
    const int capacity = 1024 * 1024;
    int level = -1, image = -1, count = 0, ok = 0;
    if (!dir || !dir[0]) return 77;
    pixels = malloc((size_t)capacity);
    reference = malloc((size_t)capacity);
    if (!pixels || !reference || nexus_v1_launcher_init(dir) != 0) goto done;
    engine = nexus_v1_launcher_get_engine();
    if (!engine) goto shutdown;
    for (level = 1; level < 16; ++level) {
        if (nexus_v1_load_level(engine, level) != 0) goto shutdown;
        for (image = 0; image < engine->current_level.structure2_texture_count; ++image) {
            size_t bytes;
            if (!nexus_v1_current_level_decode_structure2_texture(engine, image,
                    pixels, capacity, palette, 16, &active) ||
                active.level_index != level || !active.source_fnv1a64 ||
                !active.texture.source_verified ||
                nexus_v1_dgn_texture_decode(engine->current_level_dgn_data,
                    engine->current_level_dgn_size, image, reference, capacity,
                    reference_palette, 16, &raw) != NEXUS_V1_DGN_TEXTURE_DECODE_OK)
                goto shutdown;
            bytes = (size_t)raw.width * raw.height * (raw.indexed4 ? 1U : 2U);
            if (bytes > (size_t)capacity || memcmp(pixels, reference, bytes) ||
                (raw.indexed4 && memcmp(palette, reference_palette, sizeof(palette))))
                goto shutdown;
            {
                const Nexus_DMDFTextureSurface *surface =
                    &engine->structure2_surfaces[image];
                size_t pixel_count = (size_t)raw.width * raw.height;
                size_t i;
                if (!surface->valid || surface->width != raw.width ||
                    surface->height != raw.height) goto shutdown;
                if (raw.indexed4) {
                    if (!surface->pixels || memcmp(surface->pixels, reference, pixel_count))
                        goto shutdown;
                    for (i = 0; i < 16; ++i)
                        if (surface->palette[i] != nexus_v1_saturn_15bit_to_rgba(reference_palette[i]))
                            goto shutdown;
                } else {
                    if (!surface->direct_pixels || surface->direct_pixel_count != pixel_count)
                        goto shutdown;
                    for (i = 0; i < pixel_count; ++i)
                        if (surface->direct_pixels[i] !=
                            (uint16_t)((reference[i * 2] << 8) | reference[i * 2 + 1]))
                            goto shutdown;
                }
            }
            ++count;
        }
    }
    memset(pixels, 0x5a, (size_t)capacity);
    memset(palette, 0x5a, sizeof(palette));
    if (nexus_v1_current_level_decode_structure2_texture(engine, -1,
            pixels, capacity, palette, 16, &active) || active.level_index != -1 ||
        nexus_v1_current_level_decode_structure2_texture(engine, 0,
            pixels, 1, palette, 16, &active)) goto shutdown;
    engine->current_level_dgn_data[0] ^= 1U;
    if (nexus_v1_current_level_decode_structure2_texture(engine, 0,
            pixels, capacity, palette, 16, &active)) {
        engine->current_level_dgn_data[0] ^= 1U;
        goto shutdown;
    }
    engine->current_level_dgn_data[0] ^= 1U;
    for (image = 0; image < capacity; ++image)
        if (pixels[image] != 0x5a) goto shutdown;
    for (image = 0; image < 16; ++image)
        if (palette[image] != 0x5a5aU) goto shutdown;
    if (active.level_index != -1 || active.texture.source_verified) goto shutdown;
    /* LEV00 is title-only and its failed load clears the previous level. */
    if (nexus_v1_load_level(engine, 0) == 0 || engine->level_loaded ||
        engine->structure2_surface_count != 0) goto shutdown;
    for (image = 0; image < NEXUS_DGN_MAX_STRUCTURE2_TEXTURES; ++image)
        if (engine->structure2_surfaces[image].pixels ||
            engine->structure2_surfaces[image].direct_pixels ||
            engine->structure2_surfaces[image].valid ||
            engine->structure2_surfaces[image].width ||
            engine->structure2_surfaces[image].height ||
            engine->structure2_surfaces[image].direct_color) goto shutdown;
    ok = 1;
shutdown:
    nexus_v1_launcher_shutdown();
done:
    free(reference);
    free(pixels);
    if (!ok) {
        fprintf(stderr, "FAIL: active Structure2 texture binding level=%d image=%d count=%d\n", level, image, count);
        return 1;
    }
    printf("PASS: active Structure2 textures=%d, source mutation rejected\n", count);
    return 0;
}
