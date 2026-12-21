#include "nexus_v1_saturn_event.h"
#include "nexus_v1_game.h"

static int queue_valid(const Nexus_V1_SaturnEventQueue *queue) {
    return queue && queue->read_cursor < NEXUS_V1_SATURN_EVENT_CAPACITY &&
           queue->count <= NEXUS_V1_SATURN_EVENT_CAPACITY;
}

int nexus_v1_saturn_event_push(Nexus_V1_SaturnEventQueue *queue,
                               Nexus_V1_SaturnEvent event) {
    uint32_t index;
    if (!queue_valid(queue)) return -1;
    if (queue->count == NEXUS_V1_SATURN_EVENT_CAPACITY) return 0;
    index = (queue->read_cursor + queue->count) %
            NEXUS_V1_SATURN_EVENT_CAPACITY;
    ++queue->count;
    queue->records[index] = event;
    return 1;
}

int nexus_v1_saturn_event_pop(Nexus_V1_SaturnEventQueue *queue,
                              Nexus_V1_SaturnEvent *output) {
    if (!queue_valid(queue)) return -1;
    if (!queue->count) return 0;
    if (output) *output = queue->records[queue->read_cursor];
    --queue->count;
    queue->read_cursor = (queue->read_cursor + 1) %
                         NEXUS_V1_SATURN_EVENT_CAPACITY;
    return 1;
}

int nexus_v1_saturn_magic_open(Nexus_V1_SaturnEventQueue *queue,
                                uint16_t previous_pad, uint16_t current_pad) {
    const uint16_t y_mask = 0x0020U;
    const Nexus_V1_SaturnEvent event = {NEXUS_EV_GO_SPELL, 0, 0};
    if (!queue_valid(queue)) return -1;
    if (!(previous_pad & y_mask) || (current_pad & y_mask)) return 0;
    return nexus_v1_saturn_event_push(queue, event);
}

int nexus_v1_saturn_magic_window_callback(Nexus_V1_SaturnEventQueue *queue, int *queued) {
    const Nexus_V1_SaturnEvent event = {NEXUS_EV_GO_SPELL, 1, 0};
    int result;
    if (!queued) return -1;
    result = nexus_v1_saturn_event_push(queue, event);
    if (result < 0) return -1;
    *queued = result;
    /* 0602a104 returns one independently of the queue result. */
    return 1;
}

Nexus_V1_MagicDispatch nexus_v1_saturn_magic_dispatch(
    const Nexus_V1_SaturnEvent *event, uint16_t enable_word, uint32_t active) {
    /* DM.BIN 0x75e tests the word at 0x06080090 and the long at
     * 0x06079ae8. Its two calls resolve to 0x0602a106 and 0x0602a1cc. */
    if (!event) return NEXUS_V1_MAGIC_DISPATCH_INVALID;
    if (event->id != NEXUS_EV_GO_SPELL || !enable_word)
        return NEXUS_V1_MAGIC_DISPATCH_IGNORE;
    return active ? NEXUS_V1_MAGIC_DISPATCH_EXIT : NEXUS_V1_MAGIC_DISPATCH_ENTER;
}

int nexus_v1_saturn_magic_window_apply(
    Nexus_V1_MagicWindowState *state, const Nexus_V1_SaturnEvent *event,
    uint16_t enable_word, uint32_t entry_object, uint32_t exit_auxiliary) {
    Nexus_V1_MagicWindowState next;
    Nexus_V1_MagicDispatch action;
    if (!state || !event) return -1;
    action = nexus_v1_saturn_magic_dispatch(event, enable_word, state->active);
    if (action == NEXUS_V1_MAGIC_DISPATCH_IGNORE) return 0;
    if (action == NEXUS_V1_MAGIC_DISPATCH_ENTER && !entry_object) return -1;
    next = *state;
    next.saved_mode = state->mode;
    if (action == NEXUS_V1_MAGIC_DISPATCH_ENTER) {
        next.mode = 2;
        next.flags |= 0xc0U;
        next.object_address = entry_object;
        next.active = 1;
    } else {
        next.mode = state->saved_mode;
        next.flags &= ~UINT32_C(0x80);
        if (exit_auxiliary) next.flags |= 0xa6U;
        next.flags |= 0x40U;
        next.active = 0;
        next.object_address = 0;
    }
    *state = next;
    return 1;
}

static uint32_t magic_ram_long(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static void magic_ram_put_long(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}

int nexus_v1_saturn_magic_window_apply_ram(uint8_t *high, size_t size, int verified,
    const Nexus_V1_SaturnEvent *event, uint32_t entry_object) {
    Nexus_V1_MagicWindowState state;
    uint16_t enable;
    int result;
    if (!high || size != 0x100000U || verified != 1 || !event) return -1;
    enable = (uint16_t)(((uint16_t)high[0x80090] << 8) | high[0x80091]);
    state.mode = magic_ram_long(high + 0x798dc);
    state.flags = magic_ram_long(high + 0x798e0);
    state.saved_mode = magic_ram_long(high + 0x79b18);
    state.object_address = magic_ram_long(high + 0x79afc);
    state.active = magic_ram_long(high + 0x79ae8);
    result = nexus_v1_saturn_magic_window_apply(&state, event, enable,
        entry_object, magic_ram_long(high + 0x7985c));
    if (result != 1) return result;
    magic_ram_put_long(high + 0x798dc, state.mode);
    magic_ram_put_long(high + 0x798e0, state.flags);
    magic_ram_put_long(high + 0x79b18, state.saved_mode);
    magic_ram_put_long(high + 0x79afc, state.object_address);
    magic_ram_put_long(high + 0x79ae8, state.active);
    return 1;
}

int nexus_v1_saturn_magic_dispatch_ram(uint8_t *high, size_t size, int verified,
    const Nexus_V1_SaturnEvent *event, uint32_t context_address, uint32_t entry_object) {
    static const size_t globals[] = {0x798dc, 0x798e0, 0x79b18, 0x79afc, 0x79ae8, 0x7985c};
    size_t flag, object = 0, i;
    uint32_t active;
    uint16_t enable;
    Nexus_V1_MagicDispatch action;
    int result;
    if (!high || size != 0x100000U || verified != 1 || !event ||
        context_address < 0x06000000U || context_address > 0x060ffffcU) return -1;
    flag = (size_t)(context_address - 0x06000000U) + 3U;
    for (i = 0; i < sizeof(globals) / sizeof(globals[0]); ++i)
        if (flag >= globals[i] && flag < globals[i] + 4U) return -1;
    if (flag == 0x80090U || flag == 0x80091U) return -1;
    active = magic_ram_long(high + 0x79ae8);
    enable = (uint16_t)(((uint16_t)high[0x80090] << 8) | high[0x80091]);
    action = nexus_v1_saturn_magic_dispatch(event, enable, active);
    if (action == NEXUS_V1_MAGIC_DISPATCH_ENTER) {
        /* 0602a136..0602a140 writes the callback at +0x60 and clears
         * bit 4 of the allocated object's first long. */
        if (entry_object < 0x06000000U || entry_object > 0x060fff9cU ||
            (entry_object & 3U)) return -1;
        object = (size_t)(entry_object - 0x06000000U);
        if ((flag >= object && flag < object + 0x64U) ||
            (object <= 0x80091U && object + 0x64U > 0x80090U)) return -1;
        for (i = 0; i < sizeof(globals) / sizeof(globals[0]); ++i)
            if (object < globals[i] + 4U && object + 0x64U > globals[i]) return -1;
    }
    result = nexus_v1_saturn_magic_window_apply_ram(high, size, verified, event, entry_object);
    if (result != 1) return result;
    if (action == NEXUS_V1_MAGIC_DISPATCH_ENTER) {
        magic_ram_put_long(high + object + 0x60U, UINT32_C(0x0602a0f4));
        magic_ram_put_long(high + object, magic_ram_long(high + object) & ~UINT32_C(0x10));
    }
    if (active) high[flag] &= 0x7fU;
    else high[flag] |= 0x80U;
    return 1;
}

static uint16_t read_be16(const uint8_t *data) {
    return (uint16_t)(((uint16_t)data[0] << 8) | data[1]);
}

int nexus_v1_saturn_event_route(const uint8_t *dm_bin, size_t size,
                                int32_t event_id, uint32_t *target_offset) {
    static const struct {
        size_t offset;
        uint16_t word;
    } instructions[] = {
        {0x286, 0x70fe}, {0x288, 0xe13b}, {0x28a, 0x3012},
        {0x28c, 0x8b01}, {0x292, 0x4000}, {0x294, 0x6103},
        {0x296, 0xc707}, {0x298, 0x001d}, {0x29a, 0x0023}
    };
    uint16_t word;
    int32_t relative, target;
    size_t i, entry;
    if (!dm_bin || !target_offset || size < 0x32a ||
        event_id < 2 || event_id > 60) return 0;
    for (i = 0; i < sizeof(instructions) / sizeof(instructions[0]); ++i) {
        if (read_be16(dm_bin + instructions[i].offset) != instructions[i].word)
            return 0;
    }
    entry = 0x2b4 + (size_t)(event_id - 2) * 2;
    word = read_be16(dm_bin + entry);
    relative = (word & 0x8000U) ? (int32_t)word - 0x10000 : (int32_t)word;
    target = 0x29e + relative;
    /* All case bodies in this dispatcher lie in this code interval. */
    if (target < 0x32a || target > 0xb5c || (target & 1) ||
        (size_t)target + 2 > size) return 0;
    *target_offset = (uint32_t)target;
    return 1;
}
