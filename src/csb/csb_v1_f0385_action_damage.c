/* ReDMCSB ACTIDRAW.C F0385_MENUS_DrawActionDamage. */
#include "csb_v1_f0385_action_damage.h"
#include "csb_v1_atari_f0115_creature_plan.h"

#include <stdio.h>
#include <string.h>

int csb_v1_f0385_action_damage_plan(CSB_V1_F0385Edition edition, int damage,
    int source_width, int source_height, int text_length,
    CSB_V1_F0385Plan *out)
{
    int center_x, center_y;
    if (!out || edition < CSB_V1_F0385_ATARI_ST || edition > CSB_V1_F0385_F31J ||
        damage == 0 || damage > 99999) return 0;
    memset(out, 0, sizeof(*out));
    /* G0001_ai_Graphic562_Box_ActionArea, or C011 in C696. */
    out->area_x = edition == CSB_V1_F0385_ATARI_ST ? 224 : 233;
    out->area_y = edition == CSB_V1_F0385_F31J ? 85 : 77;
    out->area_width = edition == CSB_V1_F0385_ATARI_ST ? 96 : 87;
    out->area_height = edition == CSB_V1_F0385_F31J ? 72 : 45;
    if (damage > 0) {
        if (source_width <= 0 || source_height <= 0) return 0;
        text_length = snprintf(out->text, sizeof(out->text), "%d", damage);
        if (damage > 40) {
            out->width = source_width;
            out->height = source_height;
        } else { /* COORD.C G2093 to G2096; the same sizes as MEDIA009. */
            out->width = damage > 15 ? 64 : 42;
            out->height = edition != CSB_V1_F0385_F31J ? 37 :
                damage > 15 ? 69 : 52;
        }
    } else if (text_length <= 0 && edition != CSB_V1_F0385_F31J) return 0;
    if (edition == CSB_V1_F0385_ATARI_ST) {
        /* G0499, G0502 and G0503 in graphic 560. */
        out->x = damage > 40 ? 224 : damage > 15 ? 242 : 251;
        out->y = damage > 40 ? 77 : 81;
        out->text_x = damage > 0 ? 274 - 3 * text_length :
            damage == CSB_V1_ACTION_DAMAGE_CANT_REACH ? 242 : 248;
        out->text_y = 100 - 4; /* F0053 baseline, TEXT2.C subtracts four */
        return 1;
    }
    /* C075 is type 10: centred in C011 (COORD.C F0635). */
    center_x = out->area_x + ((out->area_width + 1) >> 1);
    center_y = out->area_y + ((out->area_height + 1) >> 1);
    out->x = center_x - ((out->width + 1) >> 1);
    out->y = center_y - ((out->height + 1) >> 1);
    if (edition == CSB_V1_F0385_F31J) {
        out->text_x = center_x;
        out->text_y = center_y - 8;
    } else {
        out->text_x = center_x - ((6 * text_length) >> 1);
        out->text_y = center_y - 3;
    }
    return 1;
}

/* BLTSHRNK.C F0129: 6-bit steps that start half a step in (MEDIA551). */
static int sample_720(int source, int target, int at)
{
    unsigned step = ((unsigned)source << 6) / (unsigned)target;
    return (int)(((step >> 1) + (unsigned)at * step) >> 6);
}

int csb_v1_f0385_action_damage_paint(CSB_V1_F0385Edition edition,
    const CSB_V1_F0385Plan *plan, const uint8_t *source,
    int source_width, int source_height, uint8_t *screen, int width, int height)
{
    int right, bottom, y;
    if (!plan || !screen || width < 320 || height < 200) return 0;
    if (plan->width && (!source || source_width <= 0 || source_height <= 0))
        return 0;
    right = plan->area_x + plan->area_width;
    bottom = plan->area_y + plan->area_height;
    for (y = plan->area_y; y < bottom; ++y)
        memset(screen + (size_t)y * (size_t)width + plan->area_x, 0,
               (size_t)plan->area_width);
    for (y = 0; y < plan->height; ++y) {
        int x, sy = y, py = plan->y + y;
        if (py < plan->area_y || py >= bottom) continue;
        if (plan->height != source_height)
            sy = edition == CSB_V1_F0385_ATARI_ST
                ? csb_v1_atari_f0115_scaled_pixel((unsigned)source_height,
                      (unsigned)plan->height, (unsigned)y)
                : sample_720(source_height, plan->height, y);
        for (x = 0; x < plan->width; ++x) {
            int sx = x, px = plan->x + x;
            if (px < plan->area_x || px >= right) continue;
            if (plan->width != source_width)
                sx = edition == CSB_V1_F0385_ATARI_ST
                    ? csb_v1_atari_f0115_scaled_pixel((unsigned)source_width,
                          (unsigned)plan->width, (unsigned)x)
                    : sample_720(source_width, plan->width, x);
            if (sx < 0 || sy < 0 || sx >= source_width || sy >= source_height)
                return 0;
            screen[(size_t)py * (size_t)width + (size_t)px] =
                source[(size_t)sy * (size_t)source_width + (size_t)sx] & 15u;
        }
    }
    return 1;
}
