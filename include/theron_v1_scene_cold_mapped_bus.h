#ifndef THERON_V1_SCENE_COLD_MAPPED_BUS_H
#define THERON_V1_SCENE_COLD_MAPPED_BUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "theron_v1_jp_font_asset.h"

#define THERON_COLD_BUS_MAIN_BYTES 8192u
#define THERON_COLD_BUS_CD_BYTES (32u * 8192u)
#define THERON_COLD_BUS_ROM_BYTES (32u * 8192u)
#define THERON_COLD_BUS_BACKUP_BYTES 2048u

typedef bool (*TheronColdBusReadOther)(void *context, uint32_t physical, uint8_t *value);
typedef bool (*TheronColdBusWriteOther)(void *context, uint32_t physical, uint8_t value);

typedef struct {
    uint8_t *main_ram;
    size_t main_size;
    uint8_t *cd_ram;
    size_t cd_size;
    uint8_t *backup_ram;
    size_t backup_size;
    const uint8_t *system_rom;
    size_t rom_size;
    TheronColdBusReadOther read_other;
    TheronColdBusWriteOther write_other;
    void *other_context;
} TheronV1SceneColdBusStorage;

/* Optional byte validity for a direct game entry. Unknown RAM reads fail
 * until a live bus write establishes the byte. The tracker must outlive
 * the bound bus and any stage-two handoff. */
typedef struct {
    uint8_t main_known[THERON_COLD_BUS_MAIN_BYTES/8u];
    uint8_t cd_known[THERON_COLD_BUS_CD_BYTES/8u];
} TheronV1ColdMemoryValidity;

typedef struct {
    TheronV1SceneColdBusStorage storage;
    uint8_t mpr[8];
    bool backup_enabled, bound;
    /* CD power-on establishes zero backing, independently of live writes.
     * The validity bitmap still records subsequent writes individually. */
    bool cd_power_initialized;
    TheronV1ColdMemoryValidity *validity;
    const TheronV1JpFontAsset *jp_font;
    /* Optional host-owned snapshot, updated when the backup latch closes. */
    uint8_t *backup_committed;
    bool backup_dirty;
    /* Optional second snapshot retains the last accepted closed image.
     * The physical RAM and ordinary committed snapshot remain unfiltered. */
    uint8_t *backup_accepted;
    bool (*backup_accept)(const uint8_t *);
} TheronV1SceneColdMappedBus;

/* Bind caller-owned live storage and an explicit MPR state. No memory is reset.
 * Storage and callbacks must remain valid while the bus is bound.
 * System ROM is optional for reference tests. Without it, ROM accesses fail.
 * Native startup stops at external service boundaries and needs no BIOS. */
bool theron_v1_scene_cold_bus_bind(TheronV1SceneColdMappedBus *bus,
    const TheronV1SceneColdBusStorage *storage, const uint8_t mpr[8], bool backup_enabled);
bool theron_v1_scene_cold_bus_set_mpr(TheronV1SceneColdMappedBus *bus,
    unsigned page, uint8_t bank);
/* Initialize a separate persistent snapshot from the current physical
 * backing. Its storage must outlive the bus and any stage-two handoff. */
bool theron_v1_scene_cold_bus_track_backup(TheronV1SceneColdMappedBus *,
    uint8_t *snapshot,size_t size);
/* The CD I/O owner calls this when its backup-RAM latch changes. */
bool theron_v1_scene_cold_bus_set_backup(TheronV1SceneColdMappedBus *bus, bool enabled);
bool theron_v1_scene_cold_bus_read(TheronV1SceneColdMappedBus *bus,
    uint16_t logical, uint8_t *value);
bool theron_v1_scene_cold_bus_write(TheronV1SceneColdMappedBus *bus,
    uint16_t logical, uint8_t value);

#endif
