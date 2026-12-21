#ifndef DM2_V1_DOS_COMMAND_SLOT_REFRESH_H
#define DM2_V1_DOS_COMMAND_SLOT_REFRESH_H

#include <stdint.h>

/* SKWINDOS/dm2bye.cpp:2500-2511, 2587-2612. The screen is rebuilt
 * independently of the source update. Retain the last painted name and
 * its event-hero color until the source actually paints another one. */
typedef struct {
    uint8_t dirty;
    int16_t name_hero;
    int16_t name_event_hero;
} DM2_V1_DosCommandSlotRefresh;

static inline void dm2_v1_dos_command_slot_refresh_reset(
    DM2_V1_DosCommandSlotRefresh *s)
{
    s->dirty = 1u;
    s->name_hero = -1;
    s->name_event_hero = -1;
}

/* SKWINDOS/dm2bya.cpp:3873-3894, returning to the dungeon
 * from the inventory screen schedules a panel repaint or latches the
 * squad background as dirty. */
static inline void dm2_v1_dos_command_slot_screen_return(
    DM2_V1_DosCommandSlotRefresh *s, int16_t *delay, int active_hero)
{
    if (!s || !delay) return;
    if (active_hero >= 0) *delay = 1;
    else s->dirty = 1u;
}

/* One UPDATE_RIGHT_PANEL(true) source call. Other panel drawing remains
 * owned by its respective renderer. A deferred dirty refresh survives
 * the countdown, and a special panel retains the previous name. */
static inline void dm2_v1_dos_command_slot_refresh_step(
    DM2_V1_DosCommandSlotRefresh *s, int16_t *delay, int16_t *panel_mask,
    int active_hero, int event_hero, int dirty_now, int changed_now)
{
    int force;
    if (!s || !delay || !panel_mask) return;
    if (dirty_now) s->dirty = 1u;
    if (s->dirty && *delay > 1) {
        --*delay;
        return;
    }
    force = s->dirty != 0;
    s->dirty = 0u;
    if (*delay > 1) {
        --*delay;
        return;
    }
    if (active_hero < 0) {
        s->name_hero = -1;
        s->name_event_hero = -1;
        return;
    }
    if ((*delay != 0 || force || changed_now) &&
        (*panel_mask == 0 || *delay != 0 || force)) {
        s->name_hero = (int16_t)active_hero;
        s->name_event_hero = (int16_t)event_hero;
        *panel_mask = (int16_t)((uint16_t)*panel_mask & (uint16_t)~0x0400u);
        *delay = 0;
    }
}
#endif
