/* Compare the presented Macintosh SKULL menu with its mounted source image.
 * No game pixels are written by this helper. */
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_boot.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

int main(int argc, char **argv)
{
    DM2_V1_BootProfile profile;
    DM2_V1_InterfacePalette palette;
    DM2_V1_QueryGdatSummaryImageReceipt image;
    const DM2_V1_AssetLoader *loader;
    uint8_t *pixels = NULL;
    uint64_t digest = UINT64_C(14695981039346656037);
    int width = 0, height = 0, stride = 0, result = 1;

    if (argc != 2) return 2;
    dm2_v1_boot_profile_init(&profile);
    if (dm2_v1_boot_scan_assets(&profile, argv[1]) != 0 ||
        profile.platform != DM2_PLATFORM_MAC_EN ||
        dm2_v1_boot_enter_game(&profile) != 0 ||
        !(loader = dm2_v1_boot_asset_loader(&profile)) ||
        !dm2_v1_boot_interface_palette(&profile, &palette) ||
        !dm2_v1_query_gdat_summary_image_receipt(
            loader, DM2_GDAT_CATEGORY_TITLE, 0, 4, &image) ||
        image.metadata.bits_per_pixel != 4u || !image.palette_hash ||
        dm2_v1_boot_gdat_image_asset_fetch(
            &profile, DM2_GDAT_CATEGORY_TITLE, 0, 4,
            &pixels, &width, &height, &stride) != 0 ||
        !pixels || width != 320 || height != 200 || stride < width)
        goto cleanup;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            unsigned index = image.palette16[pixels[y * stride + x] & 15u];
            for (int channel = 0; channel < 3; ++channel) {
                uint8_t value = palette.rgb6[index][channel];
                digest ^= (uint8_t)((value << 2) | (value >> 4));
                digest *= UINT64_C(1099511628211);
            }
        }
    }
    printf("%016" PRIx64 "\n", digest);
    result = 0;
cleanup:
    dm2_v1_boot_gdat_image_asset_free(pixels);
    dm2_v1_boot_cleanup(&profile);
    return result;
}
