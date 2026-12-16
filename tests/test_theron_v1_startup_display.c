#include "theron_v1_startup_display.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Supply an original raw BIN and jp or us. The table is read from the same
 * user-data offsets checked by the production asset reader. The source
 * verifier authenticates the images independently. */
int main(int argc, char **argv)
{
    static Theron_V1_VdcDevice vdc, before;
    static TheronV1SceneAssets assets, other;
    Theron_V1_StartupDisplay state = {0};
    Theron_V1_DisplayGeometryShadows geometry = {0};
    Theron_V1_ColdDisplayShadows cold = {.cr_low = 8};
    uint8_t control = 0;
    if (argc != 3) return 2;
    bool us = !strcmp(argv[2], "us");
    size_t table = us ? 0x82844u : 0x8203eu;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    for (size_t i = 0; i < sizeof assets.bat_init.entries; ++i) {
        size_t user = table + i;
        size_t raw = user / 2048u * 2352u + 16u + user % 2048u;
        if (fseek(f, (long)raw, SEEK_SET)) return 2;
        int byte = fgetc(f);
        if (byte == EOF) return 2;
        ((uint8_t *)assets.bat_init.entries)[i] = (uint8_t)byte;
    }
    fclose(f);
    assets.ready = 1;
    strcpy(assets.track02_md5, us ? THERON_TRACK02_MD5_US_BIN : THERON_TRACK02_MD5_JP_BIN);
    other = assets;
    strcpy(other.track02_md5, us ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN);
    theron_v1_vdc_device_init(&vdc);
    before = vdc;
    cold.cr_low = 0;
    assert(!theron_v1_startup_display_begin(&state, &assets, &geometry, &cold, &vdc, &control));
    assert(!memcmp(&before, &vdc, sizeof vdc) && control == 0);
    cold.cr_low = 8;
    assert(theron_v1_startup_display_begin(&state, &assets, &geometry, &cold, &vdc, &control));
    assert(control == 5 && geometry.mwr == 0x5a && cold.cr_low == 0x88);
    assert(vdc.ports.registers[0x0a] == 0x0503 && vdc.ports.registers[0x0b] == 0x0327);
    assert(cold.irq_callback == (us ? 0x42bf : 0x42bc));
    assert(!theron_v1_startup_display_bat_call(&state, &assets, &vdc));
    assert(theron_v1_startup_display_vblank(&state, &cold, &vdc));
    assert(vdc.ports.registers[5] == 0x88 && cold.cr_low == 0xc8);
    assert(theron_v1_startup_display_vblank(&state, &cold, &vdc));
    assert(vdc.ports.registers[5] == 0xc8);
    before = vdc;
    assert(!theron_v1_startup_display_bat_call(&state, &other, &vdc));
    assert(!memcmp(&before, &vdc, sizeof vdc));
    assert(theron_v1_startup_display_bat_call(&state, &assets, &vdc));
    before = vdc;
    assert(!theron_v1_startup_display_bat_wait(&state, &assets, &vdc, 7, 7));
    assert(!memcmp(&before, &vdc, sizeof vdc));
    assert(theron_v1_startup_display_bat_wait(&state, &assets, &vdc, 255, 0));
    assert(vdc.dma.running);
    assert(!theron_v1_startup_display_bat_wait(&state, &assets, &vdc, 0, 1));
    unsigned cycles = 0;
    while (vdc.dma.running) {
        Theron_V1_VdcDmaStep step = theron_v1_vdc_device_dma_cycle(&vdc);
        assert(step != THERON_V1_DMA_INVALID && step != THERON_V1_DMA_IDLE);
        ++cycles;
    }
    assert(cycles == 3200);
    assert(theron_v1_startup_display_bat_wait(&state, &assets, &vdc, 0, 1));
    assert(state.phase == THERON_STARTUP_DISPLAY_READY);
    assert(!theron_v1_startup_display_bat_wait(&state, &assets, &vdc, 1, 2));
    return 0;
}
