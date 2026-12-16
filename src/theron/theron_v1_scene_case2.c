#include "theron_v1_scene_case2.h"

bool theron_v1_scene_case2_begin(uint8_t *stage_flags, uint8_t stage,
    uint8_t stage_count, TheronV1SceneCase2Cursor *cursor)
{
    if (!stage_flags || !cursor || !stage_count || stage_count > 8u ||
        stage >= stage_count) return false;
    *stage_flags |= 0x5bu;
    *cursor = (TheronV1SceneCase2Cursor){stage, 0, THERON_SCENE2_REDISPATCH};
    return true;
}

bool theron_v1_scene_case2_advance(TheronV1SceneCase2Cursor *cursor)
{
    if (!cursor || cursor->stage >= 8u || cursor->row >= 30u) return false;
    switch (cursor->action) {
    case THERON_SCENE2_REDISPATCH: cursor->action = THERON_SCENE2_CB65; break;
    case THERON_SCENE2_CB65: cursor->action = THERON_SCENE2_CB73; break;
    case THERON_SCENE2_CB73:
        cursor->row = 0;
        cursor->action = THERON_SCENE2_D69C;
        break;
    case THERON_SCENE2_D69C:
        if (++cursor->row == 30u) {
            cursor->row = 29u;
            cursor->action = THERON_SCENE2_43C5;
        }
        break;
    case THERON_SCENE2_43C5: cursor->action = THERON_SCENE2_437E; break;
    case THERON_SCENE2_437E: cursor->action = THERON_SCENE2_INC_2926; break;
    case THERON_SCENE2_INC_2926: cursor->action = THERON_SCENE2_420A; break;
    case THERON_SCENE2_420A: cursor->action = THERON_SCENE2_DONE; break;
    default: return false;
    }
    return true;
}
