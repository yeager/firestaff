#include "nexus_v1_title_menu_layout.h"

#include <string.h>

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

int nexus_v1_title_menu_layout(
    const uint8_t *dm_bin, size_t dm_size, unsigned int selected_row,
    unsigned int marker_frame, Nexus_V1_TitleMenuLayoutSprite *output,
    size_t output_count)
{
    Nexus_V1_TitleMenuLayoutSprite sprites[NEXUS_V1_TITLE_MENU_SPRITE_COUNT];
    uint64_t fingerprint = UINT64_C(1469598103934665603);
    size_t i, row, count = 0;
    if (!dm_bin || dm_size != 555144U || !output ||
        output_count < NEXUS_V1_TITLE_MENU_SPRITE_COUNT || selected_row >= 3U ||
        marker_frame >= NEXUS_V1_TITLE_MENU_MARKER_FRAMES) return 0;
    for (i = 0; i < dm_size; ++i) {
        fingerprint ^= dm_bin[i];
        fingerprint *= UINT64_C(1099511628211);
    }
    if (fingerprint != UINT64_C(0x8d82bb551f4c5b67)) return 0;
    for (row = 0; row < 3; ++row) {
        const uint8_t *record = dm_bin + 0x3bc50U + row * 18U;
        if (row == selected_row) {
            Nexus_V1_TitleMenuLayoutSprite marker;
            marker.sprite_id = (uint16_t)(0x336U + marker_frame);
            marker.width = marker.height = 24;
            marker.control_flags = 0;
            marker.x = (int16_t)read_be16(record + 10);
            marker.y = (int16_t)read_be16(record + 12);
            sprites[count++] = marker;
            marker.control_flags = 0x10;
            marker.x = (int16_t)read_be16(record + 14);
            marker.y = (int16_t)read_be16(record + 16);
            sprites[count++] = marker;
        }
        sprites[count].sprite_id = read_be16(record);
        sprites[count].x = (int16_t)read_be16(record + 2);
        sprites[count].y = (int16_t)read_be16(record + 4);
        sprites[count].width = read_be16(record + 6);
        sprites[count].height = read_be16(record + 8);
        sprites[count].control_flags = 0;
        ++count;
    }
    memcpy(output, sprites, sizeof(sprites));
    return 1;
}
