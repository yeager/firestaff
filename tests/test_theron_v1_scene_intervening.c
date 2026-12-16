#include "theron_v1_scene_intervening.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    TheronV1SceneInterveningCommand out[THERON_SCENE_INTERVENING_MAX];
    uint8_t rows[16];
    size_t count = 0;
    for (unsigned region = 0; region < 2; ++region)
        for (unsigned stage = 0; stage < 4; ++stage)
            for (unsigned direction = 0; direction < 4; ++direction)
                for (unsigned mask = 0; mask < 16; ++mask) {
                    for (unsigned i = 0; i < 16; ++i) rows[i] = (uint8_t)(i + 1);
                    for (unsigned row = 0; row < 4; ++row)
                        if (!(mask & (1u << row))) rows[stage + 4u * row] = 0;
                    assert(theron_v1_scene_intervening_plan(region, stage, direction,
                                                           rows, out, &count));
                    unsigned n = 0;
                    while (n < 4 && (mask & (1u << n))) ++n;
                    assert(count == 7u + n);
                    for (unsigned i = 0; i < 6; ++i) {
                        unsigned pointer = region ? 0xc869 : 0xc85b;
                        assert(out[i].kind == THERON_SCENE_COMMAND_5E3A);
                        assert(out[i].length == 4 && out[i].inline_bytes[0] == 15 + 14*i);
                        assert(out[i].inline_bytes[1] == 12);
                        assert(out[i].inline_bytes[2] == (pointer & 255));
                        assert(out[i].inline_bytes[3] == (pointer >> 8));
                        assert(out[i].pointed_value == 0x60 + 6*direction + i);
                    }
                    assert(out[6].kind == THERON_SCENE_COMMAND_B920 && out[6].length == 5);
                    assert(!memcmp(out[6].inline_bytes, (uint8_t[]){0,10,22,69,9}, 5));
                    for (unsigned i = 0; i < n; ++i) {
                        unsigned pointer = region ? 0xc8b4 : 0xc8a6;
                        assert(out[7+i].kind == THERON_SCENE_COMMAND_5E3A);
                        assert(out[7+i].inline_bytes[0] == 15 + 9*i);
                        assert(out[7+i].inline_bytes[1] == 24);
                        assert(out[7+i].inline_bytes[2] == (pointer & 255));
                        assert(out[7+i].inline_bytes[3] == (pointer >> 8));
                        assert(out[7+i].pointed_value == rows[stage + 4*i]);
                    }
                }
    memset(out, 0x55, sizeof out);
    TheronV1SceneInterveningCommand before[THERON_SCENE_INTERVENING_MAX];
    memcpy(before, out, sizeof out);
    count = 99;
    assert(!theron_v1_scene_intervening_plan(0, 4, 0, rows, out, &count));
    assert(!theron_v1_scene_intervening_plan(0, 0, 4, rows, out, &count));
    assert(!theron_v1_scene_intervening_plan(2, 0, 0, rows, out, &count));
    assert(count == 99 && !memcmp(before, out, sizeof out));
    return 0;
}
