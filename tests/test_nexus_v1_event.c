#include "nexus_v1_game.h"
#include "nexus_v1_saturn_cursor.h"
#include "nexus_v1_movement.h"
#include "asset_find_by_hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures;

static int load_retail_dm_bin(uint8_t **out_data, int *out_size) {
    const char *root = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    const char *home = getenv("HOME");
    char path[512];
    FILE *f;
    long size;
    uint8_t *data;

    if (!root || !root[0]) {
        if (!home || !home[0]) return 0;
        root = home;
        snprintf(path, sizeof(path), "%s/.firestaff/data/nexus/DM.BIN", root);
    } else {
        snprintf(path, sizeof(path), "%s/DM.BIN", root);
    }
    f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return 0; }
    size = ftell(f);
    if (size <= 0 || size > 1024L * 1024L || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return 0;
    }
    data = (uint8_t *)malloc((size_t)size);
    if (!data || fread(data, 1, (size_t)size, f) != (size_t)size) {
        free(data);
        fclose(f);
        return 0;
    }
    fclose(f);
    if (!asset_file_matches_md5(path,
                                "e88d60859f65f08fa622e1992b02280f")) {
        free(data);
        return -1;
    }
    *out_data = data;
    *out_size = (int)size;
    return 1;
}

static void expect(int cond, const char *msg) {
    if (!cond) { fprintf(stderr, "FAIL: %s\n", msg); ++g_failures; }
}

int main(void) {
    Nexus_V1_GameState state;
    Nexus_Event ev;
    uint8_t *retail_dm_bin = NULL;
    int retail_dm_bin_size = 0;
    int retail_event_count = 0;

    nexus_v1_game_init(&state, "/tmp/test");

    {
        Nexus_V1_SaturnEventQueue *queue = &state.saturn_events;
        Nexus_V1_SaturnEvent event = {NEXUS_EV_MOUSE_CLICK, -7, 42};
        Nexus_V1_SaturnEvent out = {0, 0, 0};
        Nexus_V1_SaturnEventQueue saved;
        int i;
        expect(nexus_v1_saturn_event_pop(queue, &out) == 0,
               "initial queue is empty");
        for (i = 0; i < NEXUS_V1_SATURN_EVENT_CAPACITY; ++i) {
            event.argument1 = i;
            expect(nexus_v1_saturn_event_push(queue, event) == 1,
                   "queue accepts record");
        }
        saved = *queue;
        expect(nexus_v1_saturn_event_push(queue, event) == 0 &&
               memcmp(queue, &saved, sizeof(saved)) == 0,
               "full queue is unchanged");
        for (i = 0; i < 3; ++i) {
            expect(nexus_v1_saturn_event_pop(queue, &out) == 1 &&
                   out.id == NEXUS_EV_MOUSE_CLICK &&
                   out.argument1 == i && out.argument2 == 42,
                   "queue preserves FIFO records");
        }
        event.id = NEXUS_EV_SELECT_3DVIEW;
        event.argument1 = 99;
        expect(nexus_v1_saturn_event_push(queue, event) == 1,
               "queue wraps to a freed slot");
        for (i = 3; i < NEXUS_V1_SATURN_EVENT_CAPACITY; ++i) {
            expect(nexus_v1_saturn_event_pop(queue, &out) == 1 &&
                   out.argument1 == i, "wrapped queue preserves order");
        }
        expect(nexus_v1_saturn_event_pop(queue, &out) == 1 &&
               out.id == NEXUS_EV_SELECT_3DVIEW && out.argument1 == 99,
               "wrapped record is last");
        expect(nexus_v1_saturn_event_push(queue, event) == 1 &&
               nexus_v1_saturn_event_pop(queue, NULL) == 1 &&
               nexus_v1_saturn_event_pop(queue, NULL) == 0,
               "discard and empty queue");
        queue->count = 9;
        saved = *queue;
        expect(nexus_v1_saturn_event_push(queue, event) == -1 &&
               nexus_v1_saturn_event_pop(queue, &out) == -1 &&
               memcmp(queue, &saved, sizeof(saved)) == 0,
               "invalid count is rejected without mutation");
        queue->count = 0;
        queue->read_cursor = 8;
        expect(nexus_v1_saturn_event_push(queue, event) == -1 &&
               nexus_v1_saturn_event_pop(queue, &out) == -1 &&
               nexus_v1_saturn_event_push(NULL, event) == -1,
               "invalid cursor and null queue are rejected");
    }

    /* Event names match DM.BIN string table */
    expect(strcmp(nexus_v1_event_name(NEXUS_EV_NO_EVENT), "EV_NO_EVENT") == 0,
           "EV_NO_EVENT name");
    expect(strcmp(nexus_v1_event_name(NEXUS_EV_GO_FORWARD), "EV_GO_FORWARD") == 0,
           "EV_GO_FORWARD name");
    expect(strcmp(nexus_v1_event_name(NEXUS_EV_CONFIG), "EV_CONFIG") == 0,
           "EV_CONFIG name (last event)");
    expect(strcmp(nexus_v1_event_name(NEXUS_EV_COUNT), "EV_UNKNOWN") == 0,
           "out-of-range returns EV_UNKNOWN");

    /* Event count matches DM.BIN (61 events) */
    expect(NEXUS_EV_COUNT == 61, "61 event types from DM.BIN");

    {
        int retail_load_status =
            load_retail_dm_bin(&retail_dm_bin, &retail_dm_bin_size);
        if (retail_load_status > 0) {
        expect(nexus_v1_event_table_receipt(
                   retail_dm_bin, retail_dm_bin_size, &retail_event_count),
               "retail DM.BIN event-name pool receipt");
        expect(retail_event_count == 61,
               "retail DM.BIN event-name pool has 61 names");
        {
            static const struct { int id; uint32_t target; } routes[] = {
                {18, 0x890}, {19, 0x868}, {32, 0x822},
                {44, 0x8c0}, {46, 0xb5c}
            };
            size_t i;
            uint32_t target = 0;
            for (i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
                expect(nexus_v1_saturn_event_route(
                           retail_dm_bin, (size_t)retail_dm_bin_size,
                           routes[i].id, &target) &&
                       target == routes[i].target,
                       "retail relative event case target");
            }
            expect(!nexus_v1_saturn_event_route(
                       retail_dm_bin, (size_t)retail_dm_bin_size, 1, &target) &&
                   !nexus_v1_saturn_event_route(
                       retail_dm_bin, (size_t)retail_dm_bin_size, 61, &target) &&
                   !nexus_v1_saturn_event_route(retail_dm_bin, 0x329, 18, &target),
                   "out-of-range event routes are rejected");
            retail_dm_bin[0x298] ^= 1;
            expect(!nexus_v1_saturn_event_route(
                       retail_dm_bin, (size_t)retail_dm_bin_size, 18, &target),
                   "changed dispatcher instruction is rejected");
            retail_dm_bin[0x298] ^= 1;
        }
        {
            Nexus_V1_SaturnCursorTable table;
            Nexus_V1_SaturnCursor cursor = {160 * 65536, 112 * 65536};
            Nexus_V1_SaturnCursorBounds bounds = {0, 0, 313 * 65536, 219 * 65536};
            int clipped = -1;
            expect(nexus_v1_saturn_cursor_bind(&table, retail_dm_bin,
                                               (size_t)retail_dm_bin_size),
                   "bind retail cursor directions");
            expect(nexus_v1_saturn_cursor_step(&table, 8, 2 * 65536,
                       &bounds, &cursor, &clipped) && cursor.x == 162 * 65536 &&
                       cursor.y == 112 * 65536 && clipped == 0,
                   "retail cursor moves right");
            expect(nexus_v1_saturn_cursor_step(&table, 2, 2 * 65536,
                       &bounds, &cursor, &clipped) && cursor.y == 114 * 65536,
                   "retail cursor moves down");
            cursor.x = bounds.max_x;
            expect(nexus_v1_saturn_cursor_step(&table, 8, 2 * 65536,
                       &bounds, &cursor, &clipped) && cursor.x == bounds.max_x &&
                       clipped == 1, "horizontal clamp sets flag");
            cursor.y = bounds.max_y;
            expect(nexus_v1_saturn_cursor_step(&table, 2, 2 * 65536,
                       &bounds, &cursor, &clipped) && cursor.y == bounds.max_y &&
                       clipped == 0, "vertical clamp leaves horizontal flag clear");
            cursor.x = 160 * 65536;
            cursor.y = 112 * 65536;
            expect(nexus_v1_saturn_cursor_mouse_step(&table, 20, -12, &bounds,
                       &cursor, &clipped) && cursor.x == 180 * 65536 &&
                       cursor.y == 100 * 65536 && clipped == 0,
                   "retail mouse signed relative deltas");
            expect(nexus_v1_saturn_cursor_mouse_step(&table, -8, 4, &bounds,
                       &cursor, &clipped) && cursor.x == 172 * 65536 &&
                       cursor.y == 104 * 65536 && clipped == 0,
                   "retail mouse negative horizontal delta");
            cursor.x = bounds.max_x;
            expect(nexus_v1_saturn_cursor_mouse_step(&table, 20, 0, &bounds,
                       &cursor, &clipped) && cursor.x == bounds.max_x && clipped == 1,
                   "retail mouse horizontal clipping");
            expect(!nexus_v1_saturn_cursor_mouse_step(NULL, 0, 0, &bounds,
                       &cursor, &clipped), "unbound mouse path rejected");
            expect(!nexus_v1_saturn_cursor_step(&table, 16, 0, &bounds,
                                                &cursor, &clipped),
                   "invalid cursor direction rejected");
            expect(!nexus_v1_saturn_cursor_bind(&table, retail_dm_bin, 0x387fb) &&
                   !table.bound, "truncated cursor table rejected");
        }
        free(retail_dm_bin);
        } else if (retail_load_status == 0) {
            puts("note: retail DM.BIN absent; event-name receipt skipped");
        } else {
            expect(0, "retail DM.BIN matches authenticated European source");
        }
    }

    /* Event names are available, but dispatch is capture-gated. */
    memset(&ev, 0, sizeof(ev));
    ev.type = NEXUS_EV_GO_FORWARD;
    state.tick_count = 0;
    expect(nexus_v1_event_dispatch(&state, &ev) ==
               NEXUS_V1_EVENT_DISPATCH_UNBOUND,
           "forward remains unbound");
    expect(state.tick_count == 0, "unbound forward does not advance tick");

    ev.type = NEXUS_EV_TURN_LEFT;
    expect(nexus_v1_event_dispatch(&state, &ev) ==
               NEXUS_V1_EVENT_DISPATCH_UNBOUND,
           "turn remains unbound");
    expect(state.tick_count == 0, "unbound turn does not advance tick");

    /* No-event returns 0 */
    ev.type = NEXUS_EV_NO_EVENT;
    expect(nexus_v1_event_dispatch(&state, &ev) ==
               NEXUS_V1_EVENT_DISPATCH_UNBOUND,
           "no-event remains unbound");

    /* Null safety */
    expect(nexus_v1_event_dispatch(NULL, &ev) == -1, "null state returns -1");
    expect(nexus_v1_event_dispatch(&state, NULL) == -1, "null event returns -1");

    /* Inventory/spell events remain unbound. */
    ev.type = NEXUS_EV_INVENTORY;
    expect(nexus_v1_event_dispatch(&state, &ev) ==
               NEXUS_V1_EVENT_DISPATCH_UNBOUND,
           "inventory remains unbound");
    ev.type = NEXUS_EV_DO_SPELL;
    expect(nexus_v1_event_dispatch(&state, &ev) ==
               NEXUS_V1_EVENT_DISPATCH_UNBOUND,
           "spell remains unbound");

    /* No event→command mapping is admitted without Saturn capture. */
    expect(nexus_v1_event_to_command(NEXUS_EV_GO_FORWARD) == NEXUS_CMD_NONE,
           "forward remains unmapped");
    expect(nexus_v1_event_to_command(NEXUS_EV_DO_SPELL) == NEXUS_CMD_NONE,
           "spell remains unmapped");
    expect(nexus_v1_event_to_command(NEXUS_EV_GO_MAP) == NEXUS_CMD_NONE,
           "map remains unmapped");

    /* Additional dispatched events */
    ev.type = NEXUS_EV_GO_MAP;
    expect(nexus_v1_event_dispatch(&state, &ev) ==
               NEXUS_V1_EVENT_DISPATCH_UNBOUND,
           "map event remains unbound");
    ev.type = NEXUS_EV_CANCEL;
    expect(nexus_v1_event_dispatch(&state, &ev) ==
               NEXUS_V1_EVENT_DISPATCH_UNBOUND,
           "cancel event remains unbound");
    ev.type = NEXUS_EV_SET_LEAD;
    expect(nexus_v1_event_dispatch(&state, &ev) ==
               NEXUS_V1_EVENT_DISPATCH_UNBOUND,
           "set_lead event remains unbound");

    if (g_failures) {
        fprintf(stderr, "test_nexus_v1_event: %d failure(s)\n", g_failures);
        return 1;
    }
    puts("ok: Nexus 61 event-name receipts remain capture-gated");
    return 0;
}
