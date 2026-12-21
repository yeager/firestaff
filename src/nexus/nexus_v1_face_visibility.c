#include "nexus_v1_face_visibility.h"

#include <stddef.h>

static uint32_t mac_fixed(const int32_t a[3], const int32_t b[3])
{
    uint64_t accumulator = 0;
    unsigned i;
    for (i = 0; i < 3; ++i)
        accumulator += (uint64_t)((int64_t)a[i] * b[i]);
    return (uint32_t)(accumulator >> 16);
}

static int32_t signed_word(uint32_t value)
{
    if (value <= INT32_MAX) return (int32_t)value;
    return -1 - (int32_t)(UINT32_MAX - value);
}

int nexus_v1_face_transform_normal(const int32_t matrix[12],
                                    const int32_t normal[3],
                                    int32_t transformed[3])
{
    int32_t result[3];
    unsigned row;
    if (!matrix || !normal || !transformed) return 0;
    for (row = 0; row < 3; ++row)
        result[row] = signed_word(mac_fixed(matrix + 4 * row, normal));
    for (row = 0; row < 3; ++row) transformed[row] = result[row];
    return 1;
}

int nexus_v1_face_normal_shade(const int32_t normal[3],
    const int32_t direction[3], uint32_t *shade)
{
    uint32_t bucket;
    if (!normal || !direction || !shade) return 0;
    bucket = ((mac_fixed(normal, direction) + UINT32_C(65536)) * UINT32_C(16)) >> 16;
    *shade = bucket < 32 ? bucket : 31;
    return 1;
}

int nexus_v1_face_visibility_flags(const int32_t normal[3],
                                    const int32_t direction[3],
                                    const int32_t first[3],
                                    const int32_t second[3],
                                    uint32_t *flags)
{
    const int32_t *vertex;
    uint32_t bucket, facing, result;
    if (!normal || !direction || !first || !second || !flags) return 0;
    vertex = first[2] ? first : second;
    /* 0608EF12..0608EF1A also skips the depth marker one. */
    if (!vertex[2] || vertex[2] == 1) {
        *flags = UINT32_C(0xffff0000);
        return 1;
    }
    /* The bucket path increments MACH before XTRCT at 0x0608ef68. */
    nexus_v1_face_normal_shade(normal, direction, &bucket);
    facing = mac_fixed(normal, vertex);
    /* SH-2 neg followed by cmp/pl also rejects the INT32_MIN case. */
    result = bucket;
    if (!(facing & UINT32_C(0x80000000)) || facing == UINT32_C(0x80000000))
        result |= UINT32_C(0xffff0000);
    *flags = result;
    return 1;
}
