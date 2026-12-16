#include "csb_v1_amiga_spell_table.h"
#include "firestaff_ftl_container.h"
#include "firestaff_ftl_decode.h"

#include <string.h>

typedef struct {
    size_t file_size, data_size, spell_offset;
    uint32_t file_fnv;
} SpellProgram;

static uint32_t spell_fnv(const uint8_t *p, size_t size)
{
    uint32_t h = 2166136261u;
    size_t i;
    for (i = 0; i < size; ++i) h = (h ^ p[i]) * 16777619u;
    return h;
}

static uint32_t spell_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

int csb_v1_amiga_spell_table_and_cost_from_program(
    const uint8_t *program, size_t size, CSB_AmigaSpellEdition edition,
    CSB_V1_MagicSpellTablePc34 *out, CSB_V1_MagicRuneCostTablePc34 *out_cost)
{
    /* ReDMCSB COMPILE.H EXEID 23/33/36/37/40 identifies C03_GAME.
     * MENU.C G0487 has 29 eight-byte big-endian SPELL records for
     * MEDIA629. Offsets are relative to the decoded FTL DATA hunk.
     * A31M and A33M share a DATA layout, but have distinct programs. */
    static const SpellProgram programs[] = {
        {123420u, 20766u, 0x46c2u, 0xaad2cc6cu},
        {121856u, 17864u, 0x3fceu, 0xf10865ffu},
        {121942u, 17864u, 0x3fceu, 0x86f0eb13u},
        {125872u, 19930u, 0x42aeu, 0xfb1f0742u},
        {124136u, 17714u, 0x3f10u, 0x660bd478u}
    };
    const SpellProgram *layout;
    const uint8_t *data;
    FirestaffFtlContainer container;
    FirestaffFtlChecksumReport checksums;
    FirestaffFtl ftl;
    CSB_V1_MagicSpellTablePc34 table;
    CSB_V1_MagicRuneCostTablePc34 cost;
    size_t i;
    int ok = 0;
    if (out) memset(out, 0, sizeof(*out));
    if (out_cost) memset(out_cost, 0, sizeof(*out_cost));
    if (!program || !out || (unsigned)edition >= sizeof(programs)/sizeof(programs[0]))
        return 0;
    layout = &programs[edition];
    if (size != layout->file_size || spell_fnv(program, size) != layout->file_fnv ||
        FirestaffFtlContainer_Parse(program, size, &container) != 0 ||
        FirestaffFtlContainer_VerifyChecksums(program, size, &container, &checksums) != 0 ||
        checksums.common_header.status != FIRESTAFF_FTL_CHECK_MATCH ||
        checksums.bss_hunk.status != FIRESTAFF_FTL_CHECK_MATCH ||
        checksums.data_hunk.status != FIRESTAFF_FTL_CHECK_MATCH ||
        (checksums.code_hunk.status != FIRESTAFF_FTL_CHECK_MATCH &&
         checksums.code_hunk.status != FIRESTAFF_FTL_CHECK_UNSUPPORTED_COMPRESSED_CODE))
        return 0;
    memset(&ftl, 0, sizeof(ftl));
    if (FirestaffFtl_Parse(program, size, &ftl) != 0) return 0;
    if (FirestaffFtl_Decode(&ftl) != 0 || ftl.hunk_data_decoded_size != layout->data_size ||
        layout->spell_offset > layout->data_size ||
        29u * 8u > layout->data_size - layout->spell_offset) goto cleanup;
    data = ftl.hunk_data_decoded;
    /* SHA256 cf2db563508d8c0ba6e3da08b1c35555c2cff1d3071f59d1754f606c8023265f
     * for the 232-byte G0487 span in all five original programs. */
    if (!data || spell_fnv(data + layout->spell_offset, 29u * 8u) != 0xb19b8a6cu)
        goto cleanup;
    /* MENU.C G0485[4][6] and G0486[6] immediately precede G0487
     * in each admitted Amiga DATA hunk. The signed spell records do not
     * establish the byte tables by themselves. */
    if (layout->spell_offset < 30u ||
        spell_fnv(data + layout->spell_offset - 30u, 30u) != 0xac3fc8d9u)
        goto cleanup;
    memset(&cost, 0, sizeof(cost));
    memcpy(cost.base_cost, data + layout->spell_offset - 30u, 24u);
    memcpy(cost.power_multiplier, data + layout->spell_offset - 6u, 6u);
    cost.decoded_payload_fnv1a = spell_fnv(data, layout->data_size);
    cost.valid = 1;
    memset(&table, 0, sizeof(table));
    for (i = 0; i < 29u; ++i) {
        const uint8_t *r = data + layout->spell_offset + i * 8u;
        table.spells[i].spell_id = spell_be32(r);
        table.spells[i].skill_required = r[4];
        table.spells[i].skill_kind = r[5];
        table.spells[i].descriptor = (uint16_t)(((uint16_t)r[6] << 8) | r[7]);
    }
    table.spell_count = 29u;
    table.decoded_payload_fnv1a = spell_fnv(data, layout->data_size);
    table.valid = 1;
    *out = table;
    if (out_cost) *out_cost = cost;
    ok = 1;
cleanup:
    FirestaffFtl_Free(&ftl);
    return ok;
}

int csb_v1_amiga_spell_table_from_program(
    const uint8_t *program, size_t size, CSB_AmigaSpellEdition edition,
    CSB_V1_MagicSpellTablePc34 *out)
{
    return csb_v1_amiga_spell_table_and_cost_from_program(
        program, size, edition, out, NULL);
}
