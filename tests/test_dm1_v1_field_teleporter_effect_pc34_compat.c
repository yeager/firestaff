#include "dm1_v1_field_teleporter_effect_pc34_compat.h"

#include <stdio.h>

static int g_passed;
static int g_failed;

static void expect_int(const char* name, int got, int want)
{
    if (got != want) {
        printf("FAIL %s got=%d want=%d\n", name, got, want);
        ++g_failed;
        return;
    }
    printf("PASS %s == %d\n", name, want);
    ++g_passed;
}

static void expect_plan(const char* name,
                        int index,
                        int relForward,
                        int relSide,
                        int dstX,
                        int dstY,
                        int dstW,
                        int dstH,
                        int baseStartUnit,
                        int transparentColor,
                        int maskIndexAndFlip)
{
    DM1_FieldRenderPlanPc34 plan;
    int ok = dm1_v1_field_render_plan_at_pc34(index, &plan);
    expect_int(name, ok, 1);
    if (!ok) {
        return;
    }
    expect_int("plan.relForward", plan.relForward, relForward);
    expect_int("plan.relSide", plan.relSide, relSide);
    expect_int("plan.dstX", plan.dstX, dstX);
    expect_int("plan.dstY", plan.dstY, dstY);
    expect_int("plan.dstW", plan.dstW, dstW);
    expect_int("plan.dstH", plan.dstH, dstH);
    expect_int("plan.baseStartUnit", plan.baseStartUnit, baseStartUnit);
    expect_int("plan.transparentColor", plan.transparentColor, transparentColor);
    expect_int("plan.maskIndexAndFlip", plan.maskIndexAndFlip, maskIndexAndFlip);
}

/* Independent byte-stream oracle for I34 F0133. Each row has an even
 * pixel count, and a source cycle consists of lastUnit 8-byte units. */
static void check_native_packed_rows(void)
{
    uint8_t field[32 * 32];
    uint8_t mask[224 * 136];
    static const int phases[] = {0, 1, 15, 31};
    int i, j, delta, x, y;
    for (i = 0; i < (int)sizeof(field); ++i) {
        field[i] = (uint8_t)((i * 3 + i / 32) & 15);
    }
    for (i = 0; i < (int)sizeof(mask); ++i) {
        mask[i] = (uint8_t)(i % 5 == 0 ? 0 : i % 7 == 0 ? 6 : 15);
    }
    for (i = 0; i < dm1_v1_field_render_plan_count_pc34(); ++i) {
        DM1_FieldRenderPlanPc34 plan;
        if (!dm1_v1_field_render_plan_at_pc34(i, &plan)) {
            ++g_failed;
            continue;
        }
        for (j = 0; j < (int)(sizeof(phases) / sizeof(phases[0])); ++j) {
            for (delta = 0; delta < 2; ++delta) {
                for (y = 0; y < plan.dstH; ++y) {
                    int xs[] = {0, 1, 15, 16, plan.dstW - 1};
                    int k;
                    for (k = 0; k < (int)(sizeof(xs) / sizeof(xs[0])); ++k) {
                        int stream, expected, actual;
                        uint8_t pixel = 255;
                        x = xs[k];
                        if (x >= plan.dstW) continue;
                        stream = (phases[j] * 16 + y * ((plan.dstW + 1) & ~1)
                                  + x) % ((plan.baseStartUnit + delta) * 16);
                        expected = field[stream];
                        if (expected == (plan.transparentColor & 15)) expected = 0;
                        if (plan.maskIndexAndFlip != 0xff) {
                            int mx = (plan.maskIndexAndFlip & 0x80)
                                ? plan.dstW - 1 - x : x;
                            int overlay = mask[y * plan.dstW + mx];
                            if (overlay != 15) expected = overlay;
                        }
                        actual = dm1_v1_field_bitmap_pixel_native_pc34(
                            &plan, delta, phases[j], x, y, field, 32, 32, 32,
                            mask, plan.dstW, plan.dstH, plan.dstW, &pixel);
                        if ((actual ? pixel : 0) != expected) {
                            printf("FAIL native plan=%d phase=%d delta=%d x=%d y=%d"
                                   " got=%d/%d expected=%d\n",
                                   i, phases[j], delta, x, y, actual, pixel, expected);
                            ++g_failed;
                            return;
                        }
                    }
                }
            }
        }
    }
    ++g_passed;
    printf("PASS native packed rows, masks and reflections\n");
}

int main(void)
{
    DM1_FieldRenderPlanPc34 plan;

    check_native_packed_rows();
    expect_int("plan.count", dm1_v1_field_render_plan_count_pc34(), 16);
    expect_plan("plan.d3l2", 0, 3, -2, 0, 25, 36, 49, 0x3f, 0x0a, 0x00);
    expect_plan("plan.d3c", 3, 3, 0, 77, 25, 70, 49, 0x3f, 0x8a, 0xff);
    expect_plan("plan.d2l", 7, 2, -1, 0, 19, 78, 74, 0x3f, 0x0a, 0x03);
    expect_plan("plan.d1c", 11, 1, 0, 32, 9, 160, 111, 0x3d, 0x8a, 0xff);
    expect_plan("plan.d0c", 14, 0, 0, 0, 0, 224, 136, 0x3b, 0x8a, 0xff);
    expect_plan("plan.d0r", 15, 0, 1, 191, 0, 33, 136, 0x3f, 0x0a, 0x85);

    expect_int("square.none", dm1_v1_field_square_is_visible_open_pc34(0), 0);
    expect_int("square.visible.only", dm1_v1_field_square_is_visible_open_pc34(0x04), 0);
    expect_int("square.open.only", dm1_v1_field_square_is_visible_open_pc34(0x08), 0);
    expect_int("square.visible.open", dm1_v1_field_square_is_visible_open_pc34(0x0c), 1);
    expect_int("square.visible.open.extra", dm1_v1_field_square_is_visible_open_pc34(0x6c), 1);
    expect_int("at.bad.negative", dm1_v1_field_render_plan_at_pc34(-1, &plan), 0);
    expect_int("at.bad.end", dm1_v1_field_render_plan_at_pc34(16, &plan), 0);
    expect_int("at.bad.null", dm1_v1_field_render_plan_at_pc34(0, 0), 0);
    expect_int("relative.d3l2.ok", dm1_v1_field_render_plan_for_relative_pc34(3, -2, &plan), 1);
    expect_int("relative.d3l2.x", plan.dstX, 0);
    expect_int("relative.d3l2.w", plan.dstW, 36);
    expect_int("relative.d2r2.ok", dm1_v1_field_render_plan_for_relative_pc34(2, 2, &plan), 1);
    expect_int("relative.d2r2.x", plan.dstX, 216);
    expect_int("relative.d2r2.h", plan.dstH, 52);
    {
        int fieldGraphic = -1;
        int maskGraphic = -2;
        expect_int("assets.d2r2.ok", dm1_v1_field_asset_indices_pc34(
                   &plan, &fieldGraphic, &maskGraphic), 1);
        expect_int("assets.d2r2.field", fieldGraphic, 76);
        expect_int("assets.d2r2.mask", maskGraphic, 72);
    }
    expect_int("relative.bad.side", dm1_v1_field_render_plan_for_relative_pc34(3, -3, &plan), 0);
    expect_int("relative.bad.null", dm1_v1_field_render_plan_for_relative_pc34(3, -2, 0), 0);
    expect_int("asset.field.index", dm1_v1_field_graphic_index_pc34(), 76);
    expect_int("asset.mask.0", dm1_v1_field_mask_graphic_index_pc34(0), 70);
    expect_int("asset.mask.5", dm1_v1_field_mask_graphic_index_pc34(5), 75);
    expect_int("asset.mask.bad.low", dm1_v1_field_mask_graphic_index_pc34(-1), -1);
    expect_int("asset.mask.bad.high", dm1_v1_field_mask_graphic_index_pc34(6), -1);
    {
        DM1_FieldAssetBindingPc34 binding;
        expect_int("asset.binding.d3c.lookup", dm1_v1_field_render_plan_for_relative_pc34(3, 0, &plan), 1);
        expect_int("asset.binding.d3c.ok", dm1_v1_field_asset_binding_pc34(&plan, &binding), 1);
        expect_int("asset.binding.d3c.field", binding.fieldGraphicIndex, 76);
        expect_int("asset.binding.d3c.mask_required", binding.maskRequired, 0);
        expect_int("asset.binding.d3c.mask_graphic", binding.maskGraphicIndex, -1);
        expect_int("asset.binding.d3c.transparent", binding.transparentColor, 0x8a);
        expect_int("asset.binding.d2r2.lookup", dm1_v1_field_render_plan_for_relative_pc34(2, 2, &plan), 1);
        expect_int("asset.binding.d2r2.ok", dm1_v1_field_asset_binding_pc34(&plan, &binding), 1);
        expect_int("asset.binding.d2r2.field", binding.fieldGraphicIndex, 76);
        expect_int("asset.binding.d2r2.mask_required", binding.maskRequired, 1);
        expect_int("asset.binding.d2r2.mask_index", binding.maskIndex, 2);
        expect_int("asset.binding.d2r2.mask_flip", binding.maskFlip, 1);
        expect_int("asset.binding.d2r2.mask_graphic", binding.maskGraphicIndex, 72);
        expect_int("asset.binding.d2r2.transparent", binding.transparentColor, 0x0a);
        expect_int("asset.binding.bad.plan", dm1_v1_field_asset_binding_pc34(0, &binding), 0);
        expect_int("asset.binding.bad.out", dm1_v1_field_asset_binding_pc34(&plan, 0), 0);
    }
    {
        DM1_FieldBitmapSamplePc34 sample;
        uint8_t fieldPixels[256 * 128];
        uint8_t maskPixels[64 * 64];
        uint8_t pixel = 0;
        int i;
        for (i = 0; i < (int)sizeof(fieldPixels); ++i) {
            fieldPixels[i] = (uint8_t)((i % 251) + 1);
        }
        for (i = 0; i < (int)sizeof(maskPixels); ++i) {
            maskPixels[i] = 1;
        }
        expect_int("sample.d3l2.lookup", dm1_v1_field_render_plan_for_relative_pc34(3, -2, &plan), 1);
        expect_int("sample.d3l2.ok", dm1_v1_field_bitmap_sample_pc34(&plan, 0, 0, 0, 128, 64, 16, 8, &sample), 1);
        expect_int("sample.d3l2.fieldX", sample.fieldX, 0);
        expect_int("sample.d3l2.fieldY", sample.fieldY, 0);
        expect_int("sample.d3l2.maskPresent", sample.maskPresent, 1);
        expect_int("sample.d3l2.maskFlip", sample.maskFlip, 0);
        expect_int("sample.d3l2.maskX", sample.maskX, 0);
        expect_int("sample.d3l2.maskY", sample.maskY, 0);
        expect_int("sample.d2r2.lookup", dm1_v1_field_render_plan_for_relative_pc34(2, 2, &plan), 1);
        expect_int("sample.d2r2.tick0", dm1_v1_field_bitmap_sample_pc34(&plan, 0, 7, 51, 256, 128, 32, 16, &sample), 1);
        expect_int("sample.d2r2.fieldX", sample.fieldX, 55);
        expect_int("sample.d2r2.fieldY", sample.fieldY, 3);
        expect_int("sample.d2r2.maskPresent", sample.maskPresent, 1);
        expect_int("sample.d2r2.maskFlip", sample.maskFlip, 1);
        expect_int("sample.d2r2.maskX", sample.maskX, 8);
        expect_int("sample.d2r2.maskY", sample.maskY, 25);
        expect_int("sample.d2r2.transparent", sample.transparentColor, 0x0a);
        expect_int("sample.d2r2.tick3", dm1_v1_field_bitmap_sample_pc34(&plan, 3, 0, 0, 256, 128, 32, 16, &sample), 1);
        expect_int("sample.d2r2.tick3.fieldX", sample.fieldX, 80);
        expect_int("sample.d2r2.tick3.fieldY", sample.fieldY, 1);
        expect_int("sample.bad.local", dm1_v1_field_bitmap_sample_pc34(&plan, 0, plan.dstW, 0, 256, 128, 32, 16, &sample), 0);
        expect_int("sample.bad.field_size", dm1_v1_field_bitmap_sample_pc34(&plan, 0, 0, 0, 0, 128, 32, 16, &sample), 0);
        expect_int("pixel.d2r2.opaque", dm1_v1_field_bitmap_pixel_pc34(&plan, 0, 7, 51,
                   fieldPixels, 256, 128, 256,
                   maskPixels, 64, 64, 64, &pixel), 1);
        expect_int("pixel.d2r2.value", pixel, fieldPixels[3 * 256 + 55]);
        maskPixels[12 * 64 + 8] = 0;
        expect_int("pixel.d2r2.masked", dm1_v1_field_bitmap_pixel_pc34(&plan, 0, 7, 51,
                   fieldPixels, 256, 128, 256,
                   maskPixels, 64, 64, 64, &pixel), 0);
        maskPixels[12 * 64 + 8] = 1;
        fieldPixels[3 * 256 + 55] = 0x0a;
        expect_int("pixel.d2r2.transparent", dm1_v1_field_bitmap_pixel_pc34(&plan, 0, 7, 51,
                   fieldPixels, 256, 128, 256,
                   maskPixels, 64, 64, 64, &pixel), 0);
        /* F0133's final F0132 also skips black, even when the source
         * transparent color is 10. Preserve the underlying viewport. */
        fieldPixels[3 * 256 + 55] = 0;
        expect_int("pixel.d2r2.black_sample", dm1_v1_field_bitmap_pixel_pc34(&plan, 0, 7, 51,
                   fieldPixels, 256, 128, 256,
                   maskPixels, 64, 64, 64, &pixel), 1);
        expect_int("pixel.d2r2.black_final", dm1_v1_field_final_pixel_visible_pc34(pixel), 0);
        expect_int("pixel.d2r2.color_final", dm1_v1_field_final_pixel_visible_pc34(1), 1);
        fieldPixels[3 * 256 + 55] = 0x22;
        expect_int("pixel.d2r2.no_mask_asset", dm1_v1_field_bitmap_pixel_pc34(&plan, 0, 7, 51,
                   fieldPixels, 256, 128, 256,
                   NULL, 0, 0, 0, &pixel), 1);
        expect_int("pixel.d2r2.no_mask_value", pixel, 0x22);
        expect_int("assets.d1c.lookup", dm1_v1_field_render_plan_for_relative_pc34(1, 0, &plan), 1);
        {
            int fieldGraphic = -1;
            int maskGraphic = -2;
            expect_int("assets.d1c.ok", dm1_v1_field_asset_indices_pc34(
                       &plan, &fieldGraphic, &maskGraphic), 1);
            expect_int("assets.d1c.field", fieldGraphic, 76);
            expect_int("assets.d1c.no_mask", maskGraphic, -1);
        }
        {
            DM1_FieldRenderPlanPc34 badPlan = plan;
            int fieldGraphic = -1;
            int maskGraphic = -2;
            badPlan.maskIndexAndFlip = 0x06;
            expect_int("assets.bad_mask", dm1_v1_field_asset_indices_pc34(
                       &badPlan, &fieldGraphic, &maskGraphic), 0);
        }
    }

    printf("# passed=%d failed=%d\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
