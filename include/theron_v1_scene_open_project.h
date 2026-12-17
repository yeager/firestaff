#ifndef THERON_V1_SCENE_OPEN_PROJECT_H
#define THERON_V1_SCENE_OPEN_PROJECT_H
#include "theron_v1_scene_open_scan_step.h"

typedef struct { bool jp; uint32_t tag; } TheronV1SceneOpenProjectSource;
typedef struct { unsigned phase; } TheronV1SceneOpenProject;
typedef struct {
    uint16_t pc;
    uint8_t a,x,y;
} TheronV1SceneOpenProjectCall;

bool theron_v1_scene_open_project_read(const uint8_t *,size_t,const char *,
    TheronV1SceneOpenProjectSource *);

/* Begin $5764 from the $5803 tail jump. Execute the source far trampoline
 * for selector $06, target $BB85 using the supplied A/X/Y. The caller owns
 * its mapping, self-modifying operands, stack and all resulting state.
 * State must initially be zero. No RAM is modified by begin. */
bool theron_v1_scene_open_project_begin(const TheronV1SceneOpenProjectSource *,
    const TheronV1SceneOpenScanStep *,TheronV1SceneOpenProject *,
    TheronV1SceneOpenProjectCall *);

/* Enter $5768/$576A after the far return. a/x/y are its actual
 * returned registers.
 * Project source writes through the $570D call, using live $42/$43,
 * $29/$2D/$2E. Decimal arithmetic is excluded. The caller executes
 * $570D with the returned call registers and applies all effects. */
bool theron_v1_scene_open_project_after_far(const TheronV1SceneOpenProjectSource *,
    TheronV1SceneOpenProject *,uint8_t *ram,size_t,uint8_t a,uint8_t x,uint8_t y,bool decimal,
    TheronV1SceneOpenProjectCall *);

/* Enter $57C3 with A returned by $570D. Project the comparison and
 * increment, returning A at the source RTS ($57CA/$57CC). The caller
 * resumes open_scan with that value and the live RAM/MPR state. */
bool theron_v1_scene_open_project_finish(const TheronV1SceneOpenProjectSource *,
    TheronV1SceneOpenProject *,const uint8_t *ram,size_t,uint8_t a,
    TheronV1SceneOpenProjectCall *);
#endif
