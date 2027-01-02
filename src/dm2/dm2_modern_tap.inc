/* Part of dm2_v1_viewport_renderer.c. See dm2_modern_tap.h. */

static struct {
    int armed, recording, partial;
    uint8_t kind, index;
    int8_t forward, side;
    uint8_t category, type, field, heading, spot, command;
    uint16_t object;
    DM2_ModernPictures *list; /* the one that is being recorded */
    DM2_ModernPictures *lists[2 * DM2_MODERN_SIDE_MAX + 1];
    int sides;
} s_modern_tap;

static void dm2_modern_tap_clear(DM2_ModernPictures *list)
{
    if (!list) return;
    for (int i = 0; i < list->count; ++i) free(list->pictures[i].pixels);
    list->count = 0;
    list->complete = 0;
}

static int s_modern_available;

void dm2_modern_set_available(int available)
{
    s_modern_available = available != 0;
}

int dm2_modern_available(void)
{
    return s_modern_available;
}

int dm2_modern_tap_beside(int aside)
{
    DM2_ModernPictures **list;
    if (aside < -DM2_MODERN_SIDE_MAX || aside > DM2_MODERN_SIDE_MAX) return 0;
    list = &s_modern_tap.lists[aside + DM2_MODERN_SIDE_MAX];
    if (!*list) *list = calloc(1, sizeof(**list));
    if (!*list) return 0;
    s_modern_tap.list = *list;
    return 1;
}

void dm2_modern_tap_set_sides(int squares)
{
    if (squares < 0) squares = 0;
    if (squares > DM2_MODERN_SIDE_MAX) squares = DM2_MODERN_SIDE_MAX;
    s_modern_tap.sides = s_modern_tap.armed ? squares : 0;
}

int dm2_modern_tap_sides(void)
{
    /* What stood there in the last frame is not shown again. */
    for (int i = 0; i < 2 * DM2_MODERN_SIDE_MAX + 1; ++i)
        if (i != DM2_MODERN_SIDE_MAX) dm2_modern_tap_clear(s_modern_tap.lists[i]);
    return s_modern_tap.sides;
}

void dm2_modern_tap_arm(int armed)
{
    if (s_modern_tap.armed == (armed != 0)) return;
    if (armed) {
        if (!dm2_modern_tap_beside(0)) return;
    } else {
        for (int i = 0; i < 2 * DM2_MODERN_SIDE_MAX + 1; ++i) {
            dm2_modern_tap_clear(s_modern_tap.lists[i]);
            free(s_modern_tap.lists[i]);
            s_modern_tap.lists[i] = NULL;
        }
        s_modern_tap.list = NULL;
        s_modern_tap.sides = 0;
        s_modern_tap.recording = 0;
    }
    s_modern_tap.armed = armed != 0;
}

int dm2_modern_tap_armed(void)
{
    return s_modern_tap.armed;
}

const DM2_ModernPictures *dm2_modern_tap_pictures(void)
{
    return dm2_modern_tap_pictures_beside(0);
}

const DM2_ModernPictures *dm2_modern_tap_pictures_beside(int aside)
{
    const DM2_ModernPictures *list =
        aside < -DM2_MODERN_SIDE_MAX || aside > DM2_MODERN_SIDE_MAX ? NULL
        : s_modern_tap.lists[aside + DM2_MODERN_SIDE_MAX];
    return list && list->complete ? list : NULL;
}

static void dm2_modern_tap_begin(const DM2_V1_ViewportState *s)
{
    DM2_ModernPictures *list = s_modern_tap.list;
    if (!list) return;
    dm2_modern_tap_clear(list);
    ++list->generation;
    list->map = s->dungeon_level;
    list->x = s->party_x;
    list->y = s->party_y;
    list->direction = s->party_dir & 3;
    list->outdoor = s->is_outdoor;
    list->moving = s->gdat_scene_movement_active;
    list->rain = 0;
    list->rain_turn = 0;
    list->graphicsset = s->gdat_scene_material_index;
    s_modern_tap.recording = 1;
    s_modern_tap.partial = 0;
    s_modern_tap.kind = DM2_MODERN_OTHER;
}

static void dm2_modern_tap_end(const DM2_V1_ViewportState *s)
{
    if (!s_modern_tap.recording) return;
    s_modern_tap.recording = 0;
    if (s->fb_stride < DM2_MODERN_VIEW_W) return;
    for (int row = 0; row < DM2_MODERN_VIEW_H; ++row)
        memcpy(s_modern_tap.list->view + (size_t)row * DM2_MODERN_VIEW_W,
               s->framebuffer + (size_t)row * (size_t)s->fb_stride,
               DM2_MODERN_VIEW_W);
    s_modern_tap.list->complete = !s_modern_tap.partial;
}

static void dm2_modern_tap_at(int kind, int forward, int side)
{
    s_modern_tap.kind = (uint8_t)kind;
    s_modern_tap.forward = (int8_t)forward;
    s_modern_tap.side = (int8_t)side;
    s_modern_tap.index = 0;
    s_modern_tap.category = 0;
    s_modern_tap.heading = 2;
    s_modern_tap.spot = 255;
    s_modern_tap.command = 0;
    s_modern_tap.object = 0;
}

/* The rain is no picture of a square. Its images 0x6d to 0x70 and 0x71 to 0x74
 * have the strengths 2, 1, 3 and 4 in this order. */
static void dm2_modern_tap_rain(const DM2_V1_RainfallParamReceipt *rain)
{
    static const uint8_t strength[4] = { 2, 1, 3, 4 };
    if (!s_modern_tap.recording || !rain->valid) return;
    s_modern_tap.list->rain =
        strength[(rain->image_field - (rain->image_field < 0x71u ? 0x6du : 0x71u)) & 3u];
    s_modern_tap.list->rain_turn = rain->turn_delta & 3;
}

/* The GDAT image that the next picture shows. Category 0 is unknown. */
static void dm2_modern_tap_image(int category, int type, int field)
{
    s_modern_tap.category = (uint8_t)category;
    s_modern_tap.type = (uint8_t)type;
    s_modern_tap.field = (uint8_t)field;
}

static void dm2_modern_tap_creature(const DM2_V1_ViewportState *s,
                                    const DM2_CreatureSprite *sprite)
{
    s_modern_tap.heading = (uint8_t)((sprite->direction - s->party_dir) & 3);
    s_modern_tap.spot = sprite->source_occupancy_5x5_valid
        ? sprite->source_occupancy_5x5 : 255;
    s_modern_tap.command = sprite->source_command;
    s_modern_tap.object = sprite->object_id;
}

/* SKWINDOS dm2data.cpp:804-813 table1d6ad0: the square of each view cell. */
static void dm2_modern_tap_cell(int kind, int cell)
{
    static const int8_t sides[23] = {
        0, -1, 1, 0, -1, 1, 0, -1, 1, -2, 2,
        0, -1, 1, -2, 2, 0, -1, 1, -2, 2, -3, 3
    };
    static const int8_t ahead[23] = {
        0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2,
        3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4
    };
    if (cell < 0 || cell >= 23) dm2_modern_tap_at(DM2_MODERN_OTHER, 0, 0);
    else dm2_modern_tap_at(kind, ahead[cell], sides[cell]);
}

static void dm2_modern_tap_alcove(int cell, int index)
{
    dm2_modern_tap_cell(DM2_MODERN_ALCOVE, cell);
    s_modern_tap.index = (uint8_t)index;
}

static void dm2_modern_tap_map(const DM2_V1_ViewportState *s, int kind,
                               int map_x, int map_y)
{
    static const int8_t dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const int d = s->party_dir & 3, x = map_x - s->party_x,
              y = map_y - s->party_y;
    dm2_modern_tap_at(kind, x * dx[d] + y * dy[d], y * dx[d] - x * dy[d]);
}

static DM2_ModernPicture *dm2_modern_tap_new(void)
{
    DM2_ModernPictures *list = s_modern_tap.list;
    DM2_ModernPicture *p;
    if (list->count >= DM2_MODERN_PICTURE_MAX) {
        s_modern_tap.partial = 1;
        return NULL;
    }
    p = &list->pictures[list->count++];
    memset(p, 0, sizeof(*p));
    p->kind = s_modern_tap.kind;
    p->forward = s_modern_tap.forward;
    p->side = s_modern_tap.side;
    p->index = s_modern_tap.index;
    p->category = s_modern_tap.category;
    p->type = s_modern_tap.type;
    p->field = s_modern_tap.field;
    p->heading = s_modern_tap.heading;
    p->spot = s_modern_tap.spot;
    p->command = s_modern_tap.command;
    p->object = s_modern_tap.object;
    return p;
}

static void dm2_modern_tap_mark(void)
{
    if (s_modern_tap.recording) (void)dm2_modern_tap_new();
}

/* One mark for each door, also when it is open or gone. */
static void dm2_modern_tap_door(const DM2_V1_DoorRender *door, int framed)
{
    DM2_ModernPicture *p;
    if (!s_modern_tap.recording) return;
    dm2_modern_tap_cell(DM2_MODERN_DOOR, door->skproject_cell);
    if (!(p = dm2_modern_tap_new())) return;
    p->category = 14;
    p->type = door->door_gfx_admitted ? (uint8_t)door->door_gfx_index : 255u;
    p->field = door->ornate_gdat_index ? (uint8_t)door->door_ornate_gfx_index : 255u;
    p->command = door->door_state;
    p->heading = (uint8_t)door->door_opening_dir;
    p->spot = (uint8_t)(framed != 0);
}

/* Mirrors the arguments of dm2_v1_blit_scaled_material_bitmap_region_mapped. */
static void dm2_modern_tap_picture(const DM2_V1_ViewportState *s,
    const uint8_t *dst, int x, int y, int w, int h, const uint8_t *src,
    int src_x, int src_y, int src_w, int src_h, int stride, int key, int flip,
    const uint8_t *map)
{
    DM2_ModernPicture *p;
    if (!s_modern_tap.recording || dst != s->framebuffer) return;
    if (src_x < 0 || src_y < 0 || src_x + src_w > stride ||
        !(p = dm2_modern_tap_new())) {
        s_modern_tap.partial = 1;
        return;
    }
    p->x = (int16_t)x; p->y = (int16_t)y;
    p->w = (int16_t)w; p->h = (int16_t)h;
    p->source_w = (int16_t)src_w; p->source_h = (int16_t)src_h;
    p->flip = (uint8_t)(flip & 3);
    p->key = (int16_t)(key >= 0 ? (key & 255) : -1);
    p->pixels = malloc((size_t)src_w * (size_t)src_h);
    if (!p->pixels) {
        --s_modern_tap.list->count;
        s_modern_tap.partial = 1;
        return;
    }
    for (int row = 0; row < src_h; ++row)
        memcpy(p->pixels + (size_t)row * src_w,
               src + (size_t)(src_y + row) * stride + src_x, (size_t)src_w);
    if (map) memcpy(p->map, map, sizeof(p->map));
    else for (int i = 0; i < 256; ++i)
        /* As dm2_v1_material_palette_color, without its counters. */
        p->map[i] = i >= 16 ? (uint8_t)i
            : s->active_asset_palette_ready ? s->active_asset_palette16[i]
            : s->gdat_interface_palette_ready ? s->gdat_interface_palette16[i]
                                              : (uint8_t)i;
    p->hash = 2166136261u;
    for (size_t i = 0; i < (size_t)src_w * src_h; ++i)
        p->hash = (p->hash ^ p->map[p->pixels[i]]) * 16777619u;
    p->hash = (p->hash ^ (uint32_t)(src_w * 31 + key)) * 16777619u;
}
