#include "nexus_v1_scene_face_texture.h"
#include <string.h>

int nexus_v1_scene_face_texture(const uint8_t *dgn, int dgn_size,
                                 int source_hash_verified,
                                 const Nexus_V1_DgnStructure3Face *face,
                                 uint8_t *pixels, int pixel_capacity,
                                 uint16_t *palette, int palette_capacity,
                                 Nexus_V1_SceneFaceTextureReceipt *receipt)
{
    Nexus_V1_SceneFaceTextureReceipt result = {0};
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));
    if (!source_hash_verified || !face || !(face->flags & 0x40u) ||
        (face->fill_selector & 0xff00u)) return 0;
    if (nexus_v1_dgn_texture_decode(dgn, dgn_size, face->fill_selector,
            pixels, pixel_capacity, palette, palette_capacity, &result.texture)
            != NEXUS_V1_DGN_TEXTURE_DECODE_OK) return 0;
    result.source_hash_verified = 1;
    result.texture.source_verified = 1;
    *receipt = result;
    return 1;
}

int nexus_v1_scene_face_texture_pack(
    const Nexus_V1_SceneFaceTextureReceipt *source,
    const uint8_t *pixels, size_t pixel_bytes,
    const uint16_t *palette, size_t palette_entries,
    uint8_t *image_out, size_t image_capacity,
    uint8_t *palette_out, size_t palette_capacity,
    Nexus_V1_SceneFaceTexturePackReceipt *receipt)
{
    Nexus_V1_SceneFaceTexturePackReceipt result = {0};
    const Nexus_V1_DgnTextureDecodeReceipt *texture;
    size_t count, image_size, i;
    if (!receipt) return 0;
    *receipt = result;
    if (!source || !source->source_hash_verified || !pixels || !image_out)
        return 0;
    texture = &source->texture;
    if (!texture->source_verified || !texture->decoded ||
        !texture->width || texture->width > 504u || (texture->width & 1u) ||
        !texture->height || texture->height > 255u)
        return 0;
    count = (size_t)texture->width * texture->height;
    if (texture->encoding == 0x0008u && texture->indexed4 &&
        texture->palette_decoded && texture->palette_entries == 16 &&
        !texture->direct_color_555) {
        image_size = count / 2u;
        if (pixel_bytes < count || image_capacity < image_size ||
            !palette || palette_entries < 16u || !palette_out ||
            palette_capacity < 32u || texture->image_bytes != image_size)
            return 0;
        for (i = 0; i < count; ++i) if (pixels[i] > 15u) return 0;
        for (i = 0; i < image_size; ++i)
            image_out[i] = (uint8_t)((pixels[i * 2u] << 4u) | pixels[i * 2u + 1u]);
        for (i = 0; i < 16u; ++i) {
            palette_out[i * 2u] = (uint8_t)(palette[i] >> 8u);
            palette_out[i * 2u + 1u] = (uint8_t)palette[i];
        }
        result.palette_bytes = 32u;
    } else if (texture->encoding == 0x0028u && texture->direct_color_555 &&
               !texture->indexed4 && !texture->palette_decoded) {
        image_size = count * 2u;
        if (pixel_bytes < image_size || image_capacity < image_size ||
            texture->image_bytes != image_size) return 0;
        memcpy(image_out, pixels, image_size);
    } else return 0;
    result.image_bytes = image_size;
    result.valid = 1;
    *receipt = result;
    return 1;
}
