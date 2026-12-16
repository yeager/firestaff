#include "theron_v1_cold_display.h"

static void select_register(Theron_V1_VdcDevice *vdc, uint8_t reg)
{
    (void)theron_v1_vdc_device_write(vdc, 0, reg, NULL);
}

static void write_word(Theron_V1_VdcDevice *vdc, uint8_t reg, uint16_t word)
{
    select_register(vdc, reg);
    (void)theron_v1_vdc_device_write(vdc, 2, (uint8_t)word, NULL);
    (void)theron_v1_vdc_device_write(vdc, 3, (uint8_t)(word >> 8), NULL);
}

bool theron_v1_cold_display_begin(Theron_V1_ColdDisplay *state,
    Theron_V1_ColdDisplayShadows *shadows, Theron_V1_VdcDevice *vdc, bool us)
{
    if (!state || !shadows || !vdc ||
        (state->phase != THERON_COLD_DISPLAY_IDLE &&
         state->phase != THERON_COLD_DISPLAY_READY) ||
        !(shadows->cr_low & 8u) || (shadows->bios_flags & 2u)) return false;
    /* $4006-$4015, E09F and E09C. */
    shadows->satb = 0x7f00u;
    write_word(vdc, 0x13u, shadows->satb);
    shadows->dcr = 0x10u;
    select_register(vdc, 0x0fu);
    (void)theron_v1_vdc_device_write(vdc, 2, shadows->dcr, NULL);
    /* E05D and E08A update RAM only. */
    shadows->irq_callback = us ? 0x42bfu : 0x42bcu;
    shadows->cr_low |= 0x80u;
    state->phase = THERON_COLD_DISPLAY_WAIT_BACKGROUND;
    return true;
}

bool theron_v1_cold_display_vblank(Theron_V1_ColdDisplay *state,
    Theron_V1_ColdDisplayShadows *shadows, Theron_V1_VdcDevice *vdc)
{
    if (!state || !shadows || !vdc ||
        (state->phase != THERON_COLD_DISPLAY_WAIT_BACKGROUND &&
         state->phase != THERON_COLD_DISPLAY_WAIT_SPRITES)) return false;
    /* E873-E8A1: CR, counter, BXR and BYR. The E090 call
     * sets bit 6 only after the first E07B wait has completed. */
    select_register(vdc, 5u);
    (void)theron_v1_vdc_device_write(vdc, 2, shadows->cr_low, NULL);
    (void)theron_v1_vdc_device_write(vdc, 3, shadows->cr_high, NULL);
    shadows->vblank_count++;
    write_word(vdc, 7u, shadows->bg_x);
    write_word(vdc, 8u, shadows->bg_y);
    if (state->phase == THERON_COLD_DISPLAY_WAIT_BACKGROUND) {
        shadows->cr_low |= 0x40u;
        state->phase = THERON_COLD_DISPLAY_WAIT_SPRITES;
    } else {
        state->phase = THERON_COLD_DISPLAY_READY;
    }
    return true;
}
