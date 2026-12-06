/* Explicit standalone F0825 comparison control; not save/runtime policy.
 * PROJEXPL.C F0219:755-760 limits all-map +1 to S20E/S21E.
 * The actual CSB C49 owner selects its own per-variant source cadence. */
#include "csb_v1_projectile_speed_pc34_compat.h"

static int g_csb_v1_proj_speed_norm = 0;

int csb_v1_projectile_speed_normalization_get(void) {
    return g_csb_v1_proj_speed_norm;
}

void csb_v1_projectile_speed_normalization_set(int enabled) {
    g_csb_v1_proj_speed_norm = enabled ? 1 : 0;
}
