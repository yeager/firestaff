#ifndef FIRESTAFF_MEMORY_WORLD_SNAPSHOT_PC34_COMPAT_H
#define FIRESTAFF_MEMORY_WORLD_SNAPSHOT_PC34_COMPAT_H

/*
 * Complete save of a live DM1 world.
 *
 * ReDMCSB LOADSAVE.C F0433 writes the global data, the party, the event
 * queue AND the whole live dungeon (squares and every thing record), so that
 * F0435 continues exactly where the player stopped. This container keeps the
 * same promise for Firestaff's own world: opened doors, moved objects,
 * wounded creatures, objects in flight, timers and the random sequence.
 *
 * The file is a list of named fields. A reader ignores names it does not
 * know and leaves a missing field at the value of the freshly started game,
 * so newer builds can read older saves. Structs are saved as bytes, so their
 * layout is part of the format;
 * tests/test_memory_world_snapshot_pc34_compat.c guards it.
 */

#include <stddef.h>
#include <stdint.h>

#include "memory_tick_orchestrator_pc34_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WORLD_SNAPSHOT_FORMAT_VERSION 1u

enum {
    WORLD_SNAPSHOT_OK = 0,
    WORLD_SNAPSHOT_ERROR_ARGUMENT = -1,
    WORLD_SNAPSHOT_ERROR_MEMORY = -2,
    WORLD_SNAPSHOT_ERROR_BUSY = -3,     /* in the middle of an event */
    WORLD_SNAPSHOT_ERROR_FORMAT = -4,   /* not a snapshot, or damaged */
    WORLD_SNAPSHOT_ERROR_NEWER = -5,    /* written by a newer build */
    WORLD_SNAPSHOT_ERROR_DUNGEON = -6   /* belongs to another dungeon */
};

/* Extra fields owned by the caller (host state beside the world). */
typedef struct {
    const char* name;
    void* data;
    uint32_t size;
} WorldSnapshotField;

int WorldSnapshot_IsSnapshot(const unsigned char* bytes, size_t size);

/* Allocates *outBytes with malloc. extra is only read. */
int WorldSnapshot_Write(const struct GameWorld_Compat* world,
                        const WorldSnapshotField* extra, int extraCount,
                        unsigned char** outBytes, size_t* outSize);

/* Checks the whole file and reads only the party, for a list of saves. */
int WorldSnapshot_ReadParty(const unsigned char* bytes, size_t size,
                            struct PartyState_Compat* outParty);

/* base supplies the edition settings and must be the same dungeon, freshly
 * started or live; it is never changed. It is NULL when the game will only be
 * inspected or exported, never played. outWorld becomes the sole owner of
 * its own dungeon. extra receives the saved host fields; one that is missing
 * in the file keeps its value. Nothing is written unless the result is OK. */
int WorldSnapshot_Read(const unsigned char* bytes, size_t size,
                       const struct GameWorld_Compat* base,
                       struct GameWorld_Compat* outWorld,
                       const WorldSnapshotField* extra, int extraCount);

const char* WorldSnapshot_ErrorString(int result);

#ifdef __cplusplus
}
#endif

#endif
