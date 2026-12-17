#include "theron_v1_scene_palette_owner.h"
#include "theron_v1_scene_palette.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define OWNER_TAG UINT32_C(0x50414c4f)

static bool code(const uint8_t *track, size_t size, const char *md5,
    size_t base, unsigned bank, unsigned pc, uint8_t *out, size_t n)
{
    return scene_media_copy_user(track, size, md5,
        base + (bank-0x68u)*8192u + (pc & 8191u), out, n);
}

bool theron_v1_scene_palette_owner_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1ScenePaletteOwnerSource *out)
{
    uint8_t entry[19], bg[12], select[45], map[10], bg_tail[22];
    static const uint8_t tail[] = {
        0xa9,0x82,0x8d,0xce,0x28,0xa9,0x00,0x8d,0xcf,0x28,0xa9,
        0x30,0x85,0xd1,0xa9,0x10,0x85,0xd3,0x20,0x00,0x45
    };
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5)) return false;
    bool jp = scene_media_jp(md5);
    bool us = !strcmp(md5, THERON_TRACK02_MD5_US_BIN) ||
              !strcmp(md5, THERON_TRACK02_MD5_US_ISO);
    if (!jp && !us) return false;
    size_t base = jp ? 0x81800u : 0x82000u;
    if (!code(track,size,md5,base,0x6a,0xc1d1,entry,sizeof entry) ||
        !code(track,size,md5,base,0x6d,jp ? 0xd9b5 : 0xd9f0,bg,sizeof bg) ||
        !code(track,size,md5,base,0x6d,jp ? 0xd9e9 : 0xda24,bg_tail,sizeof tail) ||
        !code(track,size,md5,base,0x6d,jp ? 0xd9ff : 0xda3a,select,sizeof select) ||
        !code(track,size,md5,base,0x68,jp ? 0x44e7 : 0x44ed,map,sizeof map))
        return false;
    uint8_t expected_tail[sizeof tail];
    memcpy(expected_tail,tail,sizeof tail);
    expected_tail[19]=jp ? 0x26u : 0x2cu;
    if (memcmp(bg_tail,expected_tail,sizeof tail) ||
        entry[0] != 0xdau || entry[1] != 0xa9u || entry[2] != 12u ||
        entry[6] != 0xa6u || entry[7] != 0x29u || entry[8] != 0xbdu ||
        entry[9] != (jp ? 0x3du : 0x11u) || entry[10] != 0x69u ||
        entry[11] != 0xd0u || entry[12] != 6u ||
        bg[0] != 0x64u || bg[1] != 0xd3u || bg[2] != 0xa9u || bg[3] != 14u ||
        bg[4] != 0x20u || bg[6] != 0x44u || bg[7] != 0x73u || bg[8] != 0xf7u || bg[9] != 0x6bu ||
        select[0] != 0xadu || select[3] != 0x0au || select[4] != 0xa8u ||
        map[0] != 0x08u || map[3] != 0x65u || map[5] != 0x53u || map[6] != 0x08u)
        return false;
    *out = (TheronV1ScenePaletteOwnerSource){OWNER_TAG, jp ? 1u : 2u};
    return true;
}

static bool valid(const TheronV1ScenePaletteOwnerSource *s)
{
    return s && s->tag == OWNER_TAG && (s->region == 1u || s->region == 2u);
}

static bool bank_valid(const TheronV1ScenePaletteBank *b, uint8_t number,
                       size_t offset, size_t length)
{
    return b && b->bank == number && b->bytes && offset <= b->size &&
        length <= b->size - offset;
}

TheronV1ScenePaletteOwnerRoute theron_v1_scene_background_begin(
    TheronV1ScenePaletteOwner *s, const TheronV1ScenePaletteOwnerSource *source,
    uint8_t base, const TheronV1ScenePaletteBank *bank, uint8_t *mpr3,
    uint8_t scratch[64], TheronV1SceneIrqPalette *q)
{
    uint8_t mapped = (uint8_t)(base + 14u);
    if (!s || s->route != THERON_PALETTE_OWNER_DONE || !valid(source) ||
        !mpr3 || !scratch || !q || !bank_valid(bank,mapped,0xbf7u,0x80u))
        return THERON_PALETTE_OWNER_INVALID;
    *mpr3 = mapped;
    memcpy(scratch, bank->bytes + 0xbf7u, 32u);
    memcpy(scratch + 32u, bank->bytes + 0xc57u, 32u);
    scratch[48] = 0x82u; scratch[49] = 0;
    *q = (TheronV1SceneIrqPalette){0x28bcu,0x10u,0x20u};
    return s->route = THERON_PALETTE_OWNER_WAIT_FIRST;
}

TheronV1ScenePaletteOwnerRoute theron_v1_scene_background_after_first_wait(
    TheronV1ScenePaletteOwner *s, uint8_t scratch[64], TheronV1SceneIrqPalette *q)
{
    if (!s || s->route != THERON_PALETTE_OWNER_WAIT_FIRST || !scratch || !q)
        return THERON_PALETTE_OWNER_INVALID;
    scratch[0x12] = 0x82u; scratch[0x13] = 0;
    q->destination = (uint16_t)((q->destination & 0xff00u) | 0x30u);
    q->count = 0x10u;
    return s->route = THERON_PALETTE_OWNER_WAIT_SECOND;
}

TheronV1ScenePaletteOwnerRoute theron_v1_scene_background_after_second_wait(
    TheronV1ScenePaletteOwner *s)
{
    if (!s || s->route != THERON_PALETTE_OWNER_WAIT_SECOND)
        return THERON_PALETTE_OWNER_INVALID;
    return s->route = THERON_PALETTE_OWNER_DONE;
}

bool theron_v1_scene_base_map(const TheronV1ScenePaletteOwnerSource *source,
    uint8_t base, uint8_t *mpr3)
{
    if (!valid(source) || !mpr3) return false;
    *mpr3=(uint8_t)(base+12u);
    return true;
}

TheronV1ScenePaletteOwnerRoute theron_v1_scene_base_zero(
    const TheronV1ScenePaletteOwnerSource *source, uint8_t base, uint8_t zp29,
    const TheronV1ScenePaletteBank *bank74, const TheronV1ScenePaletteBank *bank76,
    uint8_t *mpr3, uint8_t *selector, uint8_t scratch[32], uint8_t *counter)
{
    size_t offset = (source && source->region == 1u ? 0x93du : 0x911u) + zp29;
    uint8_t mapped = (uint8_t)(base + 12u);
    if (!valid(source) || !mpr3 || !selector || !scratch || !counter ||
        !bank_valid(bank74,mapped,offset,1u)) return THERON_PALETTE_OWNER_INVALID;
    bool zero = bank74->bytes[offset] == 0;
    if (zero && !bank_valid(bank76,(uint8_t)(base+14u),0xbf7u,32u))
        return THERON_PALETTE_OWNER_INVALID;
    *mpr3 = mapped;
    if (!zero) return THERON_PALETTE_OWNER_CONTINUE_C1E4;
    *selector = 0;
    *mpr3 = (uint8_t)(base + 14u);
    if (!theron_v1_scene_base_palette_select(0,bank76->bytes,bank76->size,scratch,counter))
        return THERON_PALETTE_OWNER_INVALID;
    return THERON_PALETTE_OWNER_DONE;
}

TheronV1ScenePaletteOwnerRoute theron_v1_scene_base_index(
    const TheronV1ScenePaletteOwnerSource *source, uint8_t base, uint8_t y,
    const uint8_t *table, size_t table_size, const TheronV1ScenePaletteBank *bank76,
    uint8_t *mpr3, uint8_t *selector, uint8_t scratch[32], uint8_t *counter)
{
    if (!valid(source) || !table || table_size < 9u || !mpr3 || !selector ||
        !scratch || !counter) return THERON_PALETTE_OWNER_INVALID;
    unsigned index = (y & 0x80u) ? 0u : y >= 9u ? 8u : y;
    uint8_t selected = table[index];
    if (selected >= 6u || !bank_valid(bank76,(uint8_t)(base+14u),
                                     0xbf7u + (size_t)selected*32u,32u))
        return THERON_PALETTE_OWNER_INVALID;
    *selector = selected;
    *mpr3 = (uint8_t)(base + 14u);
    if (!theron_v1_scene_base_palette_select(selected,bank76->bytes,bank76->size,
                                              scratch,counter))
        return THERON_PALETTE_OWNER_INVALID;
    return THERON_PALETTE_OWNER_DONE;
}
