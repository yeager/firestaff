/* Authentic JP Track 02 -> native input facade movement integration.
 * Run through scripts/verify_theron_jp_native_motion_route.py.
 * The selected test pose is a source-map test position, not a claimed spawn.
 */
#include "theron_v1_boot.h"
#include "theron_v1_mechanics.h"
#include "theron_v1_runtime_admission.h"
#include "theron_v1_track02_dungeon_loader.h"
#include "theron_v1_startup_flow.h"
#include "menu_input_m12.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int clear_floor(const Theron_V1_World *w, int x, int y)
{
    const Theron_V1_Level *l = &w->levels[0][0];
    if (x < 0 || y < 0 || x >= l->width || y >= l->height ||
        l->squares[y][x] != THERON_SQUARE_FLOOR)
        return 0;
    for (int i = 0; i < w->object_count; ++i) {
        const Theron_V1_Object *o = &w->objects[i];
        if (o->dungeon_id == 1 && o->level == 0 && o->x == x && o->y == y)
            return 0;
    }
    for (int i = 0; i < w->creature_count; ++i) {
        const Theron_V1_Creature *c = &w->creatures[i];
        if (c->dungeon_id == 1 && c->level == 0 && c->x == x && c->y == y)
            return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    FILE *f;
    long raw_size;
    size_t sectors, ud_size;
    uint8_t sector[2352], *ud;
    Theron_V1_World *base, *w;
    Theron_DungeonLoadResult *loaded;
    Theron_Track02StartupRosterNameCatalog catalog = {0};
    Theron_StartupFlow flow;
    Theron_DungeonProgression progression;
    const char *names[THERON_TRACK02_MAX_STARTUP_ROSTER_NAMES] = {0};
    const int inputs[4] = { M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT,
                           M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT };
    int xs[4] = {-1, -1, -1, -1}, ys[4] = {-1, -1, -1, -1};
    assert(argc == 2);
    f = fopen(argv[1], "rb");
    assert(f && fseek(f, 0, SEEK_END) == 0);
    raw_size = ftell(f);
    assert(raw_size == 8102640 && raw_size % 2352 == 0);
    assert(fseek(f, 0, SEEK_SET) == 0);
    sectors = (size_t)raw_size / 2352u;
    ud_size = sectors * 2048u;
    ud = malloc(ud_size);
    base = calloc(1u, sizeof(*base));
    w = malloc(sizeof(*w));
    loaded = calloc(1u, sizeof(*loaded));
    assert(ud && base && w && loaded);
    for (size_t i = 0; i < sectors; ++i) {
        assert(fread(sector, 1u, sizeof(sector), f) == sizeof(sector));
        memcpy(ud + i * 2048u, sector + 16u, 2048u);
    }
    fclose(f);
    theron_v1_world_init(base);
    base->current_dungeon = 1;
    base->current_level = 0;
    assert(theron_v1_track02_load_full_dungeon_for_variant(
        base, 1, ud, ud_size, THERON_TRACK02_VARIANT_JP_BIN, loaded) == 0);
    /* Bind the actual JP party through the production startup roster. */
    /* The roster API consumes raw sectors, so read the authenticated BIN. */
    {
        uint8_t *raw = malloc((size_t)raw_size);
        assert(raw);
        f = fopen(argv[1], "rb");
        assert(f && fread(raw, 1u, (size_t)raw_size, f) == (size_t)raw_size);
        fclose(f);
        assert(theron_v1_track02_catalog_startup_roster_names(
            raw, (size_t)raw_size, THERON_TRACK02_MD5_JP_BIN, &catalog) ==
            THERON_TRACK02_SIGNAL_OK);
        for (size_t i = 0; i < catalog.name_count; ++i)
            names[i] = catalog.names[i].name;
        theron_v1_startup_flow_init(&flow);
        theron_v1_dungeon_progression_init(&progression);
        assert(theron_v1_startup_choose_stage(
            &flow, &progression, THERON_DUNGEON_1_AKUTUBA) == THERON_STARTUP_OK);
        assert(theron_v1_startup_enter_forcefield_with_track02_roster(
            &flow, &base->party, raw, (size_t)raw_size, THERON_TRACK02_MD5_JP_BIN,
            names, (int)catalog.name_count) == THERON_STARTUP_OK);
        free(raw);
    }
    /* The authentic JP party actuator opens the teleporter after its delay.
     * The source map stays immutable while the runtime tile changes B4 -> BC. */
    {
        uint8_t tile;
        Theron_V1_Object *target = NULL;
        memcpy(w, base, sizeof(*w));
        for (int i = 0; i < w->object_count; ++i) {
            Theron_V1_Object *o = &w->objects[i];
            if (o->dungeon_id == 1 && o->level == 0 && o->x == 2 && o->y == 3 &&
                o->type == THERON_OBJTYPE_TELEPORTER) {
                assert(!target);
                target = o;
            }
        }
        assert(target && target->state == 0u);
        assert(theron_v1_world_track02_runtime_tile(w, 1, 0, 2, 3, &tile) && tile == 0xb4u);
        assert(theron_v1_world_queue_track02_party_events(w, 0, 2, 3, 0, 0, 1) > 0);
        for (int i = 0; i < 14; ++i) theron_v1_world_tick(w);
        assert(target->state == 0u);
        assert(theron_v1_world_track02_runtime_tile(w, 1, 0, 2, 3, &tile) && tile == 0xb4u);
        theron_v1_world_tick(w);
        assert(target->state == 1u);
        assert(theron_v1_world_track02_runtime_tile(w, 1, 0, 2, 3, &tile) && tile == 0xbcu);
        assert(w->levels[0][0].source_tiles[3][2] == 0xb4u);
    }
    /* A cold JP II+UP capture commits (2,3) -> (3,3) with facing 1.
     * Exercise that observed pose on the decoded Akutuba map. The native
     * facade receives the normalized forward command; IRQ cadence remains
     * covered by the separate source trace. */
    {
        Theron_V1_BootRuntimeInputReceipt receipt;
        memcpy(w, base, sizeof(*w));
        w->party.leader_x = 2;
        w->party.leader_y = 3;
        w->party.leader_dir = 1;
        /* The arrival square is a closed teleporter in the source map. */
        assert(w->levels[0][0].source_tiles[3][2] == 0xb4u);
        assert(clear_floor(w, 3, 3));
        assert(theron_v1_boot_runtime_handle_m12_input(
            w, NULL, M12_MENU_INPUT_UP, &receipt) == 1);
        assert(receipt.moved && !receipt.blocked && receipt.party_x == 3 &&
               receipt.party_y == 3 && receipt.party_dir == 1);
        assert(w->party.leader_x == 3 && w->party.leader_y == 3 &&
               w->party.leader_dir == 1);
    }
    /* Each direction may use a different real edge in this corridor map. */
    for (int d = 0; d < 4; ++d) {
        for (int yy = 1; yy + 1 < base->levels[0][0].height && xs[d] < 0; ++yy)
            for (int xx = 1; xx + 1 < base->levels[0][0].width; ++xx)
                if (clear_floor(base, xx, yy) &&
                    clear_floor(base, xx + g_theron_dir_dx[d],
                                      yy + g_theron_dir_dy[d])) {
                    xs[d] = xx;
                    ys[d] = yy;
                    break;
                }
        assert(xs[d] >= 0);
    }
    for (int facing = 0; facing < 4; ++facing) {
        for (int relative = 0; relative < 4; ++relative) {
            Theron_V1_BootRuntimeInputReceipt receipt;
            int dir = (facing + relative) & 3;
            int x = xs[dir], y = ys[dir];
            memcpy(w, base, sizeof(*w));
            w->party.leader_x = x;
            w->party.leader_y = y;
            w->party.leader_dir = facing;
            assert(theron_v1_boot_runtime_handle_m12_input(
                w, NULL, inputs[relative], &receipt) == 1);
            assert(receipt.handled && receipt.moved && !receipt.blocked);
            assert(receipt.result == THERON_V1_BOOT_RUNTIME_INPUT_RESULT_REDRAW);
            assert(w->party.leader_x == x + g_theron_dir_dx[dir]);
            assert(w->party.leader_y == y + g_theron_dir_dy[dir]);
            assert(w->party.leader_dir == facing);
            assert(receipt.party_x == w->party.leader_x &&
                   receipt.party_y == w->party.leader_y &&
                   receipt.party_dir == facing);
            assert(w->world_tick == base->world_tick + 1);
        }
        {
            Theron_V1_BootRuntimeInputReceipt receipt;
            int x = xs[facing], y = ys[facing];
            memcpy(w, base, sizeof(*w));
            w->party.leader_x = x;
            w->party.leader_y = y;
            w->party.leader_dir = facing;
            assert(theron_v1_boot_runtime_handle_m12_input(
                w, NULL, M12_MENU_INPUT_TURN_LEFT, &receipt) == 1);
            assert(receipt.handled && receipt.turned && !receipt.moved);
            assert(w->party.leader_x == x && w->party.leader_y == y &&
                   w->party.leader_dir == ((facing + 3) & 3));
            assert(w->world_tick == base->world_tick);
            assert(theron_v1_boot_runtime_handle_m12_input(
                w, NULL, M12_MENU_INPUT_TURN_RIGHT, &receipt) == 1);
            assert(w->party.leader_dir == facing);
        }
    }
    printf("JP native motion route passed on source map 0, "
           "16 steps and 8 turns\n");
    /* Verify every pose-relative drawing input against the loaded JP map.
     * The directional offsets here are independent of the descriptor code. */
    {
        static const int offsets[4][5][2] = {
            {{0,0},{0,-1},{-1,0},{1,0},{0,-2}},
            {{0,0},{1,0},{0,-1},{0,1},{2,0}},
            {{0,0},{0,1},{1,0},{-1,0},{0,2}},
            {{0,0},{-1,0},{0,1},{0,-1},{-2,0}}
        };
        /* Level 1 contains source doors; level 0 has none. */
        const Theron_V1_Level *map = &base->levels[0][1];
        unsigned int poses = 0u, outside = 0u, doors = 0u;
        memcpy(w, base, sizeof(*w));
        w->current_level = 1;
        for (int yy = 0; yy < map->height; ++yy)
            for (int xx = 0; xx < map->width; ++xx) {
                if (map->squares[yy][xx] == THERON_SQUARE_WALL ||
                    map->squares[yy][xx] == THERON_SQUARE_SECRET) continue;
                for (int dir = 0; dir < 4; ++dir) {
                    Theron_V1WorldDrawCell cells[THERON_V1_WORLD_DRAW_CELL_COUNT];
                    w->party.leader_x = xx;
                    w->party.leader_y = yy;
                    w->party.leader_dir = dir;
                    assert(theron_v1_runtime_describe_world_draw_cells(w, cells));
                    for (int i = 0; i < THERON_V1_WORLD_DRAW_CELL_COUNT; ++i) {
                        int cx = xx + offsets[dir][i][0];
                        int cy = yy + offsets[dir][i][1];
                        int inside = cx >= 0 && cy >= 0 &&
                                     cx < map->width && cy < map->height;
                        assert(cells[i].x == cx && cells[i].y == cy);
                        assert(cells[i].in_bounds == inside);
                        assert(cells[i].source_tile_valid == inside);
                        assert(cells[i].square == (inside ? map->squares[cy][cx] :
                                                           THERON_SQUARE_WALL));
                        if (inside) assert(cells[i].source_tile == map->source_tiles[cy][cx]);
                        else ++outside;
                        if (inside && map->squares[cy][cx] == THERON_SQUARE_DOOR) {
                            const Theron_V1_SourceObjectRecord *source = NULL;
                            Theron_V1_Object *door = NULL;
                            for (unsigned int j = 0; j < w->source_object_count; ++j) {
                                const Theron_V1_SourceObjectRecord *s = &w->source_objects[j];
                                if (s->dungeon_id == 1 && s->level == 1 &&
                                    s->x == cx && s->y == cy && s->category == 0)
                                    source = s;
                            }
                            for (int j = 0; j < w->object_count; ++j) {
                                Theron_V1_Object *o = &w->objects[j];
                                if (o->dungeon_id == 1 && o->level == 1 &&
                                    o->x == cx && o->y == cy && o->type == THERON_OBJTYPE_DOOR)
                                    door = o;
                            }
                            assert(cells[i].door_present == (source != NULL && door != NULL));
                            if (source && door) {
                                assert(cells[i].door_state == door->state);
                                assert(cells[i].door_source_ref == source->source_ref);
                                assert(memcmp(cells[i].door_source_raw, source->raw, 4) == 0);
                                if (doors == 0u) {
                                    Theron_V1WorldDrawCell updated[THERON_V1_WORLD_DRAW_CELL_COUNT];
                                    uint8_t state = door->state;
                                    door->state = THERON_DOOR_STATE_LOCKED;
                                    assert(theron_v1_runtime_describe_world_draw_cells(w, updated));
                                    assert(updated[i].door_state == door->state);
                                    door->state = THERON_DOOR_STATE_LOCKED + 1u;
                                    assert(!theron_v1_runtime_describe_world_draw_cells(w, updated));
                                    door->state = THERON_DOOR_STATE_LOCKED;
                                    door->source_raw[0] ^= 1u;
                                    assert(!theron_v1_runtime_describe_world_draw_cells(w, updated));
                                    door->source_raw[0] ^= 1u;
                                    door->state = state;
                                }
                                ++doors;
                            }
                        }
                    }
                    ++poses;
                }
            }
        assert(poses > 0u && outside > 0u && doors > 0u);
        {
            Theron_V1WorldDrawCell cells[THERON_V1_WORLD_DRAW_CELL_COUNT];
            w->levels[0][1].source_header_verified = 0;
            assert(!theron_v1_runtime_describe_world_draw_cells(w, cells));
            w->levels[0][1].source_header_verified = 1;
            w->party.leader_dir = 4;
            assert(!theron_v1_runtime_describe_world_draw_cells(w, cells));
        }
        printf("JP source draw descriptors passed for %u poses (%u outside cells, %u doors)\n",
               poses, outside, doors);
    }
    free(loaded);
    free(w);
    free(base);
    free(ud);
    return 0;
}
