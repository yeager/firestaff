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

int dm2_v22_creature_blit_rgba(DM2_V1_BootProfile *profile,
    const DM2_V1_CreatureAssetBlit *blit, const uint8_t rgb8[256][3],
    uint8_t *rgba, size_t rgba_size)
{
    const uint8_t *pixels = NULL;
    uint8_t palette[16];
    uint32_t palette_hash;
    int width, height, stride;
    DM2_V1_BootViewportAssetEvidence evidence;
    if (!profile || !blit || !rgb8 || !rgba ||
        blit->frame_x < 0 || blit->frame_y < 0 ||
        blit->frame_w < 1 || blit->frame_w > 224 ||
        blit->frame_h < 1 || blit->frame_h > 136 ||
        (blit->flip_mirror & ~1) ||
        blit->transparent_color < 0 || blit->transparent_color > 255 ||
        rgba_size < (size_t)blit->frame_w * blit->frame_h * 4u ||
        !dm2_v1_boot_viewport_asset_evidence(profile, blit->gdat_index,
            &evidence) || evidence.category != DM2_GDAT_CATEGORY_CREATURES ||
        !evidence.raw_hash || !evidence.decoded_hash ||
        dm2_v1_boot_viewport_asset_fetch(profile, blit->gdat_index,
            &pixels, &width, &height, &stride) != 0 ||
        !pixels || stride < width || blit->src_stride != stride ||
        blit->frame_x > width - blit->frame_w ||
        blit->frame_y > height - blit->frame_h ||
        dm2_v1_boot_viewport_asset_palette_fetch(profile, blit->gdat_index,
            palette, &palette_hash) != 0 || !palette_hash) return 0;
    for (int y = 0; y < blit->frame_h; ++y) {
        for (int x = 0; x < blit->frame_w; ++x) {
            int sx = blit->frame_x +
                (blit->flip_mirror ? blit->frame_w - 1 - x : x);
            uint8_t raw = pixels[(size_t)(blit->frame_y + y) * stride + sx];
            uint8_t index = raw < 16u ? palette[raw] : raw;
            size_t i = ((size_t)y * blit->frame_w + x) * 4u;
            memcpy(rgba + i, rgb8[index], 3u);
            rgba[i + 3u] = raw == (uint8_t)blit->transparent_color ? 0u : 255u;
        }
    }
    return 1;
}
