#ifndef DM1_MODERN_CREATURE_SIGNAL_H
#define DM1_MODERN_CREATURE_SIGNAL_H

#include <stdint.h>

struct GameWorld_Compat;

typedef struct Dm1ModernCreatureSignal {
    uint32_t gameTick;
    uint16_t groupThing;
    uint8_t creatureType;
    uint8_t creatureSlot;
    uint8_t aspect;
    uint8_t attacking;
    uint8_t flipBitmap;
    uint8_t horizontalOffset;
    uint8_t verticalOffset;
} Dm1ModernCreatureSignal;

/* Read a source C04 active-group aspect without mutating game state or
 * advancing a timer. Returns 0 for an inactive, stale, or dead creature. */
int dm1_modern_creature_signal_read(const struct GameWorld_Compat *world,
                                    int groupIndex,int creatureSlot,
                                    Dm1ModernCreatureSignal *output);

#endif
