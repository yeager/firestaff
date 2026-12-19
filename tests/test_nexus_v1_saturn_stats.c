#include "nexus_v1_saturn_stats.h"

#include <stdio.h>

int main(void)
{
    /* Costs and writes observed at 0603614e and 06036158 in the
     * four-champion Ymir capture. The modifier word is -1 in all slots. */
    static const int costs[] = {-1, 11, -2, -1};
    for (int slot = 0; slot < 4; ++slot) {
        int stamina = slot == 0 ? 65 : 66;
        const int expected[] = {stamina + 1, stamina - 2, stamina, stamina + 1};
        for (int i = 0; i < 4; ++i) {
            Nexus_V1_SaturnStaminaResult result;
            if (!nexus_v1_saturn_stamina_step(stamina, 67, costs[i], -1, &result) ||
                !result.wrote_stamina || !result.update_flags || result.exhausted ||
                result.written_stamina != expected[i] || result.stamina != expected[i])
                return 1;
            stamina = result.stamina;
        }
        {
            int32_t mana;
            if (!nexus_v1_saturn_mana_recover(19, 20, 1, &mana) || mana != 20)
                return 1;
        }
    }
    puts("PASS: captured Saturn stamina cost and recovery writes");
    return 0;
}
