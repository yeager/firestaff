#include "nexus_v1_magic_composer.h"
#include "nexus_v1_magic_surface.h"
#include "nexus_v1_game.h"
#include <limits.h>

int nexus_v1_magic_direction_selection(unsigned directions, unsigned *selection)
{
    unsigned index;
    if (!selection) return 0;
    switch (directions) {
    case NEXUS_MAGIC_DIRECTION_UP: index = 0; break;
    case NEXUS_MAGIC_DIRECTION_UP | NEXUS_MAGIC_DIRECTION_RIGHT: index = 1; break;
    case NEXUS_MAGIC_DIRECTION_RIGHT: index = 2; break;
    case NEXUS_MAGIC_DIRECTION_RIGHT | NEXUS_MAGIC_DIRECTION_DOWN: index = 3; break;
    case NEXUS_MAGIC_DIRECTION_DOWN: index = 4; break;
    case NEXUS_MAGIC_DIRECTION_DOWN | NEXUS_MAGIC_DIRECTION_LEFT: index = 5; break;
    case NEXUS_MAGIC_DIRECTION_LEFT: index = 6; break;
    case NEXUS_MAGIC_DIRECTION_LEFT | NEXUS_MAGIC_DIRECTION_UP: index = 7; break;
    default: return 0;
    }
    *selection = index;
    return 1;
}

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_append(
    Nexus_V1_MagicComposer *composer, unsigned action, int mana_applied)
{
    unsigned cursor;
    if (!composer || action >= 6 || (cursor = composer->cursor) >= 4)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    if (!mana_applied) return NEXUS_MAGIC_COMPOSER_REJECTED;
    composer->actions[cursor] = (uint8_t)(0xda + cursor * 6 + action);
    if (cursor == 3) return NEXUS_MAGIC_COMPOSER_FULL;
    composer->cursor = (uint8_t)(cursor + 1);
    return NEXUS_MAGIC_COMPOSER_APPENDED;
}

static int signed_byte(uint8_t value)
{
    return value < 128 ? value : (int)value - 256;
}

/* 0602d144 indexes the signed cost table by cursor and action. */
static int action_cost(const Nexus_V1_MagicComposer *composer,
                       unsigned cursor, unsigned action, const uint8_t *dm,
                       uint16_t mode_flags, uint16_t row_condition)
{
    int amount;
    if (cursor >= 4 || action >= 6) return -1;
    amount = signed_byte(dm[0x36ad8u + cursor * 6u + action]);
    if (cursor) {
        unsigned first;
        if (composer->actions[0] < 0xda || composer->actions[0] > 0xdf)
            return -1;
        first = composer->actions[0] - 0xda;
        amount = amount * signed_byte(dm[(mode_flags & 1u ? 0x36af0u : 0x36af6u) + first]) / 8;
    }
    if (row_condition == 0x34u) {
        amount /= 2;
        if (!amount) amount = 1;
    }
    return amount;
}

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_apply(
    Nexus_V1_MagicComposer *composer, unsigned action,
    const uint8_t *dm, size_t dm_size, uint16_t mode_flags,
    uint16_t row_condition, int resource_bypass, int32_t *mana,
    uint32_t *attributes, int32_t *cost)
{
    int amount;
    int64_t balance;
    if (!composer || !dm || dm_size < 0x36afcu || !mana || !attributes ||
        !cost || composer->cursor >= 4)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    amount = action_cost(composer, composer->cursor, action, dm, mode_flags, row_condition);
    if (amount < 0) return NEXUS_MAGIC_COMPOSER_INVALID;
    /* 0602d1ec bypasses both writes when its global is set. */
    if (!resource_bypass) {
        balance = (int64_t)*mana - amount;
        if (balance < 0) return NEXUS_MAGIC_COMPOSER_REJECTED;
        if (balance > INT32_MAX) return NEXUS_MAGIC_COMPOSER_INVALID;
        *mana = (int32_t)balance;
        *attributes |= 0x0100u; /* retail literal at 0602d304 */
    }
    *cost = amount;
    if (composer->cursor != 3) *attributes |= 0x00400000u;
    return nexus_v1_magic_composer_append(composer, action, 1);
}

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_undo(
    Nexus_V1_MagicComposer *composer, const uint8_t *dm, size_t dm_size,
    uint16_t mode_flags, uint16_t row_condition, int resource_bypass,
    int32_t *mana, uint32_t *attributes, int32_t *cost)
{
    unsigned cursor, base, action;
    int amount;
    int64_t balance;
    if (!composer || !dm || dm_size < 0x36afcu || !mana || !attributes ||
        !cost || (cursor = composer->cursor) >= 4)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    if (!cursor) return NEXUS_MAGIC_COMPOSER_EMPTY;
    /* A filled fourth slot retains cursor 3. Otherwise step back first. */
    if (cursor != 3 || composer->actions[cursor] == 0x80) --cursor;
    base = 0xdau + cursor * 6u;
    if (composer->actions[cursor] < base || composer->actions[cursor] >= base + 6u)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    action = composer->actions[cursor] - base;
    amount = action_cost(composer, cursor, action, dm, mode_flags, row_condition);
    if (amount < 0) return NEXUS_MAGIC_COMPOSER_INVALID;
    if (!resource_bypass) {
        balance = (int64_t)*mana + amount;
        if (balance > INT32_MAX || balance < INT32_MIN)
            return NEXUS_MAGIC_COMPOSER_INVALID;
        *mana = (int32_t)balance;
        *attributes |= 0x0100u;
    }
    composer->actions[cursor] = 0x80;
    composer->cursor = (uint8_t)cursor;
    *attributes |= 0x00400000u; /* common callback tail, 0602a3fc */
    *cost = amount;
    return NEXUS_MAGIC_COMPOSER_UNDONE;
}

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_clear(
    Nexus_V1_MagicComposer *composer, uint8_t saved[5])
{
    unsigned i;
    if (!composer || composer->cursor >= 4)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    if (!composer->cursor) return NEXUS_MAGIC_COMPOSER_EMPTY;
    if (!saved) return NEXUS_MAGIC_COMPOSER_INVALID;
    /* 0602c438 saves the entries before clearing the live buffer. */
    for (i = 0; i < 4; ++i) saved[i] = composer->actions[i];
    saved[4] = 0x80;
    /* 06041fbc clears the slots, then 0602c470 resets the cursor. */
    for (i = 0; i < 4; ++i) composer->actions[i] = 0x80;
    composer->cursor = 0;
    return NEXUS_MAGIC_COMPOSER_CLEARED;
}

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_restore(
    Nexus_V1_MagicComposer *composer, const uint8_t saved[5],
    const uint8_t *dm, size_t dm_size, uint16_t mode_flags,
    uint16_t row_condition, int resource_bypass, int32_t *mana,
    uint32_t *attributes, int32_t *cost)
{
    Nexus_V1_MagicComposer staged = {0, {0x80, 0x80, 0x80, 0x80}};
    unsigned count;
    int total = 0;
    int64_t balance;
    if (!composer || composer->cursor != 0 || !saved || !dm ||
        dm_size < 0x36afcu || !mana || !attributes || !cost)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    for (count = 0; count < 5 && saved[count] != 0x80; ++count) {
        unsigned base = 0xdau + count * 6u;
        int amount;
        if (count >= 4 || saved[count] < base || saved[count] >= base + 6u)
            return NEXUS_MAGIC_COMPOSER_INVALID;
        amount = action_cost(&staged, count, saved[count] - base, dm,
                             mode_flags, row_condition);
        if (amount < 0) return NEXUS_MAGIC_COMPOSER_INVALID;
        total += amount;
        staged.actions[count] = saved[count];
    }
    if (count == 5) return NEXUS_MAGIC_COMPOSER_INVALID;
    if (!resource_bypass) {
        balance = (int64_t)*mana - total;
        if (balance < 0) {
            *composer = (Nexus_V1_MagicComposer){0, {0x80, 0x80, 0x80, 0x80}};
            return NEXUS_MAGIC_COMPOSER_REJECTED;
        }
        *mana = (int32_t)balance;
        *attributes |= 0x100u;
    }
    staged.cursor = (uint8_t)(count > 3 ? 3 : count);
    *composer = staged;
    *attributes |= 0x00400000u;
    *cost = total;
    return NEXUS_MAGIC_COMPOSER_RESTORED;
}

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_select(
    Nexus_V1_MagicComposer *composer, unsigned selection, uint8_t saved[5],
    const uint8_t *dm, size_t dm_size, uint16_t mode_flags,
    uint16_t row_condition, int resource_bypass, int32_t *mana,
    uint32_t *attributes, int32_t *cost)
{
    Nexus_V1_MagicComposerResult result;
    if (!composer || !dm || dm_size < 0x36afcu || !mana || !attributes ||
        !cost || selection > 7)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    if (selection < 6)
        return nexus_v1_magic_composer_apply(composer, selection, dm, dm_size,
            mode_flags, row_condition, resource_bypass, mana, attributes, cost);
    if (selection == 7)
        return nexus_v1_magic_composer_undo(composer, dm, dm_size, mode_flags,
            row_condition, resource_bypass, mana, attributes, cost);
    if (!composer->cursor && saved)
        return nexus_v1_magic_composer_restore(composer, saved, dm, dm_size,
            mode_flags, row_condition, resource_bypass, mana, attributes, cost);
    result = nexus_v1_magic_composer_clear(composer, saved);
    if (result == NEXUS_MAGIC_COMPOSER_CLEARED) *cost = 0;
    return result;
}

Nexus_V1_MagicComposerResult nexus_v1_magic_composer_input(
    Nexus_V1_MagicComposer *composer, const Nexus_V1_MagicRingInput *input,
    unsigned *selection, uint8_t saved[5], const uint8_t *dm, size_t dm_size,
    uint16_t mode_flags, uint16_t row_condition, int resource_bypass,
    int32_t *mana, uint32_t *attributes, int32_t *cost)
{
    unsigned slot;
    int resolved;
    if (!composer || !input || !selection || !dm || !mana || !attributes || !cost)
        return NEXUS_MAGIC_COMPOSER_INVALID;
    switch (input->kind) {
    case NEXUS_MAGIC_RING_DIRECTION:
        resolved = nexus_v1_magic_direction_selection(input->directions, &slot);
        break;
    case NEXUS_MAGIC_RING_POINTER:
        resolved = nexus_v1_magic_ring_hit(input->x, input->y, &slot);
        break;
    default:
        return NEXUS_MAGIC_COMPOSER_INVALID;
    }
    if (!resolved) return NEXUS_MAGIC_COMPOSER_REJECTED;
    *selection = slot;
    return nexus_v1_magic_composer_select(composer, slot, saved, dm, dm_size,
        mode_flags, row_condition, resource_bypass, mana, attributes, cost);
}

int nexus_v1_magic_composer_submit(Nexus_V1_MagicComposer *composer,
    Nexus_V1_SaturnEventQueue *queue, uint16_t previous_pad, uint16_t current_pad,
    uint32_t *attributes)
{
    const uint16_t c_mask = 0x0200U;
    const Nexus_V1_SaturnEvent event = {NEXUS_EV_DO_SPELL, 0, 0};
    int result = 0;
    if (!composer || !queue || !attributes || composer->cursor > 3U ||
        queue->read_cursor >= NEXUS_V1_SATURN_EVENT_CAPACITY ||
        queue->count > NEXUS_V1_SATURN_EVENT_CAPACITY) return -1;
    if (!(previous_pad & c_mask) || (current_pad & c_mask)) return 0;
    if (composer->cursor) {
        result = nexus_v1_saturn_event_push(queue, event);
        if (result < 0) return -1;
        if (!result) return -2;
    }
    composer->cursor = 0;
    *attributes |= UINT32_C(0x00400000);
    return result;
}
