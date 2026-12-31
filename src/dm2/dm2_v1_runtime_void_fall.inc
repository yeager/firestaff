/* Falling out of the void.
 * Part of dm2_v1_runtime.c; included there, never compiled on its own.
 *
 * The graphics set of the void has word 0x6a set. A pit there does not lead
 * to the storey below: the party lands on one of the marker texts spread over
 * the dungeon (SKULLWIN/c_move.cpp:2318-2433, c_gdatfile.cpp:2108 DM2_3D93B;
 * readable form SKWINSPX/src/v4/skcore.cpp:11938-11980, skdungn.cpp:972). */

#define DM2_GRAPHICSSET_WORD_VOID_FALL 0x6a
#define DM2_TEXT_USE_LANDING 11u
#define DM2_TEXT_USE_LANDING_GROUP 12u

static int dm2_runtime_map_is_void(DM2_V1_RuntimeState *rt,
                                   const DM2_V1_DungeonData *dungeon, int map)
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(rt->boot);
    const int style = dm2_v1_dungeon_get_map_graphics_style(dungeon, map);
    uint16_t word = 0u;
    if (!loader || style < 0 || style > 255) return 0;
    (void)dm2_v1_asset_load_word_value(loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
        (uint8_t)style, DM2_GRAPHICSSET_WORD_VOID_FALL, &word);
    return word != 0u;
}

/* The number of a tile's first text with the given use, or -1. */
static int dm2_runtime_tile_text_number(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, int map, int x, int y, unsigned use)
{
    int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    for (int step = 0; step < 1024 && link != DM2_V1_RECORD_HANDLE_END &&
             link != DM2_V1_RECORD_HANDLE_NULL &&
             dm2_v1_record_handle_pool(link) <= 3; ++step) {
        int16_t next;
        if (dm2_v1_record_handle_pool(link) == 2) {
            const uint8_t *text =
                dm2_v1_record_pool_address(&rt->record_pools, link);
            const unsigned word =
                text ? dm2_runtime_record_rd16(rt, text + 2) : 0u;
            if ((word & 6u) == 2u && ((word >> 11) & 0x1fu) == use)
                return (int)((word >> 3) & 0xffu);
        }
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, link, &next))
            break;
        link = next;
    }
    return -1;
}

/* Every marker of the group is as likely. */
static int dm2_runtime_void_landing(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, int source_map, int source_x,
    int source_y, int *out_map, int *out_x, int *out_y)
{
    int group = dm2_runtime_tile_text_number(rt, dungeon, source_map, source_x,
                                             source_y,
                                             DM2_TEXT_USE_LANDING_GROUP);
    int count = 0, wanted = 0;
    if (group < 0) group = 0;
    for (int pass = 0; pass < 2; ++pass) {
        for (int map = 0; map < dungeon->level_count; ++map)
            for (int x = 0; x < dungeon->level_widths[map]; ++x)
                for (int y = 0; y < dungeon->level_heights[map]; ++y) {
                    if (dm2_runtime_tile_text_number(rt, dungeon, map, x, y,
                            DM2_TEXT_USE_LANDING) != group) continue;
                    if (pass == 0) {
                        ++count;
                    } else if (wanted-- == 0) {
                        *out_map = map;
                        *out_x = x;
                        *out_y = y;
                        return 1;
                    }
                }
        if (count == 0) return 0;
        if (pass == 0)
            wanted = (int)dm2_v1_drops_rand16(&rt->session_rng,
                                              (uint16_t)count);
    }
    return 0;
}
