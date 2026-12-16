#include "theron_v1_scene_stage_words.h"
#include <assert.h>
#include <stddef.h>

static unsigned adc(unsigned a, unsigned b, unsigned *carry)
{
    unsigned sum = a + b + *carry;
    *carry = sum >> 8u;
    return sum & 255u;
}

/* Independent bytewise instruction execution for the source routine. */
static unsigned source_rng(unsigned seed)
{
    unsigned low = seed & 255u, high = seed >> 8u, carry = low >> 7u;
    unsigned a = ((low << 1u) & 255u) | carry;
    carry = low >> 7u;
    a = adc(a, 0x4e, &carry) ^ 0x3a;
    low = a;
    a = adc(a ^ high, 0xc3, &carry);
    return (a << 8u) | low;
}

int main(void)
{
    uint16_t seed = 0x84e8, words[2] = {1, 2};
    assert(!theron_v1_scene_stage_words(&seed, true, words));
    assert(seed == 0x84e8 && words[0] == 1 && words[1] == 2);
    assert(!theron_v1_scene_stage_words(NULL, false, words));
    assert(!theron_v1_scene_stage_words(&seed, false, NULL));
    for (unsigned i = 0; i < 65536u; ++i) {
        seed = (uint16_t)i;
        unsigned a = source_rng(i), b = source_rng(a);
        assert(theron_v1_scene_stage_words(&seed, false, words));
        assert(seed == b && words[0] == 0x05dcu + (a >> 8u) &&
               words[1] == 0x05dcu + (b >> 8u));
    }
    seed = 0x2942;
    assert(theron_v1_scene_stage_words(&seed, false, words));
    assert(words[0] == 0x0660 && words[1] == 0x063e && seed == 0x621a);
    return 0;
}
