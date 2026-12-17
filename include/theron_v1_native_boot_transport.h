#ifndef THERON_V1_NATIVE_BOOT_TRANSPORT_H
#define THERON_V1_NATIVE_BOOT_TRANSPORT_H
#include "theron_v1_cd_drive.h"
#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_scene_cold_bank87.h"

/* Bounded semantic owner for the observed first three-sector CD load.
 * The caller owns the master clock, IRQ arbitration and CPU instructions.
 * This owner never sets CPU registers or jumps into the loaded data. */
typedef struct {
    TheronV1CdDrive *drive;
    TheronV1SceneColdMappedBus *bus;
    const TheronV1SceneColdBootstrap *receipt;
    size_t written;
    bool active,failed;
} TheronV1NativeBootTransport;
typedef enum {
    THERON_BOOT_TRANSPORT_FAILED=-1,
    THERON_BOOT_TRANSPORT_WAIT=0,
    THERON_BOOT_TRANSPORT_BYTE,
    THERON_BOOT_TRANSPORT_DONE
} TheronV1NativeBootTransportResult;
bool theron_v1_native_boot_transport_begin(TheronV1NativeBootTransport *,
    TheronV1CdDrive *,TheronV1SceneColdMappedBus *,const TheronV1SceneColdBootstrap *);
TheronV1NativeBootTransportResult theron_v1_native_boot_transport_step(
    TheronV1NativeBootTransport *);
#endif
