#ifndef THERON_V1_SCENE_IDLE_DISPATCH_H
#define THERON_V1_SCENE_IDLE_DISPATCH_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t lookup[26];
    bool ready,jp;
} TheronV1SceneIdleDispatchSource;

bool theron_v1_scene_idle_dispatch_read(const uint8_t *,size_t,const char *,
    TheronV1SceneIdleDispatchSource *);

typedef struct {
    uint8_t zp_db,mode_290d,repeat_2920,sprite_x_2e7a,sprite_y_2e3a;
    uint8_t sprite_flags_2eba,visibility_2e1c; /* US sprite fields are +1 */
} TheronV1SceneIdleDispatchState;

typedef enum {
    THERON_IDLE_DISPATCH_INVALID=-1,
    THERON_IDLE_DISPATCH_RETURN,
    THERON_IDLE_DISPATCH_SEARCH
} TheronV1SceneIdleDispatchRoute;

/* Enter at JP $D41A / US $D428. The nonzero $DB path stores a mode
 * and jumps to $D479/$D487, including when the selected mode is zero
 * or $FF. The zero $DB path clamps sprite shadows and returns.
 * The $D588/$D596 call here starts X=$18, using 26 code/data bytes.
 * No search or later movement is executed. Invalid input leaves state intact.
 */
TheronV1SceneIdleDispatchRoute theron_v1_scene_idle_dispatch(
    const TheronV1SceneIdleDispatchSource *,TheronV1SceneIdleDispatchState *);
#endif
