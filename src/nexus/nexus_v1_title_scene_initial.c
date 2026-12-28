#include "nexus_v1_title_scene_initial.h"
#include "nexus_v1_saturn_position.h"
#include "nexus_v1_title_nbg0_source.h"
#include "nexus_v1_scene_projection.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_vdp2_normal_maps.h"
#include "nexus_v1_vdp2_normal_format.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_scene_vdp1_packet.h"
#include "nexus_v1_vdp1_raster_state.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int32_t initial_long(const uint8_t *p)
{
    uint32_t v = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
    return v <= INT32_MAX ? (int32_t)v : -1 - (int32_t)(UINT32_MAX - v);
}

static int initial_dm_verified(const uint8_t *dm, size_t size)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!dm || size != 555144U) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash == UINT64_C(0x8d82bb551f4c5b67);
}

int nexus_v1_title_outer_dispatch_call(const uint8_t *dm, size_t dm_size,
    uint32_t source_state, Nexus_V1_TitleState0Event *event)
{
    Nexus_V1_TitleState0Event result = {0};
    if (!event || !initial_dm_verified(dm, dm_size) ||
        memcmp(dm + 0x107e, "\x88\x04\x8f\x03\x6e\x03\x4c\x0b", 8) ||
        initial_long(dm + 0x1150) != 0x060319a0 ||
        initial_long(dm + 0x1154) != 0x0601f3f8) return 0;
    /* 0601107E preserves the returned state in R14 across calls.
     * The delay slots at 06011092, 0601109C and 060110A6 set R4. */
    if (source_state == 4) result.call = 0x060319a0U;
    else if (source_state == 3 || source_state == 5 || source_state == 8) {
        result.call = 0x0601f3f8U;
        result.r4 = source_state == 3 ? 2U : source_state == 5 ? 3U : 1U;
        result.arguments = 1;
    }
    *event = result;
    return 1;
}

static int initial_separate(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size)
{
    uintptr_t source = (uintptr_t)dm, destination = (uintptr_t)ram;
    return dm && ram && !((source <= destination && destination - source < dm_size) ||
        (destination < source && source - destination < ram_size));
}

static void initial_store_long(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}

static void initial_store_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8); p[1] = (uint8_t)value;
}

int nexus_v1_title_resource_lookup(const uint8_t *ram, size_t ram_size,
    int verified, uint32_t tag, uint32_t index, uint32_t category,
    uint32_t *address_out)
{
    uint32_t address;
    size_t cursor;
    if (!verified || ram_size != 0x100000u || category >= 6u ||
        !initial_separate(ram, ram_size, (const uint8_t *)address_out, sizeof(*address_out)))
        return 0;
    address = (uint32_t)initial_long(ram + 0x798c4u + category * 4u);
    if ((address & 3u) || address < 0x06000000u || address > 0x060ffff4u)
        return 0;
    cursor = address - 0x06000000u + 12u;
    /* 060285F8..06028638 skips the table header and scans 12-byte
     * records until LAST. Reject a missing terminator at the RAM boundary. */
    while (cursor <= ram_size - 12u) {
        uint32_t record_tag = (uint32_t)initial_long(ram + cursor);
        if (record_tag == UINT32_C(0x4c415354)) return 0;
        if (record_tag == tag && (uint32_t)initial_long(ram + cursor + 4u) == index) {
            *address_out = address + (uint32_t)initial_long(ram + cursor + 8u) + 8u;
            return 1;
        }
        cursor += 12u;
    }
    return 0;
}

int nexus_v1_title_initial_boot_program(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size)
{
    uint32_t clear_start, clear_end;
    const uint32_t ram_base = UINT32_C(0x06000000);
    const size_t program_offset = 0x10000u;
    if (!ram || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size) || dm_size > ram_size - program_offset)
        return 0;
    /* 06010014 calls 06010026. Its literals at 060465B0 and 060465B4
     * delimit the byte-clear range. 0601001A clears the word at 06082EA8.
     * The program image is loaded at 06010000 before these stores. */
    clear_start = (uint32_t)initial_long(dm + 0x365b0);
    clear_end = (uint32_t)initial_long(dm + 0x365b4);
    if (clear_start < ram_base || clear_end < clear_start ||
        clear_end - ram_base > ram_size) return 0;
    memcpy(ram + program_offset, dm, dm_size);
    memset(ram + (clear_start - ram_base), 0, clear_end - clear_start);
    initial_store_word(ram + 0x82ea8u, 0);
    return 1;
}

int nexus_v1_title_initial_control(const uint8_t *dm, size_t dm_size,
    uint8_t *control, size_t control_size)
{
    if (!control || control_size < 20u ||
        !initial_separate(dm, dm_size, control, 20u) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 060110E2..060110FA initializes the title-mode-zero control.
     * 060110FA reads the heading word at 0601114C. */
    initial_store_word(control + 0, 0);
    initial_store_word(control + 2, (uint16_t)(((unsigned)dm[0x114c] << 8) | dm[0x114d]));
    initial_store_word(control + 4, 0x20);
    initial_store_word(control + 6, 0x27);
    control[8] = 0;
    initial_store_long(control + 12, 0);
    initial_store_long(control + 16, 0);
    return 1;
}

int nexus_v1_title_initial_position(const uint8_t *dm, size_t dm_size,
    const uint8_t *control, size_t control_size, uint8_t *position, size_t position_size)
{
    if (!control || control_size < 20u || !position || position_size < 20u ||
        !initial_separate(dm, dm_size, position, 20u) ||
        !initial_separate(control, 20u, position, 20u) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 06021076..06021090 writes the stack position. The vertical
     * constant at 06021128 belongs to the caller's source record. */
    return nexus_v1_saturn_position_argument(control, control_size,
        initial_long(dm + 0x11128), position, position_size);
}

int nexus_v1_title_initial_pose_pointers(const uint8_t *dm, size_t size,
    Nexus_V1_TitleInitialPosePointers *output)
{
    Nexus_V1_TitleInitialPosePointers result;
    uint16_t slot_offset;
    if (!output || !initial_dm_verified(dm, size)) return 0;
    /* 06018898 reads the terminal offset at 06018918. The zero-index
     * branch adds the table base at 06018920. 0601f5a4 loads the pose
     * pointer from 0601f6c8. The height pointer is source + 40. */
    slot_offset = (uint16_t)(((unsigned)dm[0x8918] << 8) | dm[0x8919]);
    result.source = (uint32_t)initial_long(dm + 0x8920) + slot_offset;
    result.pose = (uint32_t)initial_long(dm + 0xf6c8);
    result.angle_target = result.pose;
    result.height = result.source + 40u;
    *output = result;
    return 1;
}

int nexus_v1_title_initial_pose_pointers_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t allocated_slot)
{
    Nexus_V1_TitleInitialPosePointers pointers;
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        allocated_slot < UINT32_C(0x06000000) || allocated_slot > UINT32_C(0x060fffd7) ||
        (allocated_slot & 3u) ||
        !nexus_v1_title_initial_pose_pointers(dm, dm_size, &pointers)) return 0;
    initial_store_long(ram + 0x64568, allocated_slot);
    initial_store_long(ram + 0x6455c, pointers.pose);
    initial_store_long(ram + 0x64560, pointers.angle_target);
    initial_store_long(ram + 0x64564, allocated_slot + 40u);
    return 1;
}

static int32_t initial_signed_word(const uint8_t *p)
{
    unsigned value = ((unsigned)p[0] << 8) | p[1];
    return value < 0x8000u ? (int32_t)value : (int32_t)value - 0x10000;
}

static uint32_t initial_pose_axis(const uint8_t *grid, const uint8_t *offset)
{
    /* 0601ABC0 uses a low-word multiply for the grid coordinate and
     * 060873B0 returns bits 16..47 of the signed 64-bit product. */
    int64_t product = (int64_t)initial_long(offset) * 0x400;
    return (uint32_t)((int64_t)initial_signed_word(grid) * 0x14000) +
        (uint32_t)((uint64_t)product >> 16) + UINT32_C(0xa000);
}

int nexus_v1_title_initial_pose_publish(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t allocated_slot,
    const uint8_t *position, size_t position_size, uint16_t angle)
{
    Nexus_V1_TitleInitialPosePointers pointers;
    uint8_t *pose;
    size_t slot_offset, pose_offset;
    uint32_t x, z, y;
    if (!verified || !position || position_size < 20u || position[4] ||
        ram_size != 0x100000u || !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(ram, ram_size, position, 20u) ||
        !nexus_v1_title_initial_pose_pointers(dm, dm_size, &pointers) ||
        allocated_slot != pointers.source || allocated_slot < UINT32_C(0x06000000) ||
        allocated_slot > UINT32_C(0x060fffc4) ||
        pointers.pose != UINT32_C(0x060792b0)) return 0;
    slot_offset = allocated_slot - UINT32_C(0x06000000);
    pose_offset = pointers.pose - UINT32_C(0x06000000);
    /* The called coordinate conversion and fixed multiply must be active. */
    if (memcmp(ram + 0x1f5a0, dm + 0xf5a0, 0x64) ||
        memcmp(ram + 0x1f6c0, dm + 0xf6c0, 0x10) ||
        memcmp(ram + 0x1abc0, dm + 0xabc0, 0x64) ||
        memcmp(ram + 0x873b0, dm + 0x773b0, 0x12) ||
        memcmp(ram + slot_offset + 40u, position, 4u) ||
        memcmp(ram + slot_offset + 48u, position + 8, 8u)) return 0;
    x = initial_pose_axis(position, position + 8);
    z = initial_pose_axis(position + 2, position + 12);
    y = (uint32_t)initial_long(position + 16);
    pose = ram + pose_offset;
    /* 0601F5A0 publishes the pointers and clears the global flag. */
    initial_store_long(ram + 0x64568, allocated_slot);
    initial_store_long(ram + 0x6455c, pointers.pose);
    initial_store_long(ram + 0x64560, pointers.angle_target);
    ram[0x64571] = 0;
    initial_store_long(ram + 0x64564, allocated_slot + 40u);
    initial_store_word(pose + 12, 0);
    initial_store_word(pose + 14, angle);
    initial_store_long(pose + 16, 0);
    /* 0601ABC0 converts the slot position, then 0601F5D0 copies Y. */
    initial_store_long(pose, x);
    initial_store_long(pose + 8, z);
    initial_store_long(pose + 4, y);
    initial_store_long(ram + 0x6456c, UINT32_MAX);
    return 1;
}

int nexus_v1_title_slot_initialize_prefix(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t slot,
    uint32_t index, uint32_t angle)
{
    uint8_t *p;
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        slot < UINT32_C(0x06000000) || slot > UINT32_C(0x060fffec) ||
        (slot & 3u) || !initial_dm_verified(dm, dm_size)) return 0;
    p = ram + (slot - UINT32_C(0x06000000));
    /* 06018944..0601895C. Bytes at offsets zero and two are retained. */
    p[1] = (uint8_t)index;
    p[3] = p[4] = p[5] = 0;
    p[6] = p[7] = 0;
    p[16] = (uint8_t)(angle >> 8); p[17] = (uint8_t)angle;
    p[18] = p[19] = 0;
    p[8] = p[9] = p[10] = p[11] = p[12] = p[13] = 0;
    return 1;
}

int nexus_v1_title_zero_slot_prepare(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t angle, uint32_t *slot)
{
    uint32_t address;
    if (!verified || !slot || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)slot, sizeof(*slot)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)slot, sizeof(*slot)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 06018890..060188AE takes the zero-index branch after adding
     * the signed terminal word at 06018918 to the base at 06018920.
     * The initializer at 06018930 makes external calls after its prefix. */
    if (memcmp(ram + 0x18890, dm + 0x8890, 0x20) ||
        memcmp(ram + 0x18918, dm + 0x8918, 0x0c) ||
        memcmp(ram + 0x18930, dm + 0x8930, 0x30)) return 0;
    {
        int64_t resolved = (int64_t)(uint32_t)initial_long(ram + 0x18920) +
            (int16_t)(((unsigned)ram[0x18918] << 8) | ram[0x18919]);
        if (resolved < UINT32_C(0x06000000) || resolved > UINT32_C(0x060fffec))
            return 0;
        address = (uint32_t)resolved;
    }
    if (!nexus_v1_title_slot_initialize_prefix(dm, dm_size, ram, ram_size,
            verified, address, 0, angle)) return 0;
    *slot = address;
    return 1;
}

int nexus_v1_title_slot_copy_position(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t slot, uint32_t source)
{
    uint32_t destination;
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size) ||
        slot < UINT32_C(0x06000000) || slot > UINT32_C(0x060fffc4) ||
        source < UINT32_C(0x06000000) || source > UINT32_C(0x060fffec) ||
        ((slot | source) & 3u)) return 0;
    destination = slot + 40u;
    /* Restrict to independent inputs. The retail instructions interleave
     * five longword loads and stores, so overlapping ranges can differ. */
    if ((destination <= source && source - destination < 20u) ||
        (source < destination && destination - source < 20u) ||
        memcmp(ram + 0x18960, dm + 0x8960, 0x1c)) return 0;
    for (size_t i = 0; i < 5; ++i)
        memcpy(ram + (destination - UINT32_C(0x06000000)) + i*4,
            ram + (source - UINT32_C(0x06000000)) + i*4, 4);
    return 1;
}

int nexus_v1_title_slot_finish_zero(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t slot)
{
    uint8_t *p;
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size) ||
        slot < UINT32_C(0x06000000) || slot > UINT32_C(0x060fffbc) ||
        (slot & 3u) || memcmp(ram + 0x18982, dm + 0x8982, 0x4a) ||
        memcmp(ram + 0x18a44, dm + 0x8a44, 4)) return 0;
    /* 06018982..060189CA clears the temporary position fields and
     * selects the index-zero state after the terrain-height call. */
    p = ram + (slot - UINT32_C(0x06000000));
    p[44] = 0;
    initial_store_long(p + 0x18, 0);
    initial_store_long(p + 0x1c, 0);
    initial_store_long(p + 0x14, 0);
    initial_store_word(p + 0x2e, 0xffff);
    initial_store_word(p + 0x0e, 0x24);
    p[2] = 0;
    initial_store_long(p + 0x20, (uint32_t)initial_long(dm + 0x8a44));
    p[0] = 2;
    return 1;
}

static int initial_title_level_verified(const uint8_t *dgn, size_t size)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!dgn || size != 147456u) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= dgn[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash == UINT64_C(0xe715281f66445610);
}

/* Reconstruct the fresh S1F slot table and its per-row links. The retail
 * insertion routine at 060159E8 sorts each row by the X coordinate. */
static int initial_title_placements(const uint8_t *records, size_t count,
    uint8_t slots[34 * 20], uint8_t rows[128])
{
    if (count != 34u) return 0;
    memset(slots, 0, count * 20u);
    memset(rows, 0xff, 128);
    for (size_t i = 0; i < count; ++i) {
        const uint8_t *source = records + i * 12u;
        uint8_t *slot = slots + i * 20u, *link;
        uint16_t current;
        if ((source[0] & 0xf0u) != 0x10u || source[1] >= 64u || source[2] >= 64u)
            return 0;
        slot[0] = source[0]; slot[1] = source[7];
        slot[2] = source[1]; slot[3] = source[2];
        memcpy(slot + 4, source + 3, 4);
        memset(slot + 16, 0xff, 4);
        link = rows + (size_t)source[2] * 2u;
        current = (uint16_t)(((unsigned)link[0] << 8) | link[1]);
        while (current != UINT16_MAX) {
            uint8_t *next;
            if (current >= i) return 0;
            next = slots + (size_t)current * 20u;
            if (next[2] == slot[2]) return 0;
            if (next[2] > slot[2]) break;
            link = next + 16;
            current = (uint16_t)(((unsigned)link[0] << 8) | link[1]);
        }
        initial_store_word(slot + 16, current);
        if (link != rows + (size_t)source[2] * 2u)
            initial_store_word(slot + 18, (uint16_t)((link - slots - 16) / 20));
        initial_store_word(link, (uint16_t)i);
        if (current != UINT16_MAX)
            initial_store_word(slots + (size_t)current * 20u + 18, (uint16_t)i);
    }
    return 1;
}

int nexus_v1_title_initial_stage_terrain(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint8_t *ram, size_t ram_size,
    uint32_t level_address)
{
    const uint32_t base = UINT32_C(0x06000000);
    uint32_t header, grid_offset, section_offset, rows, models, records;
    uint32_t work_size, destination;
    uint8_t slots[34 * 20], row_links[128];
    if (!ram || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dgn, dgn_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size) || !initial_title_level_verified(dgn, dgn_size) ||
        level_address < base + 0x10000u + dm_size ||
        level_address > base + 0xf0000u || (level_address & 3u) ||
        (uint32_t)initial_long(dm + 0xac18) != base + 0x6457cu ||
        memcmp(ram + 0x1ac18, dm + 0xac18, 4) ||
        memcmp(ram + 0x1ac76, dm + 0xac76, 0x124)) return 0;
    header = (((uint32_t)dgn[12] << 8) | dgn[13]) * 2048u;
    if (header > dgn_size || 28u > dgn_size - header ||
        dgn[header + 2] != 64 || dgn[header + 3] != 64) return 0;
    grid_offset = (uint32_t)initial_long(dgn + header + 0x14);
    section_offset = (uint32_t)initial_long(dgn + header + 0x18);
    rows = (uint32_t)initial_long(dgn + header + 0x24);
    models = (uint32_t)initial_long(dgn + header + 0x30);
    records = (uint32_t)initial_long(dgn + header + 0x34);
    work_size = (uint32_t)initial_long(dgn + 0x10);
    if (grid_offset < 28u || grid_offset > dgn_size - header ||
        section_offset < grid_offset + 32768u || section_offset > dgn_size - header ||
        rows < section_offset || rows > work_size || 128u > work_size - rows ||
        models < rows + 128u || models >= work_size || records < models ||
        records > work_size || 16u + 34u * 12u > work_size - records ||
        !work_size || work_size > dgn_size - header ||
        work_size > 0xf0000u - (level_address - base) ||
        (uint32_t)initial_long(dm + 0x5a3c) != UINT32_C(0x06064dd4)) return 0;
    destination = level_address - base;
    if ((uint32_t)initial_long(dgn + header + records + 4u) != 34u ||
        !initial_title_placements(dgn + header + records + 16u, 34u, slots, row_links)) return 0;
    /* Preserve the entire source section, including the model and placement
     * records. The row table is cleared by the retail loop at 06015970. */
    {
        uint32_t first = (uint32_t)initial_long(dgn + header + 0x10);
        if (first < 56u || first >= work_size || grid_offset + 32768u > work_size) return 0;
        memcpy(ram + destination, dgn + header, work_size);
        initial_store_long(ram + destination + 0x10, level_address + first);
    }
    initial_store_long(ram + destination + 0x14, level_address + grid_offset);
    initial_store_long(ram + destination + 0x18, level_address + section_offset);
    initial_store_long(ram + destination + 0x24, level_address + rows);
    initial_store_long(ram + destination + 0x28, UINT32_C(0x06064dd4));
    initial_store_long(ram + destination + 0x30, level_address + models);
    /* The placement records follow their 16-byte source header. */
    initial_store_long(ram + destination + 0x34, level_address + records + 16u);
    memcpy(ram + destination + rows, row_links, sizeof(row_links));
    memcpy(ram + 0x64dd4u, slots, sizeof(slots));
    for (size_t i = 0; i < 34u; ++i) {
        const uint8_t *slot = slots + i * 20u;
        size_t cell = (size_t)slot[3] * 64u + slot[2];
        ram[destination + grid_offset + cell * 8u + 1u] |= 0x40u;
    }
    initial_store_long(ram + 0x6457c, level_address);
    return 1;
}

int nexus_v1_title_slot_resolve_height(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint8_t *ram, size_t ram_size,
    int verified, uint32_t slot)
{
    uint32_t pointer_address, level_address, grid_address, disk_level, disk_grid;
    uint32_t x, z, indices[2], count = 1;
    const uint8_t *placement, *cell;
    int32_t height;
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dgn, dgn_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size) ||
        !initial_title_level_verified(dgn, dgn_size) ||
        slot < UINT32_C(0x06000000) || slot > UINT32_C(0x060fffc4) ||
        (slot & 3u) ||
        memcmp(ram + 0x18890, dm + 0x8890, 0x20) ||
        memcmp(ram + 0x18918, dm + 0x8918, 0x0c) ||
        (uint32_t)((uint32_t)initial_long(dm + 0x8920) +
            (((unsigned)dm[0x8918] << 8) | dm[0x8919])) != slot ||
        memcmp(ram + 0x1ac18, dm + 0xac18, 4) ||
        memcmp(ram + 0x1ac76, dm + 0xac76, 0x124)) return 0;
    /* 0601ABA2 follows the current level pointer and its relocated grid.
     * 0601AC76 reads only the height and direction flags of the selected
     * cell and, for a step, its neighbour. Other live flags can change. */
    pointer_address = (uint32_t)initial_long(ram + 0x1ac18);
    if (pointer_address < UINT32_C(0x06000000) ||
        pointer_address > UINT32_C(0x060ffffc) || (pointer_address & 3u)) return 0;
    level_address = (uint32_t)initial_long(ram + (pointer_address - UINT32_C(0x06000000)));
    if (level_address < UINT32_C(0x06000000) ||
        level_address > UINT32_C(0x060fffe8) || (level_address & 3u)) return 0;
    level_address -= UINT32_C(0x06000000);
    grid_address = (uint32_t)initial_long(ram + level_address + 0x14);
    if (ram[level_address + 2] != 64 || ram[level_address + 3] != 64 ||
        grid_address < UINT32_C(0x06000000) ||
        grid_address > UINT32_C(0x060f8000) || (grid_address & 3u)) return 0;
    grid_address -= UINT32_C(0x06000000);
    disk_level = (uint32_t)(((unsigned)dgn[12] << 8) | dgn[13]) * 2048u;
    disk_grid = disk_level + (uint32_t)initial_long(dgn + disk_level + 0x14);
    if (disk_grid > dgn_size || 32768u > dgn_size - disk_grid ||
        (slot - UINT32_C(0x06000000) < grid_address + 32768u &&
         grid_address < slot - UINT32_C(0x06000000) + 60u)) return 0;
    placement = ram + (slot - UINT32_C(0x06000000)) + 40;
    x = ((uint32_t)placement[0] << 8) | placement[1];
    z = ((uint32_t)placement[2] << 8) | placement[3];
    if (x >= 64u || z >= 64u) return 0;
    indices[0] = z * 64u + x;
    cell = dgn + disk_grid + indices[0] * 8u;
    if (cell[1] & 0x20u) {
        if ((cell[1] & 0x10u) ? z < 63u : x < 63u)
            indices[count++] = indices[0] + ((cell[1] & 0x10u) ? 64u : 1u);
    }
    for (uint32_t i = 0; i < count; ++i) {
        const uint8_t *live = ram + grid_address + indices[i] * 8u;
        const uint8_t *disk = dgn + disk_grid + indices[i] * 8u;
        if (((live[1] ^ disk[1]) & 0x30u) ||
            ((live[2] ^ disk[2]) & 3u) || live[3] != disk[3]) return 0;
    }
    if (!nexus_v1_grid_placement_height(dgn, dgn_size, placement, 16, &height)) return 0;
    initial_store_long(ram + (slot - UINT32_C(0x06000000)) + 56, (uint32_t)height);
    return 1;
}

int nexus_v1_title_slot_initialize_zero(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint8_t *ram, size_t ram_size,
    int verified, uint32_t source, uint32_t angle, uint32_t *slot)
{
    uint8_t *staged;
    uint32_t address;
    int ok;
    if (!verified || !slot || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dgn, dgn_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)slot, sizeof(*slot)) ||
        !initial_separate(dgn, dgn_size, (const uint8_t *)slot, sizeof(*slot)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)slot, sizeof(*slot))) return 0;
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    ok = nexus_v1_title_zero_slot_prepare(dm, dm_size, staged, ram_size, verified, angle, &address) &&
        nexus_v1_title_slot_copy_position(dm, dm_size, staged, ram_size, verified, address, source) &&
        nexus_v1_title_slot_resolve_height(dm, dm_size, dgn, dgn_size, staged, ram_size, verified, address) &&
        nexus_v1_title_slot_finish_zero(dm, dm_size, staged, ram_size, verified, address);
    if (ok) {
        memcpy(ram, staged, ram_size);
        *slot = address;
    }
    free(staged);
    return ok;
}

int nexus_v1_title_initial_pose_setup(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint8_t *ram, size_t ram_size,
    int verified, uint32_t position_address)
{
    uint8_t *staged, position[20];
    uint32_t slot;
    uint16_t angle;
    size_t stack;
    int ok;
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dgn, dgn_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size) ||
        position_address < UINT32_C(0x060f0000) ||
        position_address > UINT32_C(0x060fffec) || (position_address & 3u) ||
        memcmp(ram + 0x110e2, dm + 0x10e2, 0x3e) ||
        memcmp(ram + 0x21076, dm + 0x11076, 0x1c)) return 0;
    stack = position_address - UINT32_C(0x06000000);
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    ok = nexus_v1_title_initial_control(dm, dm_size, staged + 0x64544, 20) &&
        nexus_v1_title_initial_position(dm, dm_size, staged + 0x64544, 20,
            staged + stack, 20);
    angle = (uint16_t)(((unsigned)staged[0x64546] << 8) | staged[0x64547]);
    if (ok) {
        memcpy(position, staged + stack, sizeof(position));
        ok = nexus_v1_title_slot_initialize_zero(dm, dm_size, dgn, dgn_size,
            staged, ram_size, verified, position_address, angle, &slot) &&
            nexus_v1_title_initial_pose_publish(dm, dm_size, staged, ram_size,
                verified, slot, position, sizeof(position), angle);
    }
    if (ok) memcpy(ram, staged, ram_size);
    free(staged);
    return ok;
}

int nexus_v1_title_initial_projection(const uint8_t *dm, size_t size,
    uint16_t root_word, Nexus_V1_TitleInitialProjection *output)
{
    Nexus_V1_TitleInitialProjection p;
    uint16_t max_word;
    Nexus_V1_SceneProjectionAxes axes = {root_word, root_word, 0, 0};
    Nexus_V1_SceneProjectionMode mode;
    if (!output || !root_word || !initial_dm_verified(dm, size)) return 0;
    /* 060116ba loads the signed depth limit, 060116bc the minimum.
     * 060896a0 divides the fixed numerator at 06089774 by each axis
     * dividend supplied by the title caller. Division truncates toward zero. */
    max_word = (uint16_t)(((unsigned)dm[0x16e2] << 8) | dm[0x16e3]);
    p.depth_max = max_word <= INT16_MAX ? (int32_t)max_word : (int32_t)max_word - 65536;
    p.depth_min = initial_long(dm + 0x1768);
    /* The delay slot at 060116c2 selects mode two before 06089644.
     * The subsequent 060896a0 call supplies the title root for both axes. */
    if (!nexus_v1_scene_projection_mode(dm, size, dm[0x16c3],
            p.depth_min, p.depth_max, &axes, &mode)) return 0;
    p.dividend_x = root_word; p.dividend_y = root_word;
    p.scale_x = mode.scale_x; p.scale_y = mode.scale_y;
    p.mode = mode.mode;
    *output = p;
    return 1;
}

int nexus_v1_title_initial_projection_from_dm(const uint8_t *dm, size_t size,
    Nexus_V1_TitleInitialProjection *output)
{
    uint16_t root_word;
    if (!initial_dm_verified(dm, size)) return 0;
    root_word = (uint16_t)(((unsigned)dm[0x39b04] << 8) | dm[0x39b05]);
    return nexus_v1_title_initial_projection(dm, size, root_word, output);
}

int nexus_v1_title_initial_projection_matches_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified)
{
    Nexus_V1_TitleInitialProjection p;
    uint16_t root;
    if (!verified || !ram || ram_size != 0x100000u) return 0;
    root = (uint16_t)(((unsigned)ram[0x49b04] << 8) | ram[0x49b05]);
    if (!nexus_v1_title_initial_projection(dm, dm_size, root, &p)) return 0;
    return (uint32_t)initial_long(ram + 0x970e0) == p.mode &&
        initial_long(ram + 0x970ec) == p.dividend_x &&
        initial_long(ram + 0x970f0) == p.dividend_y &&
        initial_long(ram + 0x970f4) == p.scale_x &&
        initial_long(ram + 0x970f8) == p.scale_y &&
        initial_long(ram + 0x970fc) == p.depth_min &&
        initial_long(ram + 0x97100) == p.depth_max;
}

int nexus_v1_title_initial_projection_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    Nexus_V1_TitleInitialProjection p;
    uint16_t root;
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size)) return 0;
    root = (uint16_t)(((unsigned)ram[0x49b04] << 8) | ram[0x49b05]);
    if (!nexus_v1_title_initial_projection(dm, dm_size, root, &p)) return 0;
    initial_store_long(ram + 0x970e0, p.mode);
    initial_store_long(ram + 0x970ec, (uint32_t)p.dividend_x);
    initial_store_long(ram + 0x970f0, (uint32_t)p.dividend_y);
    initial_store_long(ram + 0x970f4, (uint32_t)p.scale_x);
    initial_store_long(ram + 0x970f8, (uint32_t)p.scale_y);
    initial_store_long(ram + 0x970fc, (uint32_t)p.depth_min);
    initial_store_long(ram + 0x97100, (uint32_t)p.depth_max);
    return 1;
}

int nexus_v1_title_initial_nbg0_zoom(const uint8_t *dm, size_t dm_size,
    uint8_t *registers, size_t registers_size)
{
    uint32_t scale, inverse;
    if (!registers || registers_size < 0x120U ||
        !initial_separate(dm, dm_size, registers, 0x120U) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 06040150's initial state calls 06038B30(0, scale, scale).
     * 06085456 uses the signed 32.32 division at 060873C4 to obtain
     * the 16.16 reciprocal. The source scale is within the clamp limits. */
    scale = (uint32_t)initial_long(dm + 0x30384);
    if (scale != UINT32_C(0x00018200) ||
        (uint32_t)initial_long(dm + 0x30388) != UINT32_C(0x06038b30))
        return 0;
    inverse = (uint32_t)(UINT64_C(0x100000000) / scale);
    initial_store_long(registers + 0x78, inverse);
    initial_store_long(registers + 0x7c, inverse);
    registers[0x99] &= (uint8_t)~1U;
    return 1;
}

int nexus_v1_title_state3_nbg0_zoom(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    uint16_t dirty;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 06038B30(0, 1.0, 1.0) clears the NBG0 reduction bit.
     * 06085456 writes the two reciprocals in 16.16 format. */
    initial_store_long(ram + 0x952e8 + 0x08, 0x10000U);
    initial_store_long(ram + 0x952ec + 0x08, 0x10000U);
    ram[0x95311] &= (uint8_t)~1U;
    initial_store_long(ram + 0x97400, 4);
    dirty = (uint16_t)(((unsigned)ram[0x97404] << 8) | ram[0x97405]);
    if (dirty <= 1U) initial_store_word(ram + 0x97404, 1);
    return 1;
}

int nexus_v1_title_state3_nbg0_scroll_reset(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 06038910 selects bank four and writes both zero scroll coordinates.
     * The register writer leaves the dirty word unchanged. */
    memset(ram + 0x952e8, 0, 8);
    initial_store_long(ram + 0x97400, 4);
    return 1;
}

static int title_normal_map_config_valid(const uint8_t *ram, unsigned layer)
{
    static const uint32_t bases[] = {0x25e3f000U, 0x25e5c000U, 0x25e60000U};
    static const uint32_t clears[] = {0x25e00000U, 0x25e20000U, 0x25e64000U};
    static const uint32_t values[] = {0, 0x1000U, 0x3200U};
    return layer < 3U &&
        (uint32_t)initial_long(ram + 0x4b904 + 4U * layer) == bases[layer] &&
        (uint32_t)initial_long(ram + 0x4b940 + 4U * layer) == values[layer] &&
        (uint32_t)initial_long(ram + 0x4b914 + 4U * layer) == clears[layer];
}

static void title_normal_map_write(unsigned layer, uint8_t *vram)
{
    static const uint32_t bases[] = {0x3f000U, 0x5c000U, 0x60000U};
    static const uint32_t clears[] = {0, 0x20000U, 0x64000U};
    static const uint32_t values[] = {0, 0x1000U, 0x3200U};
    /* 06027CB0 clears the character area. 06027CE0 fills
     * 0x4000 bytes for layers one and two using longwords. */
    memset(vram + clears[layer], 0, layer ? 64U : 256U);
    for (size_t i = 0; i < (layer ? 0x4000U : 0x1000U); i += 4)
        initial_store_long(vram + bases[layer] + i, values[layer]);
}

int nexus_v1_title_normal_map_initialize(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, unsigned layer,
    uint8_t *vram, size_t vram_size)
{
    if (!verified || ram_size != 0x100000U || vram_size != 0x80000U || layer > 2U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, vram, vram_size) ||
        !initial_separate(ram, ram_size, vram, vram_size) ||
        !initial_dm_verified(dm, dm_size) || !title_normal_map_config_valid(ram, layer))
        return 0;
    title_normal_map_write(layer, vram);
    return 1;
}

int nexus_v1_title_maps_initialize(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint8_t *vram, size_t vram_size)
{
    if (!verified || ram_size != 0x100000U || vram_size != 0x80000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, vram, vram_size) ||
        !initial_separate(ram, ram_size, vram, vram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* Validate every source before writing any destination bytes. */
    for (unsigned layer = 0; layer < 3; ++layer)
        if (!title_normal_map_config_valid(ram, layer)) return 0;
    for (unsigned layer = 0; layer < 3; ++layer)
        title_normal_map_write(layer, vram);
    /* 06038116 clears 32 bytes, then fills 0x1000 bytes at the
     * fourth map base with 0x0f00 words through 06027CF6. */
    memset(vram + 0x7e000U, 0, 32);
    for (size_t i = 0; i < 0x1000U; i += 2)
        initial_store_word(vram + 0x7c000U + i, 0x0f00U);
    return 1;
}

int nexus_v1_title_nbg1_map_initialize(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint8_t *map, size_t map_size)
{
    if (!verified || ram_size != 0x100000U || !map ||
        map_size != NEXUS_V1_TITLE_NBG1_MAP_BYTES ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, map, map_size) ||
        !initial_separate(ram, ram_size, map, map_size) ||
        !initial_dm_verified(dm, dm_size) ||
        (uint32_t)initial_long(ram + 0x4b918) != 0x25e20000U ||
        (uint32_t)initial_long(ram + 0x4b908) != 0x25e5c000U ||
        (uint32_t)initial_long(ram + 0x4b944) != 0x1000U) return 0;
    /* 06027CE0 fills 0x4000 bytes with longwords. */
    for (size_t i = 0; i < map_size; i += 4)
        initial_store_long(map + i, 0x1000U);
    return 1;
}

int nexus_v1_title_state3_nbg1_map(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint8_t *map, size_t map_size)
{
    return nexus_v1_title_nbg1_map_initialize(dm, dm_size, ram, ram_size,
        verified, map, map_size);
}

int nexus_v1_title_state3_color_control(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    uint16_t control;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 06085E94 selects the first color-calculation mode and ratio. */
    control = (uint16_t)(((unsigned)ram[0x96170] << 8) | ram[0x96171]);
    control = (uint16_t)((control & (uint16_t)~0x0340U) | 0x0041U);
    initial_store_word(ram + 0x96170, control);
    ram[0x96183] = 0;
    ram[0x9618b] = 0;
    ram[0x961a4] |= 0x98U;
    return 1;
}

int nexus_v1_title_state3_sound_stop(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 0602DA98 compares the signed low byte in each eight-byte entry. */
    for (size_t i = 0; i < 64; ++i) {
        uint8_t *entry = ram + 0x79b50 + i * 8;
        if (*entry == 0x85U) *entry = 0;
    }
    return 1;
}

int nexus_v1_title_zoom_tick(const uint8_t *dm, size_t dm_size,
    uint32_t scale, uint32_t ticks, uint8_t *registers, size_t registers_size,
    uint32_t *next_scale)
{
    uint32_t inverse, x, y, next;
    uint64_t decrement;
    if (!registers || !next_scale || registers_size < 0x120U ||
        !initial_separate(dm, dm_size, registers, 0x120U) ||
        !initial_separate(dm, dm_size, (const uint8_t *)next_scale, sizeof(*next_scale)) ||
        !initial_separate(registers, 0x120U, (const uint8_t *)next_scale, sizeof(*next_scale)) ||
        !initial_dm_verified(dm, dm_size) ||
        scale < UINT32_C(0x10000) || scale > UINT32_C(0x18200) ||
        ticks > INT32_MAX / 48U) return 0;
    /* The source divides signed 32.32 values by the incoming scale.
     * Within this range the numerators are nonnegative. It then subtracts
     * 48 times the tick count and clamps the scale to 1.0. */
    inverse = (uint32_t)(UINT64_C(0x100000000) / scale);
    x = (uint32_t)(((uint64_t)(scale - 0x10000U) * 160U << 16) / scale);
    y = (uint32_t)((((uint64_t)(scale - 0x10000U) * 60U) << 16) / scale);
    decrement = (uint64_t)ticks * 48U;
    next = decrement >= scale - 0x10000U ? 0x10000U : scale - (uint32_t)decrement;
    initial_store_long(registers + 0x70, x);
    initial_store_long(registers + 0x74, y);
    initial_store_long(registers + 0x78, inverse);
    initial_store_long(registers + 0x7c, inverse);
    registers[0x99] &= (uint8_t)~1U;
    *next_scale = next;
    return 1;
}

int nexus_v1_title_zoom_camera_word_from_work_ram(
    const uint8_t *ram, size_t ram_size, int16_t *word)
{
    uint32_t address;
    if (!ram || ram_size != 0x100000u || !word) return 0;
    address = (uint32_t)initial_long(ram + 0x64564);
    if (address < UINT32_C(0x06000000) || address > UINT32_C(0x060ffffc) ||
        (address & 1u)) return 0;
    *word = (int16_t)initial_signed_word(ram + (address - UINT32_C(0x06000000)) + 2);
    return 1;
}

int nexus_v1_title_zoom_tick_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks, int16_t camera_word)
{
    uint8_t registers[0x120] = {0};
    uint32_t next;
    uint16_t dirty;
    if (!verified || ram_size != 0x100000U || camera_word > 36 ||
        !initial_separate(dm, dm_size, ram, ram_size)) return 0;
    registers[0x98] = ram[0x95310];
    registers[0x99] = ram[0x95311];
    if (!nexus_v1_title_zoom_tick(dm, dm_size,
            (uint32_t)initial_long(ram + 0x82d38), ticks,
            registers, sizeof(registers), &next)) return 0;
    dirty = (uint16_t)(((unsigned)ram[0x97404] << 8) | ram[0x97405]);
    /* 060851AA selects register bank 4. 060851F0 sets the dirty
     * word when clear. The preceding selector clears a value of one. */
    initial_store_long(ram + 0x82d38, next);
    memcpy(ram + 0x952e8, registers + 0x70, 0x10);
    memcpy(ram + 0x95310, registers + 0x98, 2);
    initial_store_long(ram + 0x97400, 4);
    if (dirty <= 1U) initial_store_word(ram + 0x97404, 1);
    return 1;
}

int nexus_v1_title_zoom_step_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks, int16_t camera_word)
{
    if (!nexus_v1_title_zoom_tick_apply(dm, dm_size, ram, ram_size,
            verified, ticks, camera_word)) return 0;
    /* 060408D6..060408F8 follows the zoom call even when the
     * camera word prevents the transition. R13 is zero on this path. */
    if (camera_word <= 32 && initial_long(ram + 0x82d18) == 1) {
        initial_store_long(ram + 0x82d18, 2);
        initial_store_word(ram + 0x82d2e, 0xffff);
        initial_store_long(ram + 0x82d64, 0);
        initial_store_long(ram + 0x82d28, 0);
    }
    return 1;
}

int nexus_v1_title_event_queue_reset(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 06024248 clears the pending pointer and associated owner only when
     * the pointer is nonzero. The queue cursor and count are unconditional. */
    initial_store_long(ram + 0x7983c, 0);
    initial_store_long(ram + 0x79810, 0);
    initial_store_long(ram + 0x79814, 0);
    if (initial_long(ram + 0x797ac)) {
        initial_store_long(ram + 0x797ac, 0);
        initial_store_long(ram + 0x49b58, 0);
    }
    return 1;
}

int nexus_v1_title_initial_color_ratio(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    uint16_t flags;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 06085E94 selects the low bytes of the sprite and normal ratio
     * words. The shadow's dirty flags request their hardware transfer. */
    flags = (uint16_t)(((unsigned)ram[0x96170] << 8) | ram[0x96171]);
    flags = (uint16_t)((flags & 0xfcffU) | 0x0041U);
    initial_store_word(ram + 0x96170, flags);
    ram[0x96182 + 1] = 31;
    ram[0x9618a + 1] = 31;
    ram[0x961a4] |= 0x98U;
    return 1;
}

int nexus_v1_title_initial_sound_record(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t command, uint32_t argument)
{
    if (!verified || ram_size != 0x100000U || command != 32U || argument != 39U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    initial_store_long(ram + 0x82d3c, command);
    initial_store_long(ram + 0x82d40, argument);
    initial_store_long(ram + 0x82d44, UINT32_MAX);
    initial_store_long(ram + 0x82d48, UINT32_MAX);
    initial_store_long(ram + 0x82d4c, 0);
    initial_store_long(ram + 0x82d50, 0);
    return 1;
}

int nexus_v1_title_initial_sound_packet(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint8_t *packet, size_t packet_size)
{
    static const uint8_t record[24] = {
        0,0,0,32, 0,0,0,39, 0xff,0xff,0xff,0xff,
        0xff,0xff,0xff,0xff, 0,0,0,0, 0,0,0,0
    };
    static const uint8_t data[8] = {0,0,3,0x33,32,39,0xff,0xff};
    if (!verified || ram_size != 0x100000U || packet_size < sizeof(data) ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, packet, sizeof(data)) ||
        !initial_separate(ram, ram_size, packet, sizeof(data)) ||
        !initial_dm_verified(dm, dm_size) || memcmp(ram + 0x82d3c, record, sizeof(record)))
        return 0;
    memcpy(packet, data, sizeof(data));
    return 1;
}

int nexus_v1_title_initial_sound_queue(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 0601FB20 writes only the first word of each eight-byte entry. */
    for (unsigned i = 0; i < 64; ++i)
        initial_store_word(ram + 0x792ecU + 8U * i, 0xffffU);
    return 1;
}

int nexus_v1_title_initial_sound_enqueue(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *slot)
{
    uint8_t packet[8];
    int result = -1;
    if (!initial_separate(ram, ram_size, (const uint8_t *)slot, sizeof(*slot)) ||
        !initial_separate(dm, dm_size, (const uint8_t *)slot, sizeof(*slot)) ||
        !nexus_v1_title_initial_sound_packet(dm, dm_size, ram, ram_size, verified,
            packet, sizeof(packet))) return 0;
    /* 0601FB8E searches for a word of FFFF, independently of the
     * command-byte queue at 06079B50. */
    for (unsigned i = 0; i < 64; ++i) {
        uint8_t *entry = ram + 0x792ecU + 8U * i;
        if (entry[0] != 0xffU || entry[1] != 0xffU) continue;
        memcpy(entry, packet, sizeof(packet));
        result = (int)i;
        break;
    }
    *slot = result;
    return 1;
}

int nexus_v1_title_transport_pack(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *packets, size_t capacity, size_t *count)
{
    uint8_t staged[64 * 8];
    size_t n = 0;
    if (!verified || ram_size != 0x100000U || !count || !packets ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, packets, capacity) ||
        !initial_separate(ram, ram_size, packets, capacity) ||
        !initial_separate(dm, dm_size, (const uint8_t *)count, sizeof(*count)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)count, sizeof(*count)) ||
        !initial_separate(packets, capacity, (const uint8_t *)count, sizeof(*count)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 06021582 scans all 64 entries. FFFF in the first word and 09 in
     * byte two independently suppress a record. The caller receives the
     * packed byte count and stores the record count in its descriptor. */
    for (size_t i = 0; i < 64; ++i) {
        const uint8_t *entry = ram + 0x792ecU + i * 8U;
        if ((entry[0] == 0xffU && entry[1] == 0xffU) || entry[2] == 9U) continue;
        memcpy(staged + n * 8U, entry, 8);
        ++n;
    }
    if (capacity < n * 8U) return 0;
    memcpy(packets, staged, n * 8U);
    *count = n;
    return 1;
}

int nexus_v1_title_sound_queue_contains(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint32_t command, int *found)
{
    int result = 0;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)found, sizeof(*found)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)found, sizeof(*found)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 0602DAE0 compares sign-extended bytes. Equality depends on the low byte. */
    for (size_t i = 0; i < 64; ++i)
        if (ram[0x79b50U + i * 8U] == (uint8_t)command) { result = 1; break; }
    *found = result;
    return 1;
}

int nexus_v1_title_sound_queue_append(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t command,
    uint32_t argument, uint32_t mode, uint32_t value, int *slot)
{
    int result = -1;
    if (!verified || ram_size != 0x100000U || value > 0xffffU ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)slot, sizeof(*slot)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)slot, sizeof(*slot)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 0602D650 uses the first entry whose command byte is zero. */
    for (size_t i = 0; i < 64; ++i) {
        uint8_t *entry = ram + 0x79b50U + i * 8U;
        if (entry[0]) continue;
        entry[0] = (uint8_t)command;
        entry[1] = (uint8_t)mode;
        initial_store_word(entry + 2, (uint16_t)value);
        initial_store_long(entry + 4, argument);
        result = (int)i;
        break;
    }
    *slot = result;
    return 1;
}

int nexus_v1_title_state9_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed)
{
    uint8_t *staged;
    int found, slot;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (initial_long(ram + 0x82d18) != 9) { *processed = 0; return 1; }
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    if (!nexus_v1_title_sound_queue_contains(dm, dm_size, staged, ram_size, 1, 0x85, &found))
        goto failed;
    if (found) goto publish;
    if (!initial_long(staged + 0x82d28)) {
        /* 06024226 resets the cursor and count, then marks one pending item. */
        if (initial_long(staged + 0x4be24)) goto failed;
        initial_store_long(staged + 0x82d28, 1);
        initial_store_long(staged + 0x79810, 0);
        initial_store_long(staged + 0x79814, 0);
        initial_store_long(staged + 0x7983c, 1);
        goto publish;
    }
    if (!initial_long(staged + 0x7983c)) {
        if (!nexus_v1_title_sound_queue_contains(dm, dm_size, staged, ram_size, 1, 0x86, &found))
            goto failed;
        if (found) goto publish;
        initial_store_long(staged + 0x82d28, 3);
        initial_store_long(staged + 0x82d18, 11);
        goto publish;
    }
    if (initial_long(staged + 0x82d14)) {
        int16_t row = (int16_t)(((unsigned)staged[0x82d2c] << 8) | staged[0x82d2d]);
        if (row < 0 || row > 4) goto failed;
        if (row == 4) {
            if (initial_long(staged + 0x4be24) ||
                !nexus_v1_title_sound_queue_append(dm, dm_size, staged, ram_size,
                    1, 0x86, 0x10104, 0, 1, &slot) ||
                !nexus_v1_title_event_queue_reset(dm, dm_size, staged, ram_size, 1))
                goto failed;
        } else {
            staged[0x82cfc + (unsigned)row] ^= 1U;
        }
        initial_store_long(staged + 0x82d14, 0);
    }
publish:
    memcpy(ram, staged, ram_size);
    free(staged);
    *processed = 1;
    return 1;
failed:
    free(staged);
    return 0;
}

int nexus_v1_title_state10_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed,
    Nexus_V1_TitleState0ApplyCall call, void *context)
{
    uint8_t *staged;
    int found, slot;
    Nexus_V1_TitleState0Event event = {0};
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (initial_long(ram + 0x82d18) != 10) { *processed = 0; return 1; }
    if (!nexus_v1_title_sound_queue_contains(dm, dm_size, ram, ram_size, 1, 0x86, &found))
        return 0;
    if (found) { *processed = 1; return 1; }
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    /* 0604054C clears the selected option and the sprite priority. */
    initial_store_word(staged + 0x82d2c, 0);
    staged[0x9617d] = 0;
    staged[0x961a4] |= 0x20U;
    if (!nexus_v1_title_sound_queue_append(dm, dm_size, staged, ram_size,
            1, 0x85, 0x10104, 31, 1, &slot)) goto failed;
    initial_store_long(staged + 0x82d18, 9);
    initial_store_long(staged + 0x82d14, 0);
    initial_store_long(staged + 0x7981c, (uint32_t)initial_long(staged + 0x79818));
    initial_store_long(staged + 0x79818, 19);
    event = (Nexus_V1_TitleState0Event){0x06034ebaU,
        initial_long(staged + 0x7985c) ? 0x0604b31cU : 0x0604b37cU, 0, 0, 1};
    if (!call || !call(context, &event, staged, ram_size)) goto failed;
    initial_store_long(staged + 0x82d28, 0);
    memcpy(ram, staged, ram_size);
    free(staged);
    *processed = 1;
    return 1;
failed:
    free(staged);
    return 0;
}

int nexus_v1_title_state11_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed,
    Nexus_V1_TitleState0ApplyCall call, void *context)
{
    uint8_t *staged;
    uint32_t timer;
    int slot, found;
    Nexus_V1_TitleState0Event event = {0};
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (initial_long(ram + 0x82d18) != 11) { *processed = 0; return 1; }
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    timer = (uint32_t)initial_long(staged + 0x82d28);
    if (timer) {
        --timer;
        initial_store_long(staged + 0x82d28, timer);
        if (timer) goto publish;
        /* 06085B04(4,4) sets the low byte of sprite priority word two. */
        staged[0x9617d] = 4;
        staged[0x961a4] |= 0x20U;
        if (!nexus_v1_title_sound_queue_append(dm, dm_size, staged, ram_size,
                1, 0x85, 0x10104, 31, 1, &slot) ||
            !nexus_v1_title_sound_queue_append(dm, dm_size, staged, ram_size,
                1, 0x83, 7, 2, 2, &slot)) goto failed;
    } else {
        if (!nexus_v1_title_sound_queue_contains(dm, dm_size, staged, ram_size, 1, 0x85, &found))
            goto failed;
        if (!found) {
            /* 06024B44(18) records the previous queue command and
             * selects the source record for the subsequent renderer call. */
            initial_store_long(staged + 0x82d18, 4);
            initial_store_long(staged + 0x82d24, 0);
            initial_store_long(staged + 0x7981c, (uint32_t)initial_long(staged + 0x79818));
            initial_store_long(staged + 0x79818, 18);
            event = (Nexus_V1_TitleState0Event){0x06034ebaU,
                initial_long(staged + 0x7985c) ? 0x0604b31cU : 0x0604b37cU, 0, 0, 1};
            if (!call || !call(context, &event, staged, ram_size) ||
                initial_long(staged + 0x4be24)) goto failed;
            /* The following 06024226 call leaves one pending queue item. */
            initial_store_long(staged + 0x79810, 0);
            initial_store_long(staged + 0x79814, 0);
            initial_store_long(staged + 0x7983c, 1);
        }
    }
publish:
    memcpy(ram, staged, ram_size);
    free(staged);
    *processed = 1;
    return 1;
failed:
    free(staged);
    return 0;
}

int nexus_v1_title_initial_vram_descriptor(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    uint8_t *record;
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 0602273E writes the NBG0 rectangle and selects it at 060795B0. */
    record = ram + 0x7965c;
    initial_store_long(record, 0x25e00000u);
    initial_store_long(record + 4, 512);
    initial_store_long(record + 8, 320);
    initial_store_long(record + 12, 224);
    initial_store_word(record + 16, 0);
    initial_store_word(record + 18, 0);
    initial_store_long(ram + 0x795b0, 0x0607965cu);
    return 1;
}

int nexus_v1_title_initial_vram_clear(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint8_t *vram, size_t vram_size)
{
    uint32_t pointer, base, stride, width, rows;
    int32_t x, y;
    int64_t start, end;
    const uint8_t *record;
    if (!verified || ram_size != 0x100000U || vram_size != 0x80000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, vram, vram_size) ||
        !initial_separate(ram, ram_size, vram, vram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    pointer = (uint32_t)initial_long(ram + 0x795b0);
    if ((pointer & 3U) || pointer < 0x06000000U || pointer > 0x060fffe8U) return 0;
    record = ram + (pointer - 0x06000000U);
    base = (uint32_t)initial_long(record);
    stride = (uint32_t)initial_long(record + 4);
    width = (uint32_t)initial_long(record + 8);
    rows = (uint32_t)initial_long(record + 12);
    x = (int16_t)(((unsigned)record[16] << 8) | record[17]);
    y = (int16_t)(((unsigned)record[18] << 8) | record[19]);
    if (base < 0x25e00000U || base >= 0x25e80000U || (base & 3U) ||
        !width || (width & 3U) || (stride & 3U) || width > stride ||
        stride > 0x80000U || rows > 511U) return 0;
    start = (int64_t)(base - 0x25e00000U) + x + (int64_t)y * stride;
    end = start + (int64_t)rows * stride + width;
    if (start < 0 || (start & 3) || end > 0x80000) return 0;
    /* 06023080 clears width bytes for each row, including the final row.
     * The source advances by the full stride between rows. */
    for (uint32_t row = 0; row <= rows; ++row)
        memset(vram + (size_t)start + (size_t)row * stride, 0, width);
    return 1;
}

int nexus_v1_title_initial_titl_load(const uint8_t *dm, size_t dm_size,
    const uint8_t *title_bin, size_t title_size, const uint8_t *ram, size_t ram_size,
    int verified, uint8_t *vram, size_t vram_size)
{
    uint32_t pointer;
    int32_t x, y;
    int64_t column, row;
    const uint8_t *record;
    if (!verified || ram_size != 0x100000U || vram_size != 0x80000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, vram, vram_size) ||
        !initial_separate(ram, ram_size, vram, vram_size) ||
        !initial_separate(title_bin, title_size, vram, vram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    pointer = (uint32_t)initial_long(ram + 0x795b0);
    if ((pointer & 3U) || pointer < 0x06000000U || pointer > 0x060fffe8U) return 0;
    record = ram + (pointer - 0x06000000U);
    /* 0603F644 supplies eight for both coordinates to 06022898.
     * The preceding allocator return is overwritten. */
    if ((uint32_t)initial_long(record) != 0x25e00000U ||
        (uint32_t)initial_long(record + 4) != 512U) return 0;
    x = (int16_t)(((unsigned)record[16] << 8) | record[17]);
    y = (int16_t)(((unsigned)record[18] << 8) | record[19]);
    column = 8 + (int64_t)x;
    row = 8 + (int64_t)y;
    if (column < 0 || column > 512 - 304 || row < 0 || row > 256 - 104) return 0;
    return nexus_v1_title_nbg0_copy_titl(title_bin, title_size, 0,
        (unsigned)column, (unsigned)row, vram, vram_size);
}

int nexus_v1_title_outer_prelude_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks,
    int probe_result, Nexus_V1_TitleState0ApplyCall call, void *context,
    int *triggered)
{
    uint8_t *staged;
    uint32_t elapsed;
    int trigger = 0, ok = 0;
    Nexus_V1_TitleState0Event event = {0};
    if (!verified || !triggered || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)triggered, sizeof(*triggered)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)triggered, sizeof(*triggered)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* With no service call or threshold event, the only source write is
     * the elapsed word. No callback can fail or change the staged state. */
    elapsed = (uint32_t)initial_long(ram + 0x82d58) + ticks;
    if (!initial_long(ram + 0x80c8c) &&
        !(elapsed <= INT32_MAX && elapsed >= 0x528U &&
          !initial_long(ram + 0x82d54))) {
        initial_store_long(ram + 0x82d58, elapsed);
        *triggered = 0;
        return 1;
    }
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    if (initial_long(staged + 0x80c8c)) {
        event.call = 0x06027d0aU;
        if (!call || !call(context, &event, staged, ram_size)) goto done;
    }
    elapsed = (uint32_t)initial_long(staged + 0x82d58) + ticks;
    initial_store_long(staged + 0x82d58, elapsed);
    /* 06040180 uses signed comparison after the wrapping long addition. */
    if (elapsed <= INT32_MAX && elapsed >= 0x528U &&
        !initial_long(staged + 0x82d54)) {
        event = (Nexus_V1_TitleState0Event){0x0601ec24U,0,0,0,0};
        if (!call || !call(context, &event, staged, ram_size)) goto done;
        if (probe_result) {
            event = (Nexus_V1_TitleState0Event){0x0601ebceU,0,0,0,0};
            if (!call(context, &event, staged, ram_size)) goto done;
        }
        initial_store_long(staged + 0x82d54, 1);
        trigger = 1;
    }
    memcpy(ram, staged, ram_size);
    *triggered = trigger;
    ok = 1;
done:
    free(staged);
    return ok;
}

static const Nexus_V1_TitleState0Event title_state0_events[] = {
    {0x06024248,0,0,0,0}, {0x06023080,0,0,0,0}, {0x0603f644,0,0,0,0},
    {0x0603f690,32,39,0,3}, {0x06038d60,1,2,0,3},
    {0x06038794,0,0,0,1}, {0x06038794,1,0,0,1},
    {0x06038b30,0,0x18200,0x18200,7}, {0x06085e94,0x104,31,0,3}
};

static void title_state0_prefix(uint8_t *ram)
{
    initial_store_word(ram + 0x82d30, 0);
    initial_store_long(ram + 0x82d28, 0);
    initial_store_long(ram + 0x82d24, 0);
    initial_store_long(ram + 0x6460c, 0);
    initial_store_word(ram + 0x82d20, 1);
}

static void title_state0_scene(uint8_t *ram)
{
    initial_store_long(ram + 0x82d18, 1);
    initial_store_long(ram + 0x82d0c, 0);
    initial_store_word(ram + 0x82d10, 0);
    initial_store_word(ram + 0x82d12, 1);
    initial_store_long(ram + 0x82d60, 0x1a00);
    initial_store_long(ram + 0x82d38, 0x18200);
}

int nexus_v1_title_state0_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, Nexus_V1_TitleState0Plan *plan)
{
    Nexus_V1_TitleState0Plan result = {0};
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)plan, sizeof(*plan)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)plan, sizeof(*plan)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (!initial_long(ram + 0x82d18)) {
        /* 060402C6..0604032E. R13 is zero and R9 is one on this
         * branch. The caller must execute the external calls before commit. */
        title_state0_prefix(ram);
        initial_store_long(ram + 0x49b58, 0);
        title_state0_scene(ram);
        initial_store_long(ram + 0x82d14, 0);
        memcpy(result.events, title_state0_events, sizeof(title_state0_events));
        result.count = sizeof(title_state0_events) / sizeof(title_state0_events[0]);
        result.processed = 1;
    }
    *plan = result;
    return 1;
}

int nexus_v1_title_state0_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified,
    Nexus_V1_TitleState0ApplyCall call, void *context, int *processed)
{
    uint8_t *staged;
    int ok = 0;
    if (!verified || !call || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (initial_long(ram + 0x82d18)) {
        *processed = 0;
        return 1;
    }
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    title_state0_prefix(staged);
    for (size_t i = 0; i < sizeof(title_state0_events) / sizeof(title_state0_events[0]); ++i) {
        if (i == 3) initial_store_long(staged + 0x49b58, 0);
        if (i == 7) title_state0_scene(staged);
        if (!call(context, &title_state0_events[i], staged, ram_size)) goto done;
    }
    initial_store_long(staged + 0x82d14, 0);
    memcpy(ram, staged, ram_size);
    *processed = 1;
    ok = 1;
done:
    free(staged);
    return ok;
}

static void title_state2_event(Nexus_V1_TitleState2Plan *plan,
    Nexus_V1_TitleState2Call call, uint32_t r4, uint32_t r5)
{
    plan->events[plan->count++] = (Nexus_V1_TitleState2Event){call, r4, r5};
}

int nexus_v1_title_state2_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks, uint32_t mask,
    Nexus_V1_TitleState2Plan *plan)
{
    Nexus_V1_TitleState2Plan result = {0};
    uint32_t remaining, counter;
    uint16_t word;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)plan, sizeof(*plan)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)plan, sizeof(*plan)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if ((uint32_t)initial_long(ram + 0x82d18) == 2U) {
        result.processed = 1;
        remaining = (uint32_t)initial_long(ram + 0x82d64) - ticks;
        initial_store_long(ram + 0x82d64, remaining);
        /* CMP/PL tests the signed result of the wrapping subtraction. */
        if (!remaining || remaining > INT32_MAX) {
            counter = (uint32_t)initial_long(ram + 0x82d28);
            word = (uint16_t)(((unsigned)ram[0x82d2e] << 8) | ram[0x82d2f]);
            if (mask & counter) {
                initial_store_long(ram + 0x82d64, 30);
                if (word == 4U) {
                    title_state2_event(&result, NEXUS_V1_TITLE_STATE2_FADE, 4, 8);
                    initial_store_long(ram + 0x82d18, 3);
                } else {
                    title_state2_event(&result, NEXUS_V1_TITLE_STATE2_RESET_SPRITE_PRIORITIES, 0, 0);
                    title_state2_event(&result, NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL, 0, 0);
                    title_state2_event(&result, NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL, 1, 0);
                    initial_store_long(ram + 0x82d28, counter ^ mask);
                }
            } else {
                title_state2_event(&result, NEXUS_V1_TITLE_STATE2_FADE, 3, 32);
                title_state2_event(&result, NEXUS_V1_TITLE_STATE2_CLEAR_SPRITE_PRIORITIES, 0, 0);
                title_state2_event(&result, NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL, 0, 0);
                title_state2_event(&result, NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL, 1, 0);
                word = (uint16_t)(word + 1U);
                initial_store_word(ram + 0x82d2e, word);
                title_state2_event(&result, NEXUS_V1_TITLE_STATE2_MAP_UPLOAD,
                    word < 0x8000U ? word : (uint32_t)word | 0xffff0000U, 0);
                initial_store_long(ram + 0x82d64, 10);
                initial_store_long(ram + 0x82d28, counter ^ mask);
            }
        }
    }
    *plan = result;
    return 1;
}

int nexus_v1_title_state2_sprite_priorities(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, Nexus_V1_TitleState2Call call)
{
    static const uint8_t reset[8] = {1, 2, 3, 0, 5, 4, 7, 6};
    if (!verified || ram_size != 0x100000U ||
        (call != NEXUS_V1_TITLE_STATE2_RESET_SPRITE_PRIORITIES &&
         call != NEXUS_V1_TITLE_STATE2_CLEAR_SPRITE_PRIORITIES) ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    for (size_t i = 0; i < 8; ++i) {
        uint8_t priority = call == NEXUS_V1_TITLE_STATE2_RESET_SPRITE_PRIORITIES ?
            reset[i] : 0;
        ram[0x96174 + i] = (uint8_t)((ram[0x96174 + i] & 0xf0U) | priority);
    }
    ram[0x961a4] |= 0x40U;
    return 1;
}

int nexus_v1_title_state2_fade(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t mode, uint32_t duration)
{
    if (!verified || ram_size != 0x100000U ||
        !((mode == 1U && (duration == 2U || duration == 4U)) ||
          (mode == 2U && duration == 8U) ||
          (mode == 3U && (duration == 32U || duration == 4U)) ||
          (mode == 4U && duration == 8U)) ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 06038D60 initializes the descriptor, sets color offset A and advances
     * the first component after the signed division. These source paths
     * are checked by the SH instruction harness. */
    initial_store_word(ram + 0x80af0, (uint16_t)(mode == 1U ? 0xff00U | duration :
        mode == 2U ? 0xfff9U : mode == 3U ? (duration == 32U ? 224 : 252) : 7));
    initial_store_word(ram + 0x80af2, (uint16_t)(mode == 2U ? 0xff01U : mode == 4U ? 255 : 0));
    initial_store_word(ram + 0x80af4, (uint16_t)(mode == 1U ? (int)duration :
        mode == 2U || mode == 3U ? -(int)duration : 8));
    initial_store_word(ram + 0x80af6, (uint16_t)mode);
    ram[0x96193] |= 0x47U;
    ram[0x96195] &= 0xf8U;
    for (size_t i = 0; i < 3; ++i)
        initial_store_word(ram + 0x96196 + i * 2, (uint16_t)(mode == 1U ? 0xff01U :
            mode == 3U ? 255 : 0));
    ram[0x961a4] |= 4U;
    return 1;
}

int nexus_v1_title_sprite_tick(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* Validate every frame that will be copied before changing any descriptor. */
    for (size_t i = 0; i < 4; ++i) {
        const uint8_t *d = ram + 0x82694 + 12*i;
        uint32_t src, dst;
        if (!d[0] || d[2] != 0 || d[3] != 1) continue;
        src = (uint32_t)initial_long(d + 4);
        dst = (uint32_t)initial_long(d + 8);
        if ((src & 1U) || (dst & 1U) || src < 0x06000000U ||
            dst < 0x06000000U || src > 0x060ffff8U || dst > 0x060ffff8U ||
            (src < 0x060826c4U && src + 8U > 0x06082694U) ||
            (dst < 0x060826c4U && dst + 8U > 0x06082694U)) return 0;
    }
    for (size_t i = 0; i < 4; ++i) {
        uint8_t *d = ram + 0x82694 + 12*i;
        uint16_t count;
        uint32_t src, dst;
        unsigned index;
        if (!d[0]) continue;
        count = (uint16_t)((((unsigned)d[2] << 8) | d[3]) - 1U);
        initial_store_word(d + 2, count);
        if (count) continue;
        src = (uint32_t)initial_long(d + 4) - 0x06000000U;
        dst = (uint32_t)initial_long(d + 8) - 0x06000000U;
        for (size_t j = 0; j < 8; j += 2) {
            uint8_t a = ram[src + j], b = ram[src + j + 1];
            ram[dst + j] = a;
            ram[dst + j + 1] = b;
        }
        initial_store_long(d + 4, 0x06000000U + src + 8U);
        initial_store_word(d + 2, 3);
        index = (d[1] + 4U) & 255U;
        d[1] = (uint8_t)index;
        if (index > 75U && index < 128U) d[0] = 0;
    }
    return 1;
}

int nexus_v1_title_fade_advance(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    unsigned current, goal, step, mode, next;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size) ||
        initial_long(ram + 0x80c6c) || initial_long(ram + 0x80c5c)) return 0;
    current = ((unsigned)ram[0x80af0] << 8) | ram[0x80af1];
    goal = ((unsigned)ram[0x80af2] << 8) | ram[0x80af3];
    step = ((unsigned)ram[0x80af4] << 8) | ram[0x80af5];
    mode = ((unsigned)ram[0x80af6] << 8) | ram[0x80af7];
    if (mode == 1U && goal == 0U && step == 2U &&
        current >= 0xff02U && current <= 0xfffeU && current % 2U == 0U)
        next = (current + 2U) & 0xffffU;
    else if (mode == 1U && goal == 0U && step == 4U &&
             current >= 0xff04U && current <= 0xfffcU && current % 4U == 0U)
        next = (current + 4U) & 0xffffU;
    else if (mode == 2U && goal == 0xff01U && step == 0xfff8U &&
             current >= 0xff09U && current <= 0xfff9U && current % 8U == 1U)
        next = current - 8U;
    else if (mode == 3U && goal == 0U && step == 0xfffcU &&
        current >= 4U && current <= 252U && current % 4U == 0U)
        next = current - 4U;
    else if (mode == 3U && goal == 0U && step == 0xffe0U &&
        current >= 32U && current <= 224U && current % 32U == 0U)
        next = current - 32U;
    else if (mode == 4U && goal == 255U && step == 8U &&
             current >= 7U && current <= 247U && current % 8U == 7U)
        next = current + 8U;
    else return 0;
    initial_store_word(ram + 0x80af0, (uint16_t)next);
    ram[0x96193] |= 0x47U;
    ram[0x96195] &= 0xf8U;
    for (size_t i = 0; i < 3; ++i)
        initial_store_word(ram + 0x96196 + i * 2, (uint16_t)next);
    ram[0x961a4] |= 4U;
    if (next == goal) initial_store_word(ram + 0x80af6, 0);
    return 1;
}

int nexus_v1_title_state2_normal_display(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, Nexus_V1_TitleState2Call call,
    unsigned layer)
{
    /* The live title configurations checked against 060846F2. */
    static const uint8_t configs[3][32] = {
        {[1]=1,[5]=1,[6]=1,[12]=0x25,[13]=0xe0,[16]=0x25,[17]=0xe0,
         [20]=0x25,[21]=0xe0,[24]=0x25,[25]=0xe0},
        {[5]=1,[12]=0x25,[13]=0xe5,[14]=0xc0,[16]=0x25,[17]=0xe5,[18]=0xc0,
         [20]=0x25,[21]=0xe5,[22]=0xc0,[24]=0x25,[25]=0xe5,[26]=0xc0},
        {[5]=1,[12]=0x25,[13]=0xe6,[16]=0x25,[17]=0xe6,
         [20]=0x25,[21]=0xe6,[24]=0x25,[25]=0xe6}
    };
    uint8_t *config;
    uint8_t map_registers[0x120] = {0};
    uint32_t priority;
    int enabled;
    if (!verified || ram_size != 0x100000U || layer > 2U ||
        (call != NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL &&
         call != NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL) ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    config = ram + 0x80af8 + layer * 0x4c;
    priority = (uint32_t)initial_long(ram + 0x4b94c + layer * 4);
    /* NBG1 changes from the platform's 8bpp format to the title's
     * 4bpp tile format. Both descriptors occur in the retail title path. */
    if ((layer == 1U
            ? (config[5] > 1U || memcmp(config + 1, configs[layer] + 1, 4) ||
               memcmp(config + 6, configs[layer] + 6, 26))
            : memcmp(config + 1, configs[layer] + 1, 31)) ||
        ram[0x96148] || ram[0x96149] || priority > 7U) return 0;
    memcpy(map_registers + 0x28, ram + 0x952a0, 0x28);
    if (layer == 0U) {
        if (!nexus_v1_vdp2_normal_format_0(ram, ram_size, verified,
                map_registers, sizeof(map_registers))) return 0;
    } else if (layer == 1U) {
        if (!nexus_v1_vdp2_normal_format_1(ram, ram_size, verified,
                map_registers, sizeof(map_registers))) return 0;
    } else if (!nexus_v1_vdp2_normal_format_2(ram, ram_size, verified,
                   map_registers, sizeof(map_registers))) return 0;
    if (layer < 2U) {
        if (!nexus_v1_vdp2_normal_maps(ram, ram_size, verified,
                layer, map_registers, sizeof(map_registers))) return 0;
    }
    enabled = call == NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL;
    /* 06084E16 divides by the selected VRAM bank. Bank zero records
     * the retail arithmetic diagnostic in 06082EA8. */
    if (config[6] == 1U) initial_store_long(ram + 0x82ea8, 0x44eU);
    config[0] = (uint8_t)enabled;
    if (enabled) ram[0x95299] |= (uint8_t)(1U << layer);
    else ram[0x95299] &= (uint8_t)~(1U << layer);
    /* Publish the selected format and map fields to the register shadow. */
    memcpy(ram + 0x952a0, map_registers + 0x28, 0x28);
    /* 06085B04 selects the normal-background priority byte. */
    if (!nexus_v1_vdp2_scene_priority(ram, ram_size, verified, 4U << layer,
                                      (uint8_t)(enabled ? priority : 0))) return 0;
    if (layer == 0U && !ram[0x97404] && !ram[0x97405])
        initial_store_word(ram + 0x97404, 1);
    return 1;
}

int nexus_v1_title_state3_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, Nexus_V1_TitleState3Plan *plan)
{
    static const Nexus_V1_TitleState3Event calls[] = {
        {0x0603f690,32,31,0}, {0x060388cc,0,0,0},
        {0x06038794,0,0,0}, {0x060387f4,1,0,0},
        {0x06038b30,0,0x10000,0x10000}, {0x06038910,0,0,0},
        {0x060380bc,1,0,0}, {0x06085e94,0x104,0,0},
        {0x0602da98,0xffffff85U,0,0}, {0x06038d60,3,4,0}
    };
    Nexus_V1_TitleState3Plan result = {0};
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)plan, sizeof(*plan)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)plan, sizeof(*plan)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (initial_long(ram + 0x82d18) == 3) {
        result.processed = 1;
        if (!ram[0x80af6] && !ram[0x80af7]) {
            /* The terminated retail region table at 0604BC30. */
            for (size_t i = 0; i < 3; ++i) {
                const uint8_t *p = dm + 0x3bc30 + i * 8;
                unsigned id = ((unsigned)p[0] << 8) | p[1];
                unsigned x = ((unsigned)p[2] << 8) | p[3];
                unsigned y = ((unsigned)p[4] << 8) | p[5];
                result.events[result.count++] = (Nexus_V1_TitleState3Event){
                    0x5449544cU, id, x, y};
            }
            memcpy(result.events + result.count, calls, sizeof(calls));
            result.count += sizeof(calls) / sizeof(calls[0]);
            initial_store_long(ram + 0x82d18, 12);
            initial_store_long(ram + 0x82d24, 0);
        }
    }
    *plan = result;
    return 1;
}

int nexus_v1_title_state3_sound(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *slot)
{
    static const uint8_t message[8] = {0,0,3,0x33,32,31,0xff,0xff};
    int index = -1;
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)slot, sizeof(*slot)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)slot, sizeof(*slot)) ||
        !initial_dm_verified(dm, dm_size) ||
        (uint32_t)initial_long(ram + 0x4a5dc) != 0x06020c78U ||
        memcmp(ram + 0x3f690, dm + 0x2f690, 0x22) ||
        memcmp(ram + 0x2075c, dm + 0x1075c, 0x14) ||
        memcmp(ram + 0x20c78, dm + 0x10c78, 0x24)) return 0;
    /* 0603F690 fills the command descriptor. 06020C78 then builds
     * an eight-byte message and 0601FB3A takes the first free queue slot. */
    initial_store_long(ram + 0x82d3c, 32);
    initial_store_long(ram + 0x82d40, 31);
    initial_store_long(ram + 0x82d44, UINT32_MAX);
    initial_store_long(ram + 0x82d48, UINT32_MAX);
    initial_store_long(ram + 0x82d4c, 0);
    initial_store_long(ram + 0x82d50, 0);
    for (unsigned i = 0; i < 64; ++i) {
        uint8_t *entry = ram + 0x792ec + i * 8u;
        if (entry[0] == 0xffU && entry[1] == 0xffU) {
            memcpy(entry, message, sizeof(message));
            index = (int)i;
            break;
        }
    }
    *slot = index;
    return 1;
}

int nexus_v1_title_state4_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks, int *processed)
{
    uint32_t timer;
    int active;
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    active = initial_long(ram + 0x82d18) == 4;
    if (active) {
        timer = (uint32_t)initial_long(ram + 0x82d24) + ticks;
        initial_store_long(ram + 0x82d24, timer);
        if (timer < 0x80000000U && timer > 1800U)
            initial_store_long(ram + 0x64634, 8);
    }
    *processed = active;
    return 1;
}

int nexus_v1_title_state5_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed,
    Nexus_V1_TitleState0ApplyCall call, void *context)
{
    uint8_t *staged;
    Nexus_V1_TitleState0Event event;
    static const Nexus_V1_TitleState0Event effects[] = {
        {0x060289dcU, 0, 0, 0, 0}, {0x06027342U, 0, 0, 0, 0}
    };
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (initial_long(ram + 0x82d18) != 5) { *processed = 0; return 1; }
    if (ram[0x80af6] || ram[0x80af7]) { *processed = 1; return 1; }
    if (!call) return 0;
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    for (size_t i = 0; i < sizeof(effects) / sizeof(effects[0]); ++i) {
        event = effects[i];
        if (!call(context, &event, staged, ram_size)) goto failed;
    }
    initial_store_long(staged + 0x82d18, 6);
    if (initial_long(staged + 0x4be24)) goto failed;
    /* 06024226 schedules one pending item before the disabled
     * sound service returns. */
    initial_store_long(staged + 0x79810, 0);
    initial_store_long(staged + 0x79814, 0);
    initial_store_long(staged + 0x7983c, 1);
    if (!nexus_v1_title_state2_sprite_priorities(dm, dm_size, staged,
            ram_size, 1, NEXUS_V1_TITLE_STATE2_RESET_SPRITE_PRIORITIES)) goto failed;
    for (unsigned layer = 0; layer < 3; ++layer)
        if (!nexus_v1_title_state2_normal_display(dm, dm_size, staged, ram_size, 1,
                NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL, layer)) goto failed;
    if (!nexus_v1_title_state2_fade(dm, dm_size, staged, ram_size, 1, 1, 4))
        goto failed;
    /* The source tail call 06028692 records the new sound address. */
    initial_store_long(staged + 0x798e0, 0x00a304a7U);
    memcpy(ram, staged, ram_size);
    free(staged);
    *processed = 1;
    return 1;
failed:
    free(staged);
    return 0;
}

int nexus_v1_title_state6_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed)
{
    uint8_t *staged;
    int32_t count;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (initial_long(ram + 0x82d18) != 6) { *processed = 0; return 1; }
    count = initial_long(ram + 0x7987c);
    if (count < 2 || ram[0x80af6] || ram[0x80af7]) { *processed = 1; return 1; }
    if (initial_long(ram + 0x4be24)) return 0;
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    if (!nexus_v1_title_event_queue_reset(dm, dm_size, staged, ram_size, 1)) goto failed;
    /* 06038C8E(0) clears the transition-active word. */
    initial_store_long(staged + 0x80c6c, 0);
    initial_store_long(staged + 0x82d18, 7);
    initial_store_long(staged + 0x49b58, 0);
    if (!nexus_v1_title_state2_fade(dm, dm_size, staged, ram_size, 1, 2, 8))
        goto failed;
    memcpy(ram, staged, ram_size);
    free(staged);
    *processed = 1;
    return 1;
failed:
    free(staged);
    return 0;
}

int nexus_v1_title_state7_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed)
{
    uint8_t *staged, packet[8];
    int ok = 0;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)processed, sizeof(*processed)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (initial_long(ram + 0x82d18) != 7) { *processed = 0; return 1; }
    if (ram[0x80af6] || ram[0x80af7]) { *processed = 1; return 1; }
    if ((uint32_t)initial_long(ram + 0x4a5dc) != 0x06020c78U ||
        memcmp(ram + 0x3f690, dm + 0x2f690, 0x22) ||
        memcmp(ram + 0x2075c, dm + 0x1075c, 0x14) ||
        memcmp(ram + 0x20c78, dm + 0x10c78, 0x24)) return 0;
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    initial_store_long(staged + 0x6460c, 0);
    initial_store_long(staged + 0x82d18, 0);
    if (!nexus_v1_title_initial_sound_record(dm, dm_size, staged, ram_size, 1, 32, 39) ||
        !nexus_v1_title_initial_sound_packet(dm, dm_size, staged, ram_size, 1,
            packet, sizeof(packet))) goto done;
    /* 0601FB3A copies the packet to the first free FFFF entry.
     * A full queue requires the source error-reporting operation. */
    for (size_t i = 0; i < 64; ++i) {
        uint8_t *entry = staged + 0x792ec + i * 8;
        if (entry[0] != 0xffU || entry[1] != 0xffU) continue;
        memcpy(entry, packet, sizeof(packet));
        memcpy(ram, staged, ram_size);
        *processed = 1;
        ok = 1;
        break;
    }
done:
    free(staged);
    return ok;
}

int nexus_v1_title_state12_local_effect(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t call, uint32_t argument)
{
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (call == 0x06024b44U && argument == 18U && !initial_long(ram + 0x7985c)) {
        /* 06024B44 retains the previous selection before storing 18.
         * The renderer branch is inactive when 0607985C is zero. */
        memcpy(ram + 0x7981c, ram + 0x79818, 4);
        initial_store_long(ram + 0x79818, 18);
    } else if (call == 0x06024226U && !argument && !initial_long(ram + 0x4be24)) {
        /* 06024226 initializes the queue and calls the disabled sound service. */
        initial_store_long(ram + 0x79810, 0);
        initial_store_long(ram + 0x79814, 0);
        initial_store_long(ram + 0x7983c, 1);
    } else return 0;
    return 1;
}

int nexus_v1_title_state12_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks,
    uint16_t buttons, int probe_result, Nexus_V1_TitleState12Plan *plan)
{
    Nexus_V1_TitleState12Plan result = {0};
    uint32_t timer;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)plan, sizeof(*plan)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)plan, sizeof(*plan)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    if (initial_long(ram + 0x82d18) == 12) {
        result.processed = 1;
        timer = (uint32_t)initial_long(ram + 0x82d24) + ticks;
        initial_store_long(ram + 0x82d24, timer);
        /* SH-2 cmp/gt compares signed longwords. */
        if (timer < 0x80000000U && timer > 1800U) {
            initial_store_long(ram + 0x64634, 8);
        } else if (buttons & 0x0800U) {
            initial_store_long(ram + 0x82d18, 4);
            if (!initial_long(ram + 0x82d54)) {
                result.events[result.count++] = (Nexus_V1_TitleState12Event){0x0601ec24, 0};
                if (probe_result)
                    result.events[result.count++] = (Nexus_V1_TitleState12Event){0x0601ebce, 0};
                initial_store_long(ram + 0x82d54, 0);
            }
            result.events[result.count++] = (Nexus_V1_TitleState12Event){0x06024b44, 18};
            result.events[result.count++] = (Nexus_V1_TitleState12Event){0x06024226, 0};
        }
    }
    *plan = result;
    return 1;
}

int nexus_v1_title_mapd_load_transfer_table(const uint8_t *mapd, size_t mapd_size,
    uint8_t *ram, size_t ram_size, uint32_t record_address)
{
    const size_t record_size = 0x8c74u, table_offset = 0x28u;
    uint64_t hash = UINT64_C(1469598103934665603);
    size_t offset;
    uint32_t relative[5];
    if (mapd_size < record_size || ram_size != 0x100000u ||
        !initial_separate(mapd, record_size, ram, ram_size) ||
        (record_address & 3u) || record_address < 0x06000000u ||
        record_address > 0x06100000u - record_size) return 0;
    offset = record_address - 0x06000000u;
    if (offset < 0x82d0cu && offset + record_size > 0x82d08u) return 0;
    for (size_t i = 0; i < record_size; ++i) {
        hash ^= mapd[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x480274ce59a8c684)) return 0;
    /* MAPD stores offsets relative to the map table itself. Each
     * destination begins with the retail 64 by 28 word dimensions. */
    for (size_t i = 0; i < 5; ++i) {
        relative[i] = (uint32_t)initial_long(mapd + table_offset + i * 4);
        if (relative[i] > record_size - table_offset - 4u ||
            memcmp(mapd + table_offset + relative[i], "\x00\x40\x00\x1c", 4))
            return 0;
    }
    memcpy(ram + offset, mapd, record_size);
    for (size_t i = 0; i < 5; ++i)
        initial_store_long(ram + offset + table_offset + i * 4,
            record_address + (uint32_t)table_offset + relative[i]);
    initial_store_long(ram + 0x82d08u, record_address + (uint32_t)table_offset);
    return 1;
}

int nexus_v1_title_map_transfer(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, int32_t command,
    Nexus_V1_TitleMapTransfer *transfer)
{
    uint32_t table, source, offset;
    Nexus_V1_TitleMapTransfer result;
    if (!verified || ram_size != 0x100000U || command < 0 || command > 4 ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)transfer, sizeof(*transfer)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)transfer, sizeof(*transfer)) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 0603F5EE indexes the loaded table, reads two word dimensions and
     * transfers their product in longwords to the VDP2 NBG1 map. */
    table = (uint32_t)initial_long(ram + 0x82d08);
    if ((table & 3U) || table < 0x06000000U || table > 0x060fffecU) return 0;
    source = (uint32_t)initial_long(ram + (table - 0x06000000U) + (unsigned)command * 4U);
    if ((source & 3U) || source < 0x06000000U || source > 0x060fe3fcU) return 0;
    offset = source - 0x06000000U;
    if (ram[offset] != 0 || ram[offset + 1] != 64 ||
        ram[offset + 2] != 0 || ram[offset + 3] != 28) return 0;
    result.bytes = ram + offset + 4U;
    result.size = 0x1c00U;
    result.destination = 0x25e5c000U;
    *transfer = result;
    return 1;
}

int nexus_v1_title_state2_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks, uint32_t mask,
    Nexus_V1_TitleState2Result *result)
{
    Nexus_V1_TitleState2Plan plan;
    Nexus_V1_TitleState2Result output = {0};
    uint8_t *staged;
    int ok = 0;
    if (!verified || ram_size != 0x100000U ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)result, sizeof(*result)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)result, sizeof(*result))) return 0;
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    if (!nexus_v1_title_state2_step(dm, dm_size, staged, ram_size, verified,
            ticks, mask, &plan)) goto done;
    output.processed = plan.processed;
    for (size_t i = 0; i < plan.count; ++i) {
        const Nexus_V1_TitleState2Event *event = &plan.events[i];
        switch (event->call) {
        case NEXUS_V1_TITLE_STATE2_FADE:
            if (!nexus_v1_title_state2_fade(dm, dm_size, staged, ram_size,
                    verified, event->r4, event->r5)) goto done;
            break;
        case NEXUS_V1_TITLE_STATE2_RESET_SPRITE_PRIORITIES:
        case NEXUS_V1_TITLE_STATE2_CLEAR_SPRITE_PRIORITIES:
            if (!nexus_v1_title_state2_sprite_priorities(dm, dm_size, staged,
                    ram_size, verified, event->call)) goto done;
            break;
        case NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL:
        case NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL:
            if (!nexus_v1_title_state2_normal_display(dm, dm_size, staged,
                    ram_size, verified, event->call, event->r4)) goto done;
            break;
        case NEXUS_V1_TITLE_STATE2_MAP_UPLOAD:
            if (output.map_pending || event->r5) goto done;
            output.map_pending = 1;
            output.map_index = event->r4 <= INT32_MAX ? (int32_t)event->r4 :
                -1 - (int32_t)(UINT32_MAX - event->r4);
            break;
        default:
            goto done;
        }
    }
    memcpy(ram, staged, ram_size);
    *result = output;
    ok = 1;
done:
    free(staged);
    return ok;
}

int nexus_v1_title_scene_initial_constants(const uint8_t *dm, size_t size,
    Nexus_V1_TitleSceneInitialConstants *output)
{
    Nexus_V1_TitleSceneInitialConstants result;
    int32_t b[4];
    if (!output || !initial_dm_verified(dm, size)) return 0;
    /* DM.BIN is loaded at 06010000. 06010fb8 reads the clip rectangle
     * at 06097450. 0608a2b2 supplies 06097440 to the light transform.
     * 0608f2d8 reads the depth-shading literal at 0608f450. */
    for (size_t i = 0; i < 4; ++i) {
        b[i] = initial_long(dm + 0x87450 + i*4);
        if (b[i] < INT16_MIN || b[i] > INT16_MAX) return 0;
    }
    result.bounds = (Nexus_V1_SceneClipBounds){
        (int16_t)b[0], (int16_t)b[1], (int16_t)b[2], (int16_t)b[3]};
    for (size_t i = 0; i < 3; ++i)
        result.light_vector[i] = initial_long(dm + 0x87440 + i*4);
    result.depth_bias = initial_long(dm + 0x7f450);
    *output = result;
    return 1;
}

int nexus_v1_title_initial_dispatch(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t entry_state)
{
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size) ||
        memcmp(ram + 0x11000, dm + 0x1000, 12)) return 0;
    /* 06011000..0601100A sets both flags. The caller supplies the
     * loader's state read at 0601100E. */
    initial_store_long(ram + 0x4be28, 1);
    initial_store_long(ram + 0x494d4, 1);
    initial_store_long(ram + 0x4be2c, entry_state);
    return 1;
}

int nexus_v1_title_initial_viewport(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    int32_t bounds[4], center[2];
    if (!verified || ram_size != 0x100000u ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_dm_verified(dm, dm_size) ||
        memcmp(ram + 0x97450, dm + 0x87450, 16)) return 0;
    /* 06010FB8..06010FF6 derives the viewport from the signed
     * clip bounds. SHAR rounds negative odd sums downward. */
    for (size_t i = 0; i < 4; ++i) {
        bounds[i] = initial_long(ram + 0x97450 + i * 4);
        if (bounds[i] < INT16_MIN + 6 || bounds[i] > INT16_MAX) return 0;
    }
    bounds[1] -= 6;
    bounds[3] -= 6;
    if (bounds[0] > bounds[1] || bounds[2] > bounds[3]) return 0;
    for (size_t i = 0; i < 2; ++i) {
        int32_t sum = bounds[i * 2] + bounds[i * 2 + 1];
        center[i] = sum >= 0 ? sum / 2 : -((-sum + 1) / 2);
    }
    initial_store_long(ram + 0x645c8, (uint32_t)center[0] << 16);
    initial_store_long(ram + 0x645cc, (uint32_t)center[1] << 16);
    for (size_t i = 0; i < 4; ++i)
        initial_store_word(ram + 0x645d0 + i * 2,
            (uint16_t)bounds[(i >> 1) + (i & 1u) * 2u]);
    ram[0x645fc] = 0xff;
    ram[0x645ff] = 0;
    return 1;
}

int nexus_v1_title_raster_from_viewport(const uint8_t *dm, size_t dm_size,
    const Nexus_V1_SceneClipBounds *bounds, uint16_t tvmr, uint16_t fbcr,
    uint16_t tvmd, uint16_t command_index, Nexus_V1_SceneVdp1RasterState *output)
{
    Nexus_V1_TitleSceneInitialConstants initial;
    Nexus_V1_SceneVdp1RasterState raster = {0};
    uint8_t system_packet[32] = {0}, local_packet[32] = {0};
    uint16_t system[4], local[4];
    if (!bounds || !output || (tvmr & 7u) || (fbcr & 8u) ||
        (tvmd & 0x80f7u) != 0x8000u ||
        !nexus_v1_title_scene_initial_constants(dm, dm_size, &initial) ||
        bounds->left != initial.bounds.left || bounds->right != initial.bounds.right ||
        bounds->top != initial.bounds.top || bounds->bottom != initial.bounds.bottom ||
        bounds->right - bounds->left != NEXUS_FB_W ||
        bounds->bottom - bounds->top != NEXUS_FB_H ||
        bounds->left != -bounds->right || bounds->top != -bounds->bottom) return 0;
    system[0] = system[1] = 0;
    system[2] = (uint16_t)(bounds->right - bounds->left - 1);
    system[3] = (uint16_t)(bounds->bottom - bounds->top - 1);
    local[0] = (uint16_t)-bounds->left;
    local[1] = (uint16_t)-bounds->top;
    local[2] = local[3] = 0;
    if (!nexus_v1_scene_vdp1_control_fields(dm, dm_size, 1, NEXUS_V1_VDP1_SYSTEM_CLIP,
            system, system_packet, sizeof(system_packet)) ||
        !nexus_v1_scene_vdp1_control_fields(dm, dm_size, 1, NEXUS_V1_VDP1_LOCAL_COORDINATE,
            local, local_packet, sizeof(local_packet))) return 0;
    raster.state_verified = raster.single_density = raster.even_odd_verified = 1;
    raster.even_odd_coord_select = (fbcr >> 4) & 1u;
    if (!nexus_v1_vdp1_raster_apply_control(system_packet, sizeof(system_packet), &raster) ||
        !nexus_v1_vdp1_raster_apply_control(local_packet, sizeof(local_packet), &raster)) return 0;
    raster.command_index = command_index;
    *output = raster;
    return 1;
}

int nexus_v1_title_raster_from_work_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint16_t tvmr,
    uint16_t fbcr, uint16_t tvmd, uint16_t command_index,
    Nexus_V1_SceneVdp1RasterState *output)
{
    Nexus_V1_TitleSceneInitialConstants constants;
    Nexus_V1_SceneVdp1RasterState raster;
    uint16_t coordinates[4];
    uint8_t packet[32] = {0};
    if (!verified || !ram || ram_size != 0x100000u || !output ||
        !nexus_v1_title_scene_initial_constants(dm, dm_size, &constants) ||
        memcmp(ram + 0x97450, dm + 0x87450, 16) ||
        !nexus_v1_title_raster_from_viewport(dm, dm_size, &constants.bounds,
            tvmr, fbcr, tvmd, command_index, &raster)) return 0;
    /* 06031B82..06031B88 passes 0604B95C to the user-clip
     * command writer at 060837BC. */
    for (size_t i = 0; i < 4; ++i)
        coordinates[i] = (uint16_t)(((unsigned)ram[0x4b95c + i * 2] << 8) |
                                    ram[0x4b95d + i * 2]);
    if (coordinates[0] > coordinates[2] || coordinates[1] > coordinates[3] ||
        coordinates[2] > (unsigned)raster.sys_clip_h ||
        coordinates[3] > (unsigned)raster.sys_clip_v ||
        !nexus_v1_scene_vdp1_control_fields(dm, dm_size, 1, NEXUS_V1_VDP1_USER_CLIP,
            coordinates, packet, sizeof(packet)) ||
        !nexus_v1_vdp1_raster_apply_control(packet, sizeof(packet), &raster)) return 0;
    *output = raster;
    return 1;
}

int nexus_v1_title_vdp1_registers_initialize(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t mode,
    uint8_t *registers, size_t registers_size)
{
    uintptr_t r = (uintptr_t)registers, h = (uintptr_t)ram, d = (uintptr_t)dm;
    if (!verified || ram_size != 0x100000u || !registers || registers_size < 12 ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        (r <= h && h - r < 12) || (h < r && r - h < ram_size) ||
        (r <= d && d - r < 12) || (d < r && r - d < dm_size) ||
        !initial_dm_verified(dm, dm_size)) return 0;
    /* 0608D3AC clears FBCR's shadow. 0608D3C2..D3D6
     * writes FBCR, PTMR, EWDR, EWLR and EWRR. The later
     * 0608D426 stores R4 & 7 in the TVMR shadow. */
    initial_store_word(ram + 0x972be, 0);
    initial_store_word(ram + 0x972bc, (uint16_t)(mode & 7u));
    initial_store_word(registers + 0, (uint16_t)(mode & 7u));
    initial_store_word(registers + 2, 0);
    initial_store_word(registers + 4, 2);
    initial_store_word(registers + 6, 0x8000);
    initial_store_word(registers + 8, 0);
    initial_store_word(registers + 10, 0xffff);
    return 1;
}

static uint16_t initial_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

int nexus_v1_title_framebuffer_transition(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint16_t edsr,
    Nexus_V1_TitleFramebufferTransition *output)
{
    Nexus_V1_TitleFramebufferTransition result = {0};
    uint32_t pending;
    if (!verified || ram_size != 0x100000u || !output ||
        !initial_separate(dm, dm_size, ram, ram_size) ||
        !initial_separate(dm, dm_size, (const uint8_t *)output, sizeof(*output)) ||
        !initial_separate(ram, ram_size, (const uint8_t *)output, sizeof(*output)) ||
        !initial_dm_verified(dm, dm_size) ||
        initial_word(ram + 0x97424) != 2 || initial_word(ram + 0x972c0) != 0)
        return 0;
    /* 0608700C..06087020 sets the pending operation when 06097434
     * is nonzero. 060870A2 tests the resulting operation. */
    pending = (uint32_t)initial_long(ram + 0x967fc);
    if (initial_long(ram + 0x97434)) {
        pending = 2;
        initial_store_long(ram + 0x967fc, pending);
    }
    if (pending) {
        result.status_read = initial_long(ram + 0x9747c) != 0;
        if (result.status_read && !(edsr & 2u)) {
            initial_store_long(ram + 0x97438, 1);
        } else {
            result.framebuffer_control = initial_word(ram + 0x972be) | 3u;
            result.framebuffer_written = 1;
            initial_store_long(ram + 0x967fc, 0);
            initial_store_long(ram + 0x97438, 0);
        }
        initial_store_long(ram + 0x97434, 0);
    }
    *output = result;
    return 1;
}
