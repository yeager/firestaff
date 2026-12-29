#include "csb_v22_wide_door_decor.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"

#include <string.h>

typedef struct LayoutRecord { int type, parent, x, y; } LayoutRecord;

static int word(const uint8_t *p) { return p[0] | p[1] << 8; }

/* Restricted C696 record reader for F0634/F0635's door bitmap zones.
 * Each range has inclusive indices followed by eight-byte records. */
static int record(const uint8_t *data, size_t size, int index, LayoutRecord *out)
{
    size_t cursor;
    if (!data || size < 4 || word(data) != 0xfc0d || index < 0) return 0;
    int ranges = word(data+2);
    if (!ranges || (size_t)ranges > (size-4)/4) return 0;
    cursor = 4u + (size_t)ranges*4u;
    int found = 0;
    for (int r = 0; r < ranges; ++r) {
        int first = word(data+4+r*4), last = word(data+6+r*4);
        if (last < first || last > 32767 ||
            (size_t)(last-first+1) > (size-cursor)/8) return 0;
        if (index >= first && index <= last) {
            if (found) return 0;
            const uint8_t *p = data+cursor+(size_t)(index-first)*8u;
            out->type = word(p); out->parent = word(p+2);
            out->x = (int16_t)word(p+4); out->y = (int16_t)word(p+6);
            found = 1;
        }
        cursor += (size_t)(last-first+1)*8u;
    }
    return found;
}

/* COORD.C F0635, types 0..8 select the bitmap alignment at an anchor.
 * The ornament zones 2000..2011 are relative to the native D1 bitmap
 * canvas (C125 -> C122), rather than the viewport (C4). */
static int align(int type, int ax, int ay, int w, int h, int *x, int *y)
{
    if (type < 0 || type > 8 || w <= 0 || h <= 0) return 0;
    static const int horizontal[9] = {1,0,2,2,0,1,2,1,0};
    static const int vertical[9] = {1,0,0,2,2,0,1,2,1};
    *x = ax - (horizontal[type] == 1 ? (w+1)/2 : horizontal[type] == 2 ? w-1 : 0);
    *y = ay - (vertical[type] == 1 ? (h+1)/2 : vertical[type] == 2 ? h-1 : 0);
    return 1;
}

static int ornament_origin(const uint8_t *layout, size_t size, int zone,
                           int w, int h, int *x, int *y)
{
    LayoutRecord z, parent, canvas;
    if (!record(layout,size,zone,&z) || z.type < 10 || z.type > 18 ||
        z.parent != 125 || !record(layout,size,125,&parent) ||
        parent.type != 1 || parent.parent != 122 ||
        !record(layout,size,122,&canvas) || canvas.type != 9 ||
        canvas.parent != 0 || canvas.x != 96 || canvas.y != 88) return 0;
    int type = z.type-10;
    static const int hx[9] = {1,0,2,2,0,1,2,1,0};
    static const int hy[9] = {1,0,0,2,2,0,1,2,1};
    int ax = parent.x + z.x + (hx[type] == 1 ? (canvas.x+1)/2 :
                                hx[type] == 2 ? canvas.x-1 : 0);
    int ay = parent.y + z.y + (hy[type] == 1 ? (canvas.y+1)/2 :
                                hy[type] == 2 ? canvas.y-1 : 0);
    return align(type, ax, ay, w, h, x, y);
}

/* C3790 is the D1C panel's top-left in the viewport. */
int csb_v22_wide_door_d1_panel_origin(const uint8_t *layout, size_t size, int *x, int *y)
{
    LayoutRecord a,b,c,d,e;
    if (!x || !y || !record(layout,size,3790,&a) || a.type != 1 || a.parent != 138 ||
        !record(layout,size,138,&b) || b.type != 1 || b.parent != 128 ||
        !record(layout,size,128,&c) || c.type != 9 || c.parent != 4 ||
        c.x != 96 || c.y != 87 ||
        !record(layout,size,4,&d) || d.type != 1 || d.parent != 3 ||
        !record(layout,size,3,&e) || e.type != 9 || e.parent != 0 ||
        e.x != 224 || e.y != 136) return 0;
    *x = a.x+b.x+d.x; *y = a.y+b.y+d.y;
    return 1;
}

static int ornament_global(const CSB_V1_DungeonData *d, int level, int ordinal)
{
    if (!d || !d->raw_data || d->raw_size < 44 || d->square_bytes != 1 ||
        level < 0 || level >= d->level_count || ordinal < 1 ||
        d->level_count > CSB_V1_MAX_MAPS || d->level_offsets[level] < 0 ||
        d->level_widths[level] < 1 || d->level_widths[level] > 32 ||
        d->level_heights[level] < 1 || d->level_heights[level] > 32 ||
        d->map_creature_type_count[level] < 0 || d->map_creature_type_count[level] > 15 ||
        d->map_wall_ornament_count[level] < 0 || d->map_wall_ornament_count[level] > 15 ||
        d->map_floor_ornament_count[level] < 0 || d->map_floor_ornament_count[level] > 15)
        return -1;
    size_t desc = 44u+(size_t)level*16u;
    if (desc+16u > (size_t)d->raw_size) return -1;
    int count = word(d->raw_data+desc+12u) & 15;
    if (ordinal > count) return -1;
    size_t pos = (size_t)d->level_offsets[level] +
        (size_t)d->level_widths[level]*d->level_heights[level] +
        d->map_creature_type_count[level] + d->map_wall_ornament_count[level] +
        d->map_floor_ornament_count[level] + (size_t)(ordinal-1);
    if (d->raw_map_data_base < 0 ||
        (size_t)d->raw_map_data_base > (size_t)d->raw_size ||
        (size_t)word(d->raw_data+2) > (size_t)d->raw_size-(size_t)d->raw_map_data_base ||
        pos >= (size_t)d->raw_map_data_base+(size_t)word(d->raw_data+2) ||
        d->raw_data[pos] >= 12) return -1;
    return d->raw_data[pos];
}

int csb_v22_wide_door_decor_build(
    const CSB_V1_DungeonData *dungeon, const CSB_V22_WideCells *cells,
    int cell_index, int level, const uint8_t *graphics, size_t graphics_size,
    const uint8_t *layout, size_t layout_size, CSB_V22_WideDoorDecor *output)
{
    /* F31 DUNVIEW.C G0196 (1018-1030), not the PC34 table. The final
     * implicit C initializer is zero. G0197 selects button coordinate set 0. */
    static const int coord[12] = {0,1,1,1,0,1,2,1,1,1,1,0};
    CSB_V22_WideDoorDecor next;
    uint8_t pixels[96*88];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int type, bytes, thing, raw, word_value, px, py;
    if (!dungeon || !cells || !graphics || !layout || !output ||
        cells->count < 1 || cells->count > CSB_V22_WIDE_MAX_CELLS ||
        cell_index < 0 || cell_index >= cells->count ||
        level < 0 || level >= dungeon->level_count) return 0;
    const CSB_V22_WideCell *cell = &cells->cells[cell_index];
    if (cell->depth < 0 || cell->depth > 4 || cell->lateral < -16 || cell->lateral > 16 ||
        cell->raw_square < 0 || cell->raw_square > 255 || cell->raw_square >> 5 != 4 ||
        (cell->raw_square & 7) > 5 || cell->map_x < 0 || cell->map_x > 31 ||
        cell->map_y < 0 || cell->map_y > 31) return 0;
    raw = csb_v1_dungeon_get_raw_square(dungeon, level, cell->map_x, cell->map_y);
    if (raw < 0 || raw >> 5 != 4) return 0;
    thing = csb_v1_dungeon_get_first_thing(dungeon, level, cell->map_x, cell->map_y);
    if (thing < 0 || thing == 0xfffe || thing == 0xffff) return 0;
    const uint8_t *door = csb_v1_dungeon_get_thing_record(
        dungeon, (uint16_t)thing, &type, NULL, &bytes);
    if (!door || type != 0 || bytes < 4) return 0;
    word_value = word(door+2);
    memset(&next, 0, sizeof(next));
    next.cell_index = cell_index; next.map_x = cell->map_x; next.map_y = cell->map_y;
    next.state = cell->raw_square & 7;
    int ordinal = (word_value >> 1) & 15;
    if (next.state && ordinal) {
        int global = ornament_global(dungeon, level, ordinal);
        if (global < 0 || !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                (uint16_t)(441+global), pixels, sizeof(pixels), &receipt) ||
            !receipt.width || !receipt.height || receipt.width > 96 || receipt.height > 88)
            return 0;
        CSB_V22_DoorDecorRect *r = &next.ornament;
        r->graphic_index = 441+global; r->width = receipt.width; r->height = receipt.height;
        if (!ornament_origin(layout, layout_size, 2000+coord[global]*3+2,
                r->width, r->height, &r->x, &r->y)) return 0;
        r->present = 1;
    }
    if (word_value & 0x40) {
        CSB_V22_DoorDecorRect *r = &next.button;
        r->graphic_index = 453; r->width = 8; r->height = 9;
        if (!csb_v22_wide_door_d1_panel_origin(layout, layout_size, &px, &py) ||
            !csb_v1_media720_f0635_object_origin(layout, layout_size, 1953, 8, 9,
                0, 0, &r->x, &r->y)) return 0;
        r->x -= px; r->y -= py; r->present = 1;
    }
    *output = next;
    return 1;
}
