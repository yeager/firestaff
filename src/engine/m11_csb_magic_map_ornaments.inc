/* F0173 changes the sampled map only. F0174 and F0096 own the
 * party-map ornament tables used by F0804, including priest-map views. */
static int m11_csb_map_ornament(M11_CsbMagicMap *r, int index)
{
    uint8_t global;
    return csb_v1_dungeon_get_wall_ornament_index(r->dungeon, r->runtime->current_level, index, &global)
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
static int16_t m11_csb_map_floor(void *ctx, int16_t index)
{
    M11_CsbMagicMap *r = ctx;
    return index >= 0 && r->runtime->current_level >= 0 &&
        r->runtime->current_level < r->dungeon->level_count &&
        index < r->dungeon->map_floor_ornament_count[r->runtime->current_level] &&
        index < 16 ? r->dungeon->map_floor_ornament_indices[r->runtime->current_level][index] : 0;
}
