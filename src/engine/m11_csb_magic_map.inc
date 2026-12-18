/* CSB F0341/F0803/F0804. The F31 graphics bank owns every pixel. */
#include "redmcsb_f0804_draw_magic_map_pc34_compat.h"
#include "m11_csb_magic_map_presentation.h"

typedef struct M11_CsbMagicMap {
    const M11_GameViewState *view;
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    const M11_AssetSlot *icons, *panel;
    unsigned char *fb;
    int width, height, map, origin_x, origin_y, grid_x, grid_y;
    int tile_x, tile_y;
    CSB_MagicMapRandom *random;
    const unsigned char *layout;
    size_t layout_size;
    int failed;
} M11_CsbMagicMap;

static unsigned m11_csb_map_word(const unsigned char *p)
{ return (unsigned)p[0] | ((unsigned)p[1] << 8); }

/* F0635/F0636 layouts are little-endian on F31 and big-endian
 * on Amiga. Dungeon records remain in the runtime's normalized order. */
static unsigned m11_csb_map_layout_word(const unsigned char *p, int big_endian)
{ return big_endian ? ((unsigned)p[0] << 8) | p[1] : m11_csb_map_word(p); }

static int m11_csb_magic_map_profile(const CSB_V1_BootProfile *profile)
{ return m11_csb_is_fmtowns_profile(profile) || m11_csb_is_amiga_profile(profile); }

static void m11_csb_magic_map_origin(const CSB_V1_BootProfile *profile, int *x, int *y)
{
    if (m11_csb_is_amiga_profile(profile)) { *x = 0; *y = 33; }
    else csb_v1_boot_viewport_origin_pc34(profile, x, y);
}

/* F0635/F0636: C101 and its direct children in the native F31 C696. */
static int m11_csb_map_zone(const unsigned char *data, size_t size,
                            unsigned zone, int w, int h, int *x, int *y)
{
    unsigned count, i, first, last, type = 0, parent = 0;
    int be;
    int ax = 0, ay = 0, px = 0, py = 0, pw = 0, ph = 0, found = 0;
    size_t off;
    if (!data || size < 4) return 0;
    be = data[0] == 0xfc && data[1] == 0x0d;
    if (m11_csb_map_layout_word(data, be) != 0xfc0d ||
        w <= 0 || h <= 0 || !x || !y) return 0;
    count = m11_csb_map_layout_word(data + 2, be);
    if (!count || count > (size - 4) / 4) return 0;
    off = 4 + (size_t)count * 4;
    for (i = 0; i < count; ++i) {
        unsigned n;
        first = m11_csb_map_layout_word(data + 4 + i * 4, be);
        last = m11_csb_map_layout_word(data + 6 + i * 4, be);
        if (last < first || (size_t)(last - first + 1) > (size - off) / 8) return 0;
        for (n = first; n <= last; ++n, off += 8) {
            const unsigned char *p = data + off;
            if (n == 101) {
                /* C101 is anchored to C100 in the viewport coordinate space. */
                if (m11_csb_map_layout_word(p + 2, be) != 100) return 0;
                px = (int16_t)m11_csb_map_layout_word(p + 4, be) - 72;
                py = (int16_t)m11_csb_map_layout_word(p + 6, be) - 37;
                pw = 1; ph = 1;
            }
            if (n == zone) {
                type = m11_csb_map_layout_word(p, be);
                parent = m11_csb_map_layout_word(p + 2, be);
                ax = (int16_t)m11_csb_map_layout_word(p + 4, be);
                ay = (int16_t)m11_csb_map_layout_word(p + 6, be);
                found = 1;
            }
        }
    }
    if (!found || !pw || !ph || parent != 101 || type > 8) return 0;
    switch (type) {
    case 0: ax -= (w+1)/2; ay -= (h+1)/2; break;
    case 1: break;
    case 2: ax -= w-1; break;
    case 3: ax -= w-1; ay -= h-1; break;
    case 4: ay -= h-1; break;
    case 5: ax -= (w+1)/2; break;
    case 6: ax -= w-1; ay -= (h+1)/2; break;
    case 7: ax -= (w+1)/2; ay -= h-1; break;
    case 8: ay -= (h+1)/2; break;
    }
    /* C100 is the viewport origin, C101 the panel origin. */
    *x = px + ax; *y = py + ay;
    return *x >= 0 && *y >= 0 && *x + w <= 224 && *y + h <= 136;
}

static int m11_csb_map_random(const CSB_V1_DungeonData *d, int map,
                              int x, int y, int count)
{
    uint32_t a, b, value;
    if (count <= 0) return 0;
    a = (uint16_t)(2000 + x * 32 + y);
    b = (uint16_t)(3000 + (map << 6) +
        d->level_widths[map] + d->level_heights[map]);
    value = (((a * 31417u) >> 1) + b * 11u + d->ornament_random_seed) >> 2;
    value %= 30u;
    return value < (unsigned)count ? (int)value + 1 : 0;
}

static int m11_csb_map_square(void *ctx, int16_t x, int16_t y, int16_t dir,
                               RedmcsbF0804Square_Compat *out)
{
    M11_CsbMagicMap *r = ctx;
    const CSB_V1_DungeonData *d = r->dungeon;
    int sq, type, thing, count, i, is_fake = 0, allow_footprints = 0;
    int links = 0;
    if (!out || dir < 0 || dir > 3 || r->map < 0 || r->map >= d->level_count)
        return 0;
    memset(out, 0, sizeof(*out));
    sq = csb_v1_dungeon_f0151_get_square_pc34(d, r->map, x, y);
    if (sq < 0) return 0;
    type = sq >> 5;
    thing = csb_v1_dungeon_get_first_thing(d, r->map, x, y);
    if (thing < 0) thing = 0xfffe;
    out->square = (int16_t)sq;
    out->element = (int16_t)type;
    out->firstThing = (int16_t)thing;
    if (type == 6) {
        if (sq & 4) { out->element = 1; allow_footprints = !!(sq & 8); }
        else { out->element = 0; is_fake = 1; }
    }
    if (out->element == 0) {
        /* F0171 random ornaments, indexed in back/right/front/left order. */
        static const int masks[4][4] = {
            {8,4,2,1}, {4,2,1,8}, {2,1,8,4}, {1,8,4,2}
        };
        count = d->map_random_wall_ornament_count[r->map];
        for (i = 0; i < 4; ++i) {
            int yy = (y + 1) * (((dir + i) & 3) + 1);
            if (!is_fake && (sq & masks[dir][i]))
                out->wallOrnamentOrdinals[i] = (int16_t)m11_csb_map_random(d, r->map, x, yy, count);
            /* F0171 suppresses randomly generated alcoves on map edges.
             * F0151 still supplies the appropriate inward-facing wall flag. */
            if (out->wallOrnamentOrdinals[i] &&
                (x < 0 || y < 0 || x >= d->level_widths[r->map] ||
                 y >= d->level_heights[r->map])) {
                uint8_t global;
                if (csb_v1_dungeon_get_wall_ornament_index(d, r->map,
                        out->wallOrnamentOrdinals[i] - 1, &global) &&
                    global >= 1 && global <= 3)
                    out->wallOrnamentOrdinals[i] = 0;
            }
        }
        while (thing != 0xfffe && ((thing >> 10) & 15) <= 3) {
            /* A native object record is at least four bytes. Reject cyclic
             * chains in damaged custom data instead of hanging the UI. */
            if (++links > d->raw_size / 4) return 0;
            int tt = (thing >> 10) & 15, bytes = 0;
            const unsigned char *record = csb_v1_dungeon_get_thing_record(d, (uint16_t)thing, NULL, NULL, &bytes);
            int side = (((thing >> 14) - dir) & 3);
            if (!record || bytes < 4) return 0;
            if (tt == 2 && (m11_csb_map_word(record + 2) & 1u))
                out->wallOrnamentOrdinals[side] = (int16_t)(d->map_wall_ornament_count[r->map] + 1);
            else if (tt == 3 && bytes >= 6)
                out->wallOrnamentOrdinals[side] = (int16_t)(m11_csb_map_word(record + 4) >> 12);
            thing = csb_v1_dungeon_f0159_get_next_thing_pc34(d, (uint16_t)thing);
        }
        if (is_fake && r->runtime->party_x != x && r->runtime->party_y != y)
            thing = 0xfffe;
    } else {
        if (type == 1) {
            out->floorOrnamentOrdinalWithFootprints = (int16_t)m11_csb_map_random(
                d, r->map, x, y, (sq & 8) ? d->map_random_floor_ornament_count[r->map] : 0);
            allow_footprints = 1;
        } else if (type == 2) {
            if (!(sq & 8)) { out->element = 1; allow_footprints = 1; }
            else { out->pitOrTeleporterVisible = !!(sq & 4); allow_footprints = !!(sq & 1); }
        } else if (type == 5) {
            if (!(sq & 8) || !(sq & 4)) out->element = 1;
            allow_footprints = 1;
        } else if (type == 3 || type == 4) {
            int side = !!(sq & 8) == (dir & 1);
            out->element = (int16_t)((type == 3 ? 18 : 16) + !side);
            if (type == 3) out->stairsUp = !!(sq & 4);
            else {
                out->doorState = sq & 7;
                out->doorThingIndex = (int16_t)(thing & 1023);
            }
            allow_footprints = type == 4;
        }
        {
            while (thing != 0xfffe && ((thing >> 10) & 15) <= 3) {
                if (++links > d->raw_size / 4) return 0;
                int tt = (thing >> 10) & 15, bytes = 0;
                const unsigned char *record = csb_v1_dungeon_get_thing_record(d, (uint16_t)thing, NULL, NULL, &bytes);
                if (!record || bytes < 4) return 0;
                if (tt == 3 && bytes >= 6 && type != 3 && type != 4)
                    out->floorOrnamentOrdinalWithFootprints = (int16_t)(m11_csb_map_word(record + 4) >> 12);
                thing = csb_v1_dungeon_f0159_get_next_thing_pc34(d, (uint16_t)thing);
            }
        }
        if (allow_footprints) {
            const DM1_V1_NeedsScentListPc34Compat *s = &r->runtime->pc34_party_scents;
            unsigned n;
            for (n = 0; n < s->count && n < 24; ++n)
                if (s->entries[n].mapIndex == r->map && s->entries[n].mapX == x &&
                    s->entries[n].mapY == y && n >= s->firstScentIndex && n < s->lastScentIndex) {
                    out->floorOrnamentOrdinalWithFootprints |= (int16_t)0x8000;
                    break;
                }
        }
    }
    out->firstThing = (int16_t)thing;
    return 1;
}

static const unsigned char *m11_csb_map_record(M11_CsbMagicMap *r, int16_t thing, int *n)
{
    return csb_v1_dungeon_get_thing_record(r->dungeon, (uint16_t)thing, NULL, NULL, n);
}
static int m11_csb_map_ornament(M11_CsbMagicMap *r, int index)
{
    uint8_t global;
    return csb_v1_dungeon_get_wall_ornament_index(r->dungeon, r->map, index, &global)
        ? global : -1;
}
static int m11_csb_map_alcove(void *ctx, int16_t index)
{
    int g = m11_csb_map_ornament(ctx, index);
    return g >= 1 && g <= 3;
}
static int m11_csb_map_fountain(void *ctx, int16_t index)
{
    /* The source's fountain table is keyed by local wall index. */
    M11_CsbMagicMap *r = ctx;
    int g = m11_csb_map_ornament(r, index);
    return g == 35;
}
static int16_t m11_csb_map_next(void *ctx, int16_t thing)
{
    M11_CsbMagicMap *r = ctx;
    return (int16_t)csb_v1_dungeon_f0159_get_next_thing_pc34(r->dungeon, (uint16_t)thing);
}
static int16_t m11_csb_map_type(void *ctx, int16_t thing)
{ (void)ctx; return (int16_t)(((uint16_t)thing >> 10) & 15u); }
static int16_t m11_csb_map_object(void *ctx, int16_t thing)
{
    M11_CsbMagicMap *r = ctx;
    return (int16_t)csb_v1_runtime_object_icon_index(r->runtime, (uint16_t)thing);
}
static int16_t m11_csb_map_creature(void *ctx, int16_t thing)
{
    M11_CsbMagicMap *r = ctx;
    CSB_V1_F0144CreatureAttributesReceiptPc34 receipt;
    return csb_v1_runtime_f0144_creature_attributes_receipt_pc34(r->dungeon,
        (uint16_t)thing, &receipt) ? (int16_t)receipt.attributes : 0x4000;
}
static int16_t m11_csb_map_slot(void *ctx, int16_t thing)
{
    int n = 0;
    const unsigned char *p = m11_csb_map_record(ctx, thing, &n);
    return p && n >= 4 ? (int16_t)m11_csb_map_word(p + 2) : -1;
}
static int16_t m11_csb_map_aspect(void *ctx, int16_t slot)
{
    (void)ctx;
    switch ((uint16_t)slot) {
    case 0xff80: return -11;
    case 0xff81: return -13;
    case 0xff82: return -4;
    case 0xff86: case 0xff87: return -14;
    default: return (((uint16_t)slot >> 10) & 15u) == 15u ? -12 : 0;
    }
}
static int16_t m11_csb_map_direction(void *ctx, int16_t thing)
{
    M11_CsbMagicMap *r = ctx;
    int i, n = 0;
    const unsigned char *p = m11_csb_map_record(r, thing, &n);
    int slot = p && n >= 4 ? (int)m11_csb_map_word(p + 2) : -1;
    for (i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
        const struct ProjectileInstance_Compat *v = &r->runtime->projectiles.entries[i];
        if (v->slotIndex >= 0 && v->mapIndex == r->map &&
            v->mapX == r->tile_x && v->mapY == r->tile_y &&
            v->cell == (((uint16_t)thing >> 14) & 3u) &&
            (slot < 0 || v->projectileSubtype >= 0))
            return (int16_t)(v->direction & 3);
    }
    return -1;
}
static int16_t m11_csb_map_explosion(void *ctx, int16_t thing)
{
    int n = 0;
    const unsigned char *p = m11_csb_map_record(ctx, thing, &n);
    return p && n >= 4 ? (int16_t)(m11_csb_map_word(p + 2) & 127u) : 127;
}
static int16_t m11_csb_map_floor(void *ctx, int16_t index)
{
    M11_CsbMagicMap *r = ctx;
    return index >= 0 && index < r->dungeon->map_floor_ornament_count[r->map] &&
        index < 16 ? r->dungeon->map_floor_ornament_indices[r->map][index] : 0;
}
static int16_t m11_csb_map_stairs(void *ctx, int16_t x, int16_t y)
{
    M11_CsbMagicMap *r = ctx;
    return (int16_t)csb_v1_dungeon_f0155_get_stairs_exit_direction_pc34(r->dungeon, r->map, x, y);
}
static int m11_csb_map_button(void *ctx, int16_t index)
{
    int n = 0;
    const unsigned char *p = m11_csb_map_record(ctx, (int16_t)(0x1000 | index), &n);
    return p && n >= 4 && (m11_csb_map_word(p + 2) & 0x40u);
}
static int16_t m11_csb_map_random_four(void *ctx)
{
    M11_CsbMagicMap *r = ctx;
    /* BASE.C F0029 advances G0349. This is a private snapshot for one
     * source panel composition. Host repaints must never advance gameplay. */
    return csb_v1_magic_map_random_four_pc34_compat(r->random);
}
static int m11_csb_map_square_tracked(void *ctx, int16_t x, int16_t y, int16_t dir,
                                       RedmcsbF0804Square_Compat *out)
{
    M11_CsbMagicMap *r = ctx;
    r->tile_x = x; r->tile_y = y;
    return m11_csb_map_square(ctx, x, y, dir, out);
}
static void m11_csb_map_fill(void *ctx, int16_t x, int16_t y, int16_t w, int16_t h, int16_t color)
{
    M11_CsbMagicMap *r = ctx;
    m11_fill_rect(r->fb, r->width, r->height, r->origin_x+x, r->origin_y+y,
                  w, h, (unsigned char)color);
}
static void m11_csb_map_icon(void *ctx, int16_t icon, int16_t x, int16_t y)
{
    M11_CsbMagicMap *r = ctx;
    if (icon < 0 || (icon & 15)*7+7 > r->icons->width ||
        (icon >> 4)*7+7 > r->icons->height) { r->failed = 1; return; }
    M11_AssetLoader_BlitRegion(r->icons, (icon & 15)*7, (icon >> 4)*7, 7, 7,
        r->fb, r->width, r->height, r->origin_x+x, r->origin_y+y, 10);
}
static int m11_csb_map_panel(void *ctx)
{
    M11_CsbMagicMap *r = ctx;
    M11_AssetLoader_BlitRegion(r->panel, 0, 0, 144, 73, r->fb, r->width,
        r->height, r->origin_x+80, r->origin_y+52, 8);
    return 1;
}
static void m11_csb_map_symbol(void *ctx, int16_t zone, int16_t glyph,
                                 int16_t fg, int16_t bg)
{
    M11_CsbMagicMap *r = ctx;
    int x, y;
    /* F0649 measures the single Latin glyph with F0645, then F0644
     * writes six rows at the measured top plus one. */
    if (!r->layout || r->layout_size < 2u ||
        !csb_v1_media720_f0648_text_origin(r->layout, r->layout_size,
            r->layout[0] == 0xfcu, zone, 1u, &x, &y)) {
        r->failed = 1; return;
    }
    M11_Font_DrawChar(&r->view->originalFont, r->fb, r->width, r->height,
        r->origin_x+x, r->origin_y+y, (unsigned char)glyph, (unsigned char)fg, bg, 1);
}
static int m11_csb_map_select(void *ctx, int16_t map)
{
    M11_CsbMagicMap *r = ctx;
    if (map < 0 || map >= r->dungeon->level_count) return 0;
    r->map = map;
    return 1;
}

static int m11_draw_csb_fmtowns_magic_map(const M11_GameViewState *state,
    unsigned char *fb, int width, int height, CSB_MagicMapRandom *random)
{
    const CSB_V1_BootProfile *boot;
    const CSB_V1_Champion *champion;
    M11_CsbMagicMap ctx;
    RedmcsbMagicMapPanelRequest_Compat request;
    RedmcsbMagicMapPanelHooks_Compat panel;
    RedmcsbF0804Callbacks_Compat tiles;
    unsigned word;
    int index, i, global;
    if (!state || !fb || !(boot = state->csbBootProfile) ||
        !m11_csb_magic_map_profile(boot) || !state->originalFontAvailable ||
        !M11_Font_IsLoaded(&state->originalFont) || !boot->runtime.party_state_valid ||
        !boot->runtime.dungeon_handle || !boot->runtime.csbwin_random_seed_valid ||
        !(m11_csb_is_amiga_profile(boot) ? state->csbAmigaLayout696 :
          boot->fmtowns_layout696_bytes))
        return 0;
    index = m11_inventory_champion_index(state);
    if (index < 0 || index >= CSB_V1_MAX_CHAMPIONS) return 0;
    champion = &boot->runtime.party_state.Champions[index];
    memset(&ctx, 0, sizeof(ctx));
    ctx.view = state; ctx.runtime = &boot->runtime;
    ctx.dungeon = boot->runtime.dungeon_handle;
    ctx.layout = m11_csb_is_amiga_profile(boot) ? state->csbAmigaLayout696 :
        boot->fmtowns_layout696_bytes;
    ctx.layout_size = m11_csb_is_amiga_profile(boot) ? state->csbAmigaLayout696Size :
        boot->fmtowns_layout696_size;
    ctx.fb = fb; ctx.width = width; ctx.height = height;
    CSB_MagicMapRandom snapshot = {boot->runtime.csbwin_random_seed, 0};
    ctx.random = random ? random : &snapshot;
    ctx.map = boot->runtime.current_level;
    if (ctx.map < 0 || ctx.map >= ctx.dungeon->level_count ||
        !m11_csb_install_runtime_source_graphic(state, 12u) ||
        !m11_csb_install_runtime_source_graphic(state, 24u)) return 0;
    ctx.icons = M11_AssetLoader_Load((M11_AssetLoader *)&state->assetLoader, 12u);
    ctx.panel = M11_AssetLoader_Load((M11_AssetLoader *)&state->assetLoader, 24u);
    if (!ctx.icons || !ctx.icons->pixels || !ctx.panel || !ctx.panel->pixels ||
        ctx.panel->width != 144 || ctx.panel->height != 73 ||
        !m11_csb_map_zone(ctx.layout, ctx.layout_size, 614, 1, 1,
                          &ctx.grid_x, &ctx.grid_y)) return 0;
    /* C614 is a type-1 top-left anchor in Amiga C696. The FMTowns
     * source layout retains its existing one-pixel adjustment. */
    if (!m11_csb_is_amiga_profile(boot)) { ++ctx.grid_x; ++ctx.grid_y; }
    m11_csb_magic_map_origin(boot, &ctx.origin_x, &ctx.origin_y);
    memset(&request, 0, sizeof(request));
    request.tile.partyX = (int16_t)boot->runtime.party_x;
    request.tile.partyY = (int16_t)boot->runtime.party_y;
    request.tile.gameTime = boot->runtime.game_time;
    request.tile.iconWidth = request.tile.iconHeight = 7;
    request.tile.zoneMarginX = request.tile.zoneMarginY = 1;
    request.tile.champion.wizardSpellCount = champion->MagicMapWizardSpellCount;
    request.tile.champion.ninjaSpellCount = champion->MagicMapNinjaSpellCount;
    request.tile.champion.fighterSpellCount = champion->MagicMapFighterSpellCount;
    request.mapIndex = request.partyMapIndex = (int16_t)ctx.map;
    request.partyDirection = (int16_t)boot->runtime.party_dir;
    request.priestDirectionOrdinal = champion->MagicMapPriestSpellDirectionOrdinal;
    word = champion->MagicMapPriestLocationWord;
    request.priestX = (int16_t)(word & 31u);
    request.priestY = (int16_t)((word >> 5) & 31u);
    request.priestMapIndex = (int16_t)(word >> 10);
    request.panelGridX = (int16_t)ctx.grid_x;
    request.panelGridY = (int16_t)ctx.grid_y;
    memset(&panel, 0, sizeof(panel));
    panel.context = &ctx; panel.drawPanel = m11_csb_map_panel;
    panel.drawSymbol = m11_csb_map_symbol; panel.selectMap = m11_csb_map_select;
    memset(&tiles, 0, sizeof(tiles));
    tiles.context = &ctx; tiles.getSquare = m11_csb_map_square_tracked;
    tiles.fillZone = m11_csb_map_fill; tiles.drawIcon = m11_csb_map_icon;
    tiles.isWallOrnamentAlcove = m11_csb_map_alcove;
    tiles.isWallOrnamentFountain = m11_csb_map_fountain;
    tiles.getStairsExitDirection = m11_csb_map_stairs;
    tiles.doorHasButton = m11_csb_map_button; tiles.randomFour = m11_csb_map_random_four;
    tiles.getNextThing = m11_csb_map_next; tiles.getThingType = m11_csb_map_type;
    tiles.getObjectType = m11_csb_map_object; tiles.getCreatureAttributes = m11_csb_map_creature;
    tiles.getProjectileSlot = m11_csb_map_slot; tiles.getProjectileAspect = m11_csb_map_aspect;
    tiles.getProjectileDirection = m11_csb_map_direction;
    tiles.getExplosionType = m11_csb_map_explosion; tiles.floorOrnamentIndex = m11_csb_map_floor;
    tiles.currentViAltarWallOrnamentIndex = -1;
    for (i = 0; i < ctx.dungeon->map_wall_ornament_count[ctx.map]; ++i) {
        global = m11_csb_map_ornament(&ctx, i);
        if (global == 2) { tiles.currentViAltarWallOrnamentIndex = (int16_t)i; break; }
    }
    if (!redmcsb_f0341_draw_magic_map_panel_pc34_compat(&request, &panel, &tiles) ||
        ctx.failed) return 0;
    return 1;
}

/* F0342 receives the leader-hand Thing directly; F0347 receives the
 * inventory champion's action hand. They must never substitute for each
 * other while the eye is held. */
static int m11_csb_magic_map_scroll(const M11_GameViewState *state, int eye)
{
    const CSB_V1_BootProfile *boot;
    unsigned short thing;
    char decoded[DM1_V1_SCROLL_TEXT_MAX_LENGTH];
    int index;
    if (!state || !(boot = state->csbBootProfile) ||
        !boot->runtime.party_state_valid ||
        (index = m11_inventory_champion_index(state)) < 0 ||
        index >= CHAMPION_MAX_PARTY ||
        index >= boot->runtime.party_state.ChampionCount) return 0;
    /* F0347 reads the inventory champion's native action hand; F0342
     * instead receives the leader hand. The M11 party mirror may lag. */
    thing = eye ? DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) :
        boot->runtime.party_state.Champions[index].Slots[
            m11_csb_is_amiga_profile(boot) ? CSB_V1_SLOT_ACTION_HAND :
            CHAMPION_SLOT_ACTION_HAND];
    if (thing == THING_NONE || thing == THING_ENDOFLIST ||
        THING_GET_TYPE(thing) != THING_TYPE_SCROLL ||
        !csb_v1_runtime_decode_scroll_text_pc34(&boot->runtime, thing,
                                                  decoded, sizeof(decoded))) return 0;
    return !strcmp(decoded, "MAGICMAP") || !strncmp(decoded, "MAGICMAP\n", 9);
}

static void m11_draw_csb_fmtowns_magic_map_for_scroll(const M11_GameViewState *state,
    unsigned char *fb, int width, int height)
{
    if (!state || state->resting || state->world.partyIsResting ||
        state->dm1PressingMouth || !m11_csb_magic_map_profile(
            (const CSB_V1_BootProfile *)state->csbBootProfile) ||
        !state->csbMagicMapPresentation) return;
    if (m11_csb_magic_map_scroll(state, state->v1EyePressActive))
        (void)M11_GameView_CsbRepaintMagicMap(state, state->csbMagicMapPresentation,
                                              fb, width, height);
}

/* Native F31 C024 uses four-bit palette indices. The sentinel therefore
 * cannot be a source pixel. Composition is private until the transaction
 * succeeds, and the viewport beneath transparent C024 pixels is retained. */
static int m11_csb_compose_magic_map(void *context, CSB_MagicMapRaster *raster,
                                     CSB_MagicMapRandom *random)
{
    const M11_GameViewState *state = context;
    unsigned char frame[320 * 200];
    int ox, oy, x, y;
    const CSB_V1_BootProfile *boot = state->csbBootProfile;
    m11_csb_magic_map_origin(boot, &ox, &oy);
    ox += 80; oy += 52;
    if (ox < 0 || oy < 0 || ox + CSB_MAGIC_MAP_PANEL_WIDTH > 320 ||
        oy + CSB_MAGIC_MAP_PANEL_HEIGHT > 200) return 0;
    memset(frame, 0xff, sizeof(frame));
    if (!m11_draw_csb_fmtowns_magic_map(state, frame, 320, 200, random)) return 0;
    for (y = 0; y < CSB_MAGIC_MAP_PANEL_HEIGHT; ++y) {
        for (x = 0; x < CSB_MAGIC_MAP_PANEL_WIDTH; ++x) {
            unsigned char pixel = frame[(oy + y) * 320 + ox + x];
            int i = y * CSB_MAGIC_MAP_PANEL_WIDTH + x;
            if (pixel != 0xff) {
                raster->pixels[i] = pixel;
                raster->coverage[i] = 1;
            }
        }
    }
    return 1;
}

int M11_GameView_CsbPresentMagicMapEvent(M11_GameViewState *state,
    CSB_MagicMapPresentation *presentation, CSB_MagicMapSourceEvent event)
{
    CSB_V1_BootProfile *boot;
    CSB_F0292PanelInput input;
    int index;
    int eye;
    if (!state || !presentation || !state->inventoryPanelActive ||
        state->resting || state->world.partyIsResting || state->dm1PressingMouth ||
        state->candidateMirrorPanelActive ||
        state->v1FoodWaterPanelActive ||
        !(boot = state->csbBootProfile) || !m11_csb_magic_map_profile(boot) ||
        !boot->runtime.party_state_valid || !boot->runtime.csbwin_random_seed_valid)
        return 0;
    index = m11_inventory_champion_index(state);
    eye = event == CSB_MAGIC_MAP_F0342_DIRECT ||
          (event == CSB_MAGIC_MAP_F0292_REFRESH && state->v1EyePressActive);
    if (index < 0 || index >= CSB_V1_MAX_CHAMPIONS ||
        !m11_csb_magic_map_scroll(state, eye)) return 0;
    if (event == CSB_MAGIC_MAP_F0292_REFRESH) {
        memset(&input, 0, sizeof(input));
        input.champion_attributes = boot->runtime.party_state.Champions[index].Attributes;
        input.is_inventory_champion = 1;
        input.pressing_eye = eye;
        input.panel_content = eye ? 10 : 0;
        if (csb_v1_f0292_panel_route_pc34_compat(&input) !=
            (eye ? CSB_PANEL_F0342_LEADER_OBJECT : CSB_PANEL_F0347_ACTION_HAND))
            return 0;
    } else if ((event == CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE && state->v1EyePressActive) ||
               (event != CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE &&
                event != CSB_MAGIC_MAP_F0342_DIRECT)) return 0;
    return csb_v1_magic_map_present_event_pc34_compat(presentation, event,
        &boot->runtime.csbwin_random_seed, m11_csb_compose_magic_map, state);
}

int M11_GameView_CsbRepaintMagicMap(const M11_GameViewState *state,
    const CSB_MagicMapPresentation *presentation, unsigned char *frame,
    int width, int height)
{
    int x, y;
    if (!state || !state->csbBootProfile) return 0;
    m11_csb_magic_map_origin(state->csbBootProfile, &x, &y);
    return csb_v1_magic_map_repaint_pc34_compat(presentation, frame, width,
                                               height, x + 80, y + 52);
}

/* Source event owner. F0292 redraws the inventory panel when GAMELOOP
 * marks MASK0x0800_PANEL. The bit is consumed by F0292. Other panel
 * types and eye/mouth routes remain owned by their existing handlers. */
static void m11_csb_magic_map_source_panel(CSB_V1_RuntimeProfile *runtime, void *context)
{
    M11_GameViewState *state = context;
    CSB_V1_BootProfile *boot;
    int index;
    /* GAMELOOP.C F0002 skips the panel pass while resting; F0292
     * selects F0345 before the eye/action routes while pressing the mouth. */
    if (!state || state->resting || state->world.partyIsResting ||
        state->dm1PressingMouth || !(boot = state->csbBootProfile) ||
        runtime != &boot->runtime || !state->inventoryPanelActive ||
        !m11_csb_magic_map_profile(boot)) return;
    if (!m11_csb_magic_map_scroll(state, state->v1EyePressActive)) {
        csb_v1_magic_map_invalidate_pc34_compat(state->csbMagicMapPresentation);
        return;
    }
    index = m11_inventory_champion_index(state);
    if (index < 0 || index >= CSB_V1_MAX_CHAMPIONS ||
        index >= runtime->party_state.ChampionCount) return;
    runtime->party_state.Champions[index].Attributes |= 0x0800u;
    if (state->csbMagicMapPresentation) {
        if (!M11_GameView_CsbPresentMagicMapEvent(state, state->csbMagicMapPresentation,
                                                  CSB_MAGIC_MAP_F0292_REFRESH))
            csb_v1_magic_map_invalidate_pc34_compat(state->csbMagicMapPresentation);
    }
    runtime->party_state.Champions[index].Attributes &= (uint16_t)~0x0800u;
}

static void m11_csb_magic_map_open_or_change(M11_GameViewState *state)
{
    CSB_MagicMapPresentation *cache;
    if (!state || state->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !m11_csb_magic_map_profile(state->csbBootProfile)) return;
    cache = state->csbMagicMapPresentation;
    if (cache) csb_v1_magic_map_invalidate_pc34_compat(cache);
    if (!state->inventoryPanelActive) return;
    if (!cache) {
        cache = calloc(1, sizeof(*cache));
        if (!cache) return;
        state->csbMagicMapPresentation = cache;
    }
    (void)M11_GameView_CsbPresentMagicMapEvent(state, cache,
                                             CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE);
}

static void m11_csb_magic_map_eye_panel(M11_GameViewState *state)
{
    CSB_MagicMapPresentation *cache;
    if (!state || state->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !m11_csb_magic_map_profile(state->csbBootProfile)) return;
    cache = state->csbMagicMapPresentation;
    if (cache) csb_v1_magic_map_invalidate_pc34_compat(cache);
    if (!m11_csb_magic_map_scroll(state, 1)) return;
    if (!cache) {
        cache = calloc(1, sizeof(*cache));
        if (!cache) return;
        state->csbMagicMapPresentation = cache;
    }
    (void)M11_GameView_CsbPresentMagicMapEvent(state, cache, CSB_MAGIC_MAP_F0342_DIRECT);
}
