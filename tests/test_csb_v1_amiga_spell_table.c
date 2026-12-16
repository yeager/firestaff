#include "csb_v1_amiga_spell_table.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    static const char *names[] = {"A31E.ftl", "A31M.ftl", "A33M.ftl", "A35E.ftl", "A35M.ftl"};
    static const uint8_t light[4] = {0x60, 0x68, 0x6f, 0x76};
    static const uint8_t map[4] = {0x60, 0x68, 0x71, 0x74};
    const char *dir = getenv("FIRESTAFF_CSB_AMIGA_SPELL_PROGRAM_DIR");
    CSB_V1_MagicSpellTablePc34 table;
    unsigned i;
    if (csb_v1_amiga_spell_table_from_program(NULL, 0, CSB_AMIGA_SPELL_A31E, &table) ||
        table.valid) return 1;
    if (!dir || !*dir) {
        puts("SKIP: original Amiga C03_GAME programs not specified");
        return 77;
    }
    for (i = 0; i < 5; ++i) {
        char path[2048];
        FILE *f;
        long length;
        uint8_t *bytes;
        const CSB_V1_MagicSpellPc34 *spell;
        if (snprintf(path, sizeof(path), "%s/%s", dir, names[i]) >= (int)sizeof(path))
            return 1;
        f = fopen(path, "rb");
        if (!f || fseek(f, 0, SEEK_END) || (length = ftell(f)) <= 0 ||
            fseek(f, 0, SEEK_SET)) return 1;
        bytes = malloc((size_t)length);
        if (!bytes || fread(bytes, 1, (size_t)length, f) != (size_t)length) return 1;
        fclose(f);
        if (!csb_v1_amiga_spell_table_from_program(bytes, (size_t)length,
                (CSB_AmigaSpellEdition)i, &table) || table.spell_count != 29u) { fprintf(stderr,"bind failed %u\n",i); return 1; }
        spell = csb_v1_magic_spell_lookup_pc34(&table, light);
        if (!spell || spell->spell_id != 0x00686f76u ||
            spell->skill_required != 4u || spell->skill_kind != 17u ||
            spell->descriptor != 0x5803u) { fprintf(stderr,"light failed %u\n",i); return 1; }
        spell = csb_v1_magic_spell_lookup_pc34(&table, map);
        if (!spell || spell->spell_id != 0x00687174u ||
            spell->descriptor != 0x3c04u) { fprintf(stderr,"map failed %u\n",i); return 1; }
        bytes[length / 2] ^= 1u;
        if (csb_v1_amiga_spell_table_from_program(bytes, (size_t)length,
                (CSB_AmigaSpellEdition)i, &table) || table.valid) return 1;
        free(bytes);
    }
    puts("PASS: original A31E/A31M/A33M/A35E/A35M G0487 and altered-program rejection");
    return 0;
}
