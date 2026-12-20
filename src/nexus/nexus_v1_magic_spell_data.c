#include "nexus_v1_magic_composer.h"

#include <string.h>

int nexus_v1_magic_spell_record(const Nexus_V1_MagicComposer *composer,
    const uint8_t *rhifix, size_t rhifix_size, Nexus_V1_MagicSpellRecord *record)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    uint8_t key[4];
    unsigned i;
    size_t n;
    /* FUN_0602c3b6 packs four bytes and replaces the high byte with 0x80.
     * The runtime table is loaded from RHIFIX.BIN at file offset 0xe7c. */
    if (!composer || !rhifix || rhifix_size != 5448U || !record ||
        composer->actions[0] < 0xdaU || composer->actions[0] > 0xdfU ||
        composer->actions[1] < 0xe0U || composer->actions[1] > 0xe5U ||
        (composer->actions[2] != 0x80U &&
         (composer->actions[2] < 0xe6U || composer->actions[2] > 0xebU)) ||
        (composer->actions[3] != 0x80U &&
         (composer->actions[3] < 0xecU || composer->actions[3] > 0xf1U)) ||
        (composer->actions[2] == 0x80U && composer->actions[3] != 0x80U))
        return 0;
    for (n = 0; n < rhifix_size; ++n) {
        hash ^= rhifix[n];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0xa5df99c72356897a)) return 0;
    key[0] = 0x80U;
    memcpy(key + 1, composer->actions + 1, 3);
    for (i = 0; i < 25U; ++i) {
        const uint8_t *row = rhifix + 0xe7cU + i * 28U;
        if (memcmp(row, key, sizeof(key)) == 0) {
            Nexus_V1_MagicSpellRecord result;
            result.index = i;
            memcpy(result.header, row, sizeof(result.header));
            *record = result;
            return 1;
        }
    }
    return 0;
}
