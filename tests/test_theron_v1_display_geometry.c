#include "theron_v1_display_geometry.h"
#include <assert.h>

int main(void)
{
    static Theron_V1_VdcDevice vdc;
    Theron_V1_DisplayGeometryShadows s = {0x50, 0, 0, 0, 0};
    uint8_t control = 0;
    theron_v1_vdc_device_init(&vdc);
    vdc.ports.registers[9] = 0xab00;
    assert(!theron_v1_display_geometry_apply(&s, &vdc, &control, 0, 40, 25));
    assert(!theron_v1_display_geometry_apply(&s, &vdc, &control, 1, 45, 25));
    assert(!theron_v1_display_geometry_apply(&s, &vdc, &control, 1, 40, 31));
    assert(s.mwr == 0x50 && control == 0 && vdc.ports.registers[9] == 0xab00);
    s.mwr = 0;
    assert(theron_v1_display_geometry_mode(&s, &vdc, 5));
    assert(s.mwr == 0x50 && s.selected == 9);
    assert(theron_v1_display_geometry_apply(&s, &vdc, &control, 1, 40, 25));
    assert(s.mode == 1 && s.columns == 40 && s.rows == 25 && s.mwr == 0x5a);
    assert(s.selected == 9 && vdc.ports.selected == 9 && control == 5);
    assert(vdc.ports.registers[0x0c] == 0x2302);
    assert(vdc.ports.registers[0x0d] == 0x00c7);
    assert(vdc.ports.registers[0x0e] == 0x00e2);
    assert(vdc.ports.registers[0x0a] == 0x0403);
    assert(vdc.ports.registers[0x0b] == 0x0827);
    assert(vdc.ports.registers[9] == 0xab5a);
    assert(theron_v1_display_geometry_game_finish(&vdc));
    assert(vdc.ports.registers[0x0a] == 0x0503);
    assert(vdc.ports.registers[0x0b] == 0x0327);
    assert(vdc.ports.selected == 0x0b && s.selected == 9);
    assert(theron_v1_display_geometry_apply(&s, &vdc, &control, 5, 16, 10));
    assert(control == 1 && vdc.ports.registers[0x0d] == 79);
    assert(theron_v1_display_geometry_apply(&s, &vdc, &control, 1, 44, 30));
    assert(vdc.ports.registers[0x0d] == 239);
    return 0;
}
