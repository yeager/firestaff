#include "theron_v1_vdc_scan_clock.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice vdc;
static Theron_V1_VdcScanClock clock_state;

static void setup(void)
{
    theron_v1_vdc_device_init(&vdc);
    memset(&clock_state, 0, sizeof clock_state);
    /* Register values observed in the authenticated cold JP capture. */
    vdc.ports.registers[0x0c] = 0x2302;
    vdc.ports.registers[0x0d] = 0x00c7;
    vdc.ports.registers[0x0e] = 0x00e2;
    vdc.ports.registers[0x0f] = 0x0010;
    vdc.ports.registers[0x13] = 0x7f00;
}

static void frame(unsigned lines, bool copied, bool irq)
{
    assert(theron_v1_vdc_scan_frame_begin(&clock_state, &vdc));
    assert(!theron_v1_vdc_scan_frame_begin(&clock_state, &vdc));
    for (unsigned line = 0; line < lines; ++line) {
        int begin = theron_v1_vdc_scan_line_begin(&clock_state, &vdc);
        assert(begin == (line == 237 ? THERON_V1_SCAN_VBLANK |
                         (copied ? THERON_V1_SCAN_SAT_COPIED : 0) : 0));
        assert(theron_v1_vdc_scan_line_begin(&clock_state, &vdc) == THERON_V1_SCAN_INVALID);
        /* Writes after VBlank must not change the just-copied SAT. */
        if (line == 237 && copied) vdc.vram[0xfe00] ^= 0xffu;
        int end = theron_v1_vdc_scan_line_end(&clock_state, &vdc, lines == 263 ? 4 : 0);
        assert(end == (line == 238 && copied && irq ? THERON_V1_SCAN_SAT_IRQ : 0));
        assert(theron_v1_vdc_scan_line_end(&clock_state, &vdc, lines == 263 ? 4 : 0) == THERON_V1_SCAN_INVALID);
    }
    assert(!clock_state.active);
}

static bool load(const char *dir, const char *name, void *out, size_t size)
{
    char path[4096];
    int n = snprintf(path, sizeof path, "%s/%s", dir, name);
    if (n < 0 || (size_t)n >= sizeof path) return false;
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    bool ok = fread(out, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

/* The optional directory must first be authenticated by the Python test. */
static void capture(const char *dir)
{
    uint8_t expected[512], initial[512], staging[512];
    setup();
    assert(load(dir, "vdc.before.sat", initial, sizeof initial));
    assert(load(dir, "vdc.before.vram", vdc.vram, sizeof vdc.vram));
    assert(load(dir, "vdc.after.sat", expected, sizeof expected));
    memcpy(staging, vdc.vram + 0xfe00, sizeof staging);
    memcpy(vdc.sat, initial, sizeof initial);
    memcpy(vdc.vram + 0xfe00, initial, sizeof initial);
    assert(memcmp(initial, expected, sizeof initial) != 0);
    for (unsigned frame_index = 0; frame_index < 2; ++frame_index) {
        assert(theron_v1_vdc_scan_frame_begin(&clock_state, &vdc));
        for (unsigned line = 0; line < 263; ++line) {
            int event = theron_v1_vdc_scan_line_begin(&clock_state, &vdc);
            assert(event == (line == 237 ? THERON_V1_SCAN_VBLANK | THERON_V1_SCAN_SAT_COPIED : 0));
            if (frame_index == 0 && line == 238)
                memcpy(vdc.vram + 0xfe00, staging, sizeof staging);
            assert(!memcmp(vdc.sat, frame_index && line >= 237 ? expected : initial, sizeof initial));
            assert(theron_v1_vdc_scan_line_end(&clock_state, &vdc, 4) == 0);
        }
    }
    assert(!memcmp(vdc.sat, expected, sizeof expected));
}

int main(int argc, char **argv)
{
    setup();
    assert(theron_v1_vdc_scan_line_begin(&clock_state, &vdc) == THERON_V1_SCAN_INVALID);
    for (unsigned i = 0; i < 512; ++i) vdc.vram[0xfe00 + i] = (uint8_t)i;
    frame(263, true, false);
    assert(vdc.sat[0] == 0 && vdc.vram[0xfe00] == 255);
    assert(!vdc.sat_dma.irq_pending);
    vdc.ports.registers[0x0f] = 1;
    frame(262, false, false);
    theron_v1_vdc_satb_written(&vdc.sat_dma);
    frame(262, true, true);
    assert(vdc.sat_dma.irq_pending && !vdc.sat_dma.pending);

    setup();
    vdc.ports.registers[0x0c] = 0xffff;
    vdc.ports.registers[0x0d] = 0x01ff;
    assert(theron_v1_vdc_scan_frame_begin(&clock_state, &vdc));
    assert(clock_state.vblank_counter == 261);
    setup();
    vdc.ports.registers[0x13] = 0x7fff;
    assert(theron_v1_vdc_scan_frame_begin(&clock_state, &vdc));
    for (unsigned line = 0; line < 237; ++line) {
        assert(theron_v1_vdc_scan_line_begin(&clock_state, &vdc) == 0);
        assert(theron_v1_vdc_scan_line_end(&clock_state, &vdc, 4) == 0);
    }
    assert(theron_v1_vdc_scan_line_begin(&clock_state, &vdc) == THERON_V1_SCAN_INVALID);
    assert(!clock_state.line_started);
    /* A short programmed display period repeats the VBlank target
     * within a physical frame. */
    setup();
    vdc.ports.registers[0x0c] = 0;
    vdc.ports.registers[0x0d] = 0;
    vdc.ports.registers[0x0e] = 0;
    vdc.ports.registers[0x0f] = 0x11;
    assert(theron_v1_vdc_scan_frame_begin(&clock_state, &vdc));
    for (unsigned line = 0; line < 262; ++line) {
        int begin = theron_v1_vdc_scan_line_begin(&clock_state, &vdc);
        assert(begin == (line % 3 == 1 ? THERON_V1_SCAN_VBLANK |
                         THERON_V1_SCAN_SAT_COPIED : 0));
        int end = theron_v1_vdc_scan_line_end(&clock_state, &vdc, 0);
        assert(end == (line >= 2 && line % 3 == 2 ? THERON_V1_SCAN_SAT_IRQ : 0));
    }
    assert(!clock_state.active);

    /* A long programmed display clamps the target to physical line 261. */
    setup();
    vdc.ports.registers[0x0c] = 0xffff;
    vdc.ports.registers[0x0d] = 0x01ff;
    assert(theron_v1_vdc_scan_frame_begin(&clock_state, &vdc));
    for (unsigned line = 0; line < 262; ++line) {
        int begin = theron_v1_vdc_scan_line_begin(&clock_state, &vdc);
        assert(begin == (line == 261 ? THERON_V1_SCAN_VBLANK |
                         THERON_V1_SCAN_SAT_COPIED : 0));
        assert(theron_v1_vdc_scan_line_end(&clock_state, &vdc, 0) == 0);
    }
    assert(!clock_state.active);

    /* VCE is sampled at each line end. Switching to 262 lines after
     * reaching physical line 262 skips counter zero and preserves the
     * latched timing until the next actual zero. */
    setup();
    assert(theron_v1_vdc_scan_frame_begin(&clock_state, &vdc));
    vdc.ports.registers[0x0c] = 0;
    for (unsigned line = 0; line < 262; ++line) {
        assert(clock_state.line == line);
        assert(theron_v1_vdc_scan_line_begin(&clock_state, &vdc) >= 0);
        assert(theron_v1_vdc_scan_line_end(&clock_state, &vdc, 4) == 0);
    }
    assert(clock_state.active && clock_state.line == 262);
    assert(theron_v1_vdc_scan_line_begin(&clock_state, &vdc) == 0);
    assert(theron_v1_vdc_scan_line_end(&clock_state, &vdc, 0) == 0);
    assert(clock_state.active && clock_state.line == 1 && clock_state.vblank_counter == 237);
    for (unsigned line = 1; line < 262; ++line) {
        assert(theron_v1_vdc_scan_line_begin(&clock_state, &vdc) >= 0);
        assert(theron_v1_vdc_scan_line_end(&clock_state, &vdc, 0) == 0);
    }
    assert(!clock_state.active && !clock_state.line);
    assert(theron_v1_vdc_scan_frame_begin(&clock_state, &vdc));
    assert(clock_state.vblank_counter == 200);
    if (argc == 2) capture(argv[1]);
    else assert(argc == 1);
    puts("PASS: VDC scan clock and SAT scheduling");
    return 0;
}
