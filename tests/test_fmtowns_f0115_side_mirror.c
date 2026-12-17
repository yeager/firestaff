#include <stdio.h>
#ifdef BASELINE
#include "dm1_v1_creature_render_pc34_compat.h"
#else
#include "csb_v1_fmtowns_f0115_side_mirror.h"
#endif

int main(void)
{
    int party, delta, failures = 0;
    for (party = 0; party < 4; ++party) {
        for (delta = 1; delta <= 3; delta += 2) {
            int creature = (party - delta) & 3;
            int mirror = 0;
#ifdef BASELINE
            dm1_creature_sprite_for_view(0, 0, creature, party, 0, &mirror);
#else
            mirror = csb_v1_fmtowns_f0115_side_mirror(creature, party);
#endif
            if (mirror != (delta == 1)) {
                fprintf(stderr, "party %d creature %d mirror %d expected %d\n",
                        party, creature, mirror, delta == 1);
                ++failures;
            }
        }
    }
    return failures != 0;
}
