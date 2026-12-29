#include "csb_v22_actor_detail.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    uint8_t albedo[3 * 3 * 4] = {0};
    uint8_t detail[sizeof(albedo)];
    uint8_t before[sizeof(detail)];
    int x, y;
    for (y = 0; y < 3; ++y)
        for (x = 0; x < 3; ++x) {
            size_t i = ((size_t)y * 3u + (size_t)x) * 4u;
            albedo[i] = albedo[i + 1u] = albedo[i + 2u] =
                (uint8_t)(x * 100);
            albedo[i + 3u] = 255;
        }
    albedo[3] = 0;
    assert(csb_v22_actor_detail_build(
        albedo, sizeof(albedo), 3, 3, detail, sizeof(detail)));
    assert(detail[0] == 0 && detail[1] == 0 &&
           detail[2] == 0 && detail[3] == 0);
    assert(detail[(4u * 4u)] < 128u);
    assert(detail[(4u * 4u) + 1u] == 128u);
    assert(detail[(4u * 4u) + 2u] > 128u);
    assert(detail[(4u * 4u) + 3u] < 230u);
    {
        uint8_t edge_albedo[3 * 3 * 4] = {0};
        uint8_t edge_detail[sizeof(edge_albedo)];
        size_t center = 4u * 4u;
        size_t transparent_left = 3u * 4u;
        for (x = 0; x < 9; ++x) {
            edge_albedo[(size_t)x * 4u] = 128u;
            edge_albedo[(size_t)x * 4u + 1u] = 128u;
            edge_albedo[(size_t)x * 4u + 2u] = 128u;
            edge_albedo[(size_t)x * 4u + 3u] = 255u;
        }
        edge_albedo[transparent_left] = 255u;
        edge_albedo[transparent_left + 1u] = 0u;
        edge_albedo[transparent_left + 2u] = 0u;
        edge_albedo[transparent_left + 3u] = 0u;
        assert(csb_v22_actor_detail_build(
            edge_albedo, sizeof(edge_albedo), 3, 3,
            edge_detail, sizeof(edge_detail)));
        assert(edge_detail[center] == 128u &&
               edge_detail[center + 1u] == 128u &&
               edge_detail[center + 2u] == 255u &&
               edge_detail[center + 3u] == 230u);
    }
    memcpy(before, detail, sizeof(detail));
    assert(!csb_v22_actor_detail_build(
        albedo, sizeof(albedo), 3, 3, detail, sizeof(detail) - 1u));
    assert(memcmp(before, detail, sizeof(detail)) == 0);
    {
        uint8_t wide_albedo[144 * 2 * 4];
        uint8_t wide_detail[sizeof(wide_albedo)];
        memset(wide_albedo, 128, sizeof(wide_albedo));
        for (x = 0; x < 144 * 2; ++x)
            wide_albedo[(size_t)x * 4u + 3u] = 255u;
        assert(csb_v22_actor_detail_build(
            wide_albedo, sizeof(wide_albedo), 144, 2,
            wide_detail, sizeof(wide_detail)));
        assert(wide_detail[(143u * 4u) + 2u] > 128u);
        assert(!csb_v22_actor_detail_build(
            wide_albedo, sizeof(wide_albedo), 145, 2,
            wide_detail, sizeof(wide_detail)));
    }
    {
        uint8_t color[5 * 4] = {0, 0, 0, 0, 10, 20, 30, 255,
                                0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        uint8_t normal[sizeof(color)] = {0};
        normal[4] = 128; normal[5] = 129; normal[6] = 255; normal[7] = 200;
        assert(csb_v22_actor_detail_extend_border(
            color, sizeof(color), 5, 1, normal, sizeof(normal)));
        assert(color[0] == 10 && color[1] == 20 && color[2] == 30 && color[3] == 0);
        assert(color[8] == 10 && color[11] == 0 && normal[11] == 200);
        assert(color[12] == 0 && normal[15] == 0);
        assert(!csb_v22_actor_detail_extend_border(
            color, sizeof(color) - 1u, 5, 1, normal, sizeof(normal)));
    }
    {
        uint8_t tall_albedo[101 * 4];
        uint8_t tall_detail[sizeof(tall_albedo)];
        memset(tall_albedo, 128, sizeof(tall_albedo));
        for (y = 0; y < 101; ++y)
            tall_albedo[(size_t)y * 4u + 3u] = 255u;
        assert(csb_v22_actor_detail_build(
            tall_albedo, sizeof(tall_albedo), 1, 101,
            tall_detail, sizeof(tall_detail)));
        assert(!csb_v22_actor_detail_build(
            tall_albedo, sizeof(tall_albedo), 1, 102,
            tall_detail, sizeof(tall_detail)));
    }
    {
        const size_t bytes = 576u * 384u * 4u;
        uint8_t *large = malloc(bytes), *normal = malloc(bytes);
        assert(large && normal);
        for (size_t i = 0; i < bytes; i += 4) {
            large[i] = large[i+1] = large[i+2] = (uint8_t)((i/4) % 256);
            large[i+3] = 255;
        }
        assert(csb_v22_actor_detail_build(large, bytes, 576, 384, normal, bytes));
        assert(normal[4*100] < 128 && normal[4*100+2] > 128);
        assert(csb_v22_actor_detail_extend_border(
            large, bytes, 576, 384, normal, bytes));
        assert(!csb_v22_actor_detail_build(large, bytes, 575, 384, normal, bytes));
        free(normal);
        free(large);
    }
    assert(csb_v22_actor_texture_size_valid(1152,768));
    assert(!csb_v22_actor_texture_size_valid(1152,769));
    assert(!csb_v22_actor_texture_size_valid(1153,768));
    assert(csb_v22_actor_texture_size_valid(32,123));
    assert(!csb_v22_actor_texture_size_valid(32,124));
    assert(!csb_v22_actor_texture_size_valid(33,123));
    puts("CSB V2.2 actor detail: source gradient, transparency, bounds ok");
    return 0;
}
