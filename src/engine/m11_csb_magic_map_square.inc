static int m11_csb_map_random(const M11_CsbMagicMap *r, const CSB_V1_DungeonData *d, int map,
                              int x, int y, int count)
{
    uint32_t a, b, value;
    if (count <= 0) return 0;
    a = (uint16_t)(2000 + x * 32 + y);
    b = (uint16_t)(3000 + (map << 6) +
        d->level_widths[map] + d->level_heights[map]);
    value = csb_v1_f0169_native_index((uint16_t)a, (uint16_t)b,
        d->ornament_random_seed, r->amiga_int16);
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
                out->wallOrnamentOrdinals[i] = (int16_t)m11_csb_map_random(r, d, r->map, x, yy, count);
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
        /* DUNGEON.C F0172 falls through an open fake wall to
         * F0170's corridor floor ornament selection. */
        if (type == 1 || (type == 6 && (sq & 4))) {
            out->floorOrnamentOrdinalWithFootprints = (int16_t)m11_csb_map_random(
                r, d, r->map, x, y, (sq & 8) ? d->map_random_floor_ornament_count[r->map] : 0);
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
