#include "theron_v1_scene_intervening.h"
#include <string.h>

static void shape(TheronV1SceneInterveningCommand *out, uint8_t opcode,
    uint8_t control, uint16_t pointer, uint8_t value)
{
    *out = (TheronV1SceneInterveningCommand){
        THERON_SCENE_COMMAND_5E3A,
        {opcode, control, (uint8_t)pointer, (uint8_t)(pointer >> 8), 0},
        4, value
    };
}

bool theron_v1_scene_intervening_plan(TheronV1SceneCommandRegion region,
    uint8_t stage, uint8_t direction, const uint8_t row_bytes[16],
    TheronV1SceneInterveningCommand out[THERON_SCENE_INTERVENING_MAX],
    size_t *count)
{
    if (!row_bytes || !out || !count || stage >= 4u || direction >= 4u ||
        (region != THERON_SCENE_COMMAND_JP && region != THERON_SCENE_COMMAND_US))
        return false;
    const uint16_t band_pointer = region == THERON_SCENE_COMMAND_JP ? 0xc85bu : 0xc869u;
    const uint16_t row_pointer = region == THERON_SCENE_COMMAND_JP ? 0xc8a6u : 0xc8b4u;
    TheronV1SceneInterveningCommand next[THERON_SCENE_INTERVENING_MAX];
    size_t n = 0;
    /* $C81E initializes the opcode to $0F, adds $0E per call,
     * and advances the value stored at $C85B. */
    for (unsigned row = 0; row < 6u; ++row)
        shape(&next[n++], (uint8_t)(0x0fu + 0x0eu * row), 0x0c,
              band_pointer, (uint8_t)(0x60u + 6u * direction + row));
    /* $C86F calls $B920 with five inline bytes. */
    next[n++] = (TheronV1SceneInterveningCommand){
        THERON_SCENE_COMMAND_B920, {0, 0x0a, 0x16, 0x45, 0x09}, 5, 0
    };
    /* $C87E..C8A3 stops at the first zero $2CFB entry. */
    for (unsigned row = 0; row < 4u; ++row) {
        uint8_t value = row_bytes[stage + 4u * row];
        if (!value) break;
        shape(&next[n++], (uint8_t)(0x0fu + 9u * row), 0x18,
              row_pointer, value);
    }
    memcpy(out, next, n * sizeof next[0]);
    *count = n;
    return true;
}
