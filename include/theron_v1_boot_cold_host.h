#ifndef THERON_V1_BOOT_COLD_HOST_H
#define THERON_V1_BOOT_COLD_HOST_H

#include "theron_v1_boot.h"
#include "theron_v1_scene_cold_host.h"

/* Complete the initial source-owned CD transfer into caller-owned storage
 * and bind the cold host at $40FA. Call only when that transfer has
 * completed. The caller supplies the actual CPU and MPR state. No BIOS ROM
 * is required. Failure leaves the host and storage unchanged. */
bool theron_v1_boot_cold_host_after_bootstrap(const Theron_V1_BootProfile *,
    TheronV1SceneColdHost *, const TheronV1SceneColdBusStorage *,
    const uint8_t mpr[8], bool backup_enabled, const TheronV1ColdCpu *);

#endif
