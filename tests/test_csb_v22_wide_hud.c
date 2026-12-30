#include "csb_v22_wide_hud.h"
#include "csb_v22_half.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void check_hdr(int vy)
{
    CSB_V22_WideHud layout;
    uint8_t indices[320 * 200] = {0}, palette[256][3] = {{0}};
    size_t count = 640u * 400u * 4u;
    float *pixels = malloc(count * sizeof(*pixels));
    assert(pixels);
    assert(csb_v22_wide_hud_layout(640, 400, vy, &layout));
    for (size_t i = 0; i < count; ++i) pixels[i] = 2.0f;
    palette[0][0] = 63; palette[0][1] = 32;
    assert(!csb_v22_wide_hud_composite_hdr(&layout, indices, palette, pixels, count - 1));
    assert(csb_v22_wide_hud_composite_hdr(&layout, indices, palette, pixels, count));
    assert(pixels[0] == 1.0f && fabsf(pixels[1] - 0.223228f) < 0.001f);
    assert(pixels[2] == 0.0f && pixels[3] == 1.0f);
    assert(pixels[((size_t)100 * 640 + 300) * 4] == 2.0f);
    palette[0][0] = 64;
    assert(!csb_v22_wide_hud_composite_hdr(&layout, indices, palette, pixels, count));
    for (int i = 0; i < 256; ++i)
        for (int c = 0; c < 3; ++c) palette[i][c] = (uint8_t)((i * (c + 1)) & 63);
    for (int y = 0; y < 200; ++y)
        for (int x = 0; x < 320; ++x) indices[y * 320 + x] = (uint8_t)(x + y * 3);
    for (size_t i = 0; i < count; ++i) pixels[i] = 2.0f;
    assert(csb_v22_wide_hud_composite_hdr(&layout, indices, palette, pixels, count));
    for (int y = 0; y < 400; ++y) for (int x = 0; x < 640; ++x) {
        int sx, sy;
        float *p = pixels + ((size_t)y * 640 + x) * 4;
        if (!csb_v22_wide_hud_hit(&layout, x, y, &sx, &sy)) {
            assert(p[0] == 2.0f && p[3] == 2.0f);
            continue;
        }
        for (int c = 0; c < 3; ++c) {
            int v = palette[indices[sy * 320 + sx]][c];
            float s = (float)((v << 2) | (v >> 4)) / 255.0f;
            float expected = s <= 0.04045f ? s / 12.92f : powf((s + 0.055f) / 1.055f, 2.4f);
            assert(fabsf(p[c] - expected) < 0.00001f);
        }
        assert(p[3] == 1.0f);
    }
    uint16_t *half=malloc(count*sizeof(*half));
    assert(half);
    for (size_t i=0;i<count;++i) half[i]=csb_v22_float_to_half(2.0f);
    assert(!csb_v22_wide_hud_composite_hdr_half(&layout,indices,palette,half,count-1));
    assert(csb_v22_wide_hud_composite_hdr_half(&layout,indices,palette,half,count));
    for (size_t i=0;i<count;++i) assert(half[i]==csb_v22_float_to_half(pixels[i]));
    free(half);
    free(pixels);
}

static void check_layout(int vy)
{
    CSB_V22_WideHud layout, wide, uhd, unchanged;
    int sx = -1, sy = -1;
    assert(csb_v22_wide_hud_layout(320, 200, vy, &layout));
    assert(layout.destination[2].x == 224);
    assert(csb_v22_wide_hud_hit(&layout, 223, vy - 1, &sx, &sy));
    assert(sx == 223 && sy == vy - 1);
    assert(csb_v22_wide_hud_hit(&layout, 0, vy + 136, &sx, &sy));
    assert(sx == 0 && sy == vy + 136);
    assert(csb_v22_wide_hud_hit(&layout, 319, 199, &sx, &sy));
    assert(sx == 319 && sy == 199);
    sx = sy = -1;
    assert(!csb_v22_wide_hud_hit(&layout, 100, vy, &sx, &sy));
    assert(sx == -1 && sy == -1);
    assert(csb_v22_wide_hud_layout(3840, 1080, vy, &wide));
    /* The 1728-pixel HUD stays together, centred between the side views. */
    assert(wide.destination[0].x == 1056 && wide.destination[1].x == 1056);
    assert(wide.destination[2].x == 1056 + wide.destination[0].width);
    assert(wide.destination[2].x + wide.destination[2].width == 2784);
    int last = 2783;
    assert(csb_v22_wide_hud_hit(&wide, last, 1079, &sx, &sy));
    assert(sx == 319 && sy == 199);
    assert(!csb_v22_wide_hud_hit(&wide, 3839, 1079, &sx, &sy));
    assert(!csb_v22_wide_hud_hit(&wide, 1055, 0, &sx, &sy));
    assert(!csb_v22_wide_hud_hit(&wide, 2000, 500, &sx, &sy));
    assert(csb_v22_wide_hud_layout(3840, 2160, vy, &uhd));
    assert(uhd.destination[2].x + uhd.destination[2].width == 3648);
    unchanged = layout;
    assert(!csb_v22_wide_hud_layout(3841, 1080, vy, &layout));
    assert(!memcmp(&layout, &unchanged, sizeof(layout)));
    assert(!csb_v22_wide_hud_layout(320, 200, 32, &layout));
    assert(!csb_v22_wide_hud_layout(0, 200, vy, &layout));
}

static void check_message_rows(void)
{
    CSB_V22_WideHud layout;
    int sx, sy;
    /* At 2x scale and 720 by 400 there are 80 extra world columns. */
    assert(csb_v22_wide_hud_layout(720, 400, 33, &layout));
    for (int y = 338; y < 400; ++y) {
        for (int x = 0; x < 640; ++x) {
            assert(csb_v22_wide_hud_hit(&layout, x + 40, y, &sx, &sy));
            assert(sx == x / 2 && sy == y / 2);
        }
        assert(!csb_v22_wide_hud_hit(&layout, 39, y, &sx, &sy));
        assert(!csb_v22_wide_hud_hit(&layout, 680, y, &sx, &sy));
    }
    assert(csb_v22_wide_hud_hit(&layout, 679, 337, &sx, &sy));
    assert(sx == 319 && sy == 168);
    assert(csb_v22_wide_hud_layout(720, 400, 31, &layout));
    assert(csb_v22_wide_hud_hit(&layout, 487, 399, &sx, &sy));
    assert(sx == 223 && sy == 199);
    assert(!csb_v22_wide_hud_hit(&layout, 680, 399, &sx, &sy));
    assert(csb_v22_wide_hud_hit(&layout, 488, 399, &sx, &sy));
    assert(sx == 224 && sy == 199);
}

static void check_world_rects(int width, int height, int vy)
{
    CSB_V22_WideHud layout, bad;
    CSB_V22_HudRect rects[CSB_V22_HUD_MAX_WORLD_RECTS], saved[CSB_V22_HUD_MAX_WORLD_RECTS];
    int count=-1;
    memset(rects,0x55,sizeof(rects));
    memcpy(saved,rects,sizeof(rects));
    assert(csb_v22_wide_hud_layout(width,height,vy,&layout));
    assert(!csb_v22_wide_hud_world_rects(&layout,rects,0,&count));
    assert(count==-1 && !memcmp(rects,saved,sizeof(rects)));
    bad=layout; ++bad.destination[0].width;
    assert(!csb_v22_wide_hud_world_rects(&bad,rects,CSB_V22_HUD_MAX_WORLD_RECTS,&count));
    assert(count==-1 && !memcmp(rects,saved,sizeof(rects)));
    assert(csb_v22_wide_hud_world_rects(&layout,rects,CSB_V22_HUD_MAX_WORLD_RECTS,&count));
    int64_t area=0, hud_area=0;
    for (int i=0;i<3;++i)
        hud_area+=(int64_t)layout.destination[i].width*layout.destination[i].height;
    for (int i=0;i<count;++i) {
        CSB_V22_HudRect a=rects[i];
        assert(a.x>=0 && a.y>=0 && a.width>0 && a.height>0 &&
            a.x+a.width<=width && a.y+a.height<=height);
        area+=(int64_t)a.width*a.height;
        for (int j=0;j<i+3;++j) {
            CSB_V22_HudRect b=j<i ? rects[j] : layout.destination[j-i];
            assert(a.x>=b.x+b.width || b.x>=a.x+a.width ||
                   a.y>=b.y+b.height || b.y>=a.y+a.height);
        }
    }
    assert(area+hud_area==(int64_t)width*height);
    if (width<=800) for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
        int hits=0,sx,sy;
        for (int i=0;i<count;++i) {
            CSB_V22_HudRect a=rects[i];
            hits+=x>=a.x && x<a.x+a.width && y>=a.y && y<a.y+a.height;
        }
        assert(hits==!csb_v22_wide_hud_hit(&layout,x,y,&sx,&sy));
    }
}

static void check_composite(int width, int height, int vy)
{
    CSB_V22_WideHud layout, corrupt;
    const int ss = 1288, ds = width * 4 + 8;
    size_t sn = (size_t)ss * 200, dn = (size_t)ds * height;
    unsigned char *src = malloc(sn), *dst = malloc(dn), *saved = malloc(dn);
    assert(src && dst && saved);
    assert(csb_v22_wide_hud_layout(width, height, vy, &layout));
    memset(src, 0xAA, sn);
    for (int y = 0; y < 200; ++y)
        for (int x = 0; x < 320; ++x) {
            unsigned char *p = src + (size_t)y * ss + x * 4;
            p[0] = (unsigned char)x; p[1] = (unsigned char)(x >> 8);
            p[2] = (unsigned char)y; p[3] = 255;
        }
    memset(dst, 0x53, dn);
    memcpy(saved, dst, dn);
    corrupt = layout;
    corrupt.destination[0].width++;
    assert(!csb_v22_wide_hud_composite(&corrupt, src, sn, ss, dst, dn, ds));
    assert(!csb_v22_wide_hud_composite(&layout, src, sn - 100, ss, dst, dn, ds));
    assert(!csb_v22_wide_hud_composite(&layout, src, sn, ss, dst, dn - 100, ds));
    assert(!csb_v22_wide_hud_composite(&layout, src, sn, ss, src, sn, ds));
    assert(!memcmp(saved, dst, dn));
    assert(csb_v22_wide_hud_composite(&layout, src, sn, ss, dst, dn, ds));
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int sx, sy;
            const unsigned char *p = dst + (size_t)y * ds + x * 4;
            if (csb_v22_wide_hud_hit(&layout, x, y, &sx, &sy))
                assert(!memcmp(p, src + (size_t)sy * ss + sx * 4, 4));
            else
                assert(!memcmp(p, saved + (size_t)y * ds + x * 4, 4));
        }
        assert(!memcmp(dst + (size_t)y * ds + width * 4,
                       saved + (size_t)y * ds + width * 4, 8));
    }
    free(saved); free(dst); free(src);
}

int main(void)
{
    /* Every finite binary16 value round trips through binary32 exactly. */
    for (unsigned h=0;h<65536u;++h)
        if ((h & 0x7c00u)!=0x7c00u)
            assert(csb_v22_float_to_half(csb_v22_half_to_float((uint16_t)h))==h);

    check_message_rows();
    for (int vy = 31; vy <= 33; vy += 2) {
        check_hdr(vy);
        check_layout(vy);
        check_world_rects(320,200,vy);
        check_world_rects(800,400,vy);
        check_world_rects(3840,2160,vy);
        check_world_rects(7680,2160,vy);
        check_composite(320, 200, vy);
        check_composite(800, 400, vy);
    }
    return 0;
}
