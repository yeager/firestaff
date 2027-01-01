/* DM1 V1 Field/Teleporter Visual Effects — source-locked from ReDMCSB
 * MOVESENS.C F0263: teleporter square processing on party entry
 * PROJEXPL.C: explosion rendering with radial particle scatter
 * TIMELINE.C: event-scheduled visual effects (flash timers) */

#include "dm1_v1_field_teleporter_effect_pc34_compat.h"
#include <string.h>
#include <stdlib.h>

/* ReDMCSB: DUNVIEW.C F0113 lines ~6213-6219 draws field bitmaps via
 * G2035 view-square -> G0188 field-aspect mapping and layout-696
 * C702..C717 wall/field zones. DUNGEON.C F0172 line ~2685 stores the
 * visible/open teleporter bits that gate this draw path. */
enum {
    DM1_FIELD_MASK_GRAPHIC_BASE_PC34 = 70,
    DM1_FIELD_TELEPORTER_GRAPHIC_PC34 = 76
};

static const DM1_FieldRenderPlanPc34 s_fieldRenderPlans[] = {
    {3, -2, 0,   25, 36,  49, 0x3f, 0x0a, 0x00},
    {3,  2, 188, 25, 36,  49, 0x3f, 0x0a, 0x80},
    {3, -1, 7,   25, 83,  49, 0x3f, 0x0a, 0x01},
    {3,  0, 77,  25, 70,  49, 0x3f, 0x8a, 0xff},
    {3,  1, 134, 25, 83,  49, 0x3f, 0x0a, 0x81},
    {2, -2, 0,   24, 8,   52, 0x3f, 0x0a, 0x02},
    {2,  2, 216, 24, 8,   52, 0x3f, 0x0a, 0x82},
    {2, -1, 0,   19, 78,  74, 0x3f, 0x0a, 0x03},
    {2,  0, 59,  19, 106, 74, 0x3c, 0x8a, 0xff},
    {2,  1, 146, 19, 78,  74, 0x3f, 0x0a, 0x83},
    {1, -1, 0,   9,  60,  111, 0x3f, 0x0a, 0x04},
    {1,  0, 32,  9,  160, 111, 0x3d, 0x8a, 0xff},
    {1,  1, 164, 9,  60,  111, 0x3f, 0x0a, 0x84},
    {0, -1, 0,   0,  33,  136, 0x3f, 0x0a, 0x05},
    {0,  0, 0,   0,  224, 136, 0x3b, 0x8a, 0xff},
    {0,  1, 191, 0,  33,  136, 0x3f, 0x0a, 0x85}
};

int dm1_v1_field_render_plan_count_pc34(void)
{
    return (int)(sizeof(s_fieldRenderPlans) / sizeof(s_fieldRenderPlans[0]));
}

int dm1_v1_field_render_plan_at_pc34(
    int planIndex,
    DM1_FieldRenderPlanPc34* outPlan)
{
    if (planIndex < 0 ||
        planIndex >= dm1_v1_field_render_plan_count_pc34() ||
        !outPlan) {
        return 0;
    }
    *outPlan = s_fieldRenderPlans[planIndex];
    return 1;
}

int dm1_v1_field_render_plan_for_relative_pc34(
    int relForward,
    int relSide,
    DM1_FieldRenderPlanPc34* outPlan)
{
    int i;
    if (!outPlan) {
        return 0;
    }
    for (i = 0; i < dm1_v1_field_render_plan_count_pc34(); ++i) {
        const DM1_FieldRenderPlanPc34* plan = &s_fieldRenderPlans[i];
        if (plan->relForward == relForward && plan->relSide == relSide) {
            *outPlan = *plan;
            return 1;
        }
    }
    return 0;
}

/* Atari ST and Amiga 2.x: ReDMCSB Release 2 DUNVIEW.C F113/F128 with the
 * G163 wall boxes and the G188 field aspects of their graphic 558. These
 * editions have neither outer D3 nor outer D2 squares. */
int dm1_v1_field_render_plan_media009(
    int relForward,
    int relSide,
    int fluxcage,
    DM1_FieldRenderPlanMedia009* outPlan)
{
    /* Box x, y, width, height; last unit, mask, mask flip, first column. */
    static const uint8_t rows[12][8] = {
        {74, 25, 76, 51, 63, 0xff, 0, 0},   /* D3C */
        {0, 25, 84, 51, 63, 0, 1, 11},      /* D3L */
        {139, 25, 85, 51, 63, 0, 0, 0},     /* D3R */
        {60, 20, 104, 71, 60, 0xff, 0, 0},  /* D2C */
        {0, 20, 75, 71, 63, 1, 1, 5},       /* D2L */
        {149, 20, 75, 71, 63, 1, 0, 0},     /* D2R */
        {32, 9, 160, 111, 61, 0xff, 0, 0},  /* D1C */
        {0, 9, 64, 111, 63, 2, 1, 0},       /* D1L */
        {160, 9, 64, 111, 63, 2, 0, 0},     /* D1R */
        {0, 0, 224, 136, 59, 0xff, 0, 0},   /* D0C */
        {0, 0, 32, 136, 63, 3, 1, 0},       /* D0L */
        {192, 0, 32, 136, 63, 3, 0, 0}      /* D0R */
    };
    const uint8_t* row;
    if (!outPlan || relForward < 0 || relForward > 3 ||
        relSide < -1 || relSide > 1) {
        return 0;
    }
    /* F115 keeps a fluxcage only from D3L onwards. */
    if (fluxcage && relForward == 3 && relSide == 0) return 0;
    row = rows[(3 - relForward) * 3 +
               (relSide == 0 ? 0 : relSide < 0 ? 1 : 2)];
    outPlan->dstX = row[0];
    outPlan->dstY = row[1];
    outPlan->dstW = row[2];
    outPlan->dstH = row[3];
    outPlan->baseStartUnit = row[4];
    outPlan->fieldGraphicIndex = fluxcage ? 74 : 73;
    outPlan->maskGraphicIndex = row[5] == 0xff ? -1 : 69 + row[5];
    outPlan->maskFlip = row[6];
    outPlan->sourceX = row[7];
    return 1;
}

/* VIDEO.C F133 fills rows of whole 16-pixel units from one continuous
 * stream of field units, clears the units' pixels where the mask is zero,
 * and blits the box from sourceX with C10 transparent. */
int dm1_v1_field_bitmap_pixel_media009(
    const DM1_FieldRenderPlanMedia009* plan,
    int lastUnitDelta,
    int firstUnit,
    int localX,
    int localY,
    const uint8_t* fieldPixels,
    int fieldWidth,
    int fieldHeight,
    const uint8_t* maskPixels,
    int maskWidth,
    int maskHeight,
    int* outMaskOpen,
    uint8_t* outPixel)
{
    int column;
    int unitsPerRow;
    int source;
    int sourceX;
    if (outMaskOpen) *outMaskOpen = 0;
    if (!plan || !fieldPixels || !outPixel || fieldWidth < 16 ||
        (fieldWidth & 15) != 0 || fieldHeight <= 0 ||
        localX < 0 || localY < 0 ||
        localX >= plan->dstW || localY >= plan->dstH) {
        return 0;
    }
    column = plan->sourceX + localX;
    unitsPerRow = (plan->dstW + 15) / 16;
    if (plan->maskGraphicIndex >= 0) {
        if (!maskPixels || localY >= maskHeight || column >= maskWidth ||
            !maskPixels[localY * maskWidth +
                (plan->maskFlip ? maskWidth - 1 - column : column)]) {
            return 0;
        }
    }
    if (outMaskOpen) *outMaskOpen = 1;
    source = (firstUnit + localY * unitsPerRow + column / 16) %
        (plan->baseStartUnit + lastUnitDelta);
    sourceX = source % (fieldWidth / 16) * 16 + column % 16;
    source /= fieldWidth / 16;
    if (source >= fieldHeight) return 0;
    *outPixel = fieldPixels[source * fieldWidth + sourceX];
    return *outPixel != 10;
}

int dm1_v1_field_graphic_index_pc34(void)
{
    /* ReDMCSB: DEFS.H C076_GRAPHIC_FIELD_TELEPORTER. */
    return DM1_FIELD_TELEPORTER_GRAPHIC_PC34;
}

int dm1_v1_field_mask_graphic_index_pc34(int maskIndex)
{
    if (maskIndex < 0 || maskIndex > 5) {
        return -1;
    }
    /* ReDMCSB: DEFS.H C070..C075 field mask graphics consumed by F0113. */
    return DM1_FIELD_MASK_GRAPHIC_BASE_PC34 + maskIndex;
}

int dm1_v1_field_asset_binding_pc34(
    const DM1_FieldRenderPlanPc34* plan,
    DM1_FieldAssetBindingPc34* outBinding)
{
    if (!plan || !outBinding) {
        return 0;
    }
    memset(outBinding, 0, sizeof(*outBinding));
    outBinding->fieldGraphicIndex = dm1_v1_field_graphic_index_pc34();
    outBinding->maskGraphicIndex = -1;
    outBinding->maskIndex = -1;
    outBinding->transparentColor = plan->transparentColor;
    if (plan->maskIndexAndFlip != 0xff) {
        outBinding->maskRequired = 1;
        outBinding->maskIndex = plan->maskIndexAndFlip & 0x7f;
        outBinding->maskFlip = (plan->maskIndexAndFlip & 0x80) ? 1 : 0;
        outBinding->maskGraphicIndex =
            dm1_v1_field_mask_graphic_index_pc34(outBinding->maskIndex);
        if (outBinding->maskGraphicIndex < 0) {
            return 0;
        }
    }
    return 1;
}

int dm1_v1_field_bitmap_sample_pc34(
    const DM1_FieldRenderPlanPc34* plan,
    uint32_t animTick,
    int localX,
    int localY,
    int fieldWidth,
    int fieldHeight,
    int maskWidth,
    int maskHeight,
    DM1_FieldBitmapSamplePc34* outSample)
{
    return dm1_v1_field_bitmap_sample_with_phase_pc34(
        plan, (int)((animTick >> 1) & 1u), (int)((animTick * 7u) & 31u),
        localX, localY, fieldWidth, fieldHeight, maskWidth, maskHeight,
        outSample);
}

static int dm1_field_sample_with_phase_pc34(
    const DM1_FieldRenderPlanPc34* plan,
    int startUnitDelta,
    int yPhase,
    int localX,
    int localY,
    int fieldWidth,
    int fieldHeight,
    int maskWidth,
    int maskHeight,
    int nativePackedRows,
    DM1_FieldBitmapSamplePc34* outSample)
{
    int firstUnit;
    int lastUnit;
    int unitOrdinal;
    int sourceUnit;
    int sourcePixel;
    int sourceStride;
    int maskUnitWidth;
    int maskUnitOrdinal;
    int maskSourcePixel;

    if (!plan || !outSample ||
        localX < 0 || localY < 0 ||
        localX >= plan->dstW || localY >= plan->dstH ||
        fieldWidth <= 0 || fieldHeight <= 0) {
        return 0;
    }

    memset(outSample, 0, sizeof(*outSample));
    /* ReDMCSB DUNVIEW.C:F0113 passes M005_RANDOM(2)+M729 as F0133's
     * last unit, then M003_RANDOM(32) as its first unit. F0133 advances
     * through 16-pixel (8-byte) source units and wraps to unit zero when
     * it reaches the last-unit boundary. The previous pixel-modulo sampler
     * incorrectly treated those random values as horizontal and vertical
     * pixel phases. */
    lastUnit = plan->baseStartUnit + (startUnitDelta & 1);
    firstUnit = yPhase & 31;
    /* GRAPHICS.DAT rows have a 16-pixel unit stream, with a byte boundary
     * per source row; odd pixel widths use the padded 4bpp byte stride. */
    sourceStride = (fieldWidth + 1) & ~1;
    if (lastUnit <= 0 || firstUnit >= lastUnit) {
        return 0;
    }
    if (nativePackedRows) {
        /* ReDMCSB BLITMASK.C F0133 (I34E/I34M, lines 1118-1191)
         * copies a continuous byte stream into a (width+1)/2-byte row
         * buffer. The first copy starts at firstUnit, subsequent copies
         * restart at zero. There is no 16-pixel padding between rows. */
        int packedRow = (plan->dstW + 1) & ~1;
        int offset = localY * packedRow + localX;
        sourcePixel = (firstUnit * 16 + offset) % (lastUnit * 16);
    } else {
        unitOrdinal = localY * ((plan->dstW + 15) / 16) + localX / 16;
        sourceUnit = firstUnit + unitOrdinal;
        if (sourceUnit >= lastUnit) {
            sourceUnit = (sourceUnit - lastUnit) % lastUnit;
        }
        sourcePixel = sourceUnit * 16 + (localX & 15);
    }
    if (sourcePixel >= sourceStride * fieldHeight) {
        return 0;
    }
    outSample->fieldX = sourcePixel % sourceStride;
    outSample->fieldY = sourcePixel / sourceStride;
    if (outSample->fieldX >= fieldWidth) {
        return 0;
    }
    outSample->transparentColor = plan->transparentColor;

    if (plan->maskIndexAndFlip != 0xff && maskWidth > 0 && maskHeight > 0) {
        /* ReDMCSB Toolchains/Common/Source/BLITMASK.C:F0133 consumes one
         * 8-byte (16-pixel) mask unit for each destination unit. It does not
         * scale the mask to the destination rectangle. The decoded indexed
         * mask uses the same sequential unit stream as the source bitmap. */
        outSample->maskPresent = 1;
        outSample->maskFlip = (plan->maskIndexAndFlip & 0x80) ? 1 : 0;
        if (nativePackedRows) {
            /* F0133 blits the mask over the temporary rectangle at its
             * native size. The caller has already selected its reflection. */
            outSample->maskX = outSample->maskFlip
                ? maskWidth - 1 - localX : localX;
            outSample->maskY = localY;
        } else {
            maskUnitWidth = (plan->dstW + 15) / 16;
            maskUnitOrdinal = localY * maskUnitWidth + localX / 16;
            maskSourcePixel = maskUnitOrdinal * 16 + (localX & 15);
            outSample->maskX = maskSourcePixel % maskWidth;
            outSample->maskY = maskSourcePixel / maskWidth;
            if (outSample->maskFlip) {
                outSample->maskX = maskWidth - 1 - outSample->maskX;
            }
        }
    }
    return 1;
}

int dm1_v1_field_bitmap_sample_with_phase_pc34(
    const DM1_FieldRenderPlanPc34* plan, int startUnitDelta, int yPhase,
    int localX, int localY, int fieldWidth, int fieldHeight,
    int maskWidth, int maskHeight, DM1_FieldBitmapSamplePc34* outSample)
{
    return dm1_field_sample_with_phase_pc34(plan, startUnitDelta, yPhase,
        localX, localY, fieldWidth, fieldHeight, maskWidth, maskHeight, 0,
        outSample);
}

int dm1_v1_field_bitmap_pixel_pc34(
    const DM1_FieldRenderPlanPc34* plan,
    uint32_t animTick,
    int localX,
    int localY,
    const uint8_t* fieldPixels,
    int fieldWidth,
    int fieldHeight,
    int fieldStride,
    const uint8_t* maskPixels,
    int maskWidth,
    int maskHeight,
    int maskStride,
    uint8_t* outPixel)
{
    return dm1_v1_field_bitmap_pixel_with_phase_pc34(
        plan, (int)((animTick >> 1) & 1u), (int)((animTick * 7u) & 31u),
        localX, localY, fieldPixels, fieldWidth, fieldHeight, fieldStride,
        maskPixels, maskWidth, maskHeight, maskStride, outPixel);
}

static int dm1_field_pixel_with_phase_pc34(
    const DM1_FieldRenderPlanPc34* plan,
    int startUnitDelta, int yPhase, int localX, int localY,
    const uint8_t* fieldPixels, int fieldWidth, int fieldHeight, int fieldStride,
    const uint8_t* maskPixels, int maskWidth, int maskHeight, int maskStride,
    int nativePackedRows, uint8_t* outPixel)
{
    DM1_FieldBitmapSamplePc34 sample;
    uint8_t pixel;

    if (!fieldPixels || !outPixel ||
        fieldWidth <= 0 || fieldHeight <= 0 ||
        fieldStride < fieldWidth) {
        return 0;
    }
    if (!dm1_field_sample_with_phase_pc34(
            plan, startUnitDelta, yPhase, localX, localY,
            fieldWidth, fieldHeight, maskPixels ? maskWidth : 0,
            maskPixels ? maskHeight : 0, nativePackedRows, &sample)) {
        return 0;
    }

    if (sample.maskPresent) {
        if (!maskPixels || maskWidth <= 0 || maskHeight <= 0 ||
            maskStride < maskWidth || sample.maskX < 0 ||
            sample.maskX >= maskWidth || sample.maskY < 0 ||
            sample.maskY >= maskHeight) {
            return 0;
        }
        uint8_t maskPixel =
            maskPixels[sample.maskY * maskStride + sample.maskX];
        if (nativePackedRows) {
            /* F0133 overlays the mask using F0132 with white transparent,
             * then blits the composed image with black transparent. */
            if (maskPixel != 15) {
                *outPixel = maskPixel;
                return 1;
            }
        } else if (maskPixel == 0) {
            return 0;
        }
    }

    pixel = fieldPixels[sample.fieldY * fieldStride + sample.fieldX];
    if ((sample.transparentColor & 0x7f) != 0x7f &&
        pixel == (uint8_t)(sample.transparentColor & 0x7f)) {
        return 0;
    }
    *outPixel = pixel;
    return 1;
}

int dm1_v1_field_bitmap_pixel_with_phase_pc34(
    const DM1_FieldRenderPlanPc34* plan, int startUnitDelta, int yPhase,
    int localX, int localY, const uint8_t* fieldPixels, int fieldWidth,
    int fieldHeight, int fieldStride, const uint8_t* maskPixels,
    int maskWidth, int maskHeight, int maskStride, uint8_t* outPixel)
{
    return dm1_field_pixel_with_phase_pc34(plan, startUnitDelta, yPhase,
        localX, localY, fieldPixels, fieldWidth, fieldHeight, fieldStride,
        maskPixels, maskWidth, maskHeight, maskStride, 0, outPixel);
}

int dm1_v1_field_bitmap_pixel_native_pc34(
    const DM1_FieldRenderPlanPc34* plan, int startUnitDelta, int yPhase,
    int localX, int localY, const uint8_t* fieldPixels, int fieldWidth,
    int fieldHeight, int fieldStride, const uint8_t* maskPixels,
    int maskWidth, int maskHeight, int maskStride, uint8_t* outPixel)
{
    return dm1_field_pixel_with_phase_pc34(plan, startUnitDelta, yPhase,
        localX, localY, fieldPixels, fieldWidth, fieldHeight, fieldStride,
        maskPixels, maskWidth, maskHeight, maskStride, 1, outPixel);
}

int dm1_v1_field_asset_indices_pc34(
    const DM1_FieldRenderPlanPc34* plan,
    int* outFieldGraphicIndex,
    int* outMaskGraphicIndex)
{
    DM1_FieldAssetBindingPc34 binding;

    if (!plan || !outFieldGraphicIndex || !outMaskGraphicIndex) {
        return 0;
    }
    if (!dm1_v1_field_asset_binding_pc34(plan, &binding)) {
        return 0;
    }
    *outFieldGraphicIndex = binding.fieldGraphicIndex;
    *outMaskGraphicIndex = binding.maskGraphicIndex;
    return 1;
}

int dm1_v1_field_square_is_visible_open_pc34(int square)
{
    return (square & DM1_FIELD_TELEPORTER_VISIBLE_MASK_PC34) != 0 &&
           (square & DM1_FIELD_TELEPORTER_OPEN_MASK_PC34) != 0;
}

void DM1_V1_FieldTeleporter_InitPc34Compat(DM1_V1_FieldTeleporterEffectStatePc34* state) {
    if (!state) return;
    memset(state, 0, sizeof(DM1_V1_FieldTeleporterEffectStatePc34));
}

static void spawn_particles(DM1_V1_FieldTeleporterEffectStatePc34* state, int16_t cx, int16_t cy,
                             uint8_t count, uint8_t color) {
    for (uint8_t i = 0; i < count && state->particle_count < DM1_FT_MAX_PARTICLES; i++) {
        DM1_V1_FieldTeleporterParticlePc34* p = &state->particles[state->particle_count++];
        p->x = cx;
        p->y = cy;
        /* Simple radial scatter — pseudo-random via index */
        p->dx = (int16_t)((i % 5) - 2);
        p->dy = (int16_t)((i % 3) - 1);
        p->color = color;
        p->life = (uint8_t)(6 + (i % 4));
        p->active = true;
    }
}

/* MOVESENS.C F0263 pattern: teleporter triggers flash + level transition */
void DM1_V1_FieldTeleporter_StartTeleportPc34Compat(DM1_V1_FieldTeleporterEffectStatePc34* state,
                            int16_t sx, int16_t sy, int16_t sl,
                            int16_t dx, int16_t dy, int16_t dl) {
    if (!state) return;
    state->type = DM1_V1_FT_EFFECT_TELEPORT;
    state->frame = 0;
    state->total_frames = DM1_FT_TELEPORT_FRAMES;
    state->active = true;
    state->src_x = sx; state->src_y = sy; state->src_level = sl;
    state->dst_x = dx; state->dst_y = dy; state->dst_level = dl;
    state->flash_intensity = 15; /* Full white flash */
    state->particle_count = 0;
    spawn_particles(state, 112, 72, 16, 15); /* White particles at viewport center */
}

void DM1_V1_FieldTeleporter_StartPitFallPc34Compat(DM1_V1_FieldTeleporterEffectStatePc34* state,
                            int16_t x, int16_t y, int16_t level) {
    if (!state) return;
    state->type = DM1_V1_FT_EFFECT_PIT_FALL;
    state->frame = 0;
    state->total_frames = DM1_FT_PIT_FALL_FRAMES;
    state->active = true;
    state->src_x = x; state->src_y = y; state->src_level = level;
    state->dst_x = x; state->dst_y = y; state->dst_level = level + 1;
    state->flash_intensity = 0;
    state->particle_count = 0;
}

/* PROJEXPL.C pattern: explosion with radial particles */
void DM1_V1_FieldTeleporter_StartExplosionPc34Compat(DM1_V1_FieldTeleporterEffectStatePc34* state,
                             int16_t screen_x, int16_t screen_y,
                             uint8_t radius) {
    if (!state) return;
    state->type = DM1_V1_FT_EFFECT_EXPLOSION;
    state->frame = 0;
    state->total_frames = (int)(radius * 2);
    state->active = true;
    state->flash_intensity = 12;
    state->particle_count = 0;
    uint8_t count = (radius > 8) ? DM1_FT_MAX_PARTICLES : (uint8_t)(radius * 3);
    spawn_particles(state, screen_x, screen_y, count, 8); /* Red particles */
}

bool DM1_V1_FieldTeleporter_TickPc34Compat(DM1_V1_FieldTeleporterEffectStatePc34* state) {
    if (!state || !state->active) return false;

    state->frame++;

    /* Decay flash intensity */
    if (state->flash_intensity > 0) {
        state->flash_intensity--;
    }

    /* Update particles */
    for (uint8_t i = 0; i < state->particle_count; i++) {
        DM1_V1_FieldTeleporterParticlePc34* p = &state->particles[i];
        if (!p->active) continue;
        p->x += p->dx;
        p->y += p->dy;
        if (p->life > 0) {
            p->life--;
        }
        if (p->life == 0) {
            p->active = false;
        }
    }

    /* Check completion */
    if (state->frame >= state->total_frames) {
        state->active = false;
        return false;
    }

    return true;
}

bool DM1_V1_FieldTeleporter_IsActivePc34Compat(const DM1_V1_FieldTeleporterEffectStatePc34* state) {
    return state && state->active;
}

uint8_t DM1_V1_FieldTeleporter_GetFlashIntensityPc34Compat(const DM1_V1_FieldTeleporterEffectStatePc34* state) {
    if (!state) return 0;
    return state->flash_intensity;
}

uint8_t DM1_V1_FieldTeleporter_GetParticleCountPc34Compat(const DM1_V1_FieldTeleporterEffectStatePc34* state) {
    if (!state) return 0;
    uint8_t count = 0;
    for (uint8_t i = 0; i < state->particle_count; i++) {
        if (state->particles[i].active) count++;
    }
    return count;
}
