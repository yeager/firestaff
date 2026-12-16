#include "theron_v1_text_copy.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t dst[258], old[258];
static TheronV1TextCopyResult result;

static void reset(void)
{
    memset(dst, 0x55, sizeof dst);
    memcpy(old, dst, sizeof dst);
    result = (TheronV1TextCopyResult){0xa5, 0x5a, 0, 0};
}

int main(void)
{
    const uint8_t sample[] = {'A', 0x0a, 0x80, 0, 'B', 0};
    reset();
    assert(theron_v1_text_copy(sample, sizeof sample, dst, sizeof dst,
                               0, 0x20, 1, 254, &result));
    const uint8_t expected[] = {'A', 0x20, 0x80, 0, 'B', 0, 0};
    assert(!memcmp(dst+1, expected, sizeof expected));
    assert(result.end_x == 5 && result.newline_count == 0);
    assert(result.end_y == 'B' && result.accumulator == 0);
    reset();
    const uint8_t empty[] = {0};
    assert(theron_v1_text_copy(empty, 1, dst, sizeof dst, 0, 0x20, 0, 255, &result));
    assert(dst[1] == 0x81 && dst[2] == 0x81 && result.newline_count == 0);
    assert(result.end_y == 0x55 && result.accumulator == 0x81);
    reset();
    dst[0] = 0x20;
    assert(theron_v1_text_copy(empty, 1, dst, sizeof dst, 0, 0x20, 2, 7, &result));
    assert(dst[1] == 0 && dst[2] == 0 && result.newline_count == 7);
    reset();
    const uint8_t pair[] = {0xff, 0x0a, 0};
    assert(theron_v1_text_copy(pair, sizeof pair, dst, sizeof dst, 255, 0x20, 0, 4, &result));
    assert(dst[256] == 0xff && dst[1] == 0x0a);
    assert(dst[2] == 0x81 && dst[3] == 0x81);
    assert(result.end_x == 1 && result.newline_count == 5);
    for (unsigned first = 1; first < 256; ++first) {
        for (unsigned second = 0; second < 256; ++second) {
            uint8_t input[] = {(uint8_t)first, (uint8_t)second, 0};
            reset();
            /* For a one-byte first character, byte 2 may itself be
             * a two-byte lead. Supply a terminator after its payload. */
            uint8_t padded[] = {input[0], input[1], 0, 0};
            assert(theron_v1_text_copy(padded, sizeof padded, dst, sizeof dst,
                                       0, 0x20, 1, 0, &result));
            if (first & 0x80u) {
                assert(dst[1] == first && dst[2] == second && result.end_x == 2);
            } else if (!second) {
                assert(dst[1] == (first == 10 ? 0x20 : first) && result.end_x == 1);
            }
        }
    }
    reset();
    const uint8_t truncated[] = {0x80};
    assert(!theron_v1_text_copy(truncated, 1, dst, sizeof dst, 0, 0, 0, 0, &result));
    assert(!memcmp(dst, old, sizeof dst) && result.end_x == 0xa5);
    uint8_t cycle[256];
    memset(cycle, 1, sizeof cycle);
    cycle[127] = 0;
    assert(theron_v1_text_copy(cycle, sizeof cycle, dst, sizeof dst, 0x85, 0, 0, 0, &result));
    assert(result.end_x == 4 && dst[5] == 0x81 && dst[6] == 0x81);
    reset();
    for (unsigned x = 0x82; x <= 0x84; ++x) {
        assert(!theron_v1_text_copy(empty, 1, dst, sizeof dst, x, 0, 0, 0, &result));
        assert(!memcmp(dst, old, sizeof dst) && result.end_x == 0xa5);
    }
    const uint8_t alias[] = {'A', 0};
    assert(!theron_v1_text_copy(alias, sizeof alias, dst, sizeof dst, 0x83, 0, 0, 0, &result));
    assert(!memcmp(dst, old, sizeof dst));
    memset(cycle, 1, sizeof cycle);
    assert(!theron_v1_text_copy(cycle, sizeof cycle, dst, sizeof dst, 0, 0, 0, 0, &result));
    assert(!theron_v1_text_copy(empty, 1, dst, 257, 0, 0, 0, 0, &result));
    assert(!theron_v1_text_copy(dst, 1, dst, sizeof dst, 0, 0, 0, 0, &result));
    assert(!memcmp(dst, old, sizeof dst) && result.end_x == 0xa5);
    puts("PASS: bounded text copy loop");
    return 0;
}
