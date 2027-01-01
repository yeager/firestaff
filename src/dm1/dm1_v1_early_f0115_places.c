#include "dm1_v1_early_f0115_places.h"

#include "csb_v1_atari_f0115_creature_plan.h"
#include "csb_v1_atari_f0115_explosion_plan.h"
#include "csb_v1_atari_f0115_projectile_plan.h"
#include "dm1_v1_projectile_explosion_render_pc34_compat.h"

#include <string.h>

enum { SIZE_C558 = CSB_V1_ATARI_F0115_C558_SIZE };

static int scaled(int value, int scale)
{
    return (int)csb_v1_atari_f0115_scaled_dimension((unsigned)value, (unsigned)scale);
}

/* DEFS.H C00_VIEW_SQUARE_D3C to C11_VIEW_SQUARE_D0R; D3L2 and D3R2 came later. */
static int square_of_row(int row)
{
    static const signed char squares[13] = {0, 1, 2, -1, -1, 3, 4, 5, 6, 7, 8, 10, 11};
    return row >= 0 && row < 13 ? squares[row] : -1;
}

int dm1_v1_early_creature_place(const uint8_t *c558, size_t size, int type,
    int pose, int row, int viewCell, int shiftX, int shiftY, DM1_EarlyPlace *out)
{
    const int square = square_of_row(row);
    const uint8_t *aspect, *place;
    int words, half, height, coordinates, x;
    if (!c558 || size != SIZE_C558 || !out || square < 0 || viewCell < 0 ||
        viewCell > 4 || type < 0 || type >= CSB_V1_ATARI_F0115_G0219_COUNT ||
        pose < DM1_EARLY_POSE_FRONT || pose > DM1_EARLY_POSE_ATTACK) return 0;
    aspect = c558 + CSB_V1_ATARI_F0115_G0219_OFFSET +
        type * CSB_V1_ATARI_F0115_G0219_STRIDE;
    words = aspect[4 + pose * 2];
    height = aspect[5 + pose * 2];
    coordinates = aspect[10] >> 4;
    if (!words || !height || coordinates > 2) return 0;
    place = c558 + CSB_V1_ATARI_F0115_G0224_OFFSET +
        ((coordinates * 11 + (square > 9 ? square - 1 : square)) * 5 + viewCell) * 2;
    if (!place[1]) return 0;
    x = place[0] + shiftX;
    /* The lane is (ViewSquareIndex + 3) % 3, after D0L and D0R became 9, 10. */
    if (row == 1 || row == 6 || row == 9 || row == 11) x -= 100;
    else if (row == 2 || row == 7 || row == 10 || row == 12) x += 100;
    memset(out, 0, sizeof(*out));
    out->scale = square < 3 ? 16 : square < 6 ? 20 : 32;
    out->sourceWidth = words * 2;
    out->sourceHeight = height;
    half = out->scale == 32 ? words : scaled(words, out->scale);
    out->width = half * 2;
    out->height = out->scale == 32 ? height : scaled(height, out->scale);
    out->left = x - half + 1;
    out->top = place[1] + shiftY - out->height + 1;
    return 1;
}

int dm1_v1_early_projectile_place(const uint8_t *c558, size_t size, int aspect,
    int row, int viewCell, int energy, DM1_EarlyPlace *out)
{
    static const signed char squares[12] = {0, 1, 2, -1, -1, 3, 4, 5, 6, 7, 8, 9};
    const uint8_t *record, *place;
    int square, words, height, x;
    if (!c558 || size != SIZE_C558 || !out || row < 0 || row > 11 || viewCell < 0 ||
        viewCell > 3 || aspect < 0 ||
        aspect >= CSB_V1_ATARI_F0115_PROJECTILE_ASPECT_COUNT ||
        energy < 0 || energy > 255 || (square = squares[row]) < 0) return 0;
    place = c558 + CSB_V1_ATARI_F0115_PROJECTILE_G0218_OFFSET +
        (square * 5 + viewCell) * 2;
    if (!(x = place[0])) return 0;
    record = c558 + CSB_V1_ATARI_F0115_PROJECTILE_G0210_OFFSET + aspect * 6;
    words = record[2];
    height = record[3];
    if (!words || !height) return 0;
    memset(out, 0, sizeof(*out));
    out->sourceWidth = words * 2;
    out->sourceHeight = height;
    out->scale = 32;
    out->scaleIndex = (square / 3) * 2 + (viewCell >> 1);
    /* Spells shrink with their energy; only a full one beside the party, or a
     * thrown thing there, shows the bitmap itself. */
    if (square != 9 || ((record[4] & 1) && energy != 255)) {
        out->scale = c558[CSB_V1_ATARI_F0115_PROJECTILE_G0215_OFFSET + out->scaleIndex];
        if (record[4] & 1) out->scale = out->scale * (energy < 95 ? 96 : energy + 1) >> 8;
        words = scaled(words, out->scale);
        height = scaled(height, out->scale);
    }
    if (words < 1 || height < 1) return 0;
    out->width = words * 2;
    out->height = height;
    out->left = x - words + 1;
    out->top = 47 - (height >> 1) + !(height & 1);
    return 1;
}

int dm1_v1_early_explosion_place(int relForward, int relSide, int viewCell,
    int type, int attack, DM1_EarlyPlace *out)
{
    CSB_V1_AtariF0115ExplosionInput input;
    CSB_V1_AtariF0115ExplosionPlan plan;
    const int lane = relSide < 0 ? 1 : relSide > 0 ? 2 : 0;
    if (!out || relForward < 0 || relForward > 4 || relSide < -1 || relSide > 1 ||
        (!relForward && !relSide) || viewCell > 1) return 0;
    memset(&input, 0, sizeof(input));
    input.explosion_type = type;
    input.view_square = (3 - relForward) * 3 + lane;
    input.centered = viewCell < 0;
    /* With the party facing north, cells 0 and 3 are on the left. */
    input.cell = viewCell > 0 ? 1 : 0;
    input.attack = attack;
    if (csb_v1_atari_f0115_plan_explosion(&input, &plan) !=
            CSB_V1_ATARI_F0115_EXPLOSION_SPRITE ||
        plan.draw_byte_width < 1 || plan.draw_height < 1) return 0;
    memset(out, 0, sizeof(*out));
    out->scale = plan.scale_32;
    out->sourceWidth = plan.source_byte_width * 2;
    out->sourceHeight = plan.source_height;
    out->width = plan.draw_byte_width * 2;
    out->height = plan.draw_height;
    out->left = plan.center_x - plan.draw_byte_width + 1;
    out->top = plan.center_y - (plan.draw_height >> 1) + !(plan.draw_height & 1);
    return 1;
}

int dm1_v1_early_shrink(const uint8_t *source, int stride, int sourceWidth,
    int sourceHeight, uint8_t *out, int width, int height,
    const uint8_t palette[16])
{
    int x, y;
    if (!source || !out || sourceWidth < 1 || sourceHeight < 1 || width < 1 ||
        height < 1 || stride < sourceWidth) return 0;
    for (y = 0; y < height; ++y) {
        const int sy = height == sourceHeight ? y : csb_v1_atari_f0115_scaled_pixel(
            (unsigned)sourceHeight, (unsigned)height, (unsigned)y);
        if (sy < 0) return 0;
        for (x = 0; x < width; ++x) {
            const int sx = width == sourceWidth ? x : csb_v1_atari_f0115_scaled_pixel(
                (unsigned)sourceWidth, (unsigned)width, (unsigned)x);
            uint8_t pixel;
            if (sx < 0) return 0;
            pixel = source[(size_t)sy * (size_t)stride + (size_t)sx];
            out[(size_t)y * (size_t)width + (size_t)x] =
                palette ? palette[pixel & 15u] : pixel;
        }
    }
    return 1;
}
