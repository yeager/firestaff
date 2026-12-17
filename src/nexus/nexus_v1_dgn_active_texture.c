#include "nexus_v1_dgn_active_texture.h"

#include <string.h>

int nexus_v1_current_level_decode_structure2_texture(
    const Nexus_V1_Engine *engine, int image_id, uint8_t *pixels,
    int pixel_capacity, uint16_t *palette, int palette_capacity,
    Nexus_V1_DgnActiveTextureReceipt *receipt)
{
    Nexus_V1_DgnActiveTextureReceipt result;
    Nexus_V1_DgnActiveStructure2DescriptorReceipt source;
    const Nexus_V1_DgnStructure2Texture *descriptor;
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));
    receipt->level_index = -1;
    if (!engine ||
        nexus_v1_current_level_structure2_descriptor_receipt(engine, &source) != 1 ||
        !source.valid || !source.payload.material_or_image_data_proven ||
        image_id < 0 || image_id >= source.descriptor_count ||
        image_id >= engine->current_level.structure2_texture_count)
        return 0;
    descriptor = &engine->current_level.structure2_textures[image_id];
    if (descriptor->image_id != image_id) return 0;
    memset(&result, 0, sizeof(result));
    if (nexus_v1_dgn_texture_decode(engine->current_level_dgn_data,
            engine->current_level_dgn_size, image_id, pixels, pixel_capacity,
            palette, palette_capacity, &result.texture) !=
            NEXUS_V1_DGN_TEXTURE_DECODE_OK)
        return 0;
    result.level_index = source.level_index;
    result.source_fnv1a64 = source.source_bytes_fnv1a64;
    result.texture.source_verified = 1;
    *receipt = result;
    return 1;
}
