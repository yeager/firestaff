#include "theron_v1_body_armor_average_source.h"

#include <assert.h>
#include <stdio.h>

/* Byte-register model of $5A74 for the bounded dividend/divisor domain. */
static unsigned int source_divide(unsigned int divisor, unsigned int sum) {
    unsigned int a = divisor, x = sum & 255u, high = sum >> 8u, y = 0u;
    unsigned int shifts = 0u, scaled;
    assert(divisor && high < divisor);
    while (a <= high) {
        ++shifts;
        a = (a << 1u) & 255u;
    }
    scaled = a;
    y = shifts + 8u;
    a = high;
    do {
        unsigned int carry, overflow, tmp = a;
        a = x;
        x = tmp;
        carry = a >> 7u;
        a = (a << 1u) & 255u;
        tmp = a;
        a = x;
        x = tmp;
        overflow = a >> 7u;
        a = ((a << 1u) | carry) & 255u;
        if (overflow || a >= scaled) {
            a = (a - scaled) & 255u;
            x = (x + 1u) & 255u;
        }
    } while (--y);
    return x;
}

static void check(uint8_t mask, const uint8_t defenses[6]) {
    unsigned int sum = 0u, count = 0u;
    uint8_t average = 255u;
    for (unsigned int part = 0u; part < 6u; ++part) {
        if (mask & (1u << part)) {
            sum += defenses[part];
            ++count;
        }
    }
    assert(theron_v1_source_body_armor_average(mask, defenses, &average));
    assert(average == (count ? source_divide(count, sum) : 0u));
}

int main(void) {
    uint8_t defenses[6], average = 99u;
    /* Every possible sum for every count exercises division and byte carry. */
    for (unsigned int count = 1u; count <= 6u; ++count) {
        for (unsigned int sum = 0u; sum <= count * 100u; ++sum) {
            unsigned int left = sum;
            for (unsigned int part = 0u; part < 6u; ++part) {
                defenses[part] = (uint8_t)(left > 100u ? 100u : left);
                left -= defenses[part];
            }
            check((uint8_t)((1u << count) - 1u), defenses);
        }
    }
    /* Exercise arbitrary bit positions, ignored upper bits and mixed values. */
    for (unsigned int mask = 0u; mask <= 255u; ++mask) {
        for (unsigned int seed = 0u; seed <= 100u; ++seed) {
            for (unsigned int part = 0u; part < 6u; ++part)
                defenses[part] = (uint8_t)((seed + part * 31u) % 101u);
            check((uint8_t)mask, defenses);
        }
    }
    assert(theron_v1_source_body_armor_average(0xc0u, NULL, &average));
    assert(average == 0u);
    assert(!theron_v1_source_body_armor_average(1u, NULL, &average));
    assert(!theron_v1_source_body_armor_average(0u, defenses, NULL));
    defenses[2] = 101u;
    assert(!theron_v1_source_body_armor_average(4u, defenses, &average));
    assert(theron_v1_source_body_armor_average(1u, defenses, &average));
    puts("PASS: theron_v1_body_armor_average_source");
    return 0;
}
