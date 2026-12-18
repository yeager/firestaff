#include "nexus_v1_dungeon.h"

/* The source writes a secondary word only for a hit at 06019248. Retain
 * the other words from the caller's source scratch before dispatching the
 * response at 0601925a..0601943e. */
int nexus_v1_level_saturn_collision_response(const Nexus_V1_Level *level,
    const uint8_t *origin, size_t origin_size, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t initial_scale, int32_t probe_scale,
    const uint16_t retained_secondary[5], uint16_t scratch, uint32_t *response)
{
    Nexus_V1_SaturnLevelProbes probes;
    uint16_t secondary[5];
    unsigned i;
    if (!retained_secondary || !response ||
        !nexus_v1_level_saturn_collision_probes(level, origin, origin_size, dm,
            dm_size, angle, initial_scale, probe_scale, &probes)) return 0;
    for (i = 0; i < 5; ++i)
        secondary[i] = probes.hits[i] == -1 ? retained_secondary[i] : probes.secondary[i];
    return nexus_v1_saturn_collision_response(probes.hits, 5, secondary, angle,
        scratch, probes.initial_status, response);
}
