#ifndef M11_DM1_MODERN_PROGRESSIVE_H
#define M11_DM1_MODERN_PROGRESSIVE_H

#include <stddef.h>
#include <stdint.h>
#include "m11_game_view.h"
#include "dm1_modern_scene.h"

enum { M11_DM1_PROGRESSIVE_WIDTH = 1280, M11_DM1_PROGRESSIVE_HEIGHT = 800 };

typedef struct M11_Dm1ModernMummyTrio {
    const uint8_t *floorMarks; /* Borrowed until the next formation check. */
    unsigned farMembers; /* Draws that stand in the far half of the square. */
    int facing;
} M11_Dm1ModernMummyTrio;

void M11_Dm1ModernBindPuddle(const M11_GameViewState *view,Dm1ModernScene *scene,
    const uint8_t *indexed,int map,int live);

int M11_Dm1ModernBindMummyTrio(const M11_GameViewState *view,const uint8_t *indexed,
    M11_Dm1ModernMummyTrio *trio);

/* Choose a bounded integer source scale for the fitted drawable canvas. */
int M11_Dm1ModernProgressiveScaleForSize(int width,int height);
/* Requested side scale before applying the lower CPU fallback cap. */
int M11_Dm1ModernLateralScaleForHeight(int height);
/* Queue optional 32:9 world-surface bands behind the central DM1 canvas.
 * Returns zero when source visibility cannot be established. */
int M11_Dm1ModernLateralSourceVisible(const M11_GameViewState *view,
    const Dm1ModernCamera *camera);
int M11_Dm1ModernQueueLateral(const M11_GameViewState *view,
    const Dm1ModernScene *scene,const Dm1ModernCamera *camera,float exposure);


/* Compose at an integer source scale of 4, 6, 8, 10 or 12. The output
 * dimensions are 320 * scale by 200 * scale. The caller owns the output
 * buffer. Failure leaves the caller free to retry at a lower scale. */
int M11_Dm1ModernProgressiveComposeAtScale(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,int scale,
    uint64_t *creatureMask,uint64_t *itemMask,int *panelBound);

/* Enlarge the 320 x 200 source page by an even scale of at least 2 into a
 * tightly packed RGBA canvas. The HUD keeps its original arrangement. With
 * skipViewport the 224 x 136 dungeon aperture is left untouched. */
int M11_Dm1ModernDrawHud(const uint8_t *indexed,uint8_t *rgba,int scale,int skipViewport);
/* Enlarge a complete page that has no Modern scene. Pass dungeonView when
 * the aperture shows the dungeon instead of an inventory or menu panel. */
int M11_Dm1ModernDrawPage(const uint8_t *indexed,uint8_t *rgba,int scale,int dungeonView);

/* Discard display history when another presenter takes over. */
void M11_Dm1ModernProgressiveResetTemporal(void);
/* Prefer progressive composition when a supported leader-hand cursor is intact. */
int M11_Dm1ModernProgressiveCursorRequested(const M11_GameViewState *view,const uint8_t *indexed);
/* Invalidate full-scene history when the progressive presenter takes over. */
void M11_Dm1ModernInvalidateFullTemporal(void);

/* Carved stone and torchlight in the game's own Modern view. Set
 * FIRESTAFF_DM1_MODERN_STONE=0 for the previous materials. */
int M11_Dm1ModernCarvedStoneRequested(void);
/* Give live play a clock in milliseconds for creature motion. Zero keeps
 * the poses on the source tick. Visible tells whether the last displayed
 * frame has creature meshes that move with it. */
void M11_Dm1ModernSetMotionClock(uint64_t milliseconds);
int M11_Dm1ModernMotionVisible(void);
/* The host may lower only the present-only GPU scene. The canvas and
 * its HUD, source pixels and panel overlay always use canvasScale. */
int M11_Dm1ModernProgressiveComposeForDisplay(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,int canvasScale,int sceneScale);

/* Compose a partial Modern frame after full scene admission fails. The
 * caller supplies the same indexed frame drawn by the game. The output is
 * 1280 x 800 RGBA. Unsupported pixels use ownership-constrained EPX.
 * The HUD keeps its source layout with smoothed contours.
 * Returns zero without publishing when the source frame cannot be bound. */
int M11_Dm1ModernProgressiveCompose(const M11_GameViewState *view,
    const uint8_t *indexed, uint8_t *rgba, size_t capacity);

/* Optional receipt mask for diagnostics. Bit N identifies the source draw
 * whose verified volumetric mesh was included in this partial frame. */
int M11_Dm1ModernProgressiveComposeWithCreatures(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,uint64_t *drawMask);

/* Diagnostic masks identify admitted source creature and floor-item draws. */
int M11_Dm1ModernProgressiveComposeWithObjects(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,uint64_t *creatureMask,
    uint64_t *itemMask);

/* Diagnostic receipt for an admitted source panel. */
int M11_Dm1ModernProgressiveComposeWithPanels(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,uint64_t *creatureMask,
    uint64_t *itemMask,int *panelBound);

#endif
