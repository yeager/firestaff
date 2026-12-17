#ifndef THERON_V1_SCENE_HANDLER_RETURN_H
#define THERON_V1_SCENE_HANDLER_RETURN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t tag; } TheronV1SceneHandlerReturnSource;
typedef struct {
    uint16_t handle;
    uint8_t pose_y, cursor;
    bool scan_again;
} TheronV1SceneHandlerReturn;

bool theron_v1_scene_handler_return_read_us(const uint8_t *, size_t, const char *,
    TheronV1SceneHandlerReturnSource *);
bool theron_v1_scene_handler_return_us(const TheronV1SceneHandlerReturnSource *,
    uint16_t saved_handle, uint8_t saved_y, uint8_t saved_cursor,
    TheronV1SceneHandlerReturn *);

/* US uses relocated handler and scratch operands with the same bounded
 * type-6 return contract. Other handler types remain unsupported. */
bool theron_v1_scene_handler_return_read_jp(const uint8_t *, size_t, const char *,
    TheronV1SceneHandlerReturnSource *);
/* $CC80 restores the original stacked handle. After the far return, $CDBD
 * restores the caller's saved Y to $33, then $CDC0 increments the *current*
 * $B9. The $453A/$4578 far frame saves and restores $B3..$BB, so
 * saved_cursor is the pre-handler $B9, never the temporary $B9 at $CC80.
 * The result ends before $CD9A or $CDC8/$5034. */
bool theron_v1_scene_handler_return_jp(const TheronV1SceneHandlerReturnSource *,
    uint16_t saved_handle, uint8_t saved_y, uint8_t saved_cursor,
    TheronV1SceneHandlerReturn *);
#endif
