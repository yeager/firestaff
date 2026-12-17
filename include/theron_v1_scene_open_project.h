#ifndef THERON_V1_SCENE_OPEN_PROJECT_H
#define THERON_V1_SCENE_OPEN_PROJECT_H
#include "theron_v1_scene_open_scan_step.h"
#include "theron_v1_scene_project_arithmetic.h"

typedef struct { bool jp; uint32_t tag; } TheronV1SceneOpenProjectSource;
typedef struct { unsigned phase; } TheronV1SceneOpenProject;
typedef struct {
    uint16_t pc;
    uint8_t a,x,y;
} TheronV1SceneOpenProjectCall;

bool theron_v1_scene_open_project_read(const uint8_t *,size_t,const char *,
    TheronV1SceneOpenProjectSource *);

/* Begin $5764 from the $5803 tail jump. The source $453A/$4540
 * trampoline uses inline count $06 to save $B6..$BB. It preserves
 * A/X/Y on entry to $5768/$576A. The caller owns its stack,
 * self-modifying operands and scratch effects, including restoration
 * on the outer RTS. State must initially be zero. Begin writes no RAM. */
bool theron_v1_scene_open_project_begin(const TheronV1SceneOpenProjectSource *,
    const TheronV1SceneOpenScanStep *,TheronV1SceneOpenProject *,
    TheronV1SceneOpenProjectCall *);

/* Enter $5768/$576A after the scratch-save
 * trampoline. Supply the preserved A/X/Y. Project writes through
 * the $570D call using live $42/$43 and $29/$2D/$2E. Decimal
 * arithmetic is excluded. The caller executes $570D and applies
 * all effects. */
bool theron_v1_scene_open_project_after_save(const TheronV1SceneOpenProjectSource *,
    TheronV1SceneOpenProject *,uint8_t *ram,size_t,uint8_t a,uint8_t x,uint8_t y,bool decimal,
    TheronV1SceneOpenProjectCall *);

/* Enter $57C3 with A returned by $570D. Project the comparison and
 * increment, returning A at the source RTS ($57CA/$57CC). The caller
 * resumes open_scan with that value and the live RAM/MPR state. */
bool theron_v1_scene_open_project_finish(const TheronV1SceneOpenProjectSource *,
    TheronV1SceneOpenProject *,const uint8_t *ram,size_t,uint8_t a,
    TheronV1SceneOpenProjectCall *);
/* Execute the source $570D/$570F arithmetic and $57C3 comparison
 * after after_save. The caller owns the outer scratch restore and timing.
 * Both sources must identify the same regional instructions. */
bool theron_v1_scene_open_project_resolve(const TheronV1SceneOpenProjectSource *,
    const TheronV1SceneProjectArithmeticSource *,TheronV1SceneOpenProject *,
    uint8_t *ram,size_t,bool decimal,TheronV1SceneOpenProjectCall *);
#endif
