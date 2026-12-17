#include "theron_v1_boot_cold_host.h"
#include <string.h>

bool theron_v1_boot_cold_host_after_bootstrap(const Theron_V1_BootProfile *profile,
    TheronV1SceneColdHost *host, const TheronV1SceneColdBusStorage *storage,
    const uint8_t mpr[8], bool backup_enabled, const TheronV1ColdCpu *cpu)
{
    const TheronV1SceneColdBootstrap *receipt=theron_v1_boot_cold_bootstrap(profile);
    TheronV1SceneColdMappedBus bus;
    TheronV1SceneColdHost bound;
    if (!receipt || !host || !storage || !mpr || mpr[2]!=0x80u ||
        !theron_v1_scene_cold_bus_bind(&bus,storage,mpr,backup_enabled) ||
        !theron_v1_scene_cold_host_bind(&bound,&bus,cpu)) return false;
    /* The initial receipt covers three pages of bank $80 only. Later CD
     * transfers and all other memory remain owned by the caller. */
    memmove(storage->cd_ram+24u*8192u,receipt->bytes,sizeof receipt->bytes);
    *host=bound;
    return true;
}
