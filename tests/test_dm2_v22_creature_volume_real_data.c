#include "dm2_v22_creature_volume.h"
#include "dm2_v1_viewport_renderer.h"
#include "dm2_v1_creature.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *root = getenv("FIRESTAFF_DM2_DATA_DIR");
    DM2_V1_BootProfile profile;
    CSB_V22_MummyMesh mesh;
    DM2_V22_CreatureVolumeReceipt receipt;
    uint8_t rgb8[256][3], rgba[224 * 136 * 4], palette[16];
    int count = 0;
    if (!root || !*root) {
        puts("SKIP: no local canonical DM2 data");
        return 0;
    }
    dm2_v1_boot_profile_init(&profile);
    for (int i = 0; i < 256; ++i) {
        rgb8[i][0] = (uint8_t)i;
        rgb8[i][1] = (uint8_t)(255 - i);
        rgb8[i][2] = 0;
    }
    if (dm2_v1_boot_scan_assets(&profile, root) != 0 ||
        dm2_v1_boot_enter_game(&profile) != 0) {
        dm2_v1_boot_cleanup(&profile);
        return 1;
    }
    for (int type = 0; type < DM2_AI_TABLE_SIZE; ++type) {
        DM2_V1_BootDynamicCreatureMaterialReceipt material;
        int index;
        if (!dm2_v1_boot_dynamic_creature_material_receipt(
                &profile, type, 0, 0xffffu, 2, &material)) continue;
        index = dm2_v1_viewport_creature_field_graphic_index(
            type, material.image_field);
        int w = material.image.decoded_w, h = material.image.decoded_h;
        if (w < 1 || h < 1 || w > 224 || h > 136) continue;
        if (!dm2_v22_creature_volume_build(&profile, index, 0, 0, w, h,
                0, 10, &mesh, &receipt) ||
            !receipt.valid || receipt.image.entry_index != type ||
            mesh.quad_count < 3) {
            fprintf(stderr, "FAIL: creature %d volume\n", type);
            dm2_v1_boot_cleanup(&profile);
            return 1;
        }
        uint32_t hash = receipt.alpha_hash;
        DM2_V1_CreatureAssetBlit blit = {0};
        blit.gdat_index = index;
        blit.frame_w = w;
        blit.frame_h = h;
        blit.dst_rect.w = w;
        blit.dst_rect.h = h;
        blit.transparent_color = 10;
        {
            const uint8_t *pixels = NULL;
            uint32_t palette_hash;
            int sw, sh, stride;
            if (dm2_v1_boot_viewport_asset_fetch(&profile, index, &pixels,
                    &sw, &sh, &stride) != 0 ||
                dm2_v1_boot_viewport_asset_palette_fetch(&profile, index,
                    palette, &palette_hash) != 0) goto rgba_fail;
            blit.src_stride = stride;
            for (int mirror = 0; mirror < 2; ++mirror) {
                blit.flip_mirror = mirror;
                if (!dm2_v22_creature_blit_rgba(&profile, &blit, rgb8,
                        rgba, sizeof(rgba)) ||
                    dm2_v22_creature_blit_rgba(&profile, &blit, rgb8,
                        rgba, 1)) goto rgba_fail;
                for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
                    uint8_t raw = pixels[y * stride + (mirror ? w - 1 - x : x)];
                    uint8_t color = raw < 16 ? palette[raw] : raw;
                    size_t pos = ((size_t)y * w + x) * 4;
                    if (rgba[pos] != color ||
                        rgba[pos + 3] != (raw == 10 ? 0 : 255))
                        goto rgba_fail;
                }
            }
        }
        blit.flip_mirror = 0;
        if (!dm2_v22_creature_volume_from_blit(&profile, &blit, &mesh,
                &receipt) || receipt.alpha_hash != hash) {
            fprintf(stderr, "FAIL: creature %d blit binding\n", type);
            dm2_v1_boot_cleanup(&profile);
            return 1;
        }
        blit.flip_mirror = 2;
        if (dm2_v22_creature_volume_from_blit(&profile, &blit, &mesh,
                &receipt)) {
            fprintf(stderr, "FAIL: creature %d unsupported flip\n", type);
            dm2_v1_boot_cleanup(&profile);
            return 1;
        }
        if (!dm2_v22_creature_volume_build(&profile, index, 0, 0, w, h,
                1, 10, &mesh, &receipt) || !receipt.valid ||
            (w > 1 && hash == receipt.alpha_hash) ||
            dm2_v22_creature_volume_build(&profile, index, 1, 0, w, h,
                0, 10, &mesh, &receipt)) {
            fprintf(stderr, "FAIL: creature %d mirror or bounds\n", type);
            dm2_v1_boot_cleanup(&profile);
            return 1;
        }
        ++count;
        continue;
rgba_fail:
        fprintf(stderr, "FAIL: creature %d RGBA binding\n", type);
        dm2_v1_boot_cleanup(&profile);
        return 1;
    }
    dm2_v1_boot_cleanup(&profile);
    printf("DM2 source creature volumes verified: %d\n", count);
    return count ? 0 : 1;
}
