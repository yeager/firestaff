#ifndef DM1_MODERN_FITTINGS_H
#define DM1_MODERN_FITTINGS_H

#include <stdint.h>

/* Modelled wall fittings of DM1 Modern. tools/import_dm1_wall_fitting.py
 * makes the meshes. Positions are in heights of the PC34 graphic: along the
 * wall to the right, up from the middle of the graphic and out of the wall. */
enum { DM1_MODERN_FITTING_UNIT=8192 };

typedef struct Dm1ModernFittingVertex {
    int16_t position[3];
    int8_t normal[3];
    uint8_t color[3],roughness,metallic; /* Color is the root of the linear value. */
} Dm1ModernFittingVertex;

typedef struct Dm1ModernFittingMesh {
    const Dm1ModernFittingVertex *vertices;
    const uint16_t *indices;
    unsigned vertexCount,indexCount;
    unsigned skin;   /* Number of its detail maps (dm1_modern_creature_skin.h). */
    int upsideDown;  /* The pulled lever is the same model turned over. */
    float gain;      /* Brings the colours of the source to those of the stone. */
    float depth;     /* How far it stands out, in heights of the graphic. */
} Dm1ModernFittingMesh;

enum {
    DM1_FITTING_NONE=0, DM1_FITTING_RING, DM1_FITTING_SKULL, DM1_FITTING_MEDUSA,
    DM1_FITTING_MANACLES, DM1_FITTING_DEMON, DM1_FITTING_HOLDER,
    DM1_FITTING_LEVER_UP, DM1_FITTING_LEVER_DOWN, DM1_FITTING_TORCH
};

/* The kind of a wall ornament, or 0 for one without a model. The numbers are
 * those of ReDMCSB DUNVIEW.C F0107, whose graphics begin at G259 in PC 3.4. */
static inline unsigned dm1_modern_fitting_kind(int globalOrnament)
{
    switch(globalOrnament){
    case 10: return DM1_FITTING_RING;
    case 25: return DM1_FITTING_SKULL;
    case 35: return DM1_FITTING_MEDUSA;
    case 36: return DM1_FITTING_MANACLES;
    case 37: return DM1_FITTING_DEMON;
    case 38: return DM1_FITTING_HOLDER;
    case 44: return DM1_FITTING_LEVER_UP;
    case 45: return DM1_FITTING_LEVER_DOWN;
    case 46: return DM1_FITTING_TORCH;
    default: return DM1_FITTING_NONE;
    }
}

/* F0107 has a narrow graphic of each ornament for side walls, with only a few
 * pixels, and shrinks the front graphic for walls further ahead. Modern hangs
 * the whole front graphic on every wall instead. This leaves out texts (0),
 * alcoves (1 to 3), the amalgam (56 to 58) and those with a model. */
static inline int dm1_modern_fitting_turns(int globalOrnament)
{
    return (globalOrnament>3 && globalOrnament<56 &&
        !dm1_modern_fitting_kind(globalOrnament)) || globalOrnament==59;
}

/* The mirror straight ahead can hold a champion, so it keeps its own path. */
enum { DM1_FITTING_MIRROR=43 };

/* The mesh of a kind from dm1_modern_fitting_kind, or NULL. */
const Dm1ModernFittingMesh *dm1_modern_fitting_mesh(unsigned kind);

#endif
