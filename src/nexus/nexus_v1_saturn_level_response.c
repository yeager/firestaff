#include "nexus_v1_dungeon.h"

int nexus_v1_saturn_resolve_level_probes(const Nexus_V1_SaturnLevelProbes *probes,
    const uint16_t retained_secondary[5], uint16_t angle, uint16_t scratch,
    Nexus_V1_SaturnProbeResolution *output)
{
    Nexus_V1_SaturnProbeResolution result;
    unsigned i;
    if (!probes || !retained_secondary || !output) return 0;
    for (i = 0; i < 5; ++i)
        result.secondary[i] = probes->hits[i] == -1 ? retained_secondary[i] : probes->secondary[i];
    if (!nexus_v1_saturn_collision_response(probes->hits, 5, result.secondary,
            angle, scratch, probes->initial_status, &result.response)) return 0;
    *output = result;
    return 1;
}

/* The source writes a secondary word only for a hit at 06019248. Retain
 * the other words from the caller's source scratch before dispatching the
 * response at 0601925a..0601943e. */
int nexus_v1_level_saturn_collision_response(const Nexus_V1_Level *level,
    const uint8_t *origin, size_t origin_size, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t initial_scale, int32_t probe_scale,
    const uint16_t retained_secondary[5], uint16_t scratch, uint32_t *response)
{
    Nexus_V1_SaturnLevelProbes probes;
    Nexus_V1_SaturnProbeResolution result;
    if (!retained_secondary || !response ||
        !nexus_v1_level_saturn_collision_probes(level, origin, origin_size, dm,
            dm_size, angle, initial_scale, probe_scale, &probes)) return 0;
    if (!nexus_v1_saturn_resolve_level_probes(&probes, retained_secondary,
            angle, scratch, &result)) return 0;
    *response = result.response;
    return 1;
}
