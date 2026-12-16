#ifndef THERON_V1_SCENE_DIRECTION_SPECIAL_H
#define THERON_V1_SCENE_DIRECTION_SPECIAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t table[14];
    bool ready, jp;
} TheronV1SceneDirectionSpecialSource;

/* Authenticate the regional $D588/$D596 helper and its adjacent table. */
bool theron_v1_scene_direction_special_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionSpecialSource *out);

typedef struct {
    uint8_t a,x,y;
    bool n,z,c,read_visibility;
} TheronV1SceneDirectionSpecialResult;

/* Enter the $D530 BSR with X=$0C, Y=$02, after the $FE marker.
 * sprite_x is the live $2E7A (US $2E7B). visibility is $2E1C
 * (US $2E1D), sampled only on the indicated path. Supply the live
 * $D5A7/$D5B5 code-table bytes. Changed tables and incomplete views
 * are rejected. The helper writes no RAM. The caller stores A at
 * $C8, reloads Y=2 and X=$290E, then continues at $D539.
 * N/Z/C are the return flags. Other CPU flags are unchanged.
 * Failure leaves out unchanged. */
bool theron_v1_scene_direction_special(
    const TheronV1SceneDirectionSpecialSource *source,
    const uint8_t *live_table,size_t size,uint8_t sprite_x,uint8_t visibility,
    TheronV1SceneDirectionSpecialResult *out);
#endif
