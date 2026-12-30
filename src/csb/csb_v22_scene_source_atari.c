#include "csb_v22_scene_source_atari.h"

#include "csb_v1_atari_st_ornament_selectors.h"
#include "csb_v1_atari_st_wall_ornament_data.h"
#include "csb_v1_csbwin_layout_0232.h"
#include "csb_v1_csbwin_viewport_graphics_map.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "csb_v22_source_projection.h"
#include "dm1_v1_legacy_graphics_dat.h"

#include <stdlib.h>
#include <string.h>

/* The Atari ST 2.0 and 2.1 file has 563 items and no C696. Its pictures are
 * numbered as in ReDMCSB's MEDIA009 and MEDIA365 sources. The numbers below
 * are the FM Towns ones that the scene uses. */
enum {
    ST_ITEMS = 563,
    ST_COORDINATES = 558,
    ST_LAYOUT = 562,
    ST_OFFSET = 138,         /* Doors, ornaments, objects and creatures. */
    RAW_CAPACITY = 65536,
    PIXEL_CAPACITY = 320 * 200,
    WALL_FIRST = 259,
    FLOOR_FIRST = 379,       /* Footprints, then nine floor ornaments. */
    DOOR_ORNAMENT_FIRST = 441,
    DOOR_ORNAMENTS = 12,
    BUTTON = 453,
    AREA_FIRST = 454,
    AREA_LAST = 668,
    LORD_ORDER = 669,
    VIEW_WIDTH = 224,
    VIEW_HEIGHT = 136,
    ZONES = 256
};

typedef struct Area { uint8_t x, y, width, height; } Area;

static const Area areas[AREA_LAST - AREA_FIRST + 1] = {
#include "csb_v22_scene_source_atari_areas.inc"
};

/* The drawn part of the door frame pictures C077 to C083: the track beside
 * the party, the posts at D1, D2, D3 center and D3 side, and the lintels at
 * D1 and D2. The scene models the frames to these sizes. */
static const Area frame_areas[7] = {
    {0, 0, 32, 123}, {0, 0, 25, 94}, {16, 0, 18, 65}, {16, 0, 10, 42},
    {11, 0, 16, 43}, {13, 0, 102, 4}, {13, 0, 70, 3}
};

typedef struct Zone { uint16_t index, type, parent; int16_t x, y; } Zone;

typedef struct Atari {
    CSB_AtariStLoader loader;
    CSB_V1_CSBWinViewportLayout022e view;
    uint8_t coordinates[CSB_V1_CSBWIN_LAYOUT_022E_DECODED_SIZE];
    uint8_t raw[RAW_CAPACITY];
    uint8_t pixels[PIXEL_CAPACITY];
    Zone zones[ZONES];
    int zone_count;
} Atari;

static int decode(Atari *atari, int item, uint16_t *width, uint16_t *height)
{
    int size = csb_atari_st_graphics_loader_read_item(&atari->loader, (uint16_t)item,
                                                      atari->raw, sizeof(atari->raw));
    return size > 0 && dm1_v1_legacy_graphics_decode_item(atari->raw, (size_t)size, 1,
        atari->pixels, sizeof(atari->pixels), width, height) && *width && *height;
}

/* Copy part of the decoded picture into a canvas filled with one color. */
static int place(const Atari *atari, int width, int height, int from_x, int from_y,
                 int copy_width, int copy_height, uint8_t *output, size_t capacity,
                 int canvas_width, int canvas_height, int to_x, int to_y, uint8_t fill)
{
    if (canvas_width < 1 || canvas_height < 1 || copy_width < 1 || copy_height < 1 ||
        from_x < 0 || from_y < 0 || to_x < 0 || to_y < 0 ||
        from_x + copy_width > width || from_y + copy_height > height ||
        to_x + copy_width > canvas_width || to_y + copy_height > canvas_height ||
        (size_t)canvas_width * (size_t)canvas_height > capacity) return 0;
    memset(output, fill, (size_t)canvas_width * canvas_height);
    for (int y = 0; y < copy_height; ++y)
        memcpy(output + (size_t)(to_y + y) * canvas_width + to_x,
               atari->pixels + (size_t)(from_y + y) * width + from_x, (size_t)copy_width);
    return 1;
}

/* G0206 set of a floor picture: footprints use set 1 (STARTUP2.C), the
 * ornaments follow G0195. */
static int floor_set(int family)
{
    return family ? csb_atari_st_g0195_floor_sets[family - 1] : 1;
}

/* One C1500 zone serves every floor ornament, so it starts at the top left
 * corner of all three G0206 boxes of a view. */
static void floor_corner(const Atari *atari, int view, int *x, int *y)
{
    *x = VIEW_WIDTH;
    *y = VIEW_HEIGHT;
    for (int set = 0; set < 3; ++set) {
        const CSB_V1_CSBWinFloorDecorationDescriptor *box =
            &atari->view.floor_decoration_descriptors[set][view];
        if (box->x1 < *x) *x = box->x1;
        if (box->y1 < *y) *y = box->y1;
    }
}

static int floor_picture(Atari *atari, int index, uint8_t *output, size_t capacity,
                         uint16_t *width, uint16_t *height)
{
    /* Left and center views at depths 3, 2 and 1. F0108 mirrors the left
     * picture for the right side. */
    static const int views[6] = {0, 1, 3, 4, 6, 7};
    const int family = (index - FLOOR_FIRST) / 6, view = views[(index - FLOOR_FIRST) % 6];
    const CSB_V1_CSBWinFloorDecorationDescriptor *box =
        &atari->view.floor_decoration_descriptors[floor_set(family)][view];
    const int box_width = box->x2 - box->x1 + 1, box_height = box->y2 - box->y1 + 1;
    uint16_t w, h;
    int x, y, left, top;
    if (!decode(atari, index - ST_OFFSET, &w, &h) || box_width > w || box_height > h)
        return 0;
    floor_corner(atari, view, &x, &y);
    left = view % 3 == 1 ? 0 : box->x1 - x;
    top = box->y1 - y;
    if (!place(atari, w, h, 0, 0, box_width, box_height, output, capacity,
               left + box_width, top + box_height, left, top, 10)) return 0;
    *width = (uint16_t)(left + box_width);
    *height = (uint16_t)(top + box_height);
    return 1;
}

/* Many Atari wall ornaments carry a grey strip that hides the joint between
 * two bricks of the flat wall. The later editions removed it, and it does
 * not fit the stones of the 3D wall. Clear the rows above and below the
 * ornament that hold nothing else. */
static void clear_joint(uint8_t *pixels, int width, int height)
{
    const int first = width == 32 ? 13 : 0, last = width == 32 ? 18 : 3;
    if (!((width == 32 && height == 28) || (width == 16 && height == 19))) return;
    for (int side = 0; side < 2; ++side) for (int i = 0; i < height; ++i) {
        uint8_t *row = pixels + (size_t)(side ? height - 1 - i : i) * width;
        int count = 0;
        for (int x = 0; x < width; ++x) if (row[x] != 10) {
            if (x < first || x > last || (row[x] != 1 && row[x] != 2 && row[x] != 13)) {
                count = -1;
                break;
            }
            ++count;
        }
        /* The strip starts in the first two rows and is two pixels wide or
         * more. */
        if (count < 0 || (i == 1 && count < 2)) break;
        memset(row, 10, (size_t)width);
    }
}

static int atari_item(void *context, int index, uint8_t *output, size_t capacity,
                      uint16_t *width, uint16_t *height)
{
    Atari *atari = context;
    Area area = {0};
    uint16_t w, h;
    int item = -1;
    if (index >= FLOOR_FIRST && index < DOOR_ORNAMENT_FIRST - 2)
        return floor_picture(atari, index, output, capacity, width, height);
    if (index == LORD_ORDER) {
        /* The scene knows the absent Lord Order picture by the 3x3
         * transparent placeholder of the later editions. */
        if (capacity < 9) return 0;
        memset(output, 4, 9);
        *width = *height = 3;
        return 1;
    }
    if (index < 49) item = index;
    else if (index == 55) { item = 54; area = (Area){10, 0, 139, 24}; }
    else if (index == 61) { item = 60; area = (Area){8, 0, 144, 24}; }
    else if (index == 76 || index == 77) item = index - 3;
    else if (index == 78 || index == 79) item = index - 3;
    else if (index >= 86 && index <= 92) { item = index - 9; area = frame_areas[index - 86]; }
    else if (index == 97) { item = 86; area = (Area){48, 0, 160, 111}; }
    else if (index >= 246 && index <= AREA_LAST) item = index - ST_OFFSET;
    if (item < 0 || !decode(atari, item, &w, &h)) return 0;
    if (index >= WALL_FIRST && index < FLOOR_FIRST) clear_joint(atari->pixels, w, h);
    if (index == 78 || index == 79) {
        /* The later editions continue the floor and the ceiling with black
         * towards the horizon. */
        const int full = index == 78 ? 97 : 39;
        if (w != VIEW_WIDTH || h > full ||
            !place(atari, w, h, 0, 0, w, h, output, capacity, w, full, 0,
                   index == 78 ? full - h : 0, 0)) return 0;
        *width = w;
        *height = (uint16_t)full;
        return 1;
    }
    if (index >= DOOR_ORNAMENT_FIRST && index < DOOR_ORNAMENT_FIRST + DOOR_ORNAMENTS) {
        /* F0109 with G0196 and the D1 boxes of G0207: put the ornament at
         * its place on the 96x88 door. */
        static const uint8_t corner[4][2] = {{32,13}, {0,0}, {32,31}, {44,61}};
        const uint8_t *at = corner[csb_atari_st_g0196_door_sets[index - DOOR_ORNAMENT_FIRST]];
        if (!place(atari, w, h, 0, 0, w, h, output, capacity, 96, 88, at[0], at[1], 9))
            return 0;
        *width = 96;
        *height = 88;
        return 1;
    }
    if (index == BUTTON) area = (Area){8, 0, 8, 9};
    if (index >= AREA_FIRST) area = areas[index - AREA_FIRST];
    *width = area.width ? area.width : w;
    *height = area.width ? area.height : h;
    return place(atari, w, h, area.x, area.y, *width, *height, output, capacity,
                 *width, *height, 0, 0, 0);
}

/* COORD.C F0635 alignments: 0 center, 1 top left, 2 top right, 5 top center
 * and 7 bottom center of the picture on the point. 9 is a size. */
static int zone(Atari *atari, int index, int type, int parent, int x, int y)
{
    if (atari->zone_count >= ZONES) return 0;
    atari->zones[atari->zone_count++] = (Zone){(uint16_t)index, (uint16_t)type,
        (uint16_t)parent, (int16_t)x, (int16_t)y};
    return 1;
}

static int compare_zones(const void *a, const void *b)
{
    return (int)((const Zone *)a)->index - (int)((const Zone *)b)->index;
}

/* Pixels between two neighbouring squares on a plane of the original view. */
static int lane_width(float z)
{
    return (int)(80.0f / (CSB_V22_PROJECTION_A - CSB_V22_PROJECTION_B * z) + 0.5f);
}

static int wall_zones(Atari *atari)
{
    /* G0205 views in the order of the later C1004 zones, which add the two
     * outermost side walls of depth 3 first. */
    int ok = 1;
    for (int set = 0; set < 8; ++set) {
        const int first = 1004 + 15 * set;
        for (int view = 0; view < 13; ++view) {
            const uint8_t *box = csb_atari_st_g0205[set][view];
            int x = (box[0] + box[1] + 1) / 2;
            /* The front walls beside the party are cut off by the edge of
             * the view, and at depth 3 the Atari draws their ornaments off
             * center. Give them the place that the front wall ahead has. */
            if (view >= 2 && view <= 9 && view != 5 && view != 6) {
                const int depth3 = view <= 4, middle = depth3 ? 3 : 8;
                const uint8_t *center = csb_atari_st_g0205[set][middle];
                x = (center[0] + center[1] + 1) / 2 +
                    (view - middle) * lane_width(depth3 ? -2.5f : -1.5f);
            }
            ok &= zone(atari, first + 2 + view, 5, 4, x, box[2]);
            /* The next side wall outwards is three half squares away. */
            if (view < 2)
                ok &= zone(atari, first + view, 5, 4,
                           VIEW_WIDTH / 2 + 3 * (x - VIEW_WIDTH / 2), box[2]);
        }
    }
    return ok;
}

static int floor_zones(Atari *atari)
{
    static const int slots[3] = {2, 5, 8};
    int ok = 1;
    for (int row = 0; row < 3; ++row) {
        int x, y;
        floor_corner(atari, row * 3, &x, &y);
        ok &= zone(atari, 1500 + slots[row], 1, 4, x, y);
        ok &= zone(atari, 1500 + slots[row] + 2, 2, 4, VIEW_WIDTH - 1 - x, y);
        if (!row) {
            const float ndc_y = 1.0f - 2.0f * (float)(y + 3) / VIEW_HEIGHT;
            const float w = (111.0f / 136.0f) * CSB_V22_PROJECTION_EYE_Y /
                (CSB_V22_PROJECTION_HORIZON - ndc_y);
            const int lane = (int)(80.0f / w + 0.5f);
            ok &= zone(atari, 1500, 1, 4, x - lane, y);
            ok &= zone(atari, 1501, 2, 4, VIEW_WIDTH - 1 - x + lane, y);
        }
        floor_corner(atari, row * 3 + 1, &x, &y);
        ok &= zone(atari, 1500 + slots[row] + 1, 5, 4, VIEW_WIDTH / 2, y);
    }
    return ok;
}

static int door_zones(Atari *atari)
{
    const CSB_V1_CSBWinViewportProjectionRectangle *frame = atari->view.door_frame_rectangles;
    const CSB_V1_CSBWinViewportProjectionRectangle *track = atari->view.door_track_rectangles;
    const CSB_V1_CSBWinViewportProjectionRectangle *button = atari->view.door_switch_rectangles;
    const CSB_V1_CSBWinViewportProjectionRectangle *panel = &atari->view.door_rectangles[1][0];
    static const int buttons[4] = {1950, 1951, 1952, 1953};
    int ok = 1, lane, area;
    /* Frames: D1, D2 and D3 center, each right then left, then D3 right
     * and D3 left. The right ones are mirrored. */
    for (int depth = 1; depth <= 3; ++depth) {
        const int left = depth == 1 ? 726 : depth == 2 ? 724 : 722;
        area = frame_areas[depth].x;
        ok &= zone(atari, left, 1, 4, frame[depth * 2 - 1].x1 + area, frame[depth * 2 - 1].y1);
        ok &= zone(atari, left + 1, 2, 4, frame[depth * 2 - 2].x2 - area,
                   frame[depth * 2 - 2].y1);
    }
    /* The Atari leaves out the inner posts of the side doors. Put them as
     * far from the outer posts as in the center. */
    area = frame_areas[4].x;
    ok &= zone(atari, 718, 1, 4, frame[7].x1 + area, frame[7].y1);
    ok &= zone(atari, 719, 2, 4, frame[4].x2 - frame[5].x1 + frame[7].x1 - area, frame[7].y1);
    ok &= zone(atari, 720, 1, 4, frame[5].x1 + frame[6].x1 - frame[4].x1 + area, frame[6].y1);
    ok &= zone(atari, 721, 2, 4, frame[6].x2 - area, frame[6].y1);
    ok &= zone(atari, 728, 1, 4, track[6].x1, track[6].y1);
    lane = track[3].x1 - track[3].source_x - track[4].x1;
    area = track[4].x1 + frame_areas[6].x;
    ok &= zone(atari, 729, 1, 4, area - lane, track[4].y1);
    ok &= zone(atari, 730, 1, 4, area, track[4].y1);
    ok &= zone(atari, 731, 1, 4, area + lane, track[4].y1);
    lane = track[0].x1 - track[0].source_x - track[1].x1;
    area = track[1].x1 + frame_areas[5].x;
    ok &= zone(atari, 732, 1, 4, area - lane, track[1].y1);
    ok &= zone(atari, 733, 1, 4, area, track[1].y1);
    ok &= zone(atari, 734, 1, 4, area + lane, track[1].y1);
    /* The button fills the right half of its 16x9 picture. */
    for (int i = 0; i < 4; ++i)
        ok &= zone(atari, buttons[i], 0, 4,
                   button[i].x1 + ((button[i].x2 - button[i].x1 + 1) * 3 + 2) / 4,
                   button[i].y1 + (button[i].y2 - button[i].y1 + 2) / 2);
    /* The D1 door and its ornaments, which already fill the whole door. */
    ok &= zone(atari, 122, 9, 0, 96, 88);
    ok &= zone(atari, 125, 1, 122, 0, 0);
    ok &= zone(atari, 128, 9, 4, 96, 87);
    ok &= zone(atari, 138, 1, 128, panel->x1, panel->y1);
    ok &= zone(atari, 3790, 1, 138, 0, 0);
    for (int set = 0; set < 3; ++set)
        ok &= zone(atari, 2002 + 3 * set, 11, 125, 0, 0);
    return ok;
}

static int other_zones(Atari *atari)
{
    /* DUNVIEW.C F0107, bottom of each line of wall text. */
    static const int lines[4] = {48, 59, 75, 86};
    int ok = 1;
    ok &= zone(atari, 3, 9, 0, VIEW_WIDTH, VIEW_HEIGHT);
    ok &= zone(atari, 4, 1, 3, 0, 0);
    for (int i = 0; i < 4; ++i) ok &= zone(atari, 1000 + i, 7, 4, VIEW_WIDTH / 2, lines[i]);
    /* G0109, the champion portrait in its mirror. */
    ok &= zone(atari, 737, 1, 4, 96, 35);
    /* G0218[set][square][4], objects in alcoves at D3C, D3L, D3R, D2C, D2L,
     * D2R and D1C: middle and bottom. The side squares follow the wall
     * ornaments above. */
    for (int set = 0; set < 3; ++set) for (int square = 0; square < 7; ++square) {
        const uint8_t *point = atari->coordinates + 1156 + (set * 10 + square) * 10 + 8;
        const uint8_t *center = atari->coordinates + 1156 + (set * 10 + square / 3 * 3) * 10 + 8;
        const int lane = lane_width(square < 3 ? -2.5f : -1.5f);
        if (point[0] >= VIEW_WIDTH || point[1] > VIEW_HEIGHT) return 0;
        ok &= zone(atari, 2548 + set * 7 + square, 7, 4,
                   center[0] + (square % 3 == 1 ? -lane : square % 3 == 2 ? lane : 0),
                   point[1]);
    }
    return ok;
}

static void put16(uint8_t *p, int value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)((unsigned)value >> 8);
}

/* Write the zones as a little-endian C696: ranges, then their records. */
static int write_layout(Atari *atari, CSB_V22_SceneSource *source)
{
    Zone *zones = atari->zones;
    const int count = atari->zone_count;
    int ranges = 0, range = -1;
    uint8_t *p;
    qsort(zones, (size_t)count, sizeof(*zones), compare_zones);
    for (int i = 0; i < count; ++i) {
        if (i && zones[i].index == zones[i - 1].index) return 0;
        ranges += !i || zones[i].index != zones[i - 1].index + 1;
    }
    source->layout_size = 4u + (size_t)ranges * 4u + (size_t)count * 8u;
    source->layout = malloc(source->layout_size);
    if (!source->layout) return 0;
    put16(source->layout, 0xfc0d);
    put16(source->layout + 2, ranges);
    p = source->layout + 4 + ranges * 4;
    for (int i = 0; i < count; ++i, p += 8) {
        if (!i || zones[i].index != zones[i - 1].index + 1)
            put16(source->layout + 4 + ++range * 4, zones[i].index);
        put16(source->layout + 6 + range * 4, zones[i].index);
        put16(p, zones[i].type);
        put16(p + 2, zones[i].parent);
        put16(p + 4, zones[i].x);
        put16(p + 6, zones[i].y);
    }
    return 1;
}

static int read_palettes(Atari *atari, CSB_V22_SceneSource *source)
{
    CSB_V1_CSBWinLayout0232 layout;
    int size = csb_atari_st_graphics_loader_read_item(&atari->loader, ST_LAYOUT,
                                                      atari->raw, sizeof(atari->raw));
    if (size <= 0 || !csb_v1_csbwin_layout_0232_decode(atari->raw, (size_t)size, &layout))
        return 0;
    for (int row = 0; row < 6; ++row) for (int color = 0; color < 16; ++color)
        for (int c = 0; c < 3; ++c)
            source->palettes[row][color][c] = (uint8_t)(
                ((layout.viewport_palettes[row][color] >> (8 - 4 * c)) & 7) * 9);
    source->palette_count = 6;
    return 1;
}

int csb_v22_scene_source_atari(const uint8_t *bytes, size_t size, CSB_V22_SceneSource *source)
{
    Atari *atari = calloc(1, sizeof(*atari));
    int ok = 0;
    if (!atari) return 0;
    csb_atari_st_graphics_loader_init(&atari->loader);
    if (csb_atari_st_graphics_loader_open_bytes(&atari->loader, bytes, size) &&
        atari->loader.item_count == ST_ITEMS &&
        csb_atari_st_graphics_loader_read_item(&atari->loader, ST_COORDINATES,
            atari->coordinates, sizeof(atari->coordinates)) ==
            (int)sizeof(atari->coordinates) &&
        csb_v1_csbwin_viewport_layout_022e_decode(atari->coordinates,
            sizeof(atari->coordinates), &atari->view))
        ok = other_zones(atari) && wall_zones(atari) && floor_zones(atari) &&
            door_zones(atari) && write_layout(atari, source) &&
            read_palettes(atari, source) &&
            csb_v22_scene_container_build(atari_item, atari, &source->graphics,
                                          &source->graphics_size);
    csb_atari_st_graphics_loader_close(&atari->loader);
    free(atari);
    return ok;
}
