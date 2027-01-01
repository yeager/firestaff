#ifndef FIRESTAFF_CSB_V22_GL_VOLUME_H
#define FIRESTAFF_CSB_V22_GL_VOLUME_H

/* Creatures without a solid surface in the FM Towns Modern scene. */
enum {
    CSB_V22_VOLUME_FLAME, /* Black Flame, shared with DM1. */
    CSB_V22_VOLUME_SHROUD, /* Zytaz: a cloak of dust about a burning eye. */
    CSB_V22_VOLUME_RIFT,  /* Rive: a shimmer that tears open. */
    CSB_V22_VOLUME_BREATH, /* Fire from a Hellhound's jaws. */
    /* Spells in flight and explosions, centered half a height above foot. */
    CSB_V22_VOLUME_FIRE,
    CSB_V22_VOLUME_BOLT,
    CSB_V22_VOLUME_MAGIC,
    CSB_V22_VOLUME_SPARKS, /* The explosion of a spell. */
    CSB_V22_VOLUME_SLIME,
    CSB_V22_VOLUME_POISON,
    CSB_V22_VOLUME_SMOKE
};

typedef struct CSB_V22_GLVolume {
    float foot[3];  /* Scene position on the floor. */
    float height;   /* Squares. */
    int kind;
    float seconds;  /* Running time. */
    float attack;   /* 0 at rest to 1 in the blow. */
    float strength; /* Faint side view of Zytaz. */
    /* Breath only: height of the jaws, and the way across and down the view
     * that the fire blows, all in body heights. */
    float mouth, aim[2];
    /* The strength and linear color of the light thrown on the dungeon, zero
     * for none. Spells and explosions are drawn in this color too. */
    float color[3], light;
} CSB_V22_GLVolume;

#define CSB_V22_GL_MAX_VOLUMES 32

/* Volume that replaces a CSB creature type, or -1. */
int csb_v22_gl_volume_kind(int creature_type);
/* Returns 0 on failure. Needs a current OpenGL 3.3 core context. */
int csb_v22_gl_volume_programs(unsigned int programs[3]);
/* Blends into colour attachment 0 and clears attachment 1's validity. The
 * caller keeps the depth test on and restores its program and blending. */
void csb_v22_gl_volume_draw(const unsigned int programs[3],
                            const CSB_V22_GLVolume *volumes, int count,
                            const float view_projection[16], const float jitter[2]);

#endif
