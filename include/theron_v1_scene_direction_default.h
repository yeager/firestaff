#ifndef THERON_V1_SCENE_DIRECTION_DEFAULT_H
#define THERON_V1_SCENE_DIRECTION_DEFAULT_H

#include "theron_v1_scene_direction_check.h"

typedef struct {
    TheronV1SceneDirectionSpecialSource special;
    bool ready,jp;
} TheronV1SceneDirectionDefaultSource;

bool theron_v1_scene_direction_default_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionDefaultSource *);

/* Additional live inputs at $D4EC/$D4FA. The $D588/$D596 table is read
 * from the current mapping. Y is preserved unless the helper reads
 * visibility. $DB is tested only for modes >= $0D. */
typedef struct {
    const TheronV1SceneDirectionDefaultSource *source;
    const uint8_t *table;
    size_t table_size;
    uint8_t db,entry_y,visibility;
} TheronV1SceneDirectionDefaultInputs;

/* Execute only the $D4FE path: mode zero, or mode >= $0D with
 * $DB zero. The latter clears mode. The pointer in the receipt is
 * zero because this path does not read or write $C5/$C6.
 * Unsupported inputs leave mode, sprite and receipt unchanged. */
bool theron_v1_scene_direction_check_default(
    const TheronV1SceneDirectionDefaultInputs *,uint8_t *mode,
    TheronV1SceneDirectionSprite *,TheronV1SceneDirectionCheckReceipt *);
#endif
