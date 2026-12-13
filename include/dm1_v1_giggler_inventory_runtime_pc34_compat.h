#ifndef DM1_V1_GIGGLER_INVENTORY_RUNTIME_PC34_COMPAT_H
#define DM1_V1_GIGGLER_INVENTORY_RUNTIME_PC34_COMPAT_H
struct GameWorld_Compat;
/* Borrowed synchronous source F0300/F0292 owner. No RNG, target selection,
 * wake, group linking or theft/flee policy belongs to these callbacks.
 * preflight is read-only and validates BOTH possible hand removals before
 * F0193 consumes its first sample; it must not cache assumed future slots.
 * Slots are ORIGINAL source0 READY / source1 ACTION, never host19/20.
 * removeFromSlot executes actual F0300 on the current live hand and returns
 * that exact Thing, preserving its source Next (including known BUG0_12).
 * It applies all load/equipment/menu/torch/chest effects immediately, so the
 * next F0308 reads current Luck. drawState is called AFTER group linking.
 * Errors retain already-earned source effects; no rollback is promised.
 * Service/user must outlive the one synchronous dispatcher/source phase. */
typedef struct DM1GigglerInventoryRuntimePc34_Compat {
    void* user;
    int (*preflight)(void* user, const struct GameWorld_Compat* world,
                     int championIndex);
    int (*removeFromSlot)(void* user, struct GameWorld_Compat* world,
                          int championIndex, int slot,
                          unsigned short expectedThing,
                          unsigned short* removedThing);
    int (*drawState)(void* user, struct GameWorld_Compat* world,
                     int championIndex);
} DM1GigglerInventoryRuntimePc34_Compat;
#endif
