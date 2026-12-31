#ifndef NEXUS_V1_PLAY_PROGRAM_H
#define NEXUS_V1_PLAY_PROGRAM_H

/* The programs of the levels, SLEV00.BIN to SLEV15.BIN. The game loads one at
 * 00200010 with each level: what plates, switches, talking walls, timers and
 * creatures do there. The code is rewritten here; its tables and variables
 * are used where the user's own disc file put them. */

#include "nexus_v1_play_internal.h"

/* What a program may ask of the game: 0604A588, called through 0602075C with
 * the address of its words. */
enum {
    NONE, NONE2, REDRAW, LEAVE, NODE, IS_DOWN, QUEUE, HAND, SET_HAND, MESSAGE, ANIMATE, ANIMATE_STOP, LOOP, LOOP_STOP,
    FIND, DIRECTION, ITEM_THERE, CREATURE, CANCEL, PICTURE, PARTY, TELEPORT, CHANGE_ITEM, MISSILE, BODY,
    CREATURE_MOVE, ALCOVE, PLATE, PARTY_STATE, LAY, FLASH, FILM
};

typedef void (*Any)(void);
typedef struct { u32 address; Any fn; uint8_t count; } Routine;
typedef struct {
    u32 index_at, table;            /* last event, addresses of the events' routines */
    s32 events;
    const Routine *routines;
    size_t count;
} NxProgram;

u32 nx_program_ask(u32 kind, u32 args);

#endif
