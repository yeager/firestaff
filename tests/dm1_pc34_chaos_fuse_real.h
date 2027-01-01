/* Natural-input continuation from the verified Complete Firestaff return.
 * This controller is deliberately observation-led: C23 and every live C050
 * are recounted after each input. It never writes map, party, AI or inventory
 * state. Include after the campaign's UI, inventory and native route helpers. */
#ifndef DM1_PC34_CHAOS_FUSE_REAL_H
#define DM1_PC34_CHAOS_FUSE_REAL_H
#include "dm1_pc34_native_end_player_m11.h"
#include "../src/engine/m11_csb_loss.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_f0446_cage_cleanup_pc34_compat.h"
#include "render_sdl_m11.h"
#include "dm1_v1_endgame_system_pc34_compat.h"
#include <SDL3/SDL.h>

static int dm1cf_failed(const M11_GameViewState *s,
                        const char *function, int line, const char *why)
{
    int x = -1, y = -1;
    unsigned cells = 0;
    int map = s && s->world.things && s->world.things->groups
        ? locate_group(s, 95, &x, &y, &cells) : -1;
    int cages = 0;
    if (s) for (int i = 0; i < EXPLOSION_LIST_CAPACITY; ++i) {
        const struct ExplosionInstance_Compat *e = &s->world.explosions.entries[i];
        if (e->reserved0 && e->explosionType == C050_EXPLOSION_FLUXCAGE) ++cages;
    }
    fprintf(stderr,
        "CHAOS_FUSE_CHECK %s:%d %s tick%u party%d:%d,%d,d%d C23map%d:%d,%d cells%02x type%d hp%u cages%d staffOwners%d staffCarried%d axeOwners%d phase%d outcome[%s]\n",
        function, line, why ? why : "", s ? s->world.gameTick : 0,
        s ? s->world.party.mapIndex : -1, s ? s->world.party.mapX : -1,
        s ? s->world.party.mapY : -1, s ? s->world.party.direction : -1,
        map, x, y, cells,
        s && map >= 0 ? s->world.things->groups[95].creatureType : -1,
        s && map >= 0 ? s->world.things->groups[95].health[0] : 0,
        cages, s ? dm1cavern_owners(s, 0x9450u) : 0,
        s ? dm1fd_inventory_has_thing(s, 0x9450u) : 0,
        s ? dm1cavern_owners(s, 0x141eu) : 0,
        s ? s->dm1Pc34F0446Phase : -99, s ? s->lastOutcome : "");
    return 0;
}

static int dm1cf_live_chaos(M11_GameViewState *s, int *x, int *y)
{
    unsigned cells = 0;
    int map;
    if (!s || !s->world.things || !s->world.things->groups ||
        s->world.things->groupCount <= 95) return 0;
    map = locate_group(s, 95, x, y, &cells);
    return map == 12 && s->world.things->groups[95].creatureType == 23 &&
        s->world.things->groups[95].health[0] > 0 &&
        dm1cavern_owners(s, 0x105fu) == 1;
}

static int dm1cf_live_cages_at(const M11_GameViewState *s, int map, int x, int y)
{
    const struct DungeonMapDesc_Compat *mapDesc;
    const unsigned char *square;
    unsigned short thing;
    int count = 0;
    int safety = 0;
    if (!s || !s->world.dungeon || !s->world.dungeon->maps ||
        !s->world.dungeon->tiles || !s->world.dungeon->tilesLoaded ||
        !s->world.things || !s->world.things->loaded ||
        !s->world.things->explosions || map < 0 ||
        map >= s->world.dungeon->header.mapCount) return 0;
    mapDesc = &s->world.dungeon->maps[map];
    if (x < 0 || y < 0 || x >= mapDesc->width || y >= mapDesc->height ||
        !s->world.dungeon->tiles[map].squareData) return 0;
    square = &s->world.dungeon->tiles[map].squareData[
        x * mapDesc->height + y];
    /* ReDMCSB PROJEXPL.C F0221:892-902 returns false for walls/stairs,
     * then searches the square's C15 chain for Type=C050. The chain is the
     * source owner; runtime C50 occupancy flags are not needed here. */
    if (((*square >> 5) & 7) == DUNGEON_ELEMENT_WALL ||
        ((*square >> 5) & 7) == DUNGEON_ELEMENT_STAIRS) return 0;
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon, s->world.things, map, x, y);
    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 4096) {
        if (THING_GET_TYPE(thing) == THING_TYPE_EXPLOSION) {
            int index = (int)THING_GET_INDEX(thing);
            if (index >= 0 && index < s->world.things->explosionCount &&
                index < s->world.things->thingCounts[THING_TYPE_EXPLOSION] &&
                s->world.things->explosions[index].type ==
                    C050_EXPLOSION_FLUXCAGE) {
                ++count;
            }
        }
        thing = F0512_DUNGEON_GetThingNext_Compat(s->world.things, thing);
    }
    return safety > 4096 ? 0 : count;
}

static int dm1cf_live_cage_total(const M11_GameViewState *s)
{
    int count = 0;
    if (!s || !s->world.dungeon || !s->world.dungeon->maps ||
        !s->world.dungeon->tiles || !s->world.dungeon->tilesLoaded ||
        !s->world.things || !s->world.things->loaded ||
        !s->world.things->explosions) return 0;
    for (int map = 0; map < s->world.dungeon->header.mapCount; ++map) {
        const struct DungeonMapDesc_Compat *mapDesc =
            &s->world.dungeon->maps[map];
        for (int x = 0; x < mapDesc->width; ++x) {
            for (int y = 0; y < mapDesc->height; ++y) {
                count += dm1cf_live_cages_at(s, map, x, y);
            }
        }
    }
    return count;
}

/* The menu-started game keeps events in the physical slots of the original
 * EVENT pool, with free slots in between; older queues are packed. Both are
 * copied out once per check, since each pool lookup validates the pool. */
static struct TimelineEvent_Compat dm1cf_events[TIMELINE_QUEUE_STORAGE_CAPACITY];

static int dm1cf_collect_events(const M11_GameViewState *s)
{
    int count = 0;
    if (F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)) {
        struct DM1_Event_V1 source;
        for (int first = 0, slot = -1;
             count < TIMELINE_QUEUE_STORAGE_CAPACITY &&
                 F0732_TIMELINE_NativeNextSlot_Compat(&s->world.timeline,
                     first, &slot, &source, &dm1cf_events[count]);
             first = slot + 1) ++count;
        return count;
    }
    for (; count < s->world.timeline.count; ++count)
        dm1cf_events[count] = s->world.timeline.events[count];
    return count;
}

/* Require one exact original C15 -> C50 projection -> C24 ownership chain.
 * PROJEXPL F0224 publishes C24 with the C15 Thing in aux2 and its fingerprint
 * in aux3; F0828/F0829 and the orchestrator enforce that same binding. */
static int dm1cf_cage_ownership_valid(const M11_GameViewState *s)
{
    int cages = 0;
    int activeRuntime = 0;
    int removeEvents = 0;
    if (!s || !s->world.dungeon || !s->world.dungeon->maps ||
        !s->world.dungeon->tiles || !s->world.dungeon->tilesLoaded ||
        !s->world.things || !s->world.things->loaded ||
        !s->world.things->explosions ||
        !s->world.things->rawThingData[THING_TYPE_EXPLOSION] ||
        s->world.timeline.count < 0 ||
        s->world.timeline.count > TIMELINE_QUEUE_STORAGE_CAPACITY) return 0;
    const int eventCount = dm1cf_collect_events(s);

    /* F0224 stores its source C15 Thing and owner fingerprint in the C24
     * payload. Accept either Centered and Attack value, but require raw and
     * decoded values to agree, and require the runtime projection and C24 to
     * name that exact source record. */
    for (int map = 0; map < s->world.dungeon->header.mapCount; ++map) {
        const struct DungeonMapDesc_Compat *mapDesc =
            &s->world.dungeon->maps[map];
        for (int x = 0; x < mapDesc->width; ++x) {
            for (int y = 0; y < mapDesc->height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    s->world.dungeon, s->world.things, map, x, y);
                int sourceAt = 0;
                int runtimeAt = 0;
                int removeEventsAt = 0;
                int safety = 0;
                while (thing != THING_NONE && thing != THING_ENDOFLIST &&
                       safety++ < 4096) {
                    if (THING_GET_TYPE(thing) == THING_TYPE_EXPLOSION) {
                        int index = (int)THING_GET_INDEX(thing);
                        if (index >= 0 &&
                            index < s->world.things->explosionCount &&
                            index < s->world.things->thingCounts[
                                THING_TYPE_EXPLOSION] &&
                            s->world.things->explosions[index].type ==
                                C050_EXPLOSION_FLUXCAGE) {
                            const unsigned char *raw =
                                s->world.things->rawThingData[
                                    THING_TYPE_EXPLOSION] + index * 4;
                            const struct DungeonExplosion_Compat *source =
                                &s->world.things->explosions[index];
                            const uint32_t fingerprint =
                                dm1_v1_c24_fluxcage_owner_fingerprint_pc34(raw, 4u);
                            int sourceEvents = 0;
                            if ((unsigned short)(raw[0] |
                                    ((unsigned short)raw[1] << 8)) !=
                                    source->next ||
                                (raw[2] & 0x7fu) != source->type ||
                                ((raw[2] >> 7) & 1u) != source->centered ||
                                raw[3] != source->attack ||
                                fingerprint == 0u ||
                                dm1cavern_owners(s, thing) != 1) return 0;

                            for (int eidx = 0; eidx < eventCount;
                                 ++eidx) {
                                const struct TimelineEvent_Compat *event =
                                    &dm1cf_events[eidx];
                                const struct ExplosionInstance_Compat *live;
                                int slot;
                                if (event->kind !=
                                        TIMELINE_EVENT_REMOVE_FLUXCAGE ||
                                    event->fireAtTick < s->world.gameTick ||
                                    event->mapIndex != map ||
                                    event->mapX != x || event->mapY != y ||
                                    event->aux2 != (int)thing ||
                                    event->aux3 != (int)fingerprint ||
                                    event->aux1 != C050_EXPLOSION_FLUXCAGE ||
                                    event->aux4 != 0 || event->aux0 < 0 ||
                                    event->aux0 >= EXPLOSION_LIST_CAPACITY)
                                    continue;
                                slot = event->aux0;
                                live = &s->world.explosions.entries[slot];
                                if (!live->reserved0 || live->slotIndex != slot ||
                                    live->sourceC15Fingerprint != fingerprint ||
                                    live->sourceC25Priority != 0 ||
                                    live->explosionType !=
                                        C050_EXPLOSION_FLUXCAGE ||
                                    live->mapIndex != map || live->mapX != x ||
                                    live->mapY != y ||
                                    live->centered != source->centered ||
                                    live->attack != source->attack) return 0;
                                ++sourceEvents;
                            }
                            if (sourceEvents != 1) return 0;
                            ++sourceAt;
                            ++cages;
                        }
                    }
                    thing = F0512_DUNGEON_GetThingNext_Compat(
                        s->world.things, thing);
                }
                if (safety > 4096) return 0;
                for (int i = 0; i < EXPLOSION_LIST_CAPACITY; ++i) {
                    const struct ExplosionInstance_Compat *live =
                        &s->world.explosions.entries[i];
                    if (live->reserved0 && live->explosionType ==
                            C050_EXPLOSION_FLUXCAGE) {
                        if (live->slotIndex != i) return 0;
                        if (live->mapIndex == map && live->mapX == x &&
                            live->mapY == y) {
                            ++runtimeAt;
                            ++activeRuntime;
                        }
                    }
                }
                for (int eidx = 0; eidx < eventCount; ++eidx) {
                    const struct TimelineEvent_Compat *event =
                                    &dm1cf_events[eidx];
                    if (event->kind == TIMELINE_EVENT_REMOVE_FLUXCAGE &&
                        event->mapIndex == map && event->mapX == x &&
                        event->mapY == y) {
                        if (event->fireAtTick < s->world.gameTick) return 0;
                        ++removeEventsAt;
                        ++removeEvents;
                    }
                }
                if (sourceAt != runtimeAt || sourceAt != removeEventsAt)
                    return 0;
            }
        }
    }
    /* Count the entire pools as well: an orphan with invalid coordinates
     * is invisible to the per-square walk and must still fail validation. */
    int poolRuntime = 0, poolEvents = 0;
    for (int i = 0; i < EXPLOSION_LIST_CAPACITY; ++i)
        poolRuntime += s->world.explosions.entries[i].reserved0 &&
            s->world.explosions.entries[i].explosionType == C050_EXPLOSION_FLUXCAGE;
    for (int i = 0; i < eventCount; ++i) {
        poolEvents += dm1cf_events[i].kind == TIMELINE_EVENT_REMOVE_FLUXCAGE;
    }
    return cages == dm1cf_live_cage_total(s) &&
        activeRuntime == cages && removeEvents == cages &&
        poolRuntime == cages && poolEvents == cages;
}

static unsigned char *dm1cf_tile(M11_GameViewState *s, int map, int x, int y)
{
    if (!s || !s->world.dungeon || !s->world.dungeon->maps ||
        !s->world.dungeon->tiles || map < 0 ||
        map >= s->world.dungeon->header.mapCount || x < 0 || y < 0 ||
        x >= s->world.dungeon->maps[map].width ||
        y >= s->world.dungeon->maps[map].height) return NULL;
    return &s->world.dungeon->tiles[map].squareData[
        x * s->world.dungeon->maps[map].height + y];
}

static int dm1cf_escape_allowed(M11_GameViewState *s, int x, int y)
{
    unsigned char *tile = dm1cf_tile(s, 12, x, y);
    int type;
    if (!tile) return 0;
    type = (*tile >> 5) & 7;
    /* F0223/F0225 permit only these four destination classes. In
     * particular, open fake walls and stairs are not escape squares. */
    return type == DUNGEON_ELEMENT_CORRIDOR ||
        type == DUNGEON_ELEMENT_TELEPORTER || type == DUNGEON_ELEMENT_PIT ||
        type == DUNGEON_ELEMENT_DOOR;
}

static int dm1cf_staff_actor(const M11_GameViewState *s)
{
    int actor = -1;
    for (int h = 0; h < s->world.party.championCount; ++h) {
        const struct ChampionState_Compat *champion = &s->world.party.champions[h];
        if (champion->present && champion->hp.current &&
            (champion->inventory[CHAMPION_SLOT_ACTION_HAND] & 0x3fffu) == 0x1450u) {
            if (actor >= 0) return -1;
            actor = h;
        }
    }
    return actor;
}

static int dm1cf_face_actor_ui(M11_GameViewState *s, unsigned char *fb, int direction)
{
    int actor = dm1cf_staff_actor(s);
    if (actor < 0 || !dm1fd_face_with_test_refill(s, direction)) return 0;
    if (s->world.party.champions[actor].direction != direction) {
        /* CLIKCHAM.C F0368 aligns a newly selected leader with the party.
         * Select another live name first so an already-selected actor does
         * not take the source early-return path without changing direction. */
        int other = -1, x, y, w, h;
        for (int i = 0; i < s->world.party.championCount; ++i)
            if (i != actor && s->world.party.champions[i].present &&
                s->world.party.champions[i].hp.current) { other = i; break; }
        if (other < 0 ||
            !M11_GameView_GetV1StatusNameZone(other, &x, &y, &w, &h) ||
            !dm1heal_click(s, fb, x + w / 2, y + h / 2) ||
            s->world.party.activeChampionIndex != other ||
            !M11_GameView_GetV1StatusNameZone(actor, &x, &y, &w, &h) ||
            !dm1heal_click(s, fb, x + w / 2, y + h / 2) ||
            s->world.party.activeChampionIndex != actor) return 0;
    }
    return s->world.party.direction == direction &&
        s->world.party.champions[actor].direction == direction;
}

static int dm1cf_approach_target_ui(M11_GameViewState *s, unsigned char *fb,
                                    int tx, int ty, int avoidX, int avoidY,
                                    int *outFace)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    int tried = 0;
    for (int attempt = 0; attempt < 4; ++attempt) {
        int best = -1, distance = 100000;
        for (int d = 0; d < 4; ++d) {
            int x = tx + dx[d], y = ty + dy[d];
            unsigned char *tile = dm1cf_tile(s, 12, x, y);
            if ((tried & (1 << d)) || !tile ||
                (x == avoidX && y == avoidY)) continue;
            int type = (*tile >> 5) & 7;
            if (type != DUNGEON_ELEMENT_CORRIDOR &&
                !(type == DUNGEON_ELEMENT_FAKEWALL && (*tile & 4u))) continue;
            int score = abs(x - s->world.party.mapX) + abs(y - s->world.party.mapY);
            if (score < distance) { best = d; distance = score; }
        }
        if (best < 0) break;
        tried |= 1 << best;
        int x = tx + dx[best], y = ty + dy[best], face = (best + 2) & 3;
        if (getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
            /* Play without help: no fights with his demons. Take a few
             * steps round them, then look where he is now. */
            int arrived;
            dm1fd_evade_steps = 4;
            arrived = dm1fd_evade(s, 12, x, y, 2);
            dm1fd_evade_steps = 256;
            if (!arrived) return 0;
        } else
        if (!dm1fd_walk_with_native_route_combat(s, fb, 12, x, y)) continue;
        if (s->world.party.mapIndex != 12 || s->world.party.mapX != x ||
            s->world.party.mapY != y || !dm1cf_face_actor_ui(s, fb, face)) continue;
        *outFace = face;
        return 1;
    }
    return 0;
}

static int dm1cf_cage_action(M11_GameViewState *s, unsigned char *fb,
                             int actionIndex)
{
    int x, y, w, h, row = -1, actor;
    unsigned char actions[3] = {255,255,255};
    if (!s || !fb || (actionIndex != 35 && actionIndex != 43) ||
        (actor = dm1cf_staff_actor(s)) < 0) return 0;
    for (int wait = 0; wait < 256 && s->actionDisabledTicks[actor]; ++wait)
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    unsigned short cursor = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if (s->inventoryPanelActive ||
        (cursor != THING_NONE && cursor != THING_ENDOFLIST) ||
        !dm1cf_face_actor_ui(s, fb, s->world.party.direction) ||
        s->actionDisabledTicks[actor] ||
        !M11_GameView_GetV1ActionIconCellZone(actor, &x, &y, &w, &h) ||
        !dm1heal_click(s, fb, x + w / 2, y + h / 2) ||
        M11_GameView_GetActingChampionOrdinal(s) != (unsigned)actor + 1u ||
        !M11_GameView_GetActingActionIndices(s, actions)) return 0;
    for (int i = 0; i < 3; ++i) if (actions[i] == actionIndex) row = i;
    fprintf(stderr, "CHAOS_ACTION hero%d rows%u/%u/%u requested%d row%d dirs%d/%d tick%u\n",
        actor, actions[0], actions[1], actions[2], actionIndex, row,
        s->world.party.champions[actor].direction, s->world.party.direction,
        s->world.gameTick);
    return row >= 0 && M11_GameView_GetV1ActionMenuRowZone(row, &x, &y, &w, &h) &&
        dm1heal_click(s, fb, x + w / 2, y + h / 2);
}

static int dm1cf_equip_complete_staff_ui(M11_GameViewState *s,
                                         unsigned char *fb)
{
    const unsigned short staff = 0x1450u;
    int hero = -1, slot = -1;
    unsigned short held;
    if (!s || !fb || dm1cavern_owners(s, staff) != 1 ||
        !dm1fd_inventory_has_thing(s, staff) ||
        dm1_v1_dungeon_get_object_type_pc34(s->world.things, staff) != 28)
        return 0;
    for (int h = 0; h < s->world.party.championCount; ++h)
        for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i)
            if ((s->world.party.champions[h].inventory[i] & 0x3fffu) == staff) {
                if (hero >= 0) return 0;
                hero = h;
                slot = i;
            }
    if (hero < 0) return 0;
    held = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if (held != THING_NONE && held != THING_ENDOFLIST &&
        !dm1dragon_amalgam_store_cursor(s, fb)) return 0;
    if ((s->world.party.champions[hero].inventory[CHAMPION_SLOT_ACTION_HAND] &
         0x3fffu) != staff) {
        if (!dm1heal_open_inventory(s, fb, hero) ||
            !dm1heal_click_slot(s, fb, slot) ||
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) != staff ||
            !dm1heal_click_slot(s, fb, CHAMPION_SLOT_ACTION_HAND) ||
            (s->world.party.champions[hero].inventory[CHAMPION_SLOT_ACTION_HAND] &
             0x3fffu) != staff ||
            !dm1heal_close_inventory(s, fb, hero)) return 0;
        held = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
        if (held != THING_NONE && held != THING_ENDOFLIST &&
            !dm1dragon_amalgam_store_cursor(s, fb)) return 0;
    }
    if (s->inventoryPanelActive &&
        !dm1heal_close_inventory(s, fb, s->dm1InventoryChampionOrdinal - 1)) return 0;
    return !s->inventoryPanelActive && dm1cavern_owners(s, staff) == 1 &&
        dm1fd_inventory_has_thing(s, staff) &&
        (s->world.party.champions[hero].inventory[CHAMPION_SLOT_ACTION_HAND] &
         0x3fffu) == staff;
}

static int dm1cf_drive_f0446_draw_clock(M11_GameViewState *s,
                                         unsigned char *fb)
{
    if (!s || !fb || s->dm1Pc34F0446Phase != 1) return 0;
    Uint64 start = SDL_GetTicks(), previous = start;
    while ((s->dm1Pc34F0446Phase == 1 || s->dm1Pc34F0446Phase == 2) &&
           SDL_GetTicks() - start < 120000u) {
        if (s->dm1Pc34F0446Phase == 1) {
            int before = s->dm1Pc34F0445DrawCount;
            M11_GameView_Draw(s, fb, 320, 200);
            if (s->dm1Pc34F0445DrawCount != before + 1 ||
                s->dm1Pc34F0446Phase != 2) return 0;
        }
        SDL_Delay(1u);
        Uint64 now = SDL_GetTicks();
        (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(s, (uint32_t)(now - previous));
        previous = now;
        if (s->dm1Pc34F0446Phase < 0) return 0;
    }
    return s->dm1Pc34F0446Phase == 3 &&
        M11_GameView_GetEndgameFinalHandoffReady(s) &&
        M11_GameView_GetEndgameFinalPresentationReady(s) &&
        s->dm1Pc34F0445DrawCount > 0 && s->dm1Pc34F0445SoundFlushCount > 0;
}

/* The shared main-loop owner runs the authenticated END animation after the
 * actual FUSE draw/clock handoff. Only a completed phase4 can pass. */
static int dm1cf_axe_uniquely_owned(M11_GameViewState *s)
{
    if (!s || dm1cavern_owners(s, 0x141eu) != 1) return 0;
    return 1; /* carried, on a floor, or with the Giggler that stole it */
}

static int dm1_pc34_chaos_fuse_real(M11_GameViewState *s, unsigned char *fb)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    int chaosX, chaosY;
    if (!s || !fb || s->world.party.mapIndex != 12 ||
        s->world.party.mapX != 6 || s->world.party.mapY != 11 ||
        s->world.party.direction != 3 || !dm1iron_party_alive(s) ||
        !dm1fd_inventory_has_thing(s, 0x9450u) ||
        dm1cavern_owners(s, 0x9450u) != 1 ||
        !dm1cf_axe_uniquely_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1 ||
        !dm1cf_live_chaos(s, &chaosX, &chaosY))
        return dm1cf_failed(s, __func__, __LINE__, "entry guards rejected; no state was changed");

    fprintf(stderr,
        "CHAOS_FUSE_START verified map12:6,11,d3 tick%u C23 at%d,%d HP%u completeStaff/Axe owners1; guide small-room candidate local18,1 tiles %02x/%02x/%02x/%02x/%02x\n",
        s->world.gameTick, chaosX, chaosY, s->world.things->groups[95].health[0],
        dm1cf_tile(s,12,18,1) ? *dm1cf_tile(s,12,18,1) : 0xff,
        dm1cf_tile(s,12,18,0) ? *dm1cf_tile(s,12,18,0) : 0xff,
        dm1cf_tile(s,12,19,1) ? *dm1cf_tile(s,12,19,1) : 0xff,
        dm1cf_tile(s,12,18,2) ? *dm1cf_tile(s,12,18,2) : 0xff,
        dm1cf_tile(s,12,17,1) ? *dm1cf_tile(s,12,17,1) : 0xff);

    if (!dm1cf_equip_complete_staff_ui(s, fb) ||
        !dm1cf_live_chaos(s, &chaosX, &chaosY) ||
        !dm1iron_party_alive(s) || dm1cavern_owners(s, 0x9450u) != 1 ||
        !dm1cf_axe_uniquely_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1)
        return dm1cf_failed(s, __func__, __LINE__, "real inventory UI could not equip the carried complete staff");

    /* Follow the actual C23 and replan after every movement/action. F0224
     * may schedule Danger when the third cage is placed, so no planned
     * square or earlier cage count survives into the next iteration. */
    int fused = 0;
    uint32_t lastPlanTick = s->world.gameTick + 1u;
    uint32_t nextSave = 0;
    const int plans = getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") ? 16384 : 1024;
    for (int attempt = 0; attempt < plans && !fused; ++attempt) {
        /* Play without help: save, heal and sleep while he is away. */
        if (getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
            if (s->world.gameTick >= nextSave) {
                nextSave = s->world.gameTick + 30u;
                (void)dm1retry_checkpoint(s, "before Lord Chaos", 5, 3);
            }
            if (dm1m4_nearest_group(s, 12, s->world.party.mapX,
                                    s->world.party.mapY) >= 4) {
                dm1fd_heal_hurt(s, fb);
                if (dm1fd_weary(s)) (void)dm1_rest_while_safe(s, 12);
            }
        }
        /* No way to the missing side: wait for him to move or for a cage
         * to expire, as a player must. */
        if (s->world.gameTick == lastPlanTick && !dm1fd_test_refill_idle_tick(s))
            return dm1cf_failed(s, __func__, __LINE__, "native wait for a new cage plan failed");
        lastPlanTick = s->world.gameTick;
        if (!dm1cf_live_chaos(s, &chaosX, &chaosY) ||
            !dm1iron_party_alive(s) || !dm1cf_cage_ownership_valid(s))
            return dm1cf_failed(s, __func__, __LINE__, "live encounter ownership failed");
        int missing = 0, targetDir = -1, distance = 100000;
        for (int d = 0; d < 4; ++d) {
            int tx = chaosX + dx[d], ty = chaosY + dy[d];
            if (!dm1cf_escape_allowed(s, tx, ty) ||
                dm1cf_live_cages_at(s, 12, tx, ty)) continue;
            ++missing;
            int score = abs(tx - s->world.party.mapX) + abs(ty - s->world.party.mapY);
            if (score < distance) { targetDir = d; distance = score; }
        }
        fprintf(stderr,
            "CHAOS_REPLAN attempt%d C23=%d,%d missing%d cages%d party%d,%d tick%u\n",
            attempt, chaosX, chaosY, missing, dm1cf_live_cage_total(s),
            s->world.party.mapX, s->world.party.mapY, s->world.gameTick);
        int observedX = chaosX, observedY = chaosY, face = -1;
        if (!missing) {
            if (!dm1cf_approach_target_ui(s, fb, chaosX, chaosY,
                    chaosX, chaosY, &face)) continue;
            if (!dm1cf_live_chaos(s, &chaosX, &chaosY) ||
                chaosX != observedX || chaosY != observedY) continue;
            /* Waiting for the actual action cooldown can change C23 or
             * expire a cage. Re-read all four neighbors after that wait. */
            int actor = dm1cf_staff_actor(s);
            if (actor < 0) return 0;
            for (int wait = 0; wait < 256 && s->actionDisabledTicks[actor]; ++wait)
                if (!dm1fd_test_refill_idle_tick(s)) return 0;
            if (!dm1cf_live_chaos(s, &chaosX, &chaosY) ||
                s->world.party.mapX + dx[face] != chaosX ||
                s->world.party.mapY + dy[face] != chaosY) continue;
            int uncovered = 0;
            for (int d = 0; d < 4; ++d)
                uncovered += dm1cf_escape_allowed(s, chaosX + dx[d], chaosY + dy[d]) &&
                    !dm1cf_live_cages_at(s, 12, chaosX + dx[d], chaosY + dy[d]);
            if (uncovered) continue;
            if (!dm1cf_face_actor_ui(s, fb, face) || !dm1cf_cage_action(s, fb, 43))
                return dm1cf_failed(s, __func__, __LINE__, "rendered Fuse action failed");
            fused = M11_GameView_IsGameWon(s) && (s->dm1Pc34F0446Phase == 1 ||
                !dm1_v1_f0446_source_program_admitted_pc34(s->bootAssetMd5));
            if (!fused) continue;
        } else {
            int tx = chaosX + dx[targetDir], ty = chaosY + dy[targetDir];
            if (!dm1cf_approach_target_ui(s, fb, tx, ty, chaosX, chaosY, &face)) continue;
            if (!dm1cf_live_chaos(s, &chaosX, &chaosY) ||
                chaosX != observedX || chaosY != observedY) continue;
            if (dm1cf_live_cages_at(s, 12, tx, ty)) continue;
            if (!dm1cf_face_actor_ui(s, fb, face) || !dm1cf_cage_action(s, fb, 35) ||
                dm1cf_live_cages_at(s, 12, tx, ty) != 1 ||
                !dm1cf_cage_ownership_valid(s))
                return dm1cf_failed(s, __func__, __LINE__, "actual Fluxcage ownership failed after action");
            fprintf(stderr, "CHAOS_CAGE actual12:%d,%d tick%u\n", tx, ty, s->world.gameTick);
        }
        if (!dm1iron_party_alive(s) || dm1cavern_owners(s, 0x9450u) != 1 ||
            !dm1fd_inventory_has_thing(s, 0x9450u) || dm1cavern_owners(s, 0x141eu) != 1)
            return dm1cf_failed(s, __func__, __LINE__, "encounter lost party or carried equipment");
    }
    if (!fused)
        return dm1cf_failed(s, __func__, __LINE__, "bounded native cage pursuit did not produce Fuse");

    if (!dm1_v1_f0446_source_program_admitted_pc34(s->bootAssetMd5)) {
        /* One call is one VBlank: 43 steps, four texts and the last wait. */
        int blanks = 0;
        while (s->csbLossPhase != M11_DM1_WIN_PAGE && blanks++ < 20000) {
            M11_GameView_Draw(s, fb, 320, 200);
            (void)M11_GameView_AdvanceIdleTick(s);
        }
        if (s->csbLossPhase != M11_DM1_WIN_PAGE)
            return dm1cf_failed(s, __func__, __LINE__, "the champion page did not follow Fuse");
        fprintf(stderr, "PASS CHAOS_FUSE native no-escape on another edition tick%u\n",
            s->world.gameTick);
        return 1;
    }
    if (!dm1cf_drive_f0446_draw_clock(s,fb))
        return dm1cf_failed(s, __func__, __LINE__, "native F0446 draw/clock handoff failed before authenticated END playback");
    int ownsRenderer = !M11_Render_IsInitialized();
    if (ownsRenderer && M11_Render_InitWithWindowMode(
            640, 400, M11_SCALE_2X, M11_WINDOW_MODE_WINDOWED) != M11_RENDER_OK)
        return dm1cf_failed(s, __func__, __LINE__, "END renderer initialization failed");
    int ending = M11_PlayDm1Pc34NativeEnd(s, NULL, 1);
    int complete = ending == 1 && s->dm1Pc34F0446Phase == 4;
    if (ownsRenderer) M11_Render_Shutdown();
    if (!complete)
        return dm1cf_failed(s, __func__, __LINE__, "authenticated END playback did not reach phase4");
    fprintf(stderr, "PASS CHAOS_FUSE native no-escape, F0446 and full authenticated END phase4 tick%u\n",
        s->world.gameTick);
    return 1;
}

#endif
