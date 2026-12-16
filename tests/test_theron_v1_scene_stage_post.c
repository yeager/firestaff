#include "theron_v1_scene_stage_post.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *field(const char *line, const char *key)
{
    const char *p = strstr(line, key);
    assert(p);
    return p + strlen(key);
}

static unsigned nibble(char c)
{
    if (c >= '0' && c <= '9') return (unsigned)(c - '0');
    if (c >= 'a' && c <= 'f') return (unsigned)(c - 'a' + 10);
    assert(0);
    return 0;
}

static void bytes(const char *line, const char *key, uint8_t *out, size_t n)
{
    const char *p = field(line, key);
    for (size_t i = 0; i < n; ++i)
        out[i] = (uint8_t)((nibble(p[2*i]) << 4u) | nibble(p[2*i+1]));
}

static void state_from_line(const char *line, TheronV1SceneStagePost *s)
{
    bytes(line, "timers=", s->timers, 28);
    bytes(line, "values_a=", s->values_a, 28);
    bytes(line, "values_b=", s->values_b, 28);
    uint8_t flat[320];
    bytes(line, "planes=", flat, sizeof flat);
    for (unsigned p = 0; p < 4; ++p)
        memcpy(s->planes[p], flat + 80*p, 80);
}

int main(void)
{
    TheronV1SceneStagePost state = {0}, original = state;
    uint8_t tail[32] = {0};
    uint32_t sum = 42;
    assert(!theron_v1_scene_stage_post(&state, 4, tail, false, &sum));
    assert(!theron_v1_scene_stage_post(&state, 0, tail, true, &sum));
    assert(!memcmp(&state, &original, sizeof state) && sum == 42);
    assert(!theron_v1_scene_stage_post(NULL, 0, tail, false, &sum));
    assert(!theron_v1_scene_stage_post(&state, 0, NULL, false, &sum));
    assert(!theron_v1_scene_stage_post(&state, 0, tail, false, NULL));

    const char *path = getenv("FIRESTAFF_THERON_V1_STAGE_POST_TRACE");
    if (!path) return 0;
    FILE *f = fopen(path, "r");
    assert(f);
    char line[2048];
    TheronV1SceneStagePost expected;
    unsigned stage = 0, found_begin = 0, found_end = 0;
    uint8_t source[96];
    uint32_t expected_sum = 0;
    while (fgets(line, sizeof line, f)) {
        if (strstr(line, "pc=d5dd ")) {
            assert(!found_begin++);
            stage = (unsigned)strtoul(field(line, "bb="), NULL, 16);
            unsigned x = (unsigned)strtoul(field(line, "x="), NULL, 16);
            assert(x + 32 <= sizeof source);
            bytes(line, "text=", source, sizeof source);
            memcpy(tail, source + x, sizeof tail);
            state_from_line(line, &state);
        } else if (strstr(line, "pc=d6a9 ")) {
            assert(found_begin && !found_end++);
            state_from_line(line, &expected);
            uint8_t b[4];
            bytes(line, "sum=", b, 4);
            for (unsigned i = 0; i < 4; ++i)
                expected_sum |= (uint32_t)b[i] << (8u*i);
        }
    }
    fclose(f);
    assert(found_begin == 1 && found_end == 1 && stage < 4);
    assert(theron_v1_scene_stage_post(&state, (uint8_t)stage, tail, false, &sum));
    assert(!memcmp(&state, &expected, sizeof state));
    assert(sum == expected_sum);
    puts("PASS: authentic JP stage post-processing replay");
    return 0;
}
