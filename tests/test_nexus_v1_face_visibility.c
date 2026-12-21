#include "nexus_v1_face_visibility.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <limits.h>
#include <stddef.h>

int main(void)
{
    const int32_t identity[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const int32_t normal[3] = {0,0,65536};
    const int32_t forward[3] = {0,0,65536};
    const int32_t back[3] = {0,0,-65536};
    const int32_t zero[3] = {0,0,0};
    const int32_t marker[3] = {0,0,1};
    int32_t transformed[3] = {0,0,0};
    uint32_t flags = 0;
    assert(nexus_v1_face_transform_normal(identity, normal, transformed));
    assert(transformed[2] == 65536);
    assert(nexus_v1_face_visibility_flags(normal, forward, back, zero, &flags));
    assert(flags == 31);
    assert(nexus_v1_face_visibility_flags(normal, forward, forward, zero, &flags));
    assert(flags == UINT32_C(0xffff001f));
    assert(nexus_v1_face_visibility_flags(normal, forward, zero, back, &flags));
    assert(flags == 31);
    assert(nexus_v1_face_visibility_flags(normal, forward, zero, zero, &flags));
    assert(flags == UINT32_C(0xffff0000));
    assert(nexus_v1_face_visibility_flags(normal, forward, marker, back, &flags));
    assert(flags == UINT32_C(0xffff0000));
    assert(nexus_v1_face_visibility_flags(normal, forward, zero, marker, &flags));
    assert(flags == UINT32_C(0xffff0000));
    assert(!nexus_v1_face_visibility_flags(NULL, forward, back, zero, &flags));
    assert(flags == UINT32_C(0xffff0000));
    return 0;
}
