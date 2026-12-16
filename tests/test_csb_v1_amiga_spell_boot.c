#include "csb_v1_boot.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    static const char *names[] = {"A31E", "A31M", "A33M", "A35E", "A35M"};
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_AMIGA31_MULTI, CSB_V1_VARIANT_AMIGA35_EN,
        CSB_V1_VARIANT_AMIGA35_MULTI
    };
    static const uint32_t fingerprints[] = {
        0xe2b83351u, 0xc37fd622u, 0x4ecc5460u, 0xec3693e7u, 0xf240772fu
    };
    const char *root = getenv("FIRESTAFF_CSB_AMIGA_SPELL_BOOT_ROOT");
    unsigned i;
    if (!root || !*root) {
        puts("SKIP: original Amiga boot media not specified");
        return 77;
    }
    for (i = 0; i < 5u; ++i) {
        CSB_V1_BootProfile p;
        const CSB_V1_MagicSpellPc34 *spell;
        const uint8_t runes[4] = {0x60u, 0x68u, 0x71u, 0x74u};
        char path[2048];
        int ok;
        if (snprintf(path, sizeof(path), "%s/%s", root, names[i]) >= (int)sizeof(path))
            return 1;
        csb_v1_boot_profile_init(&p);
        ok = csb_v1_boot_scan_assets(&p, path) == 0 &&
             p.variant_id == variants[i] && p.assets_verified &&
             csb_v1_boot_enter_game(&p) == 0;
        spell = csb_v1_magic_spell_lookup_pc34(&p.atari_magic_spell_table, runes);
        ok = ok && p.atari_magic_spell_table.valid &&
             p.atari_magic_spell_table.spell_count == 29u &&
             p.atari_magic_spell_table.decoded_payload_fnv1a == fingerprints[i] &&
             spell && spell->spell_id == 0x00687174u && spell->descriptor == 0x3c04u;
        csb_v1_boot_cleanup(&p);
        if (!ok) {
            fprintf(stderr, "FAIL: %s source program binding\n", names[i]);
            return 1;
        }
    }
    puts("PASS: A31E/A31M/A33M/A35E/A35M boot binds the selected C03_GAME DATA hunk");
    return 0;
}
