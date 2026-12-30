/*
 * Save-game composite data layer — Phase 15 of M10.
 * See PHASE15_PLAN.md for the authoritative spec.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "memory_savegame_pc34_compat.h"

/* -------- Platform assumptions (plan §3, R4) -------- */

_Static_assert(sizeof(int) == 4, "int32 assumption required");
_Static_assert(sizeof(uint32_t) == 4, "uint32 assumption required");

/* Re-assert Phase 10..14 size constants drive our budget. Any drift
 * in upstream serialised sizes will break the build here, not at
 * runtime. Plan §8 Risk R3 mitigation. */
_Static_assert(PARTY_SERIALIZED_V1_SIZE == 1056,
               "PARTY_SERIALIZED_V1_SIZE drifted");
_Static_assert(PARTY_SERIALIZED_SIZE == 2928,
               "PARTY_SERIALIZED_SIZE drifted");
_Static_assert(SENSOR_EFFECT_LIST_SERIALIZED_SIZE == 228,
               "SENSOR_EFFECT_LIST_SERIALIZED_SIZE drifted");
_Static_assert(TIMELINE_QUEUE_SERIALIZED_SIZE == 11272,
               "TIMELINE_QUEUE_SERIALIZED_SIZE drifted");
_Static_assert(COMBAT_RESULT_SERIALIZED_SIZE == 56,
               "COMBAT_RESULT_SERIALIZED_SIZE drifted");
_Static_assert(WEAPON_PROFILE_SERIALIZED_SIZE == 32,
               "WEAPON_PROFILE_SERIALIZED_SIZE drifted");
_Static_assert(MAGIC_STATE_SERIALIZED_SIZE == 84,
               "MAGIC_STATE_SERIALIZED_SIZE drifted");
_Static_assert(DUNGEON_MUTATION_LIST_SERIALIZED_SIZE == 49156,
               "DUNGEON_MUTATION_LIST_SERIALIZED_SIZE arithmetic broken");

/* -------- LE primitive readers/writers (local duplicates so
 * Phase 15 has no dependency on another subsystem's internal
 * helpers). -------- */

static void write_u32_le(unsigned char* p, uint32_t v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}

static uint32_t read_u32_le(const unsigned char* p) {
    return ((uint32_t)p[0]) |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static void write_i32_le(unsigned char* p, int v) {
    write_u32_le(p, (uint32_t)v);
}

static int read_i32_le(const unsigned char* p) {
    return (int)read_u32_le(p);
}

/* BUG-112 (v2.7.13): per-mutation-kind field-mask valid-bit range.
 * Returns the bitmask of bits that are meaningful for the given
 * kind. Used by both F0782 (serialize) and F0782b (deserialize) to
 * clamp stray reserved bits and to reject malformed entries. */
static unsigned int dungeon_mutation_field_mask_valid(int kind) {
    switch (kind) {
        case DUNGEON_MUTATION_KIND_INVALID:      return 0u;
        case DUNGEON_MUTATION_KIND_SQUARE_BYTE:  return DUNGEON_MUTATION_FIELD_SQUARE_VALID_MASK;
        case DUNGEON_MUTATION_KIND_DOOR_STATE:   return DUNGEON_MUTATION_FIELD_DOOR_VALID_MASK;
        case DUNGEON_MUTATION_KIND_SENSOR_TOG:   return DUNGEON_MUTATION_FIELD_SENSOR_VALID_MASK;
        case DUNGEON_MUTATION_KIND_GROUP_HP:     return DUNGEON_MUTATION_FIELD_GROUP_HP_VALID_MASK;
        case DUNGEON_MUTATION_KIND_THING_LINK:   return DUNGEON_MUTATION_FIELD_THING_VALID_MASK;
        case DUNGEON_MUTATION_KIND_FIELD_GENERIC: return DUNGEON_MUTATION_FIELD_GENERIC_VALID_MASK;
        default:                                 return 0u; /* unknown kind: mask everything off */
    }
}

void F0790_SAVEGAME_SetAudioMetadata_Compat(
    struct SaveGameHeader_Compat* hdr,
    uint32_t gameID,
    int musicOn)
{
    if (hdr == 0) return;
    write_u32_le(hdr->reserved + SAVEGAME_HEADER_RESERVED_GAME_ID_OFFSET,
                 gameID);
    hdr->reserved[SAVEGAME_HEADER_RESERVED_MUSIC_ON_OFFSET] =
        (unsigned char)(musicOn ? 1 : 0);
}

uint32_t F0791_SAVEGAME_GetGameID_Compat(
    const struct SaveGameHeader_Compat* hdr)
{
    if (hdr == 0) return 0u;
    return read_u32_le(hdr->reserved + SAVEGAME_HEADER_RESERVED_GAME_ID_OFFSET);
}

int F0792_SAVEGAME_GetMusicOn_Compat(
    const struct SaveGameHeader_Compat* hdr)
{
    if (hdr == 0) return 0;
    return hdr->reserved[SAVEGAME_HEADER_RESERVED_MUSIC_ON_OFFSET] ? 1 : 0;
}

/* ==========================================================
 *  Group A — Checksum / header helpers (F0770–F0772)
 * ========================================================== */

static const uint32_t s_crc32Table[256] = {
    0x00000000u, 0x77073096u, 0xEE0E612Cu, 0x990951BAu, 0x076DC419u, 0x706AF48Fu,
    0xE963A535u, 0x9E6495A3u, 0x0EDB8832u, 0x79DCB8A4u, 0xE0D5E91Eu, 0x97D2D988u,
    0x09B64C2Bu, 0x7EB17CBDu, 0xE7B82D07u, 0x90BF1D91u, 0x1DB71064u, 0x6AB020F2u,
    0xF3B97148u, 0x84BE41DEu, 0x1ADAD47Du, 0x6DDDE4EBu, 0xF4D4B551u, 0x83D385C7u,
    0x136C9856u, 0x646BA8C0u, 0xFD62F97Au, 0x8A65C9ECu, 0x14015C4Fu, 0x63066CD9u,
    0xFA0F3D63u, 0x8D080DF5u, 0x3B6E20C8u, 0x4C69105Eu, 0xD56041E4u, 0xA2677172u,
    0x3C03E4D1u, 0x4B04D447u, 0xD20D85FDu, 0xA50AB56Bu, 0x35B5A8FAu, 0x42B2986Cu,
    0xDBBBC9D6u, 0xACBCF940u, 0x32D86CE3u, 0x45DF5C75u, 0xDCD60DCFu, 0xABD13D59u,
    0x26D930ACu, 0x51DE003Au, 0xC8D75180u, 0xBFD06116u, 0x21B4F4B5u, 0x56B3C423u,
    0xCFBA9599u, 0xB8BDA50Fu, 0x2802B89Eu, 0x5F058808u, 0xC60CD9B2u, 0xB10BE924u,
    0x2F6F7C87u, 0x58684C11u, 0xC1611DABu, 0xB6662D3Du, 0x76DC4190u, 0x01DB7106u,
    0x98D220BCu, 0xEFD5102Au, 0x71B18589u, 0x06B6B51Fu, 0x9FBFE4A5u, 0xE8B8D433u,
    0x7807C9A2u, 0x0F00F934u, 0x9609A88Eu, 0xE10E9818u, 0x7F6A0DBBu, 0x086D3D2Du,
    0x91646C97u, 0xE6635C01u, 0x6B6B51F4u, 0x1C6C6162u, 0x856530D8u, 0xF262004Eu,
    0x6C0695EDu, 0x1B01A57Bu, 0x8208F4C1u, 0xF50FC457u, 0x65B0D9C6u, 0x12B7E950u,
    0x8BBEB8EAu, 0xFCB9887Cu, 0x62DD1DDFu, 0x15DA2D49u, 0x8CD37CF3u, 0xFBD44C65u,
    0x4DB26158u, 0x3AB551CEu, 0xA3BC0074u, 0xD4BB30E2u, 0x4ADFA541u, 0x3DD895D7u,
    0xA4D1C46Du, 0xD3D6F4FBu, 0x4369E96Au, 0x346ED9FCu, 0xAD678846u, 0xDA60B8D0u,
    0x44042D73u, 0x33031DE5u, 0xAA0A4C5Fu, 0xDD0D7CC9u, 0x5005713Cu, 0x270241AAu,
    0xBE0B1010u, 0xC90C2086u, 0x5768B525u, 0x206F85B3u, 0xB966D409u, 0xCE61E49Fu,
    0x5EDEF90Eu, 0x29D9C998u, 0xB0D09822u, 0xC7D7A8B4u, 0x59B33D17u, 0x2EB40D81u,
    0xB7BD5C3Bu, 0xC0BA6CADu, 0xEDB88320u, 0x9ABFB3B6u, 0x03B6E20Cu, 0x74B1D29Au,
    0xEAD54739u, 0x9DD277AFu, 0x04DB2615u, 0x73DC1683u, 0xE3630B12u, 0x94643B84u,
    0x0D6D6A3Eu, 0x7A6A5AA8u, 0xE40ECF0Bu, 0x9309FF9Du, 0x0A00AE27u, 0x7D079EB1u,
    0xF00F9344u, 0x8708A3D2u, 0x1E01F268u, 0x6906C2FEu, 0xF762575Du, 0x806567CBu,
    0x196C3671u, 0x6E6B06E7u, 0xFED41B76u, 0x89D32BE0u, 0x10DA7A5Au, 0x67DD4ACCu,
    0xF9B9DF6Fu, 0x8EBEEFF9u, 0x17B7BE43u, 0x60B08ED5u, 0xD6D6A3E8u, 0xA1D1937Eu,
    0x38D8C2C4u, 0x4FDFF252u, 0xD1BB67F1u, 0xA6BC5767u, 0x3FB506DDu, 0x48B2364Bu,
    0xD80D2BDAu, 0xAF0A1B4Cu, 0x36034AF6u, 0x41047A60u, 0xDF60EFC3u, 0xA867DF55u,
    0x316E8EEFu, 0x4669BE79u, 0xCB61B38Cu, 0xBC66831Au, 0x256FD2A0u, 0x5268E236u,
    0xCC0C7795u, 0xBB0B4703u, 0x220216B9u, 0x5505262Fu, 0xC5BA3BBEu, 0xB2BD0B28u,
    0x2BB45A92u, 0x5CB36A04u, 0xC2D7FFA7u, 0xB5D0CF31u, 0x2CD99E8Bu, 0x5BDEAE1Du,
    0x9B64C2B0u, 0xEC63F226u, 0x756AA39Cu, 0x026D930Au, 0x9C0906A9u, 0xEB0E363Fu,
    0x72076785u, 0x05005713u, 0x95BF4A82u, 0xE2B87A14u, 0x7BB12BAEu, 0x0CB61B38u,
    0x92D28E9Bu, 0xE5D5BE0Du, 0x7CDCEFB7u, 0x0BDBDF21u, 0x86D3D2D4u, 0xF1D4E242u,
    0x68DDB3F8u, 0x1FDA836Eu, 0x81BE16CDu, 0xF6B9265Bu, 0x6FB077E1u, 0x18B74777u,
    0x88085AE6u, 0xFF0F6A70u, 0x66063BCAu, 0x11010B5Cu, 0x8F659EFFu, 0xF862AE69u,
    0x616BFFD3u, 0x166CCF45u, 0xA00AE278u, 0xD70DD2EEu, 0x4E048354u, 0x3903B3C2u,
    0xA7672661u, 0xD06016F7u, 0x4969474Du, 0x3E6E77DBu, 0xAED16A4Au, 0xD9D65ADCu,
    0x40DF0B66u, 0x37D83BF0u, 0xA9BCAE53u, 0xDEBB9EC5u, 0x47B2CF7Fu, 0x30B5FFE9u,
    0xBDBDF21Cu, 0xCABAC28Au, 0x53B39330u, 0x24B4A3A6u, 0xBAD03605u, 0xCDD70693u,
    0x54DE5729u, 0x23D967BFu, 0xB3667A2Eu, 0xC4614AB8u, 0x5D681B02u, 0x2A6F2B94u,
    0xB40BBE37u, 0xC30C8EA1u, 0x5A05DF1Bu, 0x2D02EF8Du
};

/*
 * CRC32 / IEEE 802.3 reflected polynomial 0xEDB88320.
 * Init 0xFFFFFFFF, final XOR 0xFFFFFFFF. One table lookup per byte:
 * the same result as bit by bit, but this runs over the whole world every tick.
 * Empty input returns 0 (0xFFFFFFFF ^ 0xFFFFFFFF).
 * Defined behaviour: NULL buffer with len==0 returns 0 (no deref).
 */
uint32_t F0770_SAVEGAME_CRC32_Compat(const unsigned char* buf, size_t len) {
    uint32_t c = 0xFFFFFFFFu;
    size_t i;
    if (buf == 0) {
        return len == 0 ? 0u : 0u; /* NULL+nonzero: treat as empty (defensive). */
    }
    for (i = 0; i < len; i++)
        c = (c >> 8) ^ s_crc32Table[(c ^ (uint32_t)buf[i]) & 0xFFu];
    return c ^ 0xFFFFFFFFu;
}

int F0771_SAVEGAME_WriteHeader_Compat(
    struct SaveGameHeader_Compat* hdr,
    uint32_t totalSize, uint32_t bodyCRC)
{
    if (hdr == 0) return SAVEGAME_ERROR_NULL_ARG;
    memset(hdr, 0, sizeof(*hdr));
    hdr->magic[0] = 'R'; hdr->magic[1] = 'D'; hdr->magic[2] = 'M';
    hdr->magic[3] = 'C'; hdr->magic[4] = 'S'; hdr->magic[5] = 'B';
    hdr->magic[6] = '1'; hdr->magic[7] = '5';
    hdr->formatVersion  = SAVEGAME_FORMAT_VERSION;
    hdr->endianSentinel = SAVEGAME_ENDIAN_SENTINEL;
    hdr->totalFileSize  = totalSize;
    hdr->sectionCount   = SAVEGAME_SECTION_COUNT;
    hdr->bodyCRC32      = bodyCRC;
    /* reserved stays zero-filled by memset above; callers that need
     * ReDMCSB GameID/MusicOn metadata stamp it with F0790. */
    return SAVEGAME_OK;
}

int F0772_SAVEGAME_ValidateHeader_Compat(
    const struct SaveGameHeader_Compat* hdr,
    uint32_t actualBufferSize)
{
    static const unsigned char expected[8] = {
        'R','D','M','C','S','B','1','5'
    };
    if (hdr == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (memcmp(hdr->magic, expected, 8) != 0) {
        return SAVEGAME_ERROR_BAD_MAGIC;
    }
    if (hdr->formatVersion != SAVEGAME_FORMAT_VERSION) {
        return SAVEGAME_ERROR_BAD_VERSION;
    }
    if (hdr->endianSentinel != SAVEGAME_ENDIAN_SENTINEL) {
        return SAVEGAME_ERROR_BAD_ENDIAN;
    }
    if (hdr->sectionCount != SAVEGAME_SECTION_COUNT) {
        return SAVEGAME_ERROR_BAD_SECTION_COUNT;
    }
    if (hdr->totalFileSize != actualBufferSize) {
        return SAVEGAME_ERROR_BAD_SIZE;
    }
    return SAVEGAME_OK;
}

/* Raw header (de)serialisers — buffer <-> struct. Kept file-local. */

static void savegame_header_write(
    unsigned char* buf, const struct SaveGameHeader_Compat* hdr)
{
    memcpy(buf + 0, hdr->magic, 8);
    write_u32_le(buf + 8,  hdr->formatVersion);
    write_u32_le(buf + 12, hdr->endianSentinel);
    write_u32_le(buf + 16, hdr->totalFileSize);
    write_u32_le(buf + 20, hdr->sectionCount);
    write_u32_le(buf + 24, hdr->bodyCRC32);
    memcpy(buf + 28, hdr->reserved, 36);
}

static void savegame_header_read(
    const unsigned char* buf, struct SaveGameHeader_Compat* hdr)
{
    memcpy(hdr->magic, buf + 0, 8);
    hdr->formatVersion  = read_u32_le(buf + 8);
    hdr->endianSentinel = read_u32_le(buf + 12);
    hdr->totalFileSize  = read_u32_le(buf + 16);
    hdr->sectionCount   = read_u32_le(buf + 20);
    hdr->bodyCRC32      = read_u32_le(buf + 24);
    memcpy(hdr->reserved, buf + 28, 36);
}

/* ==========================================================
 *  Group C (MovementResult local pair — F0776a / F0776b)
 * ========================================================== */

int F0776a_SAVEGAME_MovementResultSerialize_Compat(
    const struct MovementResult_Compat* mv,
    unsigned char* buf, int bufSize)
{
    if (mv == 0 || buf == 0) return 0;
    if (bufSize < MOVEMENT_RESULT_SERIALIZED_SIZE) return 0;
    write_i32_le(buf +  0, mv->resultCode);
    write_i32_le(buf +  4, mv->newMapX);
    write_i32_le(buf +  8, mv->newMapY);
    write_i32_le(buf + 12, mv->newDirection);
    write_i32_le(buf + 16, mv->newMapIndex);
    return 1;
}

int F0776b_SAVEGAME_MovementResultDeserialize_Compat(
    struct MovementResult_Compat* mv,
    const unsigned char* buf, int bufSize)
{
    if (mv == 0 || buf == 0) return 0;
    if (bufSize < MOVEMENT_RESULT_SERIALIZED_SIZE) return 0;
    mv->resultCode   = read_i32_le(buf +  0);
    mv->newMapX      = read_i32_le(buf +  4);
    mv->newMapY      = read_i32_le(buf +  8);
    mv->newDirection = read_i32_le(buf + 12);
    mv->newMapIndex  = read_i32_le(buf + 16);
    return 1;
}

/* ==========================================================
 *  Group C — per-section wrappers (F0776–F0782 + mirrors)
 * ========================================================== */

int F0776_SAVEGAME_SerializeParty_Compat(
    const struct PartyState_Compat* party,
    unsigned char* buf, int bufSize, int* outBytes)
{
    int n;
    if (party == 0 || buf == 0 || outBytes == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < PARTY_SERIALIZED_SIZE) return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    n = F0604_PARTY_Serialize_Compat(party, buf, bufSize);
    if (n != PARTY_SERIALIZED_SIZE) return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    *outBytes = n;
    return SAVEGAME_OK;
}

int F0776_SAVEGAME_DeserializeParty_Compat(
    struct PartyState_Compat* party,
    const unsigned char* buf, int bufSize)
{
    int n;
    if (party == 0 || buf == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < PARTY_SERIALIZED_SIZE) return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    n = F0605_PARTY_Deserialize_Compat(party, buf, bufSize);
    if (n != PARTY_SERIALIZED_SIZE) return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    return SAVEGAME_OK;
}

int F0777_SAVEGAME_SerializeMovement_Compat(
    const struct MovementResult_Compat* mv,
    unsigned char* buf, int bufSize, int* outBytes)
{
    if (mv == 0 || buf == 0 || outBytes == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < MOVEMENT_RESULT_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    if (!F0776a_SAVEGAME_MovementResultSerialize_Compat(mv, buf, bufSize))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    *outBytes = MOVEMENT_RESULT_SERIALIZED_SIZE;
    return SAVEGAME_OK;
}

int F0777_SAVEGAME_DeserializeMovement_Compat(
    struct MovementResult_Compat* mv,
    const unsigned char* buf, int bufSize)
{
    if (mv == 0 || buf == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < MOVEMENT_RESULT_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    if (!F0776b_SAVEGAME_MovementResultDeserialize_Compat(mv, buf, bufSize))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    return SAVEGAME_OK;
}

int F0778_SAVEGAME_SerializeSensor_Compat(
    const struct SensorEffectList_Compat* s,
    unsigned char* buf, int bufSize, int* outBytes)
{
    if (s == 0 || buf == 0 || outBytes == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < SENSOR_EFFECT_LIST_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    if (!F0713_SENSOR_ListSerialize_Compat(s, buf, bufSize))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    *outBytes = SENSOR_EFFECT_LIST_SERIALIZED_SIZE;
    return SAVEGAME_OK;
}

int F0778_SAVEGAME_DeserializeSensor_Compat(
    struct SensorEffectList_Compat* s,
    const unsigned char* buf, int bufSize)
{
    if (s == 0 || buf == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < SENSOR_EFFECT_LIST_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    if (!F0714_SENSOR_ListDeserialize_Compat(s, buf, bufSize))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    return SAVEGAME_OK;
}

int F0779_SAVEGAME_SerializeTimeline_Compat(
    const struct TimelineQueue_Compat* q,
    unsigned char* buf, int bufSize, int* outBytes)
{
    if (q == 0 || buf == 0 || outBytes == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < TIMELINE_QUEUE_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    if (!F0727_TIMELINE_QueueSerialize_Compat(q, buf, bufSize))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    *outBytes = TIMELINE_QUEUE_SERIALIZED_SIZE;
    return SAVEGAME_OK;
}

int F0779_SAVEGAME_DeserializeTimeline_Compat(
    struct TimelineQueue_Compat* q,
    const unsigned char* buf, int bufSize)
{
    if (q == 0 || buf == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < TIMELINE_QUEUE_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    if (!F0728_TIMELINE_QueueDeserialize_Compat(q, buf, bufSize))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    return SAVEGAME_OK;
}

/* CombatScratch composition: result (56) + weapon (32) + rng (4) +
 * combatActive (4) + reserved (4) = 100 bytes. */
int F0780_SAVEGAME_SerializeCombat_Compat(
    const struct CombatScratch_Compat* c,
    unsigned char* buf, int bufSize, int* outBytes)
{
    if (c == 0 || buf == 0 || outBytes == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < COMBAT_SCRATCH_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    memset(buf, 0, COMBAT_SCRATCH_SERIALIZED_SIZE);
    if (!F0742_COMBAT_ResultSerialize_Compat(
            &c->lastResult, buf + 0, COMBAT_RESULT_SERIALIZED_SIZE))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    if (!F0747a_COMBAT_WeaponProfileSerialize_Compat(
            &c->lastWeapon,
            buf + COMBAT_RESULT_SERIALIZED_SIZE,
            WEAPON_PROFILE_SERIALIZED_SIZE))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    write_u32_le(buf + 88, c->rng.seed);
    write_i32_le(buf + 92, c->combatActive);
    write_i32_le(buf + 96, c->reserved);
    *outBytes = COMBAT_SCRATCH_SERIALIZED_SIZE;
    return SAVEGAME_OK;
}

int F0780b_SAVEGAME_DeserializeCombat_Compat(
    struct CombatScratch_Compat* c,
    const unsigned char* buf, int bufSize)
{
    if (c == 0 || buf == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < COMBAT_SCRATCH_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    memset(c, 0, sizeof(*c));
    if (!F0743_COMBAT_ResultDeserialize_Compat(
            &c->lastResult, buf + 0, COMBAT_RESULT_SERIALIZED_SIZE))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    if (!F0747b_COMBAT_WeaponProfileDeserialize_Compat(
            &c->lastWeapon,
            buf + COMBAT_RESULT_SERIALIZED_SIZE,
            WEAPON_PROFILE_SERIALIZED_SIZE))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    c->rng.seed     = read_u32_le(buf + 88);
    c->combatActive = read_i32_le(buf + 92);
    c->reserved     = read_i32_le(buf + 96);
    return SAVEGAME_OK;
}

int F0781_SAVEGAME_SerializeMagic_Compat(
    const struct MagicState_Compat* m,
    unsigned char* buf, int bufSize, int* outBytes)
{
    if (m == 0 || buf == 0 || outBytes == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < MAGIC_STATE_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    if (!F0768a_MAGIC_MagicStateSerialize_Compat(m, buf, bufSize))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    *outBytes = MAGIC_STATE_SERIALIZED_SIZE;
    return SAVEGAME_OK;
}

int F0781_SAVEGAME_DeserializeMagic_Compat(
    struct MagicState_Compat* m,
    const unsigned char* buf, int bufSize)
{
    if (m == 0 || buf == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < MAGIC_STATE_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    if (!F0768b_MAGIC_MagicStateDeserialize_Compat(m, buf, bufSize))
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    return SAVEGAME_OK;
}

/*
 * DungeonMutationList: 4-byte count LE + 1024 fixed 48-byte slots.
 * Unused slots zero-filled. Each slot is 12 int32 LE.
 *
 * BUG-112 (v2.7.13 fix): the field-mask bit layout is now defined per
 * mutation kind in include/memory_savegame_pc34_compat.h
 * (DUNGEON_MUTATION_FIELD_*). The mask identifies which sub-field of
 * the targeted record actually changed, so a replay engine can apply
 * the delta without dragging a full byte-blob diff through the save.
 *
 * ReDMCSB anchor: LOADSAVE.C F0433 (SaveGame, lines 1502-1707) and
 * F0435 (LoadGame, lines 2192-2660). The original PC 3.4 code does
 * NOT carry a per-field bitmask — F0433 writes L1348_s_GlobalData and
 * M516_CHAMPIONS[] as opaque byte blocks via F0007_MAIN_CopyBytes
 * (lines 1560-1564). The DungeonMutation field-mask is a Firestaff
 * abstraction layered on top of the same byte stream, so a phase-15
 * save still round-trips through the same SAVE_HEADER framing.
 */
int F0782_SAVEGAME_SerializeDungeonDelta_Compat(
    const struct DungeonMutationList_Compat* list,
    unsigned char* buf, int bufSize, int* outBytes)
{
    int i;
    if (list == 0 || buf == 0 || outBytes == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < DUNGEON_MUTATION_LIST_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    if (list->count < 0 || list->count > DUNGEON_MUTATION_LIST_MAX_COUNT)
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;

    memset(buf, 0, DUNGEON_MUTATION_LIST_SERIALIZED_SIZE);
    write_i32_le(buf, list->count);

    for (i = 0; i < DUNGEON_MUTATION_LIST_MAX_COUNT; i++) {
        unsigned char* slot = buf + 4 + (i * DUNGEON_MUTATION_SERIALIZED_SIZE);
        if (i < list->count) {
            const struct DungeonMutation_Compat* m = &list->entries[i];
            /* BUG-112: clamp fieldMask to the per-kind valid range so
             * reserved bits never leak into the save file. */
            unsigned int validMask = dungeon_mutation_field_mask_valid(m->kind);
            unsigned int clamped = ((unsigned int)m->fieldMask) & validMask;
            write_i32_le(slot +  0, m->kind);
            write_i32_le(slot +  4, m->mapIndex);
            write_i32_le(slot +  8, m->x);
            write_i32_le(slot + 12, m->y);
            write_i32_le(slot + 16, m->cell);
            write_i32_le(slot + 20, m->thingType);
            write_i32_le(slot + 24, m->thingIndex);
            write_u32_le(slot + 28, m->beforeValue);
            write_u32_le(slot + 32, m->afterValue);
            write_i32_le(slot + 36, (int)clamped);
            write_i32_le(slot + 40, m->reserved);
            write_i32_le(slot + 44, m->reserved1);
        }
        /* Unused slots stay zero-filled. */
    }
    *outBytes = DUNGEON_MUTATION_LIST_SERIALIZED_SIZE;
    return SAVEGAME_OK;
}

int F0782b_SAVEGAME_DeserializeDungeonDelta_Compat(
    struct DungeonMutationList_Compat* list,
    const unsigned char* buf, int bufSize)
{
    int i, count;
    if (list == 0 || buf == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < DUNGEON_MUTATION_LIST_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;

    memset(list, 0, sizeof(*list));
    count = read_i32_le(buf);
    if (count < 0 || count > DUNGEON_MUTATION_LIST_MAX_COUNT)
        return SAVEGAME_ERROR_SUBSYS_DESERIALIZE;
    list->count = count;

    for (i = 0; i < DUNGEON_MUTATION_LIST_MAX_COUNT; i++) {
        const unsigned char* slot = buf + 4 + (i * DUNGEON_MUTATION_SERIALIZED_SIZE);
        struct DungeonMutation_Compat* m = &list->entries[i];
        m->kind        = read_i32_le(slot +  0);
        m->mapIndex    = read_i32_le(slot +  4);
        m->x           = read_i32_le(slot +  8);
        m->y           = read_i32_le(slot + 12);
        m->cell        = read_i32_le(slot + 16);
        m->thingType   = read_i32_le(slot + 20);
        m->thingIndex  = read_i32_le(slot + 24);
        m->beforeValue = read_u32_le(slot + 28);
        m->afterValue  = read_u32_le(slot + 32);
        /* BUG-112: clamp fieldMask to the per-kind valid range so a
         * older / non-conformant save with stray reserved bits still
         * round-trips into a sane in-memory representation. */
        m->fieldMask   = (int)(((unsigned int)read_i32_le(slot + 36)) &
                               dungeon_mutation_field_mask_valid(m->kind));
        m->reserved    = read_i32_le(slot + 40);
        m->reserved1   = read_i32_le(slot + 44);
    }
    return SAVEGAME_OK;
}

/* ==========================================================
 *  Group D — Section table helpers (F0783 / F0784)
 * ========================================================== */

/* Compile-time-constant size vector, indexed by slot. */
static const uint32_t SAVEGAME_SECTION_SIZES[SAVEGAME_SECTION_COUNT] = {
    (uint32_t)PARTY_SERIALIZED_SIZE,                 /* 0 PARTY     */
    (uint32_t)MOVEMENT_RESULT_SERIALIZED_SIZE,       /* 1 MOVEMENT  */
    (uint32_t)SENSOR_EFFECT_LIST_SERIALIZED_SIZE,    /* 2 SENSOR    */
    (uint32_t)TIMELINE_QUEUE_SERIALIZED_SIZE,        /* 3 TIMELINE  */
    (uint32_t)COMBAT_SCRATCH_SERIALIZED_SIZE,        /* 4 COMBAT    */
    (uint32_t)MAGIC_STATE_SERIALIZED_SIZE,           /* 5 MAGIC     */
    (uint32_t)DUNGEON_MUTATION_LIST_SERIALIZED_SIZE  /* 6 DUNGEON_DELTA */
};

static const uint32_t SAVEGAME_SECTION_KINDS[SAVEGAME_SECTION_COUNT] = {
    SAVEGAME_SECTION_PARTY,
    SAVEGAME_SECTION_MOVEMENT,
    SAVEGAME_SECTION_SENSOR,
    SAVEGAME_SECTION_TIMELINE,
    SAVEGAME_SECTION_COMBAT,
    SAVEGAME_SECTION_MAGIC,
    SAVEGAME_SECTION_DUNGEON_DELTA
};

int F0783_SAVEGAME_ComputeSectionTable_Compat(
    const struct SaveGame_Compat* state,
    struct SaveGameSectionEntry_Compat outTable[SAVEGAME_SECTION_COUNT],
    uint32_t* outTotalSize)
{
    uint32_t off;
    int slot;
    (void)state; /* Sizes are compile-time constants; see plan §4.4. */
    if (outTable == 0 || outTotalSize == 0) return SAVEGAME_ERROR_NULL_ARG;

    off = (uint32_t)(SAVEGAME_HEADER_SERIALIZED_SIZE +
                     SAVEGAME_SECTION_COUNT * SAVEGAME_SECTION_ENTRY_SERIALIZED_SIZE);
    for (slot = 0; slot < SAVEGAME_SECTION_COUNT; slot++) {
        outTable[slot].kind     = SAVEGAME_SECTION_KINDS[slot];
        outTable[slot].offset   = off;
        outTable[slot].size     = SAVEGAME_SECTION_SIZES[slot];
        outTable[slot].reserved = 0;
        off += SAVEGAME_SECTION_SIZES[slot];
    }
    *outTotalSize = off;
    return SAVEGAME_OK;
}

int F0784_SAVEGAME_ValidateSectionTable_Compat(
    const struct SaveGameSectionEntry_Compat table[SAVEGAME_SECTION_COUNT],
    uint32_t totalFileSize)
{
    uint32_t expectedOffset;
    int slot;
    if (table == 0) return SAVEGAME_ERROR_NULL_ARG;

    /* First slot must start at header + section table. */
    expectedOffset = (uint32_t)(SAVEGAME_HEADER_SERIALIZED_SIZE +
                               SAVEGAME_SECTION_COUNT *
                               SAVEGAME_SECTION_ENTRY_SERIALIZED_SIZE);

    for (slot = 0; slot < SAVEGAME_SECTION_COUNT; slot++) {
        uint64_t endBoundary;
        if (table[slot].kind != SAVEGAME_SECTION_KINDS[slot])
            return SAVEGAME_ERROR_BAD_SECTION_KIND;
        if (table[slot].reserved != 0)
            return SAVEGAME_ERROR_BAD_SECTION_ORDER;
        /* Offset must equal the deterministic running offset. Any
         * other value would overlap or skip. */
        if (table[slot].offset != expectedOffset) {
            /* Classify: if < expected -> overlap with prior slot; if
             * > expected -> gap/order error. */
            if (table[slot].offset < expectedOffset)
                return SAVEGAME_ERROR_SECTION_OVERLAP;
            return SAVEGAME_ERROR_BAD_SECTION_ORDER;
        }
        if (table[slot].size != SAVEGAME_SECTION_SIZES[slot])
            return SAVEGAME_ERROR_BAD_SECTION_ORDER;
        endBoundary = (uint64_t)table[slot].offset +
                      (uint64_t)table[slot].size;
        if (endBoundary > (uint64_t)totalFileSize)
            return SAVEGAME_ERROR_SECTION_OVERFLOW;
        expectedOffset = (uint32_t)endBoundary;
    }
    if (expectedOffset != totalFileSize)
        return SAVEGAME_ERROR_BAD_SIZE;
    return SAVEGAME_OK;
}

/* ==========================================================
 *  Group B — Top-level save / load (F0773 / F0774 / F0775)
 * ========================================================== */

static int savegame_serialise_slot(
    int slot,
    const struct SaveGame_Compat* state,
    unsigned char* buf, int bufSize, int* outBytes)
{
    switch (slot) {
    case 0:
        if (state->party == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0776_SAVEGAME_SerializeParty_Compat(
            state->party, buf, bufSize, outBytes);
    case 1:
        if (state->lastMovement == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0777_SAVEGAME_SerializeMovement_Compat(
            state->lastMovement, buf, bufSize, outBytes);
    case 2:
        if (state->pendingSensorEffects == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0778_SAVEGAME_SerializeSensor_Compat(
            state->pendingSensorEffects, buf, bufSize, outBytes);
    case 3:
        if (state->timeline == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0779_SAVEGAME_SerializeTimeline_Compat(
            state->timeline, buf, bufSize, outBytes);
    case 4:
        if (state->combatScratch == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0780_SAVEGAME_SerializeCombat_Compat(
            state->combatScratch, buf, bufSize, outBytes);
    case 5:
        if (state->magic == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0781_SAVEGAME_SerializeMagic_Compat(
            state->magic, buf, bufSize, outBytes);
    case 6:
        if (state->mutations == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0782_SAVEGAME_SerializeDungeonDelta_Compat(
            state->mutations, buf, bufSize, outBytes);
    default:
        return SAVEGAME_ERROR_INTERNAL;
    }
}

static int savegame_deserialise_slot(
    int slot,
    const unsigned char* buf, int bufSize,
    struct SaveGame_Compat* outState)
{
    switch (slot) {
    case 0:
        if (outState->party == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0776_SAVEGAME_DeserializeParty_Compat(
            outState->party, buf, bufSize);
    case 1:
        if (outState->lastMovement == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0777_SAVEGAME_DeserializeMovement_Compat(
            outState->lastMovement, buf, bufSize);
    case 2:
        if (outState->pendingSensorEffects == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0778_SAVEGAME_DeserializeSensor_Compat(
            outState->pendingSensorEffects, buf, bufSize);
    case 3:
        if (outState->timeline == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0779_SAVEGAME_DeserializeTimeline_Compat(
            outState->timeline, buf, bufSize);
    case 4:
        if (outState->combatScratch == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0780b_SAVEGAME_DeserializeCombat_Compat(
            outState->combatScratch, buf, bufSize);
    case 5:
        if (outState->magic == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0781_SAVEGAME_DeserializeMagic_Compat(
            outState->magic, buf, bufSize);
    case 6:
        if (outState->mutations == 0) return SAVEGAME_ERROR_NULL_ARG;
        return F0782b_SAVEGAME_DeserializeDungeonDelta_Compat(
            outState->mutations, buf, bufSize);
    default:
        return SAVEGAME_ERROR_INTERNAL;
    }
}

int F0773_SAVEGAME_SaveToBuffer_Compat(
    const struct SaveGame_Compat* state,
    unsigned char* outBuf, int outBufSize,
    int* outBytesWritten)
{
    struct SaveGameSectionEntry_Compat table[SAVEGAME_SECTION_COUNT];
    struct SaveGameHeader_Compat hdr;
    uint32_t totalSize = 0;
    uint32_t bodyCRC;
    int slot;
    int err;

    if (state == 0 || outBuf == 0 || outBytesWritten == 0)
        return SAVEGAME_ERROR_NULL_ARG;

    err = F0783_SAVEGAME_ComputeSectionTable_Compat(state, table, &totalSize);
    if (err != SAVEGAME_OK) return err;
    if ((int)totalSize > outBufSize)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;

    /* Determinism in reserved regions (header.reserved, unused
     * section-table slot.reserved, per-subsystem padding). */
    memset(outBuf, 0, totalSize);

    /* Pass 1: write each section payload. */
    for (slot = 0; slot < SAVEGAME_SECTION_COUNT; slot++) {
        int bytesWritten = 0;
        unsigned char* dst = outBuf + table[slot].offset;
        int dstSize = (int)table[slot].size;
        err = savegame_serialise_slot(slot, state, dst, dstSize, &bytesWritten);
        if (err != SAVEGAME_OK) return err;
        if ((uint32_t)bytesWritten != table[slot].size)
            return SAVEGAME_ERROR_INTERNAL;
    }

    /* Pass 2: write section table at offset 64. */
    for (slot = 0; slot < SAVEGAME_SECTION_COUNT; slot++) {
        unsigned char* entry = outBuf +
            SAVEGAME_HEADER_SERIALIZED_SIZE +
            slot * SAVEGAME_SECTION_ENTRY_SERIALIZED_SIZE;
        write_u32_le(entry +  0, table[slot].kind);
        write_u32_le(entry +  4, table[slot].offset);
        write_u32_le(entry +  8, table[slot].size);
        write_u32_le(entry + 12, table[slot].reserved);
    }

    /* Pass 3: compute body CRC and stamp header. */
    bodyCRC = F0770_SAVEGAME_CRC32_Compat(
        outBuf + SAVEGAME_HEADER_SERIALIZED_SIZE,
        (size_t)(totalSize - SAVEGAME_HEADER_SERIALIZED_SIZE));
    err = F0771_SAVEGAME_WriteHeader_Compat(&hdr, totalSize, bodyCRC);
    if (err != SAVEGAME_OK) return err;
    memcpy(hdr.reserved, state->header.reserved, sizeof(hdr.reserved));
    savegame_header_write(outBuf, &hdr);

    *outBytesWritten = (int)totalSize;
    return SAVEGAME_OK;
}

int F0774_SAVEGAME_LoadFromBuffer_Compat(
    const unsigned char* buf, int bufSize,
    struct SaveGame_Compat* outState)
{
    struct SaveGameHeader_Compat hdr;
    struct SaveGameSectionEntry_Compat table[SAVEGAME_SECTION_COUNT];
    uint32_t bodyCRC;
    int slot;
    int err;

    if (buf == 0 || outState == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < SAVEGAME_HEADER_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;

    outState->lastFailingSection = -1;

    /* Phase 1: header */
    savegame_header_read(buf, &hdr);
    err = F0772_SAVEGAME_ValidateHeader_Compat(&hdr, (uint32_t)bufSize);
    if (err != SAVEGAME_OK) return err;

    /* Phase 2: body CRC */
    bodyCRC = F0770_SAVEGAME_CRC32_Compat(
        buf + SAVEGAME_HEADER_SERIALIZED_SIZE,
        (size_t)(hdr.totalFileSize - SAVEGAME_HEADER_SERIALIZED_SIZE));
    if (bodyCRC != hdr.bodyCRC32) return SAVEGAME_ERROR_BAD_CRC;

    /* Phase 3: section table */
    for (slot = 0; slot < SAVEGAME_SECTION_COUNT; slot++) {
        const unsigned char* entry = buf +
            SAVEGAME_HEADER_SERIALIZED_SIZE +
            slot * SAVEGAME_SECTION_ENTRY_SERIALIZED_SIZE;
        table[slot].kind     = read_u32_le(entry +  0);
        table[slot].offset   = read_u32_le(entry +  4);
        table[slot].size     = read_u32_le(entry +  8);
        table[slot].reserved = read_u32_le(entry + 12);
    }
    err = F0784_SAVEGAME_ValidateSectionTable_Compat(table, hdr.totalFileSize);
    if (err != SAVEGAME_OK) return err;

    /* Phase 4: delegate to each subsystem. */
    for (slot = 0; slot < SAVEGAME_SECTION_COUNT; slot++) {
        uint64_t endBoundary =
            (uint64_t)table[slot].offset + (uint64_t)table[slot].size;
        if (endBoundary > (uint64_t)hdr.totalFileSize)
            return SAVEGAME_ERROR_SECTION_OVERFLOW;
        err = savegame_deserialise_slot(
            slot,
            buf + table[slot].offset,
            (int)table[slot].size,
            outState);
        if (err != SAVEGAME_OK) {
            outState->lastFailingSection = slot;
            return err;
        }
    }

    /* Phase 5: stamp header into outState for round-trip parity. */
    outState->header = hdr;
    return SAVEGAME_OK;
}

int F0775_SAVEGAME_InitEmpty_Compat(struct SaveGame_Compat* state) {
    if (state == 0) return SAVEGAME_ERROR_NULL_ARG;
    memset(&state->header, 0, sizeof(state->header));
    state->lastFailingSection = -1;
    /* Subsystem pointers are caller-owned — do NOT touch them. */
    return SAVEGAME_OK;
}

/* ==========================================================
 *  Group E — Filesystem wrappers (F0785 / F0786).
 *  Only IO in Phase 15. Contract: fully read or fully write; no
 *  partial operations; no mmap; all buffers live in the process
 *  heap for the duration of one call.
 * ========================================================== */

int F0785_SAVEGAME_SaveToFile_Compat(
    const char* path,
    const struct SaveGame_Compat* state)
{
    struct SaveGameSectionEntry_Compat table[SAVEGAME_SECTION_COUNT];
    uint32_t totalSize = 0;
    unsigned char* buf;
    FILE* f;
    int written = 0;
    int err;
    size_t w;

    if (path == 0 || state == 0) return SAVEGAME_ERROR_NULL_ARG;
    err = F0783_SAVEGAME_ComputeSectionTable_Compat(state, table, &totalSize);
    if (err != SAVEGAME_OK) return err;
    if (totalSize == 0) return SAVEGAME_ERROR_INTERNAL;

    buf = (unsigned char*)malloc((size_t)totalSize);
    if (buf == 0) return SAVEGAME_ERROR_INTERNAL;

    err = F0773_SAVEGAME_SaveToBuffer_Compat(state, buf, (int)totalSize, &written);
    if (err != SAVEGAME_OK) { free(buf); return err; }

    f = fopen(path, "wb");
    if (f == 0) { free(buf); return SAVEGAME_ERROR_FILE_OPEN; }
    w = fwrite(buf, 1, (size_t)totalSize, f);
    fclose(f);
    free(buf);
    if (w != (size_t)totalSize) return SAVEGAME_ERROR_FILE_WRITE;
    return SAVEGAME_OK;
}

int F0786_SAVEGAME_LoadFromFile_Compat(
    const char* path,
    struct SaveGame_Compat* outState)
{
    FILE* f;
    long sz;
    unsigned char* buf;
    size_t r;
    int err;

    if (path == 0 || outState == 0) return SAVEGAME_ERROR_NULL_ARG;
    f = fopen(path, "rb");
    if (f == 0) return SAVEGAME_ERROR_FILE_OPEN;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return SAVEGAME_ERROR_FILE_READ; }
    sz = ftell(f);
    if (sz <= 0 || sz > SAVEGAME_MAX_FILE_SIZE) {
        fclose(f); return SAVEGAME_ERROR_FILE_SIZE;
    }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return SAVEGAME_ERROR_FILE_READ; }
    buf = (unsigned char*)malloc((size_t)sz);
    if (buf == 0) { fclose(f); return SAVEGAME_ERROR_INTERNAL; }
    r = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (r != (size_t)sz) { free(buf); return SAVEGAME_ERROR_FILE_READ; }

    err = F0774_SAVEGAME_LoadFromBuffer_Compat(buf, (int)sz, outState);
    free(buf);
    return err;
}

/* ==========================================================
 *  Group F — Diagnostics (F0787 / F0788 / F0789)
 * ========================================================== */

int F0787_SAVEGAME_Compare_Compat(
    const unsigned char* bufA, int sizeA,
    const unsigned char* bufB, int sizeB,
    int* outFirstDiffOffset)
{
    int i;
    int lim = sizeA < sizeB ? sizeA : sizeB;
    if (outFirstDiffOffset) *outFirstDiffOffset = -1;
    if (bufA == 0 || bufB == 0) return 0;
    if (sizeA != sizeB) {
        if (outFirstDiffOffset) *outFirstDiffOffset = lim;
        return 0;
    }
    for (i = 0; i < lim; i++) {
        if (bufA[i] != bufB[i]) {
            if (outFirstDiffOffset) *outFirstDiffOffset = i;
            return 0;
        }
    }
    return 1;
}

int F0788_SAVEGAME_InspectHeader_Compat(
    const unsigned char* buf, int bufSize,
    struct SaveGameHeader_Compat* outHdr)
{
    if (buf == 0 || outHdr == 0) return SAVEGAME_ERROR_NULL_ARG;
    if (bufSize < SAVEGAME_HEADER_SERIALIZED_SIZE)
        return SAVEGAME_ERROR_BUFFER_TOO_SMALL;
    savegame_header_read(buf, outHdr);
    /* Deliberately tolerant — no validation. */
    return SAVEGAME_OK;
}

const char* F0789_SAVEGAME_ErrorToString_Compat(int code) {
    switch (code) {
    case SAVEGAME_OK:                       return "ok";
    case SAVEGAME_ERROR_NULL_ARG:           return "null argument";
    case SAVEGAME_ERROR_BUFFER_TOO_SMALL:   return "buffer too small";
    case SAVEGAME_ERROR_BAD_MAGIC:          return "bad magic";
    case SAVEGAME_ERROR_BAD_VERSION:        return "bad version";
    case SAVEGAME_ERROR_BAD_ENDIAN:         return "bad endian sentinel";
    case SAVEGAME_ERROR_BAD_SIZE:           return "bad total file size";
    case SAVEGAME_ERROR_BAD_CRC:            return "bad CRC";
    case SAVEGAME_ERROR_BAD_SECTION_COUNT:  return "bad section count";
    case SAVEGAME_ERROR_BAD_SECTION_KIND:   return "bad section kind";
    case SAVEGAME_ERROR_BAD_SECTION_ORDER:  return "bad section order";
    case SAVEGAME_ERROR_SECTION_OVERFLOW:   return "section overflows file";
    case SAVEGAME_ERROR_SECTION_OVERLAP:    return "section overlaps another";
    case SAVEGAME_ERROR_SUBSYS_DESERIALIZE: return "subsystem deserialise failed";
    case SAVEGAME_ERROR_FILE_OPEN:          return "file open failed";
    case SAVEGAME_ERROR_FILE_READ:          return "file read failed";
    case SAVEGAME_ERROR_FILE_WRITE:         return "file write failed";
    case SAVEGAME_ERROR_FILE_SIZE:          return "file size invalid";
    case SAVEGAME_ERROR_INTERNAL:           return "internal error";
    default:                                 return "unknown";
    }
}

/* ================================================================
 *  F0417 SaveUtil port (minimal subset) — SAVEHEAD.C:44,97,104
 * ================================================================
 *
 * The original ReDMCSB F0417_SAVEUTIL_GetChecksumAndObfuscate
 * carries Noise[10] + Keys[16] + Checksums[16] + a 16-byte XOR
 * pass derived from the running Noise accumulator.  v1 ports a
 * minimal subset:
 *
 *   - 10 uint16_t Noise entries (deterministic from the
 *     exporter's RNG state).
 *   - 16 uint16_t per-section XOR keys derived from
 *     crc32(noise[0..9]).
 *   - 16 uint32_t per-section checksums (caller-supplied
 *     pre-obfuscation; the obfuscation does not modify them
 *     because the obfuscation is in the post-checksum space).
 *   - XOR pass: byte[i] ^= noise[0] ^ (noise[i % 10] << (i % 7))
 *
 * The full F0417 port with CPSC checksum derivation and the
 * group-of-16 word XOR is deferred — the minimal port is enough
 * to byte-validate the obfuscation cycle (importer echoes the
 * same Noise[] back to deobfuscate).
 */
int F0417_SAVEUTIL_Port_Hint_Compat(
    struct SaveGameHeader_Compat* hdr,
    const uint16_t noiseSeed[10])
{
    int i;
    uint32_t derivedKey;
    if (!hdr) return 0;
    if (noiseSeed) {
        for (i = 0; i < 10; ++i) {
            hdr->noise[i] = noiseSeed[i];
        }
    }
    /* F0417: noise[0..9] -> 16 section keys via simple FNV-style
     * fold.  The full port would derive each from a different
     * byte of the CPSC hash; v1 keeps the derivation simple so
     * the importer can reverse-engineer it. */
    derivedKey = 0x811C9DC5u;  /* FNV-1a basis */
    for (i = 0; i < 10; ++i) {
        derivedKey ^= (uint32_t)hdr->noise[i];
        derivedKey *= 0x01000193u; /* FNV prime */
    }
    for (i = 0; i < 16; ++i) {
        hdr->sectionKeys[i] = (uint16_t)(derivedKey ^ (uint32_t)i * 0x9E37u);
    }
    /* sectionChecksums[0..15] is caller-supplied: the F0417
     * original does not compute them; it XORs a 16-byte block
     * of the data into the per-section key accumulator.  v1
     * exposes the field so the caller can fill it. */
    return 1;
}

int F0417_SAVEUTIL_GetChecksumAndObfuscate_Compat(
    const struct SaveGameHeader_Compat* hdr,
    unsigned char* buf,
    int bufLen)
{
    int i;
    uint16_t runningKey;
    if (!hdr || !buf || bufLen <= 0) return 0;
    /* F0417 XOR pass: noise[0] ^ (noise[i % 10] << (i % 7)).  The
     * original uses a more complex accumulator; v1 uses a simple
     * byte-index rolling key so the importer can reverse it. */
    runningKey = hdr->noise[0];
    for (i = 0; i < bufLen; ++i) {
        uint16_t k = (uint16_t)(runningKey ^ ((uint16_t)hdr->noise[i % 10] << (i % 7)));
        buf[i] = (unsigned char)(buf[i] ^ (unsigned char)(k & 0xFF));
    }
    return 1;
}

uint16_t F0417_SAVEUTIL_GetChecksumAndObfuscatePC34_Compat(
    unsigned char* bytes,
    size_t word_count,
    uint16_t key)
{
    size_t i;
    uint16_t checksum = key;
    uint16_t rolling_key = key;

    if (!bytes || word_count == 0u) {
        return checksum;
    }
    for (i = 0u; i < word_count; ++i) {
        unsigned char* word = bytes + i * 2u;
        uint16_t value = (uint16_t)((uint16_t)word[0] |
                                    ((uint16_t)word[1] << 8));
        checksum = (uint16_t)(checksum + value);
        value = (uint16_t)(value ^ rolling_key);
        word[0] = (unsigned char)(value & 0xffu);
        word[1] = (unsigned char)(value >> 8);
        checksum = (uint16_t)(checksum + value);
        rolling_key = (uint16_t)(rolling_key +
                                 (uint16_t)(word_count - i));
    }
    return checksum;
}

uint16_t F0418_SAVEUTIL_GetChecksumPC34_Compat(
    const unsigned char* bytes,
    size_t word_count,
    uint16_t key)
{
    size_t i;
    uint16_t checksum = key;
    uint16_t rolling_key = key;
    if (!bytes || word_count == 0u) return checksum;
    for (i = 0u; i < word_count; ++i) {
        const unsigned char* word = bytes + i * 2u;
        uint16_t value = (uint16_t)((uint16_t)word[0] |
                                    ((uint16_t)word[1] << 8));
        checksum = (uint16_t)(checksum + value);
        checksum = (uint16_t)(checksum + (uint16_t)(value ^ rolling_key));
        rolling_key = (uint16_t)(rolling_key +
                                 (uint16_t)(word_count - i));
    }
    return checksum;
}
