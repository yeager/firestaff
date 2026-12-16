#include "theron_v1_scene_sprite_palette.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define SPRITE_PALETTE_TAG UINT32_C(0x53504c54)

bool theron_v1_scene_sprite_palette_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneSpritePaletteSource *out)
{
    static const uint8_t jp_code[] = {
        0xa9,0x0e,0x20,0xe7,0x44,0x73,0xf7,0x6b,0xbc,0x28,0x20,0x00,
        0x9c,0xbe,0x28,0x9c,0xbf,0x28,0xa9,0x28,0x85,0xd0,0xa9,0xbc,
        0x85,0xcf,0xa9,0x01,0x85,0xd2,0x64,0xd1,0xa9,0x20,0x85,0xd3,
        0x20,0x26,0x45,0xf3,0x1d,0x41,0xbc,0x28,0x20,0x00,0xa9,0x20,
        0x85,0xd1,0xa9,0x10,0x85,0xd3,0x20,0x26,0x45,0xee,0x26,0x29,0x60
    };
    uint8_t code[sizeof jp_code], expected[sizeof jp_code];
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp = scene_media_jp(md5);
    bool us = !strcmp(md5,THERON_TRACK02_MD5_US_BIN) ||
              !strcmp(md5,THERON_TRACK02_MD5_US_ISO);
    if (!jp && !us) return false;
    size_t base = jp ? 0x81800u : 0x82000u;
    if (!scene_media_copy_user(track,size,md5,base+5u*8192u+0x1610u,
                               code,sizeof code)) return false;
    memcpy(expected,jp_code,sizeof expected);
    if (us) {
        expected[3]=0xedu; /* $44ED mapper */
        expected[37]=expected[55]=0x2cu; /* $452C wait */
    }
    if (memcmp(code,expected,sizeof code)) return false;
    *out = (TheronV1SceneSpritePaletteSource){SPRITE_PALETTE_TAG};
    return true;
}

TheronV1SceneSpritePalettePhase theron_v1_scene_sprite_palette_begin(
    TheronV1SceneSpritePalette *state, const TheronV1SceneSpritePaletteSource *source,
    uint8_t base, const TheronV1ScenePaletteBank *bank, uint8_t *mpr3,
    uint8_t scratch[64], TheronV1SceneIrqPalette *queue)
{
    uint8_t mapped=(uint8_t)(base+14u);
    if (!state || (state->phase != THERON_SPRITE_PALETTE_IDLE &&
                   state->phase != THERON_SPRITE_PALETTE_DONE) ||
        !source || source->tag != SPRITE_PALETTE_TAG || !bank ||
        bank->bank != mapped || !bank->bytes || bank->size < 0xc17u ||
        !mpr3 || !scratch || !queue) return THERON_SPRITE_PALETTE_INVALID;
    *mpr3=mapped;
    memmove(scratch,bank->bytes+0xbf7u,32u);
    scratch[2]=scratch[3]=0;
    *queue=(TheronV1SceneIrqPalette){0x28bcu,0x100u,32u};
    return state->phase=THERON_SPRITE_PALETTE_WAIT_FIRST;
}

TheronV1SceneSpritePalettePhase theron_v1_scene_sprite_palette_after_first(
    TheronV1SceneSpritePalette *state, const uint8_t pair[2],
    uint8_t scratch[64], TheronV1SceneIrqPalette *queue)
{
    if (!state || state->phase != THERON_SPRITE_PALETTE_WAIT_FIRST ||
        !pair || !scratch || !queue) return THERON_SPRITE_PALETTE_INVALID;
    uint8_t low=pair[0], high=pair[1];
    for (unsigned i=0;i<32u;i+=2u) { scratch[i]=low; scratch[i+1u]=high; }
    queue->destination=(uint16_t)((queue->destination & 0xff00u) | 0x20u);
    queue->count=16u;
    return state->phase=THERON_SPRITE_PALETTE_WAIT_SECOND;
}

TheronV1SceneSpritePalettePhase theron_v1_scene_sprite_palette_after_second(
    TheronV1SceneSpritePalette *state, uint8_t *redraw)
{
    if (!state || state->phase != THERON_SPRITE_PALETTE_WAIT_SECOND || !redraw)
        return THERON_SPRITE_PALETTE_INVALID;
    ++*redraw;
    return state->phase=THERON_SPRITE_PALETTE_DONE;
}
