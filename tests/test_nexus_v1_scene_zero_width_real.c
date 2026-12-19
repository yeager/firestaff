#include "asset_find_by_hash.h"
#include "nexus_v1_dgn_texture_decode.h"
#include "nexus_v1_scene_face_texture.h"
#include "nexus_v1_vdp1_ymir_stepper_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void word(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

int main(void)
{
    const char *dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    char path[2048];
    FILE *f;
    long length;
    uint8_t *dgn = NULL, pixels[6 * 18], packed[6 * 18 / 2], palette_bus[32];
    uint8_t palette_le[32], command[32] = {0}, reference[4];
    uint16_t palette[16];
    Nexus_V1_DgnTextureDecodeReceipt decoded;
    Nexus_V1_SceneFaceTextureReceipt source;
    Nexus_V1_SceneFaceTexturePackReceipt pack;
    Nexus_V1_Vdp1YmirCaptureInput input = {0};
    Nexus_V1_Vdp1YmirCaptureReceipt receipt;
    Nexus_V1_SceneVdp1WordSurface *a = NULL, *b = NULL;
    int result = 1, stage = 0;
    if (!dir || snprintf(path, sizeof(path), "%s/LEV05.DGN", dir) >= (int)sizeof(path))
        return 77;
    f = fopen(path, "rb");
    if (!f) return 77;
    if (fseek(f, 0, SEEK_END) || (length = ftell(f)) <= 0 ||
        length > 16 * 1024 * 1024 || fseek(f, 0, SEEK_SET)) {
        fclose(f);
        return 1;
    }
    dgn = malloc((size_t)length);
    if (!dgn || fread(dgn, 1, (size_t)length, f) != (size_t)length) {
        fclose(f);
        goto done;
    }
    fclose(f);
    stage = 1;
    if (!asset_file_matches_md5(path, "ed5d54ab0ac1c927c1346dd966c8a5cc") ||
        nexus_v1_dgn_texture_decode(dgn, (int)length, 92, pixels, sizeof(pixels),
            palette, 16, &decoded) != NEXUS_V1_DGN_TEXTURE_DECODE_OK ||
        decoded.width != 6 || decoded.height != 18 || !decoded.indexed4)
        goto done;
    stage = 2;
    memset(&source, 0, sizeof(source));
    source.source_hash_verified = 1;
    source.texture = decoded;
    source.texture.source_verified = 1;
    if (!nexus_v1_scene_face_texture_pack(&source, pixels, sizeof(pixels),
            palette, 16, packed, sizeof(packed), palette_bus, sizeof(palette_bus), &pack) ||
        pack.image_bytes != sizeof(packed)) goto done;
    stage = 3;
    for (unsigned i = 0; i < 32; i += 2) {
        palette_le[i] = palette_bus[i + 1];
        palette_le[i + 1] = palette_bus[i];
    }
    /* A controlled quad compares Ymir's zero-width fetch with an explicit
     * one-texel repetition of the first authentic retail texel. */
    word(command, 2);
    word(command + 4, (1 << 3) | 0x40);
    word(command + 10, 6 * 32 + 18);
    word(command + 16, 15);
    word(command + 20, 15);
    word(command + 22, 15);
    word(command + 26, 15);
    input.command = command;
    input.command_size = sizeof(command);
    input.texture_bytes = packed;
    input.texture_size = sizeof(packed);
    input.palette_bytes = palette_le;
    input.palette_size = sizeof(palette_le);
    input.source_image_join_verified = input.palette_join_verified = 1;
    input.local_origin_verified = input.system_clip_verified = 1;
    input.single_density_verified = 1;
    input.sys_clip_h = input.sys_clip_v = 31;
    input.command_index = 1;
    stage = 4;
    a = calloc(1, sizeof(*a));
    b = calloc(1, sizeof(*b));
    if (!a || !b ||
        !nexus_v1_vdp1_ymir_rasterize_source_words_distorted(a, &input, &receipt, 1) ||
        !receipt.valid || receipt.pixels_written <= 0) goto done;
    stage = 5;
    memset(reference, (packed[0] & 0xf0) | (packed[0] >> 4), sizeof(reference));
    word(command + 10, 8 * 32 + 1);
    input.texture_bytes = reference;
    input.texture_size = sizeof(reference);
    if (!nexus_v1_vdp1_ymir_rasterize_source_words_distorted(b, &input, &receipt, 1) ||
        memcmp(a, b, sizeof(*a))) goto done;
    stage = 6;
    {
        Nexus_V1_DgnStructure3Face face = {0};
        Nexus_V1_SceneTextureFace draw = {0};
        Nexus_V1_SceneVdp1PacketState packet = {0};
        Nexus_V1_SceneVdp1RasterState state = {0};
        Nexus_V1_SceneVdp1RasterReceipt scene_receipt;
        Nexus_V1_SceneVdp1RasterWorkspace workspace = {
            pixels, sizeof(pixels), packed, sizeof(packed)
        };
        face.flags = 0x40;
        face.fill_selector = 92;
        draw.words.control = 2;
        draw.words.pmod = (1 << 3) | 0x40;
        draw.words.size = 6 * 32 + 18;
        draw.corners[1] = 15U << 16;
        draw.corners[2] = (15U << 16) | 15U;
        draw.corners[3] = 15U;
        state.state_verified = state.source_palette_active = 1;
        state.single_density = 1;
        state.sys_clip_h = state.sys_clip_v = 31;
        state.command_index = 1;
        memset(a, 0, sizeof(*a));
        if (!nexus_v1_scene_vdp1_rasterize_words(a, dgn, (int)length, 1,
                &face, &draw, &packet, &state, &workspace, &scene_receipt) ||
            !scene_receipt.valid || memcmp(a, b, sizeof(*a))) goto done;
    }
    result = 0;
    puts("PASS: LEV05 descriptor 92 zero-width VDP1 fetch");
done:
    if (result) fprintf(stderr, "FAIL: zero-width test stage %d\n", stage);
    free(a);
    free(b);
    free(dgn);
    return result;
}
