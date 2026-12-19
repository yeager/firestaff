#include "nexus_v1_title_initial_angle.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_exact(const char *path, uint8_t *bytes, size_t size)
{
    FILE *file = fopen(path, "rb");
    int ok;
    if (!file) return 0;
    ok = fread(bytes, 1, size, file) == size && fgetc(file) == EOF;
    fclose(file);
    return ok;
}

int main(void)
{
    const char *dm_path = getenv("FIRESTAFF_NEXUS_JAPANESE_DM_BIN");
    const char *ram_path = getenv("FIRESTAFF_NEXUS_TITLE_LOW_RAM");
    uint8_t *dm, *ram, *expected;
    uint64_t hash = UINT64_C(1469598103934665603);
    uint32_t state = UINT32_MAX;
    int result = 1;
    if (!dm_path || !ram_path) return 77;
    dm = malloc(555144U);
    ram = malloc(0x100000U);
    expected = malloc(0x100000U);
    if (!dm || !ram || !expected || !read_exact(dm_path, dm, 555144U) ||
        !read_exact(ram_path, ram, 0x100000U)) goto done;
    for (size_t i = 0; i < 0x100000U; ++i) {
        hash ^= ram[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x6115a775986d5a9c)) goto done;
    if (nexus_v1_title_entry_state_from_loader(dm, 555144U, ram, 11U,
            NULL, 0, &state) != NEXUS_V1_TITLE_ENTRY_UNAVAILABLE ||
        state != UINT32_MAX ||
        nexus_v1_title_entry_state_from_loader(dm, 555144U, ram, 0x100000U,
            NULL, 0, &state) != NEXUS_V1_TITLE_ENTRY_READY || state != 1U)
        goto done;
    memcpy(expected, ram, 0x100000U);
    if (nexus_v1_title_entry_state_apply_loader(dm, 555144U, ram, 0x100000U,
            &state) != NEXUS_V1_TITLE_ENTRY_READY || state != 1U ||
        memcmp(expected, ram, 0x100000U)) goto done;
    /* A derived state-two control exercises the source copy using captured
     * bytes. It does not represent an observed state-two boot. */
    ram[11] = 2;
    ram[0xc000] = 0; ram[0xc001] = 0;
    ram[0xc002] = 0x90; ram[0xc003] = 0;
    memcpy(expected, ram, 0x100000U);
    memmove(expected + 0x4000, expected + 0xc004, 0x9000);
    if (nexus_v1_title_entry_state_apply_loader(dm, 555144U, ram, 0x100000U,
            &state) != NEXUS_V1_TITLE_ENTRY_READY || state != 2U ||
        memcmp(expected, ram, 0x100000U)) goto done;
    memset(ram + 0xc000, 0xff, 4);
    memcpy(expected, ram, 0x100000U);
    state = UINT32_MAX;
    if (nexus_v1_title_entry_state_apply_loader(dm, 555144U, ram, 0x100000U,
            &state) != NEXUS_V1_TITLE_ENTRY_UNAVAILABLE || state != UINT32_MAX ||
        memcmp(expected, ram, 0x100000U)) goto done;
    puts("PASS: captured loader state 1 and derived state-two copy controls");
    result = 0;
done:
    free(dm);
    free(ram);
    free(expected);
    return result;
}
