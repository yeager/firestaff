#include "theron_v1_cold_display.h"
#include <assert.h>
#include <string.h>

int main(void)
{
    static Theron_V1_VdcDevice vdc;
    Theron_V1_ColdDisplay state = {0};
    Theron_V1_ColdDisplayShadows s = {0};
    theron_v1_vdc_device_init(&vdc);
    assert(!theron_v1_cold_display_begin(&state, &s, &vdc, false));
    assert(state.phase == THERON_COLD_DISPLAY_IDLE && vdc.ports.selected == 0);
    assert(!theron_v1_cold_display_vblank(&state, &s, &vdc));
    s.cr_low = 8; s.bios_flags = 2;
    assert(!theron_v1_cold_display_begin(&state, &s, &vdc, false));
    s.bios_flags = 0; s.cr_high = 0x12; s.bg_x = 0x123; s.bg_y = 0x1ab;
    s.vblank_count = 255;
    assert(theron_v1_cold_display_begin(&state, &s, &vdc, false));
    assert(s.satb == 0x7f00 && s.dcr == 0x10 && s.irq_callback == 0x42bc);
    assert(s.cr_low == 0x88 && vdc.ports.registers[5] == 0);
    assert(!theron_v1_cold_display_begin(&state, &s, &vdc, true));
    assert(state.phase == THERON_COLD_DISPLAY_WAIT_BACKGROUND && s.irq_callback == 0x42bc);
    assert(vdc.ports.registers[0x13] == 0x7f00);
    assert((vdc.ports.registers[0x0f] & 255) == 0x10);
    assert(theron_v1_cold_display_vblank(&state, &s, &vdc));
    assert(s.vblank_count == 0 && s.cr_low == 0xc8);
    assert(vdc.ports.registers[5] == 0x1288);
    assert(vdc.ports.registers[7] == 0x123 && vdc.ports.registers[8] == 0x1ab);
    assert(theron_v1_cold_display_vblank(&state, &s, &vdc));
    assert(s.vblank_count == 1 && vdc.ports.registers[5] == 0x12c8);
    assert(state.phase == THERON_COLD_DISPLAY_READY);
    assert(!theron_v1_cold_display_vblank(&state, &s, &vdc));
    assert(theron_v1_cold_display_begin(&state, &s, &vdc, true));
    assert(s.irq_callback == 0x42bf);
    return 0;
}
