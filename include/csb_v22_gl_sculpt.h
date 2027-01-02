#ifndef FIRESTAFF_CSB_V22_GL_SCULPT_H
#define FIRESTAFF_CSB_V22_GL_SCULPT_H

#include "csb_v22_creature_walk.h"
#include "dm1_modern_creature_sculpt.h"

#include <stddef.h>
#include <stdint.h>

/* Jointed bodies for the FM Towns Modern scene. Most creatures are the same
 * in Dungeon Master and Chaos Strikes Back and share one body. */
typedef struct CSB_V22_Sculpt {
    DM1ModernCreatureSculpt body;
    /* RGBA pages of DM1_MODERN_SKIN_SIZE. color holds sRGB, and its alpha
     * falls from one to a half with the glow and is zero in holes. detail
     * holds two tangent slopes, occlusion and roughness. */
    uint8_t *color, *detail;
    float (*pose)[6];
    float scale;                    /* Squares per model unit. */
    float left, right, back, front; /* Reach of the resting pose and walk. */
    int tried;
} CSB_V22_Sculpt;

typedef struct CSB_V22_SculptPlace {
    float x, z;          /* Where the member stands. */
    float square_x, square_z; /* Centre of its map square. */
    float lift;
    int delta;           /* F0115 view: 2 faces the viewer, 0 shows the back. */
    int packed;          /* The member shares the square with others. */
    CSB_V22_CreatureWalk *walk; /* NULL stands still where the game has it. */
    CSB_V22_WalkPlace stands;
} CSB_V22_SculptPlace;

/* File number of the body, or -1 when the creature keeps its older mesh.
 * CSB replaced ten DM1 creatures. Their bodies are numbered from 40. */
int csb_v22_sculpt_file(int creature_type);
/* Loads once. Returns 0 when the files are missing. */
int csb_v22_sculpt_load(CSB_V22_Sculpt *sculpt, int creature_type);
void csb_v22_sculpt_free(CSB_V22_Sculpt *sculpt);
/* Writes body.indexCount corners of position, uv and normal. */
int csb_v22_sculpt_build(const CSB_V22_Sculpt *sculpt,
                         const CSB_V22_SculptPlace *place,
                         float phase, float attack, float *out, size_t floats);

/* Host time in milliseconds moves the bodies between game ticks. Zero, the
 * initial value, follows the tick and makes captures repeatable. */
void csb_v22_sculpt_set_clock(uint64_t milliseconds);
uint64_t csb_v22_sculpt_clock(void);
/* True while the newest scene holds a jointed body and a clock runs. */
int csb_v22_sculpt_moving(void);
void csb_v22_sculpt_begin_scene(void);
/* Walk phase in radians and eased strike for one group member. */
float csb_v22_sculpt_phase(uint32_t tick, uint32_t key);
/* Running time for fire, which has no loop. */
float csb_v22_sculpt_seconds(uint32_t tick, uint32_t key);
/* Seconds for the water of a fountain in the view, from 0 to 20 pi. The water
 * stands still without a clock. */
float csb_v22_sculpt_water(void);
float csb_v22_sculpt_strike(uint32_t key, int attacking);

#endif
