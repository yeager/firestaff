#ifndef THERON_V1_SCENE_DIRECTION_COORDINATES_H
#define THERON_V1_SCENE_DIRECTION_COORDINATES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { bool ready, jp; } TheronV1SceneCoordinateSource;

/* Authenticate the regional $D515 pointer setup and $D539 loop. */
bool theron_v1_scene_coordinate_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneCoordinateSource *out);

typedef struct {
    uint8_t c9, ca, control, y;
    uint16_t records;
} TheronV1SceneCoordinateResult;

typedef enum {
    THERON_COORDINATES_INVALID=-1,
    THERON_COORDINATES_RETURN,
    THERON_COORDINATES_CONTINUE
} TheronV1SceneCoordinateRoute;

/* Enter at JP $D539 / US $D547, after the caller has resolved $C5/$C6
 * and executed the preceding $D515..$D536 work. Y starts at 2.
 * window[i] is the current byte read through ($C5),Y for Y=i. The caller
 * owns the active bank mapping and any mutable source data. Each record
 * stores C9 and CA, then reads a control byte. $FF repeats, zero returns,
 * and other values continue at $D54C (US $D55A). The latter path and all
 * subsequent movement work remain caller-owned.
 *
 * A complete 256-byte window is required. An endless $FF control cycle
 * is rejected after all Y values have been visited. Failure leaves out
 * unchanged. This function does not establish that the source called it. */
TheronV1SceneCoordinateRoute theron_v1_scene_direction_coordinates(
    const TheronV1SceneCoordinateSource *source, const uint8_t *window,
    size_t size, TheronV1SceneCoordinateResult *out);
/* Resolve the $D515 table through the caller's live MPR3 bank view.
 * entry is A at $D515, established by the caller's preceding control flow.
 * Only entries 1..12 and pointers whose entire Y window stays in MPR3 are
 * supported. The caller must establish the live bank mapping and source
 * entry. This does not execute $D515..$D536 or the later collision checks.
 * On failure both outputs remain unchanged. */
TheronV1SceneCoordinateRoute theron_v1_scene_direction_coordinates_bank(
    const TheronV1SceneCoordinateSource *source, const uint8_t *mpr3,
    size_t size, uint8_t entry, uint16_t *pointer,
    TheronV1SceneCoordinateResult *out);
#endif
