#include "theron_v1_vram_trace_loader.h"
#include "theron_v1_palette.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static void test_load_raw(void) {
    Theron_V1_Viewport vp;
    memset(&vp, 0, sizeof(vp));

    uint8_t vram[THERON_VRAM_SIZE];
    uint8_t vce[THERON_VCE_SIZE];
    memset(vram, 0, sizeof(vram));
    memset(vce, 0, sizeof(vce));

    /* BAT words select tile 0/1/2 and palette groups 3/4/5. */
    vram[0] = 0x00; vram[1] = 0x38;
    vram[2] = 0x01; vram[3] = 0x48;
    vram[4] = 0x02; vram[5] = 0x58;
    /* Historical fixture bytes retained for raw-copy coverage only. */
    for (int i = 0; i < 32; i++) vram[0x1000 + i] = (uint8_t)(i + 1);

    /* Put a HuC6260 GRB333 color in VCE entry 1:
     * R=7, G=0, B=0 → 0x0038 LE. */
    vce[2] = 0x38;
    vce[3] = 0x00;

    int rc = theron_v1_vram_trace_load_raw(&vp, vram, THERON_VRAM_SIZE,
                                            vce, THERON_VCE_SIZE);
    assert(rc == 0);
    assert(vp.vram_trace_loaded == 1);
    assert(vp.vram_trace_data != NULL);
    assert(vp.vce_trace_data != NULL);

    /* Palette entry 1 should be red (R=7*36=252) */
    uint32_t rgba = vp.palette.entries[1].rgba;
    unsigned r = (rgba >> 16) & 0xFF;
    assert(r == 252);

    /* A verified VCE snapshot owns the palette.  A later generic setter must
     * not overwrite source-bound colors with an unbound palette. */
    {
        TQR_PaletteState replacement;
        memset(&replacement, 0, sizeof(replacement));
        replacement.entries[1].bgr333 = 0x01ffu;
        replacement.entries[1].rgba = 0xffffffffu;
        theron_vp_set_palette(&vp, &replacement);
        assert(vp.palette.entries[1].rgba == rgba);
    }

    theron_v1_vram_trace_unload(&vp);
    assert(vp.vram_trace_loaded == 0);
    assert(vp.vram_trace_data == NULL);
    printf("PASS: test_load_raw\n");
}

static void write_u32_le(FILE *file, uint32_t value) {
    uint8_t bytes[4] = {
        (uint8_t)(value & 0xffu),
        (uint8_t)((value >> 8) & 0xffu),
        (uint8_t)((value >> 16) & 0xffu),
        (uint8_t)((value >> 24) & 0xffu)
    };
    assert(fwrite(bytes, 1, sizeof(bytes), file) == sizeof(bytes));
}

static void test_load_tqtr_extended_vram_alignment(void) {
    static char path[512];
    const char *tmpdir = getenv("TMPDIR");
    const uint32_t vram_size = THERON_VRAM_SIZE + 16u;
    const uint32_t vce_size = THERON_VCE_SIZE + 8u;
    uint8_t vram[THERON_VRAM_SIZE];
    uint8_t vce[THERON_VCE_SIZE];
    uint8_t extension[16];
    uint8_t vce_extension[8];
    FILE *file;
    Theron_V1_Viewport vp;

    if (!tmpdir || !tmpdir[0]) tmpdir = "/tmp";
    assert(snprintf(path, sizeof(path), "%s/firestaff_theron_vram_trace_loader.tqtr",
                    tmpdir) > 0);

    memset(vram, 0, sizeof(vram));
    memset(vce, 0, sizeof(vce));
    memset(extension, 0xee, sizeof(extension));
    memset(vce_extension, 0xdd, sizeof(vce_extension));
    vce[2] = 0x38; /* VCE entry 1: red in HuC6260 GRB333. */

    file = fopen(path, "wb");
    assert(file != NULL);
    assert(fwrite("TQTR", 1, 4, file) == 4);
    write_u32_le(file, 1u); /* version */
    write_u32_le(file, 0u); /* screen type */
    write_u32_le(file, vram_size);
    write_u32_le(file, vce_size);
    write_u32_le(file, 0u); /* cdram size */
    write_u32_le(file, 0u); /* sysram size */
    assert(fwrite(vram, 1, sizeof(vram), file) == sizeof(vram));
    assert(fwrite(extension, 1, sizeof(extension), file) == sizeof(extension));
    assert(fwrite(vce, 1, sizeof(vce), file) == sizeof(vce));
    assert(fwrite(vce_extension, 1, sizeof(vce_extension), file) ==
           sizeof(vce_extension));
    assert(fclose(file) == 0);

    memset(&vp, 0, sizeof(vp));
    assert(theron_v1_vram_trace_load_tqtr(&vp, path) == 0);
    assert(vp.vram_trace_loaded == 1);
    assert(((vp.palette.entries[1].rgba >> 16) & 0xffu) == 252u);
    theron_v1_vram_trace_unload(&vp);
    assert(remove(path) == 0);
    printf("PASS: test_load_tqtr_extended_vram_alignment\n");
}

static void test_populate_tiles(void) {
    Theron_V1_Viewport vp;
    uint8_t framebuffer[TQR_FB_W * TQR_FB_H];
    memset(&vp, 0, sizeof(vp));
    memset(framebuffer, 0, sizeof(framebuffer));
    vp.fb.data = framebuffer;
    vp.fb.w = TQR_FB_W;
    vp.fb.h = TQR_FB_H;
    vp.fb.stride = TQR_FB_W;

    uint8_t vram[THERON_VRAM_SIZE];
    uint8_t vce[THERON_VCE_SIZE];
    memset(vram, 0, sizeof(vram));
    memset(vce, 0, sizeof(vce));

    /* BAT words select three source tiles with distinct palette groups. */
    vram[0] = 0x80; vram[1] = 0x30;
    vram[2] = 0x81; vram[3] = 0x40;
    vram[4] = 0x82; vram[5] = 0x50;
    /* Create three source tiles at their actual hardware indices 128..130.
     * Lower indices overlap the BAT itself in this layout. */
    for (int t = 0; t < 3; t++)
        for (int i = 0; i < 32; i++)
            vram[0x1000 + t * 32 + i] = (uint8_t)(t + 1);

    int rc = theron_v1_vram_trace_load_raw(&vp, vram, THERON_VRAM_SIZE,
                                            vce, THERON_VCE_SIZE);
    assert(rc == 0);

    int loaded = theron_v1_vram_trace_populate_tiles(&vp, 0, 3, 1);
    assert(loaded == 3);
    assert(theron_v1_vram_trace_palette_relation_verified(&vp));
    assert(vp.bat_palette_group_mask == (uint16_t)((1u << 3) |
                                                   (1u << 4) |
                                                   (1u << 5)));
    assert(vp.palette.tile_count == 3);
    assert(vp.palette.tiles[0].vram_index == 128);
    assert(vp.palette.tiles[0].pal_group == 3);
    assert(vp.palette.tiles[1].vram_index == 129);
    assert(vp.palette.tiles[1].pal_group == 4);
    assert(vp.palette.tiles[2].vram_index == 130);
    assert(vp.palette.tiles[2].pal_group == 5);
    assert(theron_v1_vram_trace_bat_atlas_index(&vp, 0) == 0);
    assert(theron_v1_vram_trace_bat_atlas_index(&vp, 1) == 1);
    assert(theron_v1_vram_trace_bat_atlas_index(&vp, 2) == 2);
    assert(theron_v1_vram_trace_bat_atlas_index(&vp, 3) == -1);
    assert(theron_v1_vram_trace_render_bat_preview(&vp, 0, 3, 1, 0, 0) == 3);
    assert(framebuffer[7] != 0 || framebuffer[15] != 0 ||
           framebuffer[23] != 0);
    /* The source tile bytes are planar 4bpp (all 0x01 for tile 0).  After
     * decoding, the rightmost pixel of the first tile is palette index 15,
     * then BAT group 3 contributes the indexed base 48. */
    assert(framebuffer[7] == 63);
    assert(theron_v1_vram_trace_render_bat_preview(&vp, 0, 3, 1,
                                                   TQR_FB_W - 16, 0) == -1);

    assert(theron_v1_vram_trace_populate_tiles(&vp, -1, 32, 32) == -1);
    assert(theron_v1_vram_trace_populate_tiles(&vp, 0, 65, 1) == -1);
    assert(theron_v1_vram_trace_populate_tiles(&vp, 4080, 8, 4) == -1);
    assert(theron_v1_vram_trace_bat_atlas_index(&vp, 2048) == -1);

    assert(theron_v1_vram_trace_render_authenticated_screen(&vp) > 0);

    theron_v1_vram_trace_unload(&vp);
    printf("PASS: test_populate_tiles\n");
}

static void test_authenticated_screen_obeys_cr_layer_enables(void) {
    Theron_V1_Viewport vp;
    uint8_t framebuffer[8 * 8];
    uint8_t tile[32];
    uint8_t vram[THERON_VRAM_SIZE];
    uint8_t sat[THERON_VDC_SAT_SIZE];

    memset(&vp, 0, sizeof(vp));
    memset(framebuffer, 0, sizeof(framebuffer));
    memset(tile, 0xff, sizeof(tile));
    memset(vram, 0, sizeof(vram));
    /* The BAT selects pattern 1 in the same VRAM image. */
    vram[0] = 1u;
    memset(vram + 32u, 0xff, 32u);
    memset(sat, 0, sizeof(sat));
    vp.fb.data = framebuffer;
    vp.fb.w = vp.fb.stride = 8;
    vp.fb.h = 8;
    vp.vram_trace_data = vram;
    vp.vram_trace_loaded = 1;
    vp.palette.tile_count = 1;
    vp.palette.tiles[0].data = tile;
    vp.palette.tiles[0].bpp = 4;
    vp.bat_atlas_indices[0] = 0;
    vp.vdc_state_loaded = 1;
    vp.vdc_bat_width = 64;
    vp.vdc_bat_height = 64;
    vp.vdc_display_width = vp.vdc_display_height = 8;
    vp.vdc_sat_loaded = 1;
    vp.vdc_sat_trace_data = sat;

    /* This exercises register gating only; it is not retail rendering evidence. */
    vp.vdc_cr = 0x0080u;
    assert(theron_v1_vram_trace_render_authenticated_screen(&vp) > 0);
    assert(vp.host_palette_source_indices[0] == 15u);

    memset(framebuffer, 0xff, sizeof(framebuffer));
    vp.vdc_cr = 0x0040u;
    assert(theron_v1_vram_trace_render_authenticated_screen(&vp) == 0);
    for (size_t i = 0; i < sizeof(framebuffer); ++i)
        assert(framebuffer[i] == 0);

    memset(framebuffer, 0xff, sizeof(framebuffer));
    vp.vdc_cr = 0;
    assert(theron_v1_vram_trace_render_authenticated_screen(&vp) == 0);
    for (size_t i = 0; i < sizeof(framebuffer); ++i)
        assert(framebuffer[i] == 0);
    free(vp.vdc_source_frame);
    printf("PASS: test_authenticated_screen_obeys_cr_layer_enables\n");
}

static void test_sat_priority_before_background_mix(void) {
    Theron_V1_Viewport vp = {0};
    uint8_t framebuffer[16 * 8] = {0};
    uint8_t tile[32] = {0};
    uint8_t vram[THERON_VRAM_SIZE] = {0};
    uint8_t sat[THERON_VDC_SAT_SIZE] = {0};

    /* A synthetic overlap isolates the HuC6270 SAT ordering rule. The
     * lower-numbered sprite is behind BG, the other sprite is in front. */
    vp.fb.data = framebuffer;
    vp.fb.w = vp.fb.stride = 16;
    vp.fb.h = 8;
    vp.vram_trace_data = vram;
    vp.vram_trace_loaded = 1;
    vp.palette.tile_count = 1;
    vp.palette.tiles[0].data = tile;
    vp.palette.tiles[0].bpp = 4;
    vp.palette.tiles[0].pal_group = 3;
    vp.vdc_state_loaded = 1;
    vp.vdc_bat_width = vp.vdc_bat_height = 64;
    vp.vdc_display_width = 16;
    vp.vdc_display_height = 8;
    vp.vdc_sat_loaded = 1;
    vp.vdc_sat_trace_data = sat;
    vp.vdc_cr = 0x00c0u;
    /* Place the BG BAT away from sprite pattern 0 in shared VRAM. */
    vp.vdc_byr = 8u;
    vp.bat_atlas_indices[64] = 0;
    vram[128] = 2u; vram[129] = 0x30u; /* Pattern 2, palette 3. */
    vram[64] = 0x80u; /* BG index 1 at x=0, clear at x=1. */
    for (int i = 0; i < 2; ++i) {
        sat[i * 8] = 0x40u;     /* y=0 */
        sat[i * 8 + 2] = 0x20u; /* x=0 */
    }
    sat[8 + 4] = 2u;  /* Sprite pattern 1. */
    sat[8 + 6] = 0x80u; /* In front of BG. */
    vram[1] = 0xc0u; /* Pattern 0, plane 0, pixels x=0 and x=1. */
    vram[128 + 32 + 1] = 0xc0u; /* Pattern 1, plane 1. */

    assert(theron_v1_vram_trace_render_authenticated_screen(&vp) > 0);
    assert(vp.vdc_source_frame[0] == 49u); /* BG hides winning sprite. */
    assert(vp.vdc_source_frame[1] == 0x101u); /* Winning sprite over BG 0. */
    sat[6] = 0x80u;
    assert(theron_v1_vram_trace_render_authenticated_screen(&vp) > 0);
    assert(vp.vdc_source_frame[0] == 0x101u);
    free(vp.vdc_source_frame);
    printf("PASS: test_sat_priority_before_background_mix\n");
}

static void test_sat_two_plane_mode(void) {
    Theron_V1_Viewport vp = {0};
    uint8_t framebuffer[32 * 8] = {0};
    uint8_t vram[THERON_VRAM_SIZE] = {0};
    uint8_t sat[THERON_VDC_SAT_SIZE] = {0};

    vp.fb.data = framebuffer;
    vp.fb.w = vp.fb.stride = 32;
    vp.fb.h = 8;
    vp.vram_trace_data = vram;
    vp.vram_trace_loaded = vp.vdc_state_loaded = vp.vdc_sat_loaded = 1;
    vp.vdc_sat_trace_data = sat;
    vp.vdc_bat_width = vp.vdc_bat_height = 64;
    vp.vdc_display_width = 32;
    vp.vdc_display_height = 8;
    vp.vdc_cr = 0x0040u;
    vp.vdc_mwr = 0x0004u;
    /* SAT pattern bit 0 selects the lower or upper plane pair. */
    sat[0] = sat[8] = 0x40u;
    sat[2] = 0x20u;
    sat[10] = 0x30u;
    sat[12] = 1u;
    vram[1] = 0x80u;
    vram[33] = 0x40u;
    vram[65] = 0x20u;
    vram[97] = 0x10u;
    assert(theron_v1_vram_trace_render_authenticated_screen(&vp) == 0);
    assert(vp.vdc_source_frame[0] == 0x101u);
    assert(vp.vdc_source_frame[1] == 0x102u);
    assert(vp.vdc_source_frame[2] == 0u);
    assert(vp.vdc_source_frame[16] == 0u);
    assert(vp.vdc_source_frame[18] == 0x101u);
    assert(vp.vdc_source_frame[19] == 0x102u);
    vp.vdc_mwr = 0u;
    assert(theron_v1_vram_trace_render_authenticated_screen(&vp) == 0);
    assert(vp.vdc_source_frame[2] == 0x104u);
    assert(vp.vdc_source_frame[3] == 0x108u);
    assert(vp.vdc_source_frame[18] == 0x104u);
    free(vp.vdc_source_frame);
    printf("PASS: test_sat_two_plane_mode\n");
}

static void test_bgr333_decode(void) {
    /* HuC6260 GRB333: G[8:6] R[5:3] B[2:0]
     * White: R=7 G=7 B=7 → 0x01FF */
    uint32_t white = tqr_bgr333_to_rgba(0x01FF);
    unsigned r = (white >> 16) & 0xFF;
    unsigned g = (white >> 8) & 0xFF;
    unsigned b = white & 0xFF;
    assert(r == 252 && g == 252 && b == 252);

    /* Black: all zero */
    uint32_t black = tqr_bgr333_to_rgba(0x0000);
    assert((black & 0x00FFFFFF) == 0);

    /* Pure blue: B=7, G=0, R=0 → 0x0007 */
    uint32_t blue = tqr_bgr333_to_rgba(0x0007);
    r = (blue >> 16) & 0xFF;
    g = (blue >> 8) & 0xFF;
    b = blue & 0xFF;
    assert(r == 0 && g == 0 && b == 252);

    /* Keep red and green bit lanes distinct; swapping these was previously
     * hidden by white/black-only coverage. */
    uint32_t red = tqr_bgr333_to_rgba(0x0038);
    uint32_t green = tqr_bgr333_to_rgba(0x01C0);
    assert(((red >> 16) & 0xFF) == 252 &&
           ((red >> 8) & 0xFF) == 0 && (red & 0xFF) == 0);
    assert(((green >> 16) & 0xFF) == 0 &&
           ((green >> 8) & 0xFF) == 252 && (green & 0xFF) == 0);

    printf("PASS: test_bgr333_decode\n");
}

static void test_tile_decode_msb_first(void) {
    /* 2bpp tile row: plane0=0x80 (bit7=1), plane1=0x00
     * MSB-first: pixel 0 should be 1, pixels 1-7 should be 0 */
    uint8_t src[2] = {0x80, 0x00};
    uint8_t out[8] = {0};
    tqr_decode_tile_row(out, src, 2);
    assert(out[0] == 1);
    for (int i = 1; i < 8; i++) assert(out[i] == 0);

    /* 2bpp: plane0=0x01 (bit0=1), plane1=0x00
     * MSB-first: pixel 7 should be 1, pixels 0-6 should be 0 */
    src[0] = 0x01; src[1] = 0x00;
    tqr_decode_tile_row(out, src, 2);
    assert(out[7] == 1);
    for (int i = 0; i < 7; i++) assert(out[i] == 0);

    printf("PASS: test_tile_decode_msb_first\n");
}

static void test_4bpp_interleaved(void) {
    /* 4bpp tile: 32 bytes. Set plane 2 bit 7 for row 0.
     * Bytes 16+0*2 = byte 16 = plane 2 for row 0.
     * Result: pixel 0, row 0 should have bit 2 set = value 4 */
    uint8_t src[32];
    memset(src, 0, 32);
    src[16] = 0x80;  /* plane 2, row 0, bit 7 */

    uint8_t out[64];
    memset(out, 0, 64);
    tqr_decode_tile(out, src, 4);
    assert(out[0] == 4);
    for (int i = 1; i < 8; i++) assert(out[i] == 0);

    printf("PASS: test_4bpp_interleaved\n");
}

static void test_null_safety(void) {
    uint8_t vram[THERON_VRAM_SIZE] = {0};
    uint8_t vce[THERON_VCE_SIZE] = {0};
    Theron_V1_Viewport vp;
    memset(&vp, 0, sizeof(vp));
    assert(theron_v1_vram_trace_load_raw(NULL, NULL, 0, NULL, 0) == -1);
    assert(theron_v1_vram_trace_load_raw(&vp, vram, THERON_VRAM_SIZE + 1,
                                         vce, THERON_VCE_SIZE) == -1);
    assert(theron_v1_vram_trace_load_raw(&vp, vram, THERON_VRAM_SIZE,
                                         vce, THERON_VCE_SIZE + 1) == -1);
    assert(theron_v1_vram_trace_load_verified_files(
        &vp, "/tmp/not-authenticated-vram.bin", "/tmp/not-authenticated-vce.bin",
        0xf8ab6c1bu, 0xea83f117u) == -1);
    theron_v1_vram_trace_unload(NULL);
    assert(theron_v1_vram_trace_populate_tiles(NULL, 0, 0, 0) == -1);
    printf("PASS: test_null_safety\n");
}

static void test_verified_real_capture(void) {
    const char *vram_path = getenv("FIRESTAFF_THERON_VRAM_SNAPSHOT");
    const char *vce_path = getenv("FIRESTAFF_THERON_VCE_SNAPSHOT");
    Theron_V1_Viewport vp;

    if (!vram_path || !vce_path) {
        printf("SKIP: test_verified_real_capture (snapshot paths absent)\n");
        return;
    }
    memset(&vp, 0, sizeof(vp));
    assert(theron_v1_vram_trace_load_verified_files(
        &vp, vram_path, vce_path, 0xf11c6b2au, 0xea83f117u) == 0);
    assert(vp.vram_trace_loaded == 1);
    assert(theron_v1_vram_trace_populate_tiles(&vp, 0, 64, 32) > 0);
    {
        uint8_t framebuffer[TQR_FB_W * TQR_FB_H];
        memset(framebuffer, 0, sizeof(framebuffer));
        vp.fb.data = framebuffer;
        vp.fb.w = TQR_FB_W;
        vp.fb.h = TQR_FB_H;
        vp.fb.stride = TQR_FB_W;
        assert(theron_v1_vram_trace_render_authenticated_screen(&vp) > 0);
    }
    theron_v1_vram_trace_unload(&vp);
    printf("PASS: test_verified_real_capture\n");
}

int main(void) {
    test_bgr333_decode();
    test_tile_decode_msb_first();
    test_4bpp_interleaved();
    test_load_raw();
    test_load_tqtr_extended_vram_alignment();
    test_populate_tiles();
    test_authenticated_screen_obeys_cr_layer_enables();
    test_sat_priority_before_background_mix();
    test_sat_two_plane_mode();
    test_null_safety();
    test_verified_real_capture();
    printf("All VRAM trace loader tests passed.\n");
    return 0;
}
