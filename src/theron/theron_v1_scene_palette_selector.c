#include "theron_v1_scene_palette_selector.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define SELECTOR_TAG UINT32_C(0x5053454c)

static bool code(const uint8_t *track, size_t size, const char *md5, size_t base,
    unsigned bank, unsigned pc, uint8_t *out, size_t length)
{
    return scene_media_copy_user(track,size,md5,
        base + (bank-0x68u)*8192u + (pc & 8191u),out,length);
}

bool theron_v1_scene_palette_selector_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1ScenePaletteSelectorSource *out)
{
    uint8_t prefix[21], continuation[47], calc[99], table[9], offset[14], loop[53];
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    bool jp = scene_media_jp(md5);
    bool us = !strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base = jp ? 0x81800u : 0x82000u;
    if (!code(track,size,md5,base,0x68,jp?0x4f6e:0x4f73,prefix,sizeof prefix) ||
        !code(track,size,md5,base,0x68,jp?0x4f83:0x4f88,continuation,sizeof continuation) ||
        !code(track,size,md5,base,0x6a,0xc1e4,loop,sizeof loop) ||
        !code(track,size,md5,base,0x6a,0xc219,calc,sizeof calc) ||
        !code(track,size,md5,base,0x6a,0xc283,table,sizeof table) ||
        !code(track,size,md5,base,0x6a,0xc28c,offset,sizeof offset)) return false;
    const uint8_t expected_loop[53] = {
        0xa2,0x03,0x86,0xbb,0x20,jp?0x60:0x62,0x5b,
        0x20,jp?0xc6:0xc8,0x5b,0xa6,0xbb,0x20,jp?0xe0:0xe2,0x58,0xf0,0x07,
        0x20,jp?0xa1:0xa6,0x52,0x95,0xb1,0x80,0x02,0x74,0xb1,
        0xa9,0x00,0x20,jp?0x62:0x64,0x5b,0x20,jp?0xc6:0xc8,0x5b,
        0xa6,0xbb,0x20,jp?0xe0:0xe2,0x58,0xf0,0x07,
        0x20,jp?0xa1:0xa6,0x52,0x95,0xb5,0x80,0x02,0x74,0xb5,
        0xca,0x10,0xcd
    };
    if (memcmp(loop,expected_loop,sizeof loop)) return false;
    if (prefix[0]!=0xe4 || prefix[1]!=0x29 || prefix[9]!=0x86 || prefix[10]!=0x29 ||
        prefix[11]!=0xbd || prefix[12]!=(jp?0x1d:0xf1) || prefix[16]!=0xbd ||
        continuation[0]!=0x8a || continuation[1]!=0x0a || continuation[2]!=0xaa ||
        continuation[3]!=0xbd || continuation[7]!=0x2a || continuation[12]!=0x0c ||
        continuation[17]!=0x2b || continuation[19]!=0x2c || continuation[25]!=(jp?0x79:0x4d) ||
        continuation[35]!=0x60 || continuation[36]!=0x29 ||
        calc[0]!=0xa0 || calc[1]!=6 || calc[4]!=0xb9 || calc[36]!=0xe6 ||
        calc[54]!=0xac || calc[55]!=(jp?0x84:0x85) || calc[93]!=0xb9 ||
        calc[94]!=0x83 || calc[95]!=0xc2) return false;
    *out = (TheronV1ScenePaletteSelectorSource){SELECTOR_TAG,jp?1u:2u};
    return true;
}

static bool valid(const TheronV1ScenePaletteSelectorSource *s)
{
    return s && s->tag == SELECTOR_TAG && (s->region == 1 || s->region == 2);
}

TheronV1ScenePaletteDirectionRoute theron_v1_scene_direction_prefix(
    const TheronV1ScenePaletteSelectorSource *source, uint8_t x, uint8_t base,
    const TheronV1ScenePaletteBank *bank, TheronV1SceneDirectionPrefix *state)
{
    if (!valid(source) || !state || x > 3u) return THERON_PALETTE_DIRECTION_INVALID;
    if (x == state->direction_29) return THERON_PALETTE_DIRECTION_UNCHANGED;
    size_t lo = (source->region == 1u ? 0x91du : 0x8f1u) + x;
    if (!bank || !bank->bytes || bank->bank != (uint8_t)(base+12u) ||
        lo+4u >= bank->size) return THERON_PALETTE_DIRECTION_INVALID;
    state->mpr3 = (uint8_t)(base+12u);
    state->direction_29 = x;
    state->extent_2d = bank->bytes[lo];
    state->extent_2e = bank->bytes[lo+4u];
    return THERON_PALETTE_DIRECTION_CONTINUE_4F83;
}

bool theron_v1_scene_palette_selector_y(
    const TheronV1ScenePaletteSelectorSource *source, uint8_t slots[8],
    uint8_t adjustment, const uint8_t *offset, size_t offset_size,
    uint8_t *b9, uint8_t *y)
{
    if (!valid(source) || !slots || !offset || offset_size < 14u || !b9 || !y)
        return false;
    unsigned index;
    bool negative = (adjustment & 0x80u) != 0;
    if (negative) {
        index = (uint8_t)(0u-adjustment);
        if (index >= 14u) return false;
    } else index = adjustment >= 14u ? 13u : adjustment;
    /* $C219 repeats adjacent swaps until a full pass has no swaps. */
    for (unsigned end=7; end>0; --end)
        for (unsigned i=0; i<end; ++i)
            if (slots[i] < slots[i+1]) {
                uint8_t t=slots[i]; slots[i]=slots[i+1]; slots[i+1]=t;
            }
    /* $B1 aliases $20B1. INC precedes the four-byte reduction. */
    ++slots[0];
    uint8_t value = slots[3];
    for (int i=2; i>=0; --i)
        value = (uint8_t)((uint8_t)(slots[i]+value) >> 1u);
    *b9 = value;
    uint8_t adjusted = negative ? (uint8_t)(value-offset[index]) :
                                 (uint8_t)(value+offset[index]);
    *y = (adjusted & 0x80u) ? 0u : adjusted >= 9u ? 8u : adjusted;
    return true;
}

bool theron_v1_scene_direction_continue(
    const TheronV1ScenePaletteSelectorSource *source, uint8_t x,
    const TheronV1ScenePaletteBank *bank, const TheronV1SceneDirectionPrefix *prefix,
    TheronV1SceneDirectionContinuation *out)
{
    if (!valid(source) || x > 3u || !bank || !bank->bytes || !prefix || !out ||
        prefix->direction_29 != x || prefix->mpr3 != bank->bank) return false;
    size_t tile = (source->region == 1u ? 0xa91u : 0xa65u) + 2u*x;
    size_t ptr = (source->region == 1u ? 0x971u : 0x945u) + 2u*x;
    if (tile+1u >= bank->size || ptr+1u >= bank->size) return false;
    uint8_t high = bank->bytes[tile+1u], page = 0x0cu;
    /* $4FA7/$4FAC repeatedly subtract $20 while the sign bit is set. */
    while (high & 0x80u) {
        ++page;
        high = (uint8_t)(high-0x20u);
    }
    uint16_t pointer = (uint16_t)(bank->bytes[ptr] |
        ((uint16_t)bank->bytes[ptr+1u] << 8u));
    pointer = (uint16_t)(pointer + (source->region == 1u ? 0x6979u : 0x694du));
    *out = (TheronV1SceneDirectionContinuation){bank->bytes[tile], high, page,
                                                (uint8_t)(2u*x),pointer};
    return true;
}

bool theron_v1_scene_base_continue_begin(
    const TheronV1ScenePaletteSelectorSource *source,
    TheronV1SceneBaseContinuation *state, TheronV1SceneBaseRegisters *r,
    uint8_t *bb)
{
    if (!valid(source) || !state || !r || !bb) return false;
    r->x=3; r->zero=false; *bb=3;
    state->call=THERON_BASE_CALL_5B60; state->loop_x=3;
    return true;
}

bool theron_v1_scene_base_continue_return(
    const TheronV1ScenePaletteSelectorSource *source,
    TheronV1SceneBaseContinuation *state, TheronV1SceneBaseRegisters *r,
    uint8_t *bb, uint8_t slots[8])
{
    if (!valid(source) || !state || !r || !bb || !slots) return false;
    switch (state->call) {
    case THERON_BASE_CALL_5B60:
        state->call=THERON_BASE_CALL_5BC6_FIRST; return true;
    case THERON_BASE_CALL_5BC6_FIRST:
        r->x=*bb; r->zero=r->x==0;
        state->call=THERON_BASE_CALL_58E0_FIRST; return true;
    case THERON_BASE_CALL_58E0_FIRST:
        if (!r->zero) { state->call=THERON_BASE_CALL_52A1_FIRST; return true; }
        if (r->x>=4) return false;
        slots[r->x]=0;
        break;
    case THERON_BASE_CALL_52A1_FIRST:
        if (r->x>=4) return false;
        slots[r->x]=r->a;
        break;
    case THERON_BASE_CALL_5B62:
        state->call=THERON_BASE_CALL_5BC6_SECOND; return true;
    case THERON_BASE_CALL_5BC6_SECOND:
        r->x=*bb; r->zero=r->x==0;
        state->call=THERON_BASE_CALL_58E0_SECOND; return true;
    case THERON_BASE_CALL_58E0_SECOND:
        if (!r->zero) { state->call=THERON_BASE_CALL_52A1_SECOND; return true; }
        if (r->x>=4 || r->x!=state->loop_x) return false;
        slots[4u+r->x]=0;
        goto next;
    case THERON_BASE_CALL_52A1_SECOND:
        if (r->x>=4 || r->x!=state->loop_x) return false;
        slots[4u+r->x]=r->a;
        goto next;
    default: return false;
    }
    /* $C1FE: LDA #0, followed by the second call. */
    r->a=0; r->zero=true;
    state->call=THERON_BASE_CALL_5B62;
    return true;
next:
    /* $C216: DEX/BPL. Limit stores to the four supported indices. */
    r->x=(uint8_t)(r->x-1u); r->zero=r->x==0;
    if (r->x & 0x80u) state->call=THERON_BASE_CALL_DONE;
    else {
        *bb=r->x; state->loop_x=r->x; r->zero=r->x==0;
        state->call=THERON_BASE_CALL_5B60;
    }
    return true;
}
