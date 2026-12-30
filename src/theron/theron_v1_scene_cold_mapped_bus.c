#include "theron_v1_scene_cold_mapped_bus.h"

#include <string.h>

bool theron_v1_scene_cold_bus_bind(TheronV1SceneColdMappedBus *bus,
    const TheronV1SceneColdBusStorage *storage, const uint8_t mpr[8], bool backup_enabled)
{
    TheronV1SceneColdMappedBus result={0};
    if (!bus || !storage || !mpr || !storage->main_ram ||
        storage->main_size<THERON_COLD_BUS_MAIN_BYTES || !storage->cd_ram ||
        storage->cd_size<THERON_COLD_BUS_CD_BYTES || !storage->backup_ram ||
        storage->backup_size<THERON_COLD_BUS_BACKUP_BYTES ||
        ((!storage->system_rom && storage->rom_size) ||
         (storage->system_rom && storage->rom_size<THERON_COLD_BUS_ROM_BYTES))) return false;
    result.storage=*storage;
    memcpy(result.mpr,mpr,sizeof result.mpr);
    result.backup_enabled=backup_enabled;
    result.bound=true;
    *bus=result;
    return true;
}

bool theron_v1_scene_cold_bus_set_mpr(TheronV1SceneColdMappedBus *bus,
    unsigned page, uint8_t bank)
{
    if (!bus || !bus->bound || page>=8u) return false;
    bus->mpr[page]=bank;
    return true;
}

bool theron_v1_scene_cold_bus_track_backup(TheronV1SceneColdMappedBus *bus,
    uint8_t *snapshot,size_t size)
{
    if (!bus || !bus->bound || bus->backup_enabled || bus->backup_committed ||
        !snapshot || size<THERON_COLD_BUS_BACKUP_BYTES ||
        snapshot==bus->storage.backup_ram) return false;
    memcpy(snapshot,bus->storage.backup_ram,THERON_COLD_BUS_BACKUP_BYTES);
    bus->backup_committed=snapshot;
    bus->backup_dirty=false;
    return true;
}

bool theron_v1_scene_cold_bus_set_backup(TheronV1SceneColdMappedBus *bus, bool enabled)
{
    if (!bus || !bus->bound) return false;
    if (bus->backup_enabled && !enabled && bus->backup_dirty) {
        if (bus->backup_committed)
            memcpy(bus->backup_committed,bus->storage.backup_ram,
                THERON_COLD_BUS_BACKUP_BYTES);
        if (bus->backup_accepted && bus->backup_accept &&
            bus->backup_accept(bus->storage.backup_ram))
            memcpy(bus->backup_accepted,bus->storage.backup_ram,
                THERON_COLD_BUS_BACKUP_BYTES);
        bus->backup_dirty=false;
    }
    bus->backup_enabled=enabled;
    return true;
}

static uint32_t physical_address(const TheronV1SceneColdMappedBus *bus, uint16_t logical)
{
    return ((uint32_t)bus->mpr[logical>>13]<<13) | (logical&0x1fffu);
}

static bool known(const uint8_t *bits,unsigned offset)
{ return (bits[offset>>3]&(1u<<(offset&7u)))!=0; }
static void establish(uint8_t *bits,unsigned offset)
{ bits[offset>>3]|=(uint8_t)(1u<<(offset&7u)); }

bool theron_v1_scene_cold_bus_read(TheronV1SceneColdMappedBus *bus,
    uint16_t logical, uint8_t *value)
{
    if (!bus || !bus->bound || !value) return false;
    uint32_t physical=physical_address(bus,logical);
    unsigned bank=physical>>13, offset=physical&0x1fffu;
    if (bank<0x40u) {
        if (!bus->storage.system_rom) return false;
        *value=bus->storage.system_rom[physical];
    }
    else if (bank>=0x68u && bank<=0x87u) {
        unsigned index=physical-0x68u*8192u;
        if (bus->validity && !bus->cd_power_initialized &&
            !known(bus->validity->cd_known,index)) return false;
        *value=bus->storage.cd_ram[index];
    }
    else if (bank==0xf7u)
        *value=bus->backup_enabled && offset<2048u ? bus->storage.backup_ram[offset] : 0xffu;
    else if (bank>=0xf8u && bank<=0xfbu) {
        if (bus->validity && !known(bus->validity->main_known,offset)) return false;
        *value=bus->storage.main_ram[offset];
    }
    else if (bus->storage.read_other)
        return bus->storage.read_other(bus->storage.other_context,physical,value);
    else return false;
    return true;
}

bool theron_v1_scene_cold_bus_write(TheronV1SceneColdMappedBus *bus,
    uint16_t logical, uint8_t value)
{
    if (!bus || !bus->bound) return false;
    uint32_t physical=physical_address(bus,logical);
    unsigned bank=physical>>13, offset=physical&0x1fffu;
    if (bank<0x40u) return bus->storage.system_rom!=NULL; /* optional ROM */
    if (bank>=0x68u && bank<=0x87u) {
        unsigned index=physical-0x68u*8192u;
        bus->storage.cd_ram[index]=value;
        if (bus->validity) establish(bus->validity->cd_known,index);
    }
    else if (bank==0xf7u) {
        if (bus->backup_enabled && offset<2048u &&
            bus->storage.backup_ram[offset]!=value) {
            bus->storage.backup_ram[offset]=value;
            bus->backup_dirty=true;
        }
    } else if (bank>=0xf8u && bank<=0xfbu) {
        bus->storage.main_ram[offset]=value;
        if (bus->validity) establish(bus->validity->main_known,offset);
    }
    else if (bus->storage.write_other)
        return bus->storage.write_other(bus->storage.other_context,physical,value);
    else return false;
    return true;
}
