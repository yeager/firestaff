#include "dm1_modern_hdr10.h"
#include "../src/engine/m11_dm1_pq.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    float rgb[3] = {0.25f, 1.0f, 4.0f}, out[3];
    dm1_modern_hdr_linear_rgb(rgb, 1.0f, 4.0f, out);
    assert(out[2] > 1.0f && out[2] < 4.0f);
    assert(fabsf(out[0] / out[2] - 0.0625f) < 0.00001f);
    dm1_modern_hdr_linear_rgb(rgb, 1.0f, 1.0f, out);
    assert(fabsf(out[2] - 1.0f) < 0.00001f);
    rgb[0] = 0.2f; rgb[1] = 0.5f; rgb[2] = 1.0f;
    dm1_modern_hdr_linear_rgb(rgb, 1.0f, 4.0f, out);
    for (int i = 0; i < 3; ++i) assert(fabsf(out[i] - rgb[i]) < 0.00001f);
    assert(dm1_modern_srgb8_linear(0) == 0.0f);
    assert(fabsf(dm1_modern_srgb8_linear(255) - 1.0f) < 0.00001f);
    assert(fabsf(dm1_modern_srgb8_linear(128) - 0.21586f) < 0.0001f);
    static M11_PQTable table;
    m11_pq_prepare(&table,203);
    static const struct {float nits; unsigned code;} reference[]={
        {0,0},{.001f,6},{.01f,22},{.1f,64},{1,153},{10,307},{80,497},
        {100,520},{203,594},{1000,769},{4000,923},{10000,1023},{20000,1023}
    };
    for (unsigned i=0;i<sizeof(reference)/sizeof(*reference);i++)
        assert(m11_pq_code(&table,reference[i].nits)==reference[i].code);
    /* Independent forward PQ on a dense logarithmic range. */
    for (int i=-22000;i<=14000;i++) {
        float nits=exp2f(i*0.001f);
        double y=pow(fmin(nits/10000.0,1.0),2610.0/16384.0);
        double pq=pow((0.8359375+18.8515625*y)/(1.0+18.6875*y),78.84375);
        assert(fabs(m11_pq_code(&table,nits)-1023*pq)<0.5001);
    }
    static const struct {uint16_t src[3]; unsigned red,green,blue;} gamut[]={
        {{0x3c00,0,0},545,335,225},{{0,0x3c00,0},479,585,355},
        {{0,0,0x3c00},296,201,582},{{0x4400,0x4000,0x3c00},722,676,608},
        {{0x3c00,0x3c00,0x3c00},594,594,594},{{0x7c00,0x7e00,0xbc00},0,0,0}
    };
    for (unsigned i=0;i<sizeof(gamut)/sizeof(*gamut);i++)
        assert(m11_pq_pixel(&table,gamut[i].src)==
            (0xc0000000u | gamut[i].red | gamut[i].green<<10 | gamut[i].blue<<20));
    /* Two four-row runs differ only in the last blue sample. Include
     * an isolated row and guard the padding in a non-tight upload. */
    uint16_t source[9][3][4]={0};
    uint32_t packed[9][5]={0};
    for (int y=0;y<9;y++) {
        source[y][0][0]=source[y][1][0]=0x3c00;
        source[y][2][2]=y<4?0x3c00:y==4?0x4000:0x4400;
    }
    m11_pq_pack(&table,&source[0][0][0],&packed[0][0],3,9,5);
    for (int y=0;y<9;y++) {
        for (int x=0;x<3;x++) assert(packed[y][x]==m11_pq_pixel(&table,source[y][x]));
        assert(!packed[y][3] && !packed[y][4]);
    }
    m11_pq_prepare(&table,80);
    assert(m11_pq_pixel(&table,gamut[4].src)==(0xc0000000u | 497u | 497u<<10 | 497u<<20));
    return 0;
}
