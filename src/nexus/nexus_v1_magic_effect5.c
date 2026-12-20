#include "nexus_v1_magic_composer.h"
#include <string.h>

int nexus_v1_magic_spell_effect5_add(
    const Nexus_V1_MagicComposer *composer, const Nexus_V1_MagicSpellRecord *record,
    const uint8_t *dm, size_t dm_size, uint16_t value, uint16_t *updated)
{
    /* Japanese DM.BIN table at the address loaded by 0602c8d4. */
    static const uint8_t table_identity[9] = {
        0x00, 0x05, 0x0c, 0x18, 0x21, 0x28, 0x2e, 0x33, 0x3b
    };
    unsigned index;
    int amount;
    if (!composer || !record || !dm || !updated || dm_size < 0x36b05u ||
        record->index >= 25 || record->header[0] != 0x80 ||
        record->header[6] != 5 || (record->header[9] & 15u) != 3 ||
        composer->actions[0] < 0xda || composer->actions[0] > 0xdf ||
        memcmp(record->header + 1, composer->actions + 1, 3) != 0 ||
        memcmp(dm + 0x36afcu, table_identity, sizeof(table_identity)) != 0)
        return 0;
    /* 0602c8d8..0602c8fe indexes power + 2 and adds a signed byte. */
    index = (unsigned)(composer->actions[0] - 0xda) + 3u;
    amount = dm[0x36afcu + index];
    if (amount >= 128) amount -= 256;
    *updated = (uint16_t)((int)value + amount);
    return 1;
}
