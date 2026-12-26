#include "dm2_v22_creature_volume.h"
#include "dm2_v1_asset_loader.h"

#include <string.h>

int dm2_v22_creature_volume_build(
    DM2_V1_BootProfile *profile, int gdat_index,
    int frame_x, int frame_y, int frame_w, int frame_h,
    int mirrored, uint8_t transparent_color,
    CSB_V22_MummyMesh *mesh, DM2_V22_CreatureVolumeReceipt *receipt)
{
    DM2_V22_CreatureVolumeReceipt candidate;
    const uint8_t *pixels = NULL;
    uint8_t rgba[224 * 136 * 4];
    int width = 0, height = 0, stride = 0;
    uint32_t hash = 2166136261u;
    if (!profile || !mesh || !receipt || frame_x < 0 || frame_y < 0 ||
        frame_w < 1 || frame_w > 224 || frame_h < 1 || frame_h > 136 ||
        (mirrored != 0 && mirrored != 1)) return 0;
    memset(&candidate, 0, sizeof(candidate));
    if (!dm2_v1_boot_viewport_asset_evidence(profile, gdat_index,
            &candidate.image) ||
        candidate.image.category != DM2_GDAT_CATEGORY_CREATURES ||
        !candidate.image.raw_hash || !candidate.image.decoded_hash ||
        dm2_v1_boot_viewport_asset_fetch(profile, gdat_index, &pixels,
            &width, &height, &stride) != 0 ||
        !pixels || stride < width || frame_x > width - frame_w ||
        frame_y > height - frame_h) return 0;
    for (int y = 0; y < frame_h; ++y) {
        for (int x = 0; x < frame_w; ++x) {
            uint8_t color = pixels[(size_t)(frame_y + y) * stride +
                frame_x + (mirrored ? frame_w - 1 - x : x)];
            size_t i = ((size_t)y * frame_w + x) * 4u;
            rgba[i] = rgba[i + 1] = rgba[i + 2] = color;
            rgba[i + 3] = color == transparent_color ? 0u : 255u;
            hash = (hash ^ color) * 16777619u;
        }
    }
    if (!hash || !csb_v22_creature_volume_mesh_build(
            rgba, (size_t)frame_w * frame_h * 4u,
            frame_w, frame_h, mesh)) return 0;
    candidate.frame_x = frame_x;
    candidate.frame_y = frame_y;
    candidate.frame_w = frame_w;
    candidate.frame_h = frame_h;
    candidate.mirrored = mirrored;
    candidate.transparent_color = transparent_color;
    candidate.alpha_hash = hash;
    candidate.valid = 1;
    *receipt = candidate;
    return 1;
}

int dm2_v22_creature_volume_from_blit(DM2_V1_BootProfile *profile,
    const DM2_V1_CreatureAssetBlit *blit, CSB_V22_MummyMesh *mesh,
    DM2_V22_CreatureVolumeReceipt *receipt)
{
    if (!blit || blit->gdat_index == 0 || blit->dst_rect.w <= 0 ||
        blit->dst_rect.h <= 0 || (blit->flip_mirror & ~1) != 0 ||
        blit->transparent_color < 0 || blit->transparent_color > 255)
        return 0;
    return dm2_v22_creature_volume_build(profile, blit->gdat_index,
        blit->frame_x, blit->frame_y, blit->frame_w, blit->frame_h,
        blit->flip_mirror, (uint8_t)blit->transparent_color, mesh, receipt);
}
