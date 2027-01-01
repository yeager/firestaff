#include "csb_v1_csbwin_viewport_graphics_map.h"
#include "csb_v1_atari_st_ornament_selectors.h"

int csb_v1_csbwin_atari_floor_pit_material(
    CSB_V1_CSBWinViewportWall wall, int pit_invisible,
    uint16_t *out_graphic, int *out_mirrored, uint8_t *out_rect)
{
    /* ReDMCSB DUNVIEW.C F0116–F0124: M554 suppresses far
     * pits; only the nearer views select an invisible-pit bitmap. */
    static const struct {
        uint8_t rect, normal_graphic, invisible_graphic, mirrored;
    } source[CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT] = {
        { UINT8_MAX, 0, 0, 0 }, { 11, 49, 0, 0 }, { 10, 50, 0, 0 },
        { 9, 49, 0, 1 }, { UINT8_MAX, 0, 0, 0 }, { 8, 51, 57, 0 },
        { 7, 52, 58, 0 }, { 6, 51, 57, 1 }, { 5, 53, 59, 0 },
        { 4, 54, 60, 0 }, { 3, 53, 59, 1 }, { 2, 55, 61, 0 },
        { 1, 56, 62, 0 }, { 0, 55, 61, 1 }
    };
    unsigned int index = (unsigned int)wall;
    uint8_t graphic;

    if (!out_graphic || !out_mirrored || !out_rect ||
        index >= CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT ||
        source[index].rect == UINT8_MAX) return 0;
    graphic = pit_invisible ? source[index].invisible_graphic
                            : source[index].normal_graphic;
    if (graphic == 0u) return 0; /* far pit uses the already-drawn floor */
    *out_graphic = graphic;
    *out_mirrored = source[index].mirrored != 0u;
    *out_rect = source[index].rect;
    return 1;
}
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"

#include <stdlib.h>
#include <string.h>

int csb_v1_csbwin_floor_ceiling_graphic_index(uint16_t floor_set,
                                               int ceiling,
                                               uint16_t *out_graphic_index)
{
    if (!out_graphic_index || floor_set > 15u) return 0;
    *out_graphic_index = (uint16_t)(CSB_V1_CSBWIN_FLOORSET_FIRST_GRAPHIC +
        floor_set * CSB_V1_CSBWIN_FLOORSET_GRAPHIC_COUNT + (ceiling ? 1u : 0u));
    return 1;
}

int csb_v1_csbwin_packed_byte_width(uint16_t pixel_width,
                                    uint16_t *out_byte_width)
{
    if (!out_byte_width || pixel_width == 0u) return 0;
    *out_byte_width = (uint16_t)(((unsigned int)pixel_width + 1u) / 2u);
    return 1;
}

int csb_v1_csbwin_viewport_graphic_index(uint16_t wall_set,
                                          uint16_t slot,
                                          uint16_t *out_graphic_index)
{
    unsigned int index;

    if (!out_graphic_index || wall_set > 15u ||
        slot >= CSB_V1_CSBWIN_WALLSET_GRAPHIC_COUNT) return 0;
    index = CSB_V1_CSBWIN_WALLSET_FIRST_GRAPHIC +
        wall_set * CSB_V1_CSBWIN_WALLSET_GRAPHIC_COUNT + slot;
    if (index > UINT16_MAX) return 0;
    *out_graphic_index = (uint16_t)index;
    return 1;
}

int csb_v1_csbwin_door_panel_graphic_index(uint16_t door_set,
                                            uint8_t door_type,
                                            uint8_t nearness,
                                            uint16_t *out_graphic_index)
{
    unsigned int first_graphic;

    if (!out_graphic_index || door_set > 15u || door_type > 1u ||
        nearness > 2u) return 0;
    first_graphic = 108u + 3u * (unsigned int)door_set;
    /* Code390e writes backward through DoorGraphic's first dimension:
     * F3=first, F2=first+1, F1=first+2. */
    *out_graphic_index = (uint16_t)(first_graphic + 2u - nearness);
    return 1;
}

int csb_v1_csbwin_viewport_door_is_facing(uint8_t raw_square,
                                           int party_direction)
{
    /* ReDMCSB Codea59a.cpp / CSBWin Codea59a.cpp:376-386:
     * a roomDOOR is edge-on when its N/S bit has the same axis as the
     * party direction; otherwise it is a flat, door-facing room. */
    if (((raw_square >> 5) & 0x07u) != 4u ||
        party_direction < 0 || party_direction > 3) return 0;
    return ((raw_square >> 3) & 0x01u) !=
        (unsigned int)(party_direction & 1);
}

int csb_v1_csbwin_viewport_square_is_open_pit(uint8_t raw_square)
{
    /* ReDMCSB DUNGEON.C F0172:2627-2647 converts a closed pit to
     * corridor. F0119-F0124 draw a pit only for the open square aspect. */
    return ((raw_square >> 5) & 7u) == 2u && (raw_square & 0x08u) != 0u;
}

int csb_v1_csbwin_viewport_square_uses_stone_material(uint8_t raw_square)
{
    const unsigned int room_type = (raw_square >> 5) & 0x07u;

    /* CSBWin Codea59a.cpp::SummarizeRoomInfo case roomFALSEWALL: when
     * bit 0x04 is clear it calls SummarizeStoneRoom(..., true), whose
     * graphicRoomType is gRoomSTONE. When the bit is set it becomes
     * roomOPEN instead. Do not collapse the latter to a host wall. */
    return room_type == 0u || (room_type == 6u && (raw_square & 0x04u) == 0u);
}

int csb_v1_csbwin_viewport_wall_source(
    uint16_t wall_set, CSB_V1_CSBWinViewportWall wall,
    uint16_t *out_graphic_index, int *out_mirrored)
{
    static const uint8_t source_slot[CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT] = {
        5u, 4u, 4u, 4u, 5u, 3u, 3u, 3u, 2u, 2u, 2u, 1u, UINT8_MAX, 0u
    };

    if (out_mirrored) *out_mirrored = 0;
    if (!out_graphic_index || !out_mirrored ||
        (unsigned int)wall >= CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT) return 0;
    /* StdBitmapPointers deliberately has no BMP_StdWallBitmapF0. */
    if (source_slot[wall] == UINT8_MAX) return 0;
    if (!csb_v1_csbwin_viewport_graphic_index(
            wall_set, (uint16_t)(CSB_V1_CSBWIN_DOOR_GRAPHIC_COUNT +
                                  source_slot[wall]), out_graphic_index)) {
        return 0;
    }
    *out_mirrored = wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F3R2;
    return 1;
}

int csb_v1_csbwin_viewport_wall_large_heap_variant_pc34(
    uint16_t wall_set, CSB_V1_CSBWinViewportWall wall, int flip_large_heap,
    uint16_t *out_graphic_index, int *out_flip_source, int *out_mirrored)
{
    CSB_V1_CSBWinViewportWall source_wall = wall;
    int mirrored = 0;

    if (!out_graphic_index || !out_flip_source || !out_mirrored ||
        (flip_large_heap != 0 && flip_large_heap != 1) ||
        !csb_v1_csbwin_viewport_wall_source(
            wall_set, wall, out_graphic_index, &mirrored)) return 0;
    *out_mirrored = mirrored;
    *out_flip_source = 0;
    if (!flip_large_heap) return 1;

    if ((wall >= CSB_V1_CSBWIN_VIEWPORT_WALL_F3L1 &&
         wall <= CSB_V1_CSBWIN_VIEWPORT_WALL_F3R1) ||
        (wall >= CSB_V1_CSBWIN_VIEWPORT_WALL_F2L1 &&
         wall <= CSB_V1_CSBWIN_VIEWPORT_WALL_F2R1) ||
        (wall >= CSB_V1_CSBWIN_VIEWPORT_WALL_F1L1 &&
         wall <= CSB_V1_CSBWIN_VIEWPORT_WALL_F1R1)) {
        *out_flip_source = 1;
        return 1;
    }
    if (wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1) {
        source_wall = CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1;
    } else if (wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1) {
        source_wall = CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1;
    } else {
        /* G0697/G3L2 and generated F3R2 are not replaced in this source
         * branch. Preserve F3R2's independent MakeMirror contract. */
        return 1;
    }
    if (!csb_v1_csbwin_viewport_wall_source(
            wall_set, source_wall, out_graphic_index, &mirrored)) return 0;
    *out_flip_source = 1;
    return 1;
}

int csb_v1_csbwin_viewport_flip_atari_wall_surface_pc34(
    CSB_V1_CSBWinViewportWall wall, const uint8_t *source,
    size_t source_size, int width, int height, uint8_t *destination,
    size_t destination_size)
{
    size_t required_size;
    int copy_width;
    int source_x = 0;
    int y;

    if (!source || !destination ||
        (unsigned int)wall >= CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT ||
        width <= 0 || height <= 0 ||
        (size_t)width > SIZE_MAX / (size_t)height) return 0;
    required_size = (size_t)width * (size_t)height;
    if (source_size < required_size || destination_size < required_size)
        return 0;
    /* ReDMCSB DUNVIEW.C F1000 (MEDIA670 F31): widths divisible
     * by 32 use the full F1006 horizontal flip. Other widths are
     * filled with flesh before the flipped bitmap is shifted right
     * by 32 - (width & 31), with the right edge clipped. */
    copy_width = width;
    if (wall >= CSB_V1_CSBWIN_VIEWPORT_WALL_F3L1 &&
        wall <= CSB_V1_CSBWIN_VIEWPORT_WALL_F3R1) {
        if (width != 128 || height != 51) return 0;
        /* ReDMCSB DUNVIEW.C F0128:2389-2395 copies the flipped
         * 128-pixel D3 bitmap from x=11 into destination x=0..115.
         * The remaining 12 pixels retain the flesh fill. */
        source_x = 11;
        copy_width = 116;
    } else if (wall >= CSB_V1_CSBWIN_VIEWPORT_WALL_F2L1 &&
               wall <= CSB_V1_CSBWIN_VIEWPORT_WALL_F2R1) {
        if (width != 144 || height != 71) return 0;
        /* F0128:2397-2403 copies flipped D2 source x=8..143 into
         * destination x=0..135, retaining flesh at x=136..143. */
        source_x = 8;
        copy_width = 136;
    } else if (wall >= CSB_V1_CSBWIN_VIEWPORT_WALL_F1L1 &&
               wall <= CSB_V1_CSBWIN_VIEWPORT_WALL_F1R1) {
        if (width != 256 || height != 111) return 0;
    } else if (wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1 ||
               wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1) {
        if (width != 32 || height != 136) return 0;
    } else {
        return 0;
    }
    for (y = 0; y < height; ++y) {
        const uint8_t *source_row = source + (size_t)y * (size_t)width;
        uint8_t *destination_row = destination + (size_t)y * (size_t)width;
        int x;
        memset(destination_row, 10, (size_t)width);
        for (x = 0; x < copy_width; ++x)
            destination_row[x] = source_row[width - 1 - source_x - x];
    }
    return 1;
}

static void flip_row_horizontal(uint8_t *row, int width)
{
    int left = 0;
    int right = width - 1;
    while (left < right) {
        const uint8_t pixel = row[left];
        row[left++] = row[right];
        row[right--] = pixel;
    }
}

int csb_v1_csbwin_viewport_atari_f0128_flip_floor_ceiling_pc34(
    uint8_t *viewport, size_t viewport_size, int width, int height,
    int ceiling_height, int black_height, int floor_height,
    int party_x, int party_y, int party_direction)
{
    size_t required_size;
    int row;

    if (!viewport || width <= 0 || height <= 0 || ceiling_height <= 0 ||
        black_height < 0 || floor_height <= 0 || party_direction < 0 ||
        party_direction > 3 ||
        ceiling_height > height || black_height > height - ceiling_height ||
        floor_height != height - ceiling_height - black_height ||
        (size_t)width > SIZE_MAX / (size_t)height) return 0;
    required_size = (size_t)width * (size_t)height;
    if (viewport_size < required_size) return 0;
    if (((party_x + party_y + party_direction) & 1) != 0) {
        /* ReDMCSB MEDIA007/F0128 flips only the floor for odd poses. */
        for (row = ceiling_height + black_height; row < height; ++row)
            flip_row_horizontal(viewport + (size_t)row * (size_t)width,
                                width);
    } else {
        /* ReDMCSB MEDIA142/F0128 flips only the ceiling for even poses. */
        for (row = 0; row < ceiling_height; ++row)
            flip_row_horizontal(viewport + (size_t)row * (size_t)width,
                                width);
    }
    return 1;
}

int csb_v1_csbwin_viewport_wall_projection_rectangle(
    CSB_V1_CSBWinViewportWall wall, uint8_t *out_rectangle_index)
{
    static const uint8_t rectangle_index[CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT] = {
        13u, 1u, 0u, 2u, 12u, 4u, 3u, 5u, 7u, 6u, 8u, 10u, 9u, 11u
    };

    if (!out_rectangle_index ||
        (unsigned int)wall >= CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT) return 0;
    *out_rectangle_index = rectangle_index[wall];
    return 1;
}

int csb_v1_csbwin_viewport_projection_rectangle_is_valid(
    const CSB_V1_CSBWinViewportProjectionRectangle *rectangle)
{
    unsigned int source_width;

    if (!rectangle || rectangle->x1 > rectangle->x2 ||
        rectangle->y1 > rectangle->y2 || rectangle->y2 >= 200u) return 0;
    /* F0 is composed by CSBWin's local-cell path, not a pWallBitmaps source;
     * its source tuple is deliberately all zero in GRAPHICS.DAT item 0x22e. */
    if (rectangle->source_stride == 0u || rectangle->source_height == 0u) {
        return rectangle->source_stride == 0u && rectangle->source_height == 0u &&
            rectangle->source_x == 0u && rectangle->source_y == 0u;
    }
    source_width = (unsigned int)rectangle->source_stride * 2u;
    return rectangle->source_x < source_width &&
        rectangle->source_y < rectangle->source_height;
}

int csb_v1_csbwin_viewport_layout_022e_decode(
    const uint8_t *decoded_graphic, size_t decoded_size,
    CSB_V1_CSBWinViewportLayout022e *out_layout)
{
    size_t index;
    const CSB_V1_CSBWinViewportProjectionRectangle *door_rectangles;
    uint8_t switch_family;

    if (!out_layout) return 0;
    memset(out_layout, 0, sizeof(*out_layout));
    if (!decoded_graphic || decoded_size !=
        CSB_V1_CSBWIN_LAYOUT_022E_DECODED_SIZE) return 0;
    if (CSB_V1_CSBWIN_LAYOUT_022E_DOOR_RECTANGLE_OFFSET +
            sizeof(out_layout->door_rectangles) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_DOOR_TRACK_RECTANGLE_OFFSET +
            sizeof(out_layout->door_track_rectangles) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_DOOR_FRAME_RECTANGLE_OFFSET +
            sizeof(out_layout->door_frame_rectangles) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_WALL_RECTANGLE_OFFSET +
            sizeof(out_layout->rectangles) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_CEILING_PIT_RECTANGLE_OFFSET +
            sizeof(out_layout->ceiling_pit_rectangles) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_PIT_RECTANGLE_OFFSET +
            sizeof(out_layout->floor_pit_rectangles) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_STAIR_EDGE_RECTANGLE_OFFSET +
            sizeof(out_layout->stair_edge_rectangles) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_STAIR_FACING_DOWN_RECTANGLE_OFFSET +
            sizeof(out_layout->stair_facing_down_rectangles) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_STAIR_FACING_UP_RECTANGLE_OFFSET +
            sizeof(out_layout->stair_facing_up_rectangles) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_TELEPORTER_RECTANGLE_OFFSET +
            sizeof(out_layout->teleporter_rectangles) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_DECORATION_OFFSET +
            sizeof(out_layout->floor_decoration_descriptors) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_DECORATION_TYPE_OFFSET +
            sizeof(out_layout->floor_decoration_type) > decoded_size ||
        CSB_V1_CSBWIN_LAYOUT_022E_RELATIVE_CELL_INCREMENT_OFFSET +
            sizeof(out_layout->relative_cell_graphic_increment) > decoded_size) return 0;
    memcpy(out_layout->door_rectangles,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_DOOR_RECTANGLE_OFFSET,
           sizeof(out_layout->door_rectangles));
    memcpy(out_layout->door_track_rectangles,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_DOOR_TRACK_RECTANGLE_OFFSET,
           sizeof(out_layout->door_track_rectangles));
    memcpy(out_layout->door_frame_rectangles,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_DOOR_FRAME_RECTANGLE_OFFSET,
           sizeof(out_layout->door_frame_rectangles));
    memcpy(out_layout->rectangles,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_WALL_RECTANGLE_OFFSET,
           sizeof(out_layout->rectangles));
    memcpy(out_layout->ceiling_pit_rectangles,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_CEILING_PIT_RECTANGLE_OFFSET,
           sizeof(out_layout->ceiling_pit_rectangles));
    memcpy(out_layout->floor_pit_rectangles,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_PIT_RECTANGLE_OFFSET,
           sizeof(out_layout->floor_pit_rectangles));
    memcpy(out_layout->stair_edge_rectangles,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_STAIR_EDGE_RECTANGLE_OFFSET,
           sizeof(out_layout->stair_edge_rectangles));
    memcpy(out_layout->stair_facing_down_rectangles,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_STAIR_FACING_DOWN_RECTANGLE_OFFSET,
           sizeof(out_layout->stair_facing_down_rectangles));
    memcpy(out_layout->stair_facing_up_rectangles,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_STAIR_FACING_UP_RECTANGLE_OFFSET,
           sizeof(out_layout->stair_facing_up_rectangles));
    memcpy(out_layout->teleporter_rectangles,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_TELEPORTER_RECTANGLE_OFFSET,
           sizeof(out_layout->teleporter_rectangles));
    memcpy(out_layout->floor_decoration_descriptors,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_DECORATION_OFFSET,
           sizeof(out_layout->floor_decoration_descriptors));
    memcpy(out_layout->floor_decoration_type,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_DECORATION_TYPE_OFFSET,
           sizeof(out_layout->floor_decoration_type));
    memcpy(out_layout->relative_cell_graphic_increment,
           decoded_graphic + CSB_V1_CSBWIN_LAYOUT_022E_RELATIVE_CELL_INCREMENT_OFFSET,
           sizeof(out_layout->relative_cell_graphic_increment));
    /* CSBCode.cpp TAG004c5e uses Byte4124[0] as its switch family, then
     * indexes Byte5094 + 24 * family + 6 * lane. The expanded item-0x22e
     * representation stores that lane sequence forward from Byte5094 even
     * though the surrounding native Byte labels descend, so preserve the
     * original lane order rather than treating the records as a reverse
     * array. */
    if (3122u >= decoded_size) {
        memset(out_layout, 0, sizeof(*out_layout));
        return 0;
    }
    switch_family = decoded_graphic[3122u];
    if (switch_family > 1u ||
        CSB_V1_CSBWIN_LAYOUT_022E_DOOR_SWITCH_RECTANGLE_BASE_OFFSET <
            (size_t)switch_family * 24u) {
        memset(out_layout, 0, sizeof(*out_layout));
        return 0;
    }
    for (index = 0u;
         index < CSB_V1_CSBWIN_LAYOUT_022E_DOOR_SWITCH_RECTANGLE_COUNT;
         ++index) {
        size_t offset = CSB_V1_CSBWIN_LAYOUT_022E_DOOR_SWITCH_RECTANGLE_BASE_OFFSET -
            (size_t)switch_family * 24u + index * 6u;
        CSB_V1_CSBWinViewportProjectionRectangle *rectangle =
            &out_layout->door_switch_rectangles[index];
        rectangle->x1 = decoded_graphic[offset + 0u];
        rectangle->x2 = decoded_graphic[offset + 1u];
        rectangle->y1 = decoded_graphic[offset + 2u];
        rectangle->y2 = decoded_graphic[offset + 3u];
        rectangle->source_stride = decoded_graphic[offset + 4u];
        rectangle->source_height = decoded_graphic[offset + 5u];
        rectangle->source_x = 0u;
        rectangle->source_y = 0u;
    }
    door_rectangles = &out_layout->door_rectangles[0][0];
    for (index = 0u; index < CSB_V1_CSBWIN_LAYOUT_022E_DOOR_RECTANGLE_FAMILY_COUNT *
            CSB_V1_CSBWIN_LAYOUT_022E_DOOR_RECTANGLE_STATE_COUNT; ++index) {
        if (!csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                door_rectangles + index)) {
            memset(out_layout, 0, sizeof(*out_layout));
            return 0;
        }
    }
    for (index = 0u; index < CSB_V1_CSBWIN_LAYOUT_022E_DOOR_TRACK_RECTANGLE_COUNT;
         ++index) {
        if (!csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                &out_layout->door_track_rectangles[index])) {
            memset(out_layout, 0, sizeof(*out_layout));
            return 0;
        }
    }
    for (index = 0u; index < CSB_V1_CSBWIN_LAYOUT_022E_DOOR_FRAME_RECTANGLE_COUNT;
         ++index) {
        if (!csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                &out_layout->door_frame_rectangles[index])) {
            memset(out_layout, 0, sizeof(*out_layout));
            return 0;
        }
    }
    for (index = 0u; index < CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT; ++index) {
        if (!csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                &out_layout->rectangles[index])) {
            memset(out_layout, 0, sizeof(*out_layout));
            return 0;
        }
    }
    for (index = 0u;
         index < CSB_V1_CSBWIN_LAYOUT_022E_CEILING_PIT_RECTANGLE_COUNT;
         ++index) {
        if (!csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                &out_layout->ceiling_pit_rectangles[index])) {
            memset(out_layout, 0, sizeof(*out_layout));
            return 0;
        }
    }
    for (index = 0u;
         index < CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_PIT_RECTANGLE_COUNT;
         ++index) {
        if (!csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                &out_layout->floor_pit_rectangles[index])) {
            memset(out_layout, 0, sizeof(*out_layout));
            return 0;
        }
    }
    for (index = 0u;
         index < CSB_V1_CSBWIN_LAYOUT_022E_STAIR_EDGE_RECTANGLE_COUNT;
         ++index) {
        if (!csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                &out_layout->stair_edge_rectangles[index])) {
            memset(out_layout, 0, sizeof(*out_layout));
            return 0;
        }
    }
    for (index = 0u;
         index < CSB_V1_CSBWIN_LAYOUT_022E_STAIR_FACING_RECTANGLE_COUNT;
         ++index) {
        if (!csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                &out_layout->stair_facing_down_rectangles[index]) ||
            !csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                &out_layout->stair_facing_up_rectangles[index])) {
            memset(out_layout, 0, sizeof(*out_layout));
            return 0;
        }
    }
    for (index = 0u;
         index < CSB_V1_CSBWIN_LAYOUT_022E_DOOR_SWITCH_RECTANGLE_COUNT;
         ++index) {
        if (!csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                &out_layout->door_switch_rectangles[index])) {
            memset(out_layout, 0, sizeof(*out_layout));
            return 0;
        }
    }
    out_layout->valid = 1;
    return 1;
}

int csb_v1_csbwin_viewport_door_switch_projection(
    const CSB_V1_CSBWinViewportLayout022e *layout,
    uint8_t lane,
    const CSB_V1_CSBWinViewportProjectionRectangle **out_projection)
{
    if (out_projection) *out_projection = NULL;
    if (!layout || !layout->valid || !out_projection ||
        lane >= CSB_V1_CSBWIN_LAYOUT_022E_DOOR_SWITCH_RECTANGLE_COUNT ||
        !csb_v1_csbwin_viewport_projection_rectangle_is_valid(
            &layout->door_switch_rectangles[lane])) {
        return 0;
    }
    *out_projection = &layout->door_switch_rectangles[lane];
    return 1;
}

int csb_v1_csbwin_viewport_floor_decoration_draw(
    const CSB_V1_CSBWinViewportLayout022e *layout,
    const CSB_V1_DungeonData *dungeon, int level, uint16_t graphic_ordinal,
    uint8_t relative_cell, CSB_V1_CSBWinFloorDecorationDraw *out_draw)
{
    uint8_t toc_index;
    uint8_t descriptor_family;
    const CSB_V1_CSBWinFloorDecorationDescriptor *descriptor;

    if (!out_draw) return 0;
    memset(out_draw, 0, sizeof(*out_draw));
    /* CSBCode.cpp TAG004a1a: ordinary decoration ordinal zero is a no-op;
     * 0x8000 carries the separate footprints overlay and 0x4000 selects an
     * external CSBgraphics decoration. Neither can be converted into one of
     * C22E's native basic graphic commands. */
    if (!layout || !layout->valid || !dungeon || dungeon->square_bytes != 1 ||
        level < 0 || level >= dungeon->level_count || graphic_ordinal == 0u ||
        (graphic_ordinal & UINT16_C(0xc000)) != 0u || relative_cell >=
            CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_DECORATION_RELATIVE_CELL_COUNT ||
        graphic_ordinal > (uint16_t)dungeon->map_floor_ornament_count[level]) {
        return 0;
    }
    toc_index = dungeon->map_floor_ornament_indices[level][graphic_ordinal - 1u];
    if (toc_index >= CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_DECORATION_TYPE_COUNT) {
        return 0;
    }
    descriptor_family = layout->floor_decoration_type[toc_index];
    if (descriptor_family >= CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_DECORATION_FAMILY_COUNT) {
        return 0;
    }
    descriptor = &layout->floor_decoration_descriptors[descriptor_family][relative_cell];
    if (descriptor->x1 > descriptor->x2 || descriptor->y1 > descriptor->y2 ||
        descriptor->y2 >= 200u || descriptor->source_stride == 0u ||
        descriptor->source_height == 0u ||
        (unsigned int)(descriptor->x2 - descriptor->x1 + 1u) >
            (unsigned int)descriptor->source_stride * 2u ||
        (unsigned int)(descriptor->y2 - descriptor->y1 + 1u) >
            descriptor->source_height) return 0;
    /* Code390e.cpp ReadGraphicsForLevel: basic graphic 247 + 6 * TOC,
     * then Byte4034's relative-cell increment. */
    out_draw->graphic_index = (uint16_t)(247u + 6u * (unsigned int)toc_index +
        layout->relative_cell_graphic_increment[relative_cell]);
    out_draw->mirrored = relative_cell == 2u || relative_cell == 5u ||
        relative_cell == 8u;
    out_draw->projection = *descriptor;
    out_draw->valid = 1;
    return 1;
}

int csb_v1_csbwin_viewport_floor_decoration_draw_atari_st(
    const CSB_V1_CSBWinViewportLayout022e *layout,
    const CSB_V1_DungeonData *dungeon, int level, uint16_t graphic_ordinal,
    uint8_t relative_cell, CSB_V1_CSBWinFloorDecorationDraw *out_draw)
{
    /* DUNVIEW.C G0195, MEDIA009. C15 footprints use a separate path. */
    uint8_t toc_index;
    const CSB_V1_CSBWinFloorDecorationDescriptor *descriptor;

    if (!out_draw) return 0;
    memset(out_draw, 0, sizeof(*out_draw));
    if (!layout || !layout->valid || !dungeon || dungeon->square_bytes != 1 ||
        level < 0 || level >= dungeon->level_count || graphic_ordinal == 0u ||
        (graphic_ordinal & UINT16_C(0xc000)) != 0u || relative_cell >= 9u ||
        graphic_ordinal > (uint16_t)dungeon->map_floor_ornament_count[level]) {
        return 0;
    }
    toc_index = dungeon->map_floor_ornament_indices[level][graphic_ordinal - 1u];
    if (toc_index >= CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_DECORATION_TYPE_COUNT)
        return 0;

    if (toc_index >= sizeof(csb_atari_st_g0195_floor_sets)) return 0;
    /* G0195 selects set 2 for the round pressure plate and tiny pressure pad.
     * The CSBWin TOC family table is independent of this Atari mapping. */
    descriptor = &layout->floor_decoration_descriptors[
        csb_atari_st_g0195_floor_sets[toc_index]][relative_cell];
    if (descriptor->x1 > descriptor->x2 || descriptor->y1 > descriptor->y2 ||
        descriptor->y2 >= 200u || descriptor->source_stride == 0u ||
        descriptor->source_height == 0u ||
        (unsigned int)(descriptor->x2 - descriptor->x1 + 1u) !=
            (unsigned int)descriptor->source_stride * 2u ||
        (unsigned int)(descriptor->y2 - descriptor->y1 + 1u) !=
            descriptor->source_height) return 0;

    out_draw->graphic_index = (uint16_t)(247u + 6u * (unsigned int)toc_index +
        layout->relative_cell_graphic_increment[relative_cell]);
    out_draw->mirrored = relative_cell == 2u || relative_cell == 5u ||
        relative_cell == 8u;
    out_draw->projection = *descriptor;
    out_draw->valid = 1;
    return 1;
}

int csb_v1_csbwin_viewport_floor_footprints_draw_atari_st(
    const CSB_V1_CSBWinViewportLayout022e *layout,
    uint8_t relative_cell, int flip_center,
    CSB_V1_CSBWinFloorDecorationDraw *out_draw)
{
    const CSB_V1_CSBWinFloorDecorationDescriptor *descriptor;

    if (!out_draw) return 0;
    memset(out_draw, 0, sizeof(*out_draw));
    if (!layout || !layout->valid || relative_cell >= 9u) return 0;
    /* STARTUP2.C prepares C15 footprints with G0206 coordinate set 1
     * for MEDIA009. Set 2 belongs to the round/tiny pressure pads. */
    descriptor = &layout->floor_decoration_descriptors[1][relative_cell];
    if (descriptor->x1 > descriptor->x2 || descriptor->y1 > descriptor->y2 ||
        descriptor->y2 >= 200u || descriptor->source_stride == 0u ||
        descriptor->source_height == 0u ||
        (unsigned int)(descriptor->x2 - descriptor->x1 + 1u) !=
            (unsigned int)descriptor->source_stride * 2u ||
        (unsigned int)(descriptor->y2 - descriptor->y1 + 1u) !=
            descriptor->source_height) return 0;
    out_draw->graphic_index = (uint16_t)(241u +
        layout->relative_cell_graphic_increment[relative_cell]);
    out_draw->mirrored = relative_cell % 3u == 2u ||
        (relative_cell % 3u == 1u && flip_center);
    out_draw->projection = *descriptor;
    out_draw->valid = 1;
    return 1;
}

int csb_v1_csbwin_viewport_floor_decoration_blit(
    const CSB_V1_CSBWinFloorDecorationDraw *draw,
    const uint8_t *source_pixels, uint16_t source_width,
    uint16_t source_height, uint8_t transparent_color,
    uint8_t *frame, int frame_width, int frame_height)
{
    int zone_width;
    int zone_height;
    int x;
    int y;

    if (!draw || !draw->valid || !source_pixels || source_width == 0u ||
        source_height == 0u || !frame || frame_width <= 0 ||
        frame_height <= 0) return 0;
    zone_width = (int)draw->projection.x2 -
                 (int)draw->projection.x1 + 1;
    zone_height = (int)draw->projection.y2 -
                  (int)draw->projection.y1 + 1;
    /* ReDMCSB F0108 passes G0206's ByteWidth to F0132 as the
     * source row stride, including for the dedicated footprint graphics.
     * Their decoded GRAPHICS.DAT extents can be larger than that stride. */
    if (zone_width <= 0 || zone_height <= 0 ||
        draw->projection.x1 >= frame_width ||
        draw->projection.y1 >= frame_height ||
        (int)draw->projection.x1 + zone_width <= 0 ||
        (int)draw->projection.y1 + zone_height <= 0 ||
        zone_width > (int)source_width ||
        zone_height > (int)source_height ||
        zone_width != (int)draw->projection.source_stride * 2 ||
        zone_height != (int)draw->projection.source_height ||
        draw->projection.source_stride == 0u ||
        draw->projection.source_height == 0u) return 0;
    for (y = 0; y < zone_height; ++y) {
        const int destination_y = (int)draw->projection.y1 + y;
        if (destination_y < 0 || destination_y >= frame_height) continue;
        for (x = 0; x < zone_width; ++x) {
            const int destination_x = (int)draw->projection.x1 + x;
            const int source_pixel_x = draw->mirrored
                ? zone_width - 1 - x : x;
            const uint8_t pixel = source_pixels[
                (size_t)y * (size_t)zone_width + (size_t)source_pixel_x];
            if (destination_x < 0 || destination_x >= frame_width ||
                pixel == transparent_color) continue;
            frame[(size_t)destination_y * (size_t)frame_width +
                  (size_t)destination_x] = pixel & 0x0fu;
        }
    }
    return 1;
}

int csb_v1_csbwin_viewport_layout_022e_read_graphics_dat(
    const char *graphics_dat_path, CSB_V1_CSBWinViewportLayout022e *out_layout)
{
    CSB_AtariStLoader loader;
    uint8_t *decoded = NULL;
    int ok = 0;

    if (!out_layout) return 0;
    memset(out_layout, 0, sizeof(*out_layout));
    if (!graphics_dat_path || !graphics_dat_path[0]) return 0;
    csb_atari_st_graphics_loader_init(&loader);
    if (!csb_atari_st_graphics_loader_open(&loader, graphics_dat_path) ||
        loader.item_count != 563u ||
        loader.items[CSB_V1_CSBWIN_LAYOUT_022E_GRAPHIC_INDEX].decompressed_size !=
            CSB_V1_CSBWIN_LAYOUT_022E_DECODED_SIZE) goto done;
    decoded = (uint8_t *)malloc(CSB_V1_CSBWIN_LAYOUT_022E_DECODED_SIZE);
    if (!decoded || csb_atari_st_graphics_loader_read_item(
            &loader, CSB_V1_CSBWIN_LAYOUT_022E_GRAPHIC_INDEX, decoded,
            CSB_V1_CSBWIN_LAYOUT_022E_DECODED_SIZE) !=
            (int)CSB_V1_CSBWIN_LAYOUT_022E_DECODED_SIZE) goto done;
    ok = csb_v1_csbwin_viewport_layout_022e_decode(
        decoded, CSB_V1_CSBWIN_LAYOUT_022E_DECODED_SIZE, out_layout);
done:
    free(decoded);
    csb_atari_st_graphics_loader_close(&loader);
    return ok;
}

int csb_v1_csbwin_viewport_build_wall_plan(
    uint16_t wall_set, const CSB_V1_CSBWinViewportLayout022e *layout,
    CSB_V1_CSBWinViewportWallPlan *out_plan)
{
    unsigned int wall;

    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!layout || !layout->valid || wall_set > 15u) return 0;
    for (wall = 0u; wall < CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT; ++wall) {
        CSB_V1_CSBWinViewportWallDraw *draw;
        uint8_t rectangle_index;
        uint16_t graphic_index;
        int mirrored;

        if ((CSB_V1_CSBWinViewportWall)wall ==
            CSB_V1_CSBWIN_VIEWPORT_WALL_F0) continue;
        if (out_plan->count >= CSB_V1_CSBWIN_VIEWPORT_WALL_DRAW_COUNT ||
            !csb_v1_csbwin_viewport_wall_projection_rectangle(
                (CSB_V1_CSBWinViewportWall)wall, &rectangle_index) ||
            !csb_v1_csbwin_viewport_wall_source(
                wall_set, (CSB_V1_CSBWinViewportWall)wall,
                &graphic_index, &mirrored) ||
            rectangle_index >= CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT) {
            memset(out_plan, 0, sizeof(*out_plan));
            return 0;
        }
        draw = &out_plan->draws[out_plan->count++];
        draw->wall = (CSB_V1_CSBWinViewportWall)wall;
        draw->graphic_index = graphic_index;
        draw->mirrored = mirrored;
        draw->projection = layout->rectangles[rectangle_index];
    }
    out_plan->valid = out_plan->count ==
        CSB_V1_CSBWIN_VIEWPORT_WALL_DRAW_COUNT;
    return out_plan->valid;
}

static uint32_t csb_v1_csbwin_viewport_material_hash_bytes(uint32_t hash,
                                                            const void *bytes,
                                                            size_t size)
{
    const uint8_t *cursor = (const uint8_t *)bytes;
    size_t index;

    for (index = 0u; index < size; ++index) {
        hash ^= cursor[index];
        hash *= UINT32_C(16777619);
    }
    return hash;
}

static uint32_t csb_v1_csbwin_viewport_material_hash_u16(uint32_t hash,
                                                          uint16_t value)
{
    const uint8_t bytes[2] = {
        (uint8_t)(value & 0xffu), (uint8_t)(value >> 8)
    };

    return csb_v1_csbwin_viewport_material_hash_bytes(hash, bytes,
                                                        sizeof(bytes));
}

static uint32_t csb_v1_csbwin_viewport_material_hash_projection(
    uint32_t hash, const CSB_V1_CSBWinViewportProjectionRectangle *projection)
{
    if (!projection) return 0u;
    return csb_v1_csbwin_viewport_material_hash_bytes(
        hash, projection, sizeof(*projection));
}

int csb_v1_csbwin_viewport_build_f0128_material_plan(
    uint16_t floor_set, uint16_t wall_set,
    const CSB_V1_CSBWinViewportLayout022e *layout,
    CSB_V1_CSBWinViewportMaterialPlan *out_plan)
{
    CSB_V1_CSBWinViewportWallPlan wall_plan;
    size_t index;
    uint32_t hash = UINT32_C(2166136261);

    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!layout || !layout->valid ||
        !csb_v1_csbwin_floor_ceiling_graphic_index(
            floor_set, 0, &out_plan->floor_graphic_index) ||
        !csb_v1_csbwin_floor_ceiling_graphic_index(
            floor_set, 1, &out_plan->ceiling_graphic_index) ||
        !csb_v1_csbwin_viewport_build_wall_plan(wall_set, layout, &wall_plan)) {
        memset(out_plan, 0, sizeof(*out_plan));
        return 0;
    }
    out_plan->palette_graphic_index = 0x232u; /* CSBWin ReadTablesFromGraphicsFile */
    out_plan->wall_command_count = wall_plan.count;
    for (index = 0u; index < wall_plan.count; ++index) {
        out_plan->wall_commands[index].wall = wall_plan.draws[index].wall;
        out_plan->wall_commands[index].graphic_index =
            wall_plan.draws[index].graphic_index;
        out_plan->wall_commands[index].mirrored = wall_plan.draws[index].mirrored;
        out_plan->wall_commands[index].projection = wall_plan.draws[index].projection;
    }
    hash = csb_v1_csbwin_viewport_material_hash_u16(
        hash, out_plan->floor_graphic_index);
    hash = csb_v1_csbwin_viewport_material_hash_u16(
        hash, out_plan->ceiling_graphic_index);
    hash = csb_v1_csbwin_viewport_material_hash_u16(
        hash, out_plan->palette_graphic_index);
    for (index = 0u; index < out_plan->wall_command_count; ++index) {
        const CSB_V1_CSBWinViewportMaterialCommand *command =
            &out_plan->wall_commands[index];
        const uint8_t wall = (uint8_t)command->wall;
        const uint8_t mirrored = command->mirrored ? 1u : 0u;

        hash = csb_v1_csbwin_viewport_material_hash_bytes(hash, &wall,
                                                            sizeof(wall));
        hash = csb_v1_csbwin_viewport_material_hash_u16(
            hash, command->graphic_index);
        hash = csb_v1_csbwin_viewport_material_hash_bytes(hash, &mirrored,
                                                            sizeof(mirrored));
        hash = csb_v1_csbwin_viewport_material_hash_projection(
            hash, &command->projection);
    }
    out_plan->plan_hash = hash;
    out_plan->valid = out_plan->wall_command_count ==
        CSB_V1_CSBWIN_VIEWPORT_WALL_DRAW_COUNT && hash != 0u;
    if (!out_plan->valid) memset(out_plan, 0, sizeof(*out_plan));
    return out_plan->valid;
}

int csb_v1_csbwin_viewport_door_panel_projections(
    const CSB_V1_CSBWinViewportLayout022e *layout,
    CSB_V1_CSBWinDoorPanelFamily family, uint8_t door_state,
    int db0_mode, const CSB_V1_CSBWinViewportProjectionRectangle **out_first,
    const CSB_V1_CSBWinViewportProjectionRectangle **out_second)
{
    if (out_first) *out_first = NULL;
    if (out_second) *out_second = NULL;
    if (!layout || !layout->valid || !out_first || !out_second ||
        (unsigned int)family >= CSB_V1_CSBWIN_DOOR_PANEL_COUNT ||
        door_state >= CSB_V1_CSBWIN_LAYOUT_022E_DOOR_RECTANGLE_STATE_COUNT) {
        return 0;
    }
    if (door_state == 0u) return 1;
    if (door_state >= 4u) {
        *out_first = &layout->door_rectangles[family][0];
        return 1;
    }
    if (db0_mode) {
        *out_first = &layout->door_rectangles[family][door_state];
        return 1;
    }
    /* DUNVIEW.C F0111 skips a half whose frame has no width: the far half of
     * a door beside the square ahead lies outside the view. */
    if (layout->door_rectangles[family][4u + door_state - 1u].source_stride)
        *out_first = &layout->door_rectangles[family][4u + door_state - 1u];
    if (layout->door_rectangles[family][7u + door_state - 1u].source_stride)
        *out_second = &layout->door_rectangles[family][7u + door_state - 1u];
    return 1;
}

static int append_door_frame_draw(
    CSB_V1_CSBWinDoorFramePlan *plan, uint8_t bitmap_slot, int mirrored,
    const CSB_V1_CSBWinViewportProjectionRectangle *projection)
{
    CSB_V1_CSBWinDoorFrameDraw *draw;

    if (!plan || !projection || plan->count >= sizeof(plan->draws) /
        sizeof(plan->draws[0])) return 0;
    draw = &plan->draws[plan->count++];
    draw->bitmap_slot = bitmap_slot;
    draw->mirrored = mirrored;
    draw->projection = *projection;
    return 1;
}

int csb_v1_csbwin_viewport_build_door_frame_plan(
    const CSB_V1_CSBWinViewportLayout022e *layout,
    CSB_V1_CSBWinDoorPanelFamily family,
    CSB_V1_CSBWinDoorFramePlan *out_plan)
{
    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!layout || !layout->valid ||
        (unsigned int)family >= CSB_V1_CSBWIN_DOOR_PANEL_COUNT) return 0;
    switch (family) {
    case CSB_V1_CSBWIN_DOOR_PANEL_F1R1:
        if (!append_door_frame_draw(out_plan, 6u, 0,
                &layout->door_track_rectangles[0])) return 0;
        break;
    case CSB_V1_CSBWIN_DOOR_PANEL_F1:
        if (!append_door_frame_draw(out_plan, 6u, 0,
                &layout->door_track_rectangles[1]) ||
            !append_door_frame_draw(out_plan, 2u, 0,
                &layout->door_frame_rectangles[1]) ||
            !append_door_frame_draw(out_plan, 0u, 0,
                &layout->door_frame_rectangles[0])) return 0;
        break;
    case CSB_V1_CSBWIN_DOOR_PANEL_F1L1:
        if (!append_door_frame_draw(out_plan, 6u, 0,
                &layout->door_track_rectangles[2])) return 0;
        break;
    case CSB_V1_CSBWIN_DOOR_PANEL_F2R1:
        if (!append_door_frame_draw(out_plan, 7u, 0,
                &layout->door_track_rectangles[3])) return 0;
        break;
    case CSB_V1_CSBWIN_DOOR_PANEL_F2:
        if (!append_door_frame_draw(out_plan, 7u, 0,
                &layout->door_track_rectangles[4]) ||
            !append_door_frame_draw(out_plan, 3u, 0,
                &layout->door_frame_rectangles[3]) ||
            !append_door_frame_draw(out_plan, 3u, 1,
                &layout->door_frame_rectangles[2])) return 0;
        break;
    case CSB_V1_CSBWIN_DOOR_PANEL_F2L1:
        if (!append_door_frame_draw(out_plan, 7u, 0,
                &layout->door_track_rectangles[5])) return 0;
        break;
    case CSB_V1_CSBWIN_DOOR_PANEL_F3R1:
        if (!append_door_frame_draw(out_plan, 5u, 1,
                &layout->door_frame_rectangles[6])) return 0;
        break;
    case CSB_V1_CSBWIN_DOOR_PANEL_F3:
        if (!append_door_frame_draw(out_plan, 4u, 0,
                &layout->door_frame_rectangles[5]) ||
            !append_door_frame_draw(out_plan, 4u, 1,
                &layout->door_frame_rectangles[4])) return 0;
        break;
    case CSB_V1_CSBWIN_DOOR_PANEL_F3L1:
        if (!append_door_frame_draw(out_plan, 5u, 0,
                &layout->door_frame_rectangles[7])) return 0;
        break;
    default:
        return 0;
    }
    out_plan->valid = 1;
    return 1;
}

/* ReDMCSB DUNVIEW.C F0096 / DEFS.H MEDIA020 place the original Atari
 * ST stair family at 90..107, before door sets at 108. Codea59a.cpp
 * classifies stair orientation by the party axis. */
int csb_v1_csbwin_atari_stair_has_ceiling_pit_pass(
    CSB_V1_CSBWinViewportWall wall, uint8_t raw_square, int party_direction)
{
    int side;
    if (party_direction < 0 || party_direction > 3) return 0;
    side = ((raw_square >> 3u) & 1u) == (unsigned)(party_direction & 1);
    /* ReDMCSB DUNVIEW.C F0121/F0124 have no C18 branch for the
     * centre lane. F0125/F0126 return after drawing C18, before F0112.
     * F0119/F0120 and F0122/F0123 reach F0112 for either orientation.
     * F0127 calls F0112 after its switch, including the C18 case. */
    switch (wall) {
        case CSB_V1_CSBWIN_VIEWPORT_WALL_F2:
        case CSB_V1_CSBWIN_VIEWPORT_WALL_F1:
        case CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1:
            return !side;
        case CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1:
            return 0;
        case CSB_V1_CSBWIN_VIEWPORT_WALL_F2L1:
        case CSB_V1_CSBWIN_VIEWPORT_WALL_F2R1:
        case CSB_V1_CSBWIN_VIEWPORT_WALL_F1L1:
        case CSB_V1_CSBWIN_VIEWPORT_WALL_F1R1:
        case CSB_V1_CSBWIN_VIEWPORT_WALL_F0:
            return 1;
        default:
            return 0;
    }
}

int csb_v1_csbwin_atari_stair_material(
    CSB_V1_CSBWinViewportWall wall, uint8_t raw_square, int party_direction,
    uint16_t wall_set, uint16_t *out_graphic, int *out_mirrored,
    const CSB_V1_CSBWinViewportLayout022e *layout,
    const CSB_V1_CSBWinViewportProjectionRectangle **out_projection)
{
    static const struct {
        int8_t facing_rect;
        int8_t facing_slot;
        int8_t edge_rect;
        int8_t edge_slot;
        uint8_t mirrored;
    } source[CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT] = {
        { -1, -1, -1, -1, 0 }, { 10, 6, -1, -1, 0 },
        {  9, 5, -1, -1, 0 }, {  8, 6, -1, -1, 1 },
        { -1, -1, -1, -1, 0 }, {  7, 4, 7, 3, 0 },
        {  6, 3, -1, -1, 0 }, {  5, 4, 6, 3, 1 },
        {  4, 2, 5, 2, 0 }, {  3, 1, -1, -1, 0 },
        {  2, 2, 4, 2, 1 }, { -1, -1, 1, 0, 0 },
        { -1, -1, -1, -1, 0 }, { -1, -1, 0, 0, 1 }
    };
    const unsigned int index = (unsigned int)wall;
    int stair_facing;
    int stair_up;
    int slot;
    int rect;

    if (out_graphic) *out_graphic = 0u;
    if (out_mirrored) *out_mirrored = 0;
    if (out_projection) *out_projection = NULL;
    if (!layout || !out_graphic || !out_mirrored || !out_projection ||
        index >= CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT || wall_set > 15u ||
        party_direction < 0 || party_direction > 3) {
        return 0;
    }
    stair_facing = ((raw_square >> 3) & 1u) !=
        (unsigned int)(party_direction & 1);
    /* DUNVIEW.C F0125/F0126 (D0L/R) draw C18 and return. Their
     * switches have no C19 case, so a front stair in either adjacent
     * square must not borrow a facing bitmap from another lane. */
    if (stair_facing &&
        (wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1 ||
         wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1)) return 0;
    stair_up = (raw_square & 0x04u) != 0u;
    slot = stair_facing ? source[index].facing_slot : source[index].edge_slot;
    rect = stair_facing ? source[index].facing_rect : source[index].edge_rect;
    /* Viewport.cpp DrawCellF1L1/F1R1 selects both the edge graphic and
     * its rectangle by the stair direction, unlike the F2/F0 edges. */
    if (!stair_facing && !stair_up) {
        if (wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F1L1) {
            slot = 1;
            rect = 3;
        } else if (wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F1R1) {
            slot = 1;
            rect = 2;
        }
    }
    if (slot < 0 || rect < 0) return 0;
    if (stair_facing) {
        /* Original Atari ST MEDIA020 has one global stair family,
         * M645=90 through M633=108. WallSet selects wall graphics only. */
        *out_graphic = (uint16_t)(
            stair_up ? 96u - (unsigned int)slot :
                       103u - (unsigned int)slot);
        *out_projection = stair_up ? &layout->stair_facing_up_rectangles[rect]
            : &layout->stair_facing_down_rectangles[rect];
    } else {
        *out_graphic = (uint16_t)(107u - (unsigned int)slot);
        *out_projection = &layout->stair_edge_rectangles[rect];
    }
    *out_mirrored = source[index].mirrored != 0u;
    return 1;
}

/* F0173 copies the per-map door ornament TOC after creatures, wall and floor
 * ornaments. F0109 uses G0196/G0207; STARTUP2.C assigns reserved masks
 * C15/C16 to graphics 301/302 and coordinate set 1. */
int csb_v1_csbwin_atari_door_window_plan(
    int d1_center, unsigned eye_count, CSB_V1_AtariDoorOrnamentPlan *out_plan)
{
    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    /* DUNVIEW.C F0111:4291-4294 draws C16 on the D1C temporary
     * door before its moving panels are cropped. DEFS.H M649 is 301. */
    if (!d1_center || !eye_count) return 0;
    out_plan->graphic_index = 302u;
    out_plan->coordinate_set = 1u;
    out_plan->depth = 0u;
    return 1;
}

int csb_v1_csbwin_atari_door_ornament_plan(
    const CSB_V1_DungeonData *dungeon, int level, uint16_t door_word,
    uint8_t door_state, uint8_t depth, unsigned layer,
    CSB_V1_AtariDoorOrnamentPlan *out_plan)
{
    unsigned ordinal = (door_word >> 1u) & 15u;
    size_t descriptor, offset, count;
    unsigned global;
    if (!out_plan) return 0;
    memset(out_plan, 0, sizeof(*out_plan));
    if (!dungeon || !dungeon->raw_data || dungeon->square_bytes != 1 ||
        level < 0 || level >= dungeon->level_count || depth > 2u ||
        layer > 1u || dungeon->raw_size < 44 ||
        (size_t)level > (SIZE_MAX - 44u) / 16u) return 0;
    if (layer == 1u) {
        if (door_state != 5u) return 0;
        out_plan->graphic_index = 301u;
        out_plan->coordinate_set = 1u;
        out_plan->depth = depth;
        return 1;
    }
    if (!ordinal) return 0;
    descriptor = 44u + (size_t)level * 16u;
    if (descriptor + 16u > (size_t)dungeon->raw_size) return 0;
    count = dungeon->raw_data[descriptor + 12u] & 15u;
    if (ordinal > count || dungeon->level_offsets[level] < 0 ||
        dungeon->level_widths[level] <= 0 ||
        dungeon->level_heights[level] <= 0 ||
        dungeon->map_creature_type_count[level] < 0 ||
        dungeon->map_wall_ornament_count[level] < 0 ||
        dungeon->map_floor_ornament_count[level] < 0) return 0;
    offset = (size_t)dungeon->level_offsets[level] +
        (size_t)dungeon->level_widths[level] *
        (size_t)dungeon->level_heights[level] +
        (size_t)dungeon->map_creature_type_count[level] +
        (size_t)dungeon->map_wall_ornament_count[level] +
        (size_t)dungeon->map_floor_ornament_count[level];
    if (offset > (size_t)dungeon->raw_size ||
        count > (size_t)dungeon->raw_size - offset) return 0;
    global = dungeon->raw_data[offset + ordinal - 1u];
    if (global >= sizeof(csb_atari_st_g0196_door_sets)) return 0;
    out_plan->graphic_index = (uint16_t)(303u + global);
    out_plan->coordinate_set = csb_atari_st_g0196_door_sets[global];
    out_plan->depth = depth;
    return 1;
}

/* Source coordinates are relative to the temporary door bitmap. F0129 uses
 * fixed-point centre sampling and the D2/D3 palette tables before F0132
 * copies the ornament with color 9 transparent. */
int csb_v1_csbwin_atari_door_ornament_composite(
    const CSB_V1_AtariDoorOrnamentPlan *plan,
    const uint8_t *source, uint16_t source_width, uint16_t source_height,
    uint8_t *panel, uint16_t panel_width, uint16_t panel_height)
{
    static const uint8_t coords[4][3][6] = {
        {{17,31,8,17,8,10}, {22,42,11,23,16,13}, {32,63,13,31,16,19}},
        {{0,47,0,40,24,41}, {0,63,0,60,32,61}, {0,95,0,87,48,88}},
        {{17,31,15,24,8,10}, {22,42,22,34,16,13}, {32,63,31,49,16,19}},
        {{23,35,31,39,8,9}, {30,48,41,52,16,12}, {44,75,61,79,16,19}}
    };
    static const uint8_t palette_d3[16] = {
        0,12,1,3,4,3,0,6,3,9,10,11,0,2,0,13
    };
    static const uint8_t palette_d2[16] = {
        0,1,2,3,4,3,6,7,5,9,10,11,12,13,14,15
    };
    const uint8_t *src_rect, *dst_rect, *palette;
    unsigned view, sw, sh, dw, dh, x, y;
    uint32_t rx, ry, start_x, start_y;
    if (!plan || !source || !panel || plan->coordinate_set >= 4u ||
        plan->depth > 2u || !source_width || !source_height ||
        !panel_width || !panel_height) return 0;
    view = 2u - plan->depth;
    src_rect = coords[plan->coordinate_set][2];
    dst_rect = coords[plan->coordinate_set][view];
    sw = (unsigned)src_rect[4] * 2u;
    sh = src_rect[5];
    dw = (unsigned)dst_rect[1] - dst_rect[0] + 1u;
    dh = (unsigned)dst_rect[3] - dst_rect[2] + 1u;
    if ((size_t)sw * sh > (size_t)source_width * source_height ||
        (unsigned)dst_rect[0] + dw > panel_width ||
        (unsigned)dst_rect[2] + dh > panel_height) return 0;
    palette = plan->depth == 2u ? palette_d3 : palette_d2;
    rx = ((1024u * sw) / dw) << 6u;
    ry = ((1024u * sh) / dh) << 6u;
    start_x = (rx >> 1u) + 32767u;
    start_y = (ry >> 1u) + 32767u;
    for (y = 0u; y < dh; ++y) {
        unsigned sy = plan->depth ? (start_y + y * ry) >> 16u : y;
        for (x = 0u; x < dw; ++x) {
            unsigned sx = plan->depth ? (start_x + x * rx) >> 16u : x;
            uint8_t color;
            if (sx >= sw || sy >= sh) return 0;
            color = source[(size_t)sy * sw + sx];
            if (color > 15u) return 0;
            if (plan->depth) color = palette[color];
            if (color != 9u)
                panel[((size_t)dst_rect[2] + y) * panel_width +
                      dst_rect[0] + x] = color;
        }
    }
    return 1;
}

/* DUNVIEW.C F0110, MEDIA009. F0129 shrinks the 16x9 D1C native
 * button with G0198/G0199 before F0132 blits the destination box. */
int csb_v1_csbwin_atari_door_button_blit(
    unsigned lane, const uint8_t *source, uint16_t source_width,
    uint16_t source_height,
    const CSB_V1_CSBWinViewportProjectionRectangle *projection,
    uint8_t *frame, int frame_width, int frame_height)
{
    static const uint8_t palette_d3[16] =
        {0,0,12,3,4,3,0,6,3,9,10,11,0,1,0,2};
    static const uint8_t palette_d2[16] =
        {0,12,1,3,4,3,6,7,5,9,10,11,0,2,14,13};
    int width, height;
    if (lane > 3u || !source || source_width < 16u || source_height < 9u ||
        !projection || !frame || frame_width <= 0 || frame_height <= 0)
        return 0;
    width = (int)projection->x2 - projection->x1 + 1;
    height = (int)projection->y2 - projection->y1 + 1;
    if (width <= 0 || height <= 0 || width > 16 || height > 9) return 0;
    if (lane == 3u && (width != 16 || height != 9)) return 0;
    for (int y = 0; y < height; ++y) {
        unsigned sy = (unsigned)y;
        if (lane != 3u) {
            uint32_t step = ((1024u * 9u) / (unsigned)height) << 6u;
            sy = (step / 2u + 32767u + (unsigned)y * step) >> 16u;
        }
        for (int x = 0; x < width; ++x) {
            unsigned sx = (unsigned)x;
            int dx = (int)projection->x1 + x;
            int dy = (int)projection->y1 + y;
            uint8_t color;
            if (lane != 3u) {
                uint32_t step = ((1024u * 16u) / (unsigned)width) << 6u;
                sx = (step / 2u + 32767u + (unsigned)x * step) >> 16u;
            }
            if (sx >= 16u || sy >= 9u || dx < 0 || dx >= frame_width ||
                dy < 0 || dy >= frame_height) continue;
            /* F0132 uses G0208 D1C's byte stride, not the decoded asset pitch. */
            color = source[sy * 16u + sx];
            if (color > 15u) continue;
            if (lane < 2u) color = palette_d3[color];
            else if (lane == 2u) color = palette_d2[color];
            if (color != 10u) frame[(size_t)dy * frame_width + dx] = color;
        }
    }
    return 1;
}

int csb_v1_csbwin_atari_door_animation_prepare(
    CSB_V1_RuntimeProfile *runtime, uint8_t *pixels, unsigned width,
    unsigned height)
{
    int horizontal, vertical;
    if (!runtime || !pixels || !width || !height || width > 96u || height > 88u)
        return 0;
    /* M005_RANDOM(2) is evaluated horizontally, then vertically. */
    horizontal = csb_v1_runtime_main_random_bit(runtime);
    vertical = csb_v1_runtime_main_random_bit(runtime);
    if (horizontal < 0 || vertical < 0) return 0;
    if (horizontal || vertical) {
        uint8_t flipped[96u * 88u];
        for (unsigned y = 0; y < height; ++y)
            for (unsigned x = 0; x < width; ++x)
                flipped[(size_t)y * width + x] = pixels[
                    csb_v1_csbwin_atari_door_animation_index(width, height,
                        x, y, horizontal, vertical)];
        for (unsigned i = 0; i < width * height; ++i) pixels[i] = flipped[i];
    }
    return 1;
}
