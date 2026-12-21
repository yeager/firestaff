#include "nexus_v1_saturn_event.h"
#include "nexus_v1_game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int probe_window_ram(uint32_t object, uint32_t context) {
    const size_t size = 0x100000U;
    Nexus_V1_SaturnEvent event = {NEXUS_EV_GO_SPELL, 0, 0};
    uint8_t *ram = malloc(size), *before = malloc(size);
    int ok = 0;
    if (!ram || !before || fread(ram, 1, size, stdin) != size || fgetc(stdin) != EOF) goto done;
    memcpy(before, ram, size);
    if (object < 0x06000000U || object > 0x060fff9cU) goto done;
    {
        size_t offset = (size_t)(object - 0x06000000U);
        /* Perturb the captured object to exercise the retail bit clear. */
        ram[offset + 3] |= 0x10U;
        ram[offset + 0x63] ^= 0x5aU;
        if (nexus_v1_saturn_magic_dispatch_ram(ram, size, 1, &event, context, object) != 1 ||
            (ram[offset + 3] & 0x10U) || ram[offset + 0x60] != 0x06U ||
            ram[offset + 0x61] != 0x02U || ram[offset + 0x62] != 0xa0U ||
            ram[offset + 0x63] != 0xf4U) goto done;
        memcpy(ram, before, size);
    }
    if (nexus_v1_saturn_magic_window_apply_ram(ram, size, 0, &event, object) != -1 ||
        nexus_v1_saturn_magic_window_apply_ram(ram, size - 1, 1, &event, object) != -1 ||
        memcmp(before, ram, size) ||
        nexus_v1_saturn_magic_window_apply_ram(ram, size, 1, &event, 0) != -1 ||
        memcmp(before, ram, size) ||
        nexus_v1_saturn_magic_dispatch_ram(ram, size, 1, &event, 0x06100000U, object) != -1 ||
        nexus_v1_saturn_magic_dispatch_ram(ram, size, 1, &event, 0x060798d9U, object) != -1 ||
        memcmp(before, ram, size) ||
        nexus_v1_saturn_magic_dispatch_ram(ram, size, 1, &event, context, object) != 1 ||
        fwrite(ram, 1, size, stdout) != size ||
        nexus_v1_saturn_magic_dispatch_ram(ram, size, 1, &event, context, object) != 1 ||
        fwrite(ram, 1, size, stdout) != size) goto done;
    ok = 1;
done:
    free(before);
    free(ram);
    return ok ? 0 : 1;
}

int main(int argc, char **argv) {
    Nexus_V1_SaturnEventQueue queue = {0};
    Nexus_V1_SaturnEvent event;
    unsigned previous, current, enable, active;
    Nexus_V1_MagicWindowState window;
    uint32_t target;
    uint8_t *dm;
    FILE *file;
    long size;
    int result;
    if (argc == 4 && !strcmp(argv[1], "--ram"))
        return probe_window_ram((uint32_t)strtoul(argv[2], NULL, 0),
            (uint32_t)strtoul(argv[3], NULL, 0));
    if (argc != 13) return 1;
    previous = (unsigned)strtoul(argv[2], NULL, 0);
    current = (unsigned)strtoul(argv[3], NULL, 0);
    enable = (unsigned)strtoul(argv[4], NULL, 0);
    active = (unsigned)strtoul(argv[5], NULL, 0);
    file = fopen(argv[1], "rb");
    if (!file || fseek(file, 0, SEEK_END) || (size = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET)) return 2;
    dm = malloc((size_t)size);
    if (!dm || fread(dm, 1, (size_t)size, file) != (size_t)size) return 3;
    fclose(file);
    result = nexus_v1_saturn_magic_open(&queue, (uint16_t)previous, (uint16_t)current);
    if (result != 1 || nexus_v1_saturn_event_pop(&queue, &event) != 1 ||
        event.id != NEXUS_EV_GO_SPELL || event.argument1 || event.argument2 ||
        !nexus_v1_saturn_event_route(dm, (size_t)size, event.id, &target)) return 4;
    if (nexus_v1_saturn_magic_open(&queue, (uint16_t)current, (uint16_t)current) != 0 ||
        nexus_v1_saturn_event_pop(&queue, NULL) != 0 ||
        nexus_v1_saturn_magic_open(NULL, (uint16_t)previous, (uint16_t)current) != -1) return 5;
    {
        int queued = -1;
        if (nexus_v1_saturn_magic_window_callback(&queue, NULL) != -1 ||
            nexus_v1_saturn_magic_window_callback(NULL, &queued) != -1 || queued != -1 ||
            nexus_v1_saturn_magic_window_callback(&queue, &queued) != 1 || queued != 1 ||
            nexus_v1_saturn_event_pop(&queue, &event) != 1 ||
            event.id != NEXUS_EV_GO_SPELL || event.argument1 != 1 || event.argument2 != 0) return 10;
        for (unsigned i = 0; i < NEXUS_V1_SATURN_EVENT_CAPACITY; ++i)
            if (nexus_v1_saturn_event_push(&queue, event) != 1) return 11;
        if (nexus_v1_saturn_magic_window_callback(&queue, &queued) != 1 || queued != 0) return 12;
        while (nexus_v1_saturn_event_pop(&queue, NULL) == 1) {}
        event.argument1 = 0;
    }
    if (nexus_v1_saturn_magic_dispatch(&event, (uint16_t)enable, 0) !=
            NEXUS_V1_MAGIC_DISPATCH_ENTER ||
        nexus_v1_saturn_magic_dispatch(&event, (uint16_t)enable, active) !=
            NEXUS_V1_MAGIC_DISPATCH_EXIT ||
        nexus_v1_saturn_magic_dispatch(&event, 0, active) !=
            NEXUS_V1_MAGIC_DISPATCH_IGNORE ||
        nexus_v1_saturn_magic_dispatch(NULL, (uint16_t)enable, active) !=
            NEXUS_V1_MAGIC_DISPATCH_INVALID) return 6;
    window.mode = (uint32_t)strtoul(argv[6], NULL, 0);
    window.flags = (uint32_t)strtoul(argv[7], NULL, 0);
    window.saved_mode = (uint32_t)strtoul(argv[8], NULL, 0);
    window.object_address = (uint32_t)strtoul(argv[9], NULL, 0);
    window.active = (uint32_t)strtoul(argv[10], NULL, 0);
    {
        uint32_t object = (uint32_t)strtoul(argv[11], NULL, 0);
        uint32_t auxiliary = (uint32_t)strtoul(argv[12], NULL, 0);
        Nexus_V1_MagicWindowState unchanged = window;
        if (nexus_v1_saturn_magic_window_apply(&window, &event, (uint16_t)enable,
                0, auxiliary) != -1 || window.active != unchanged.active ||
            window.mode != unchanged.mode) return 7;
        if (nexus_v1_saturn_magic_window_apply(&window, &event, (uint16_t)enable,
                object, auxiliary) != 1) return 8;
        printf("enter %u %u %u %u %u\n", window.mode, window.flags,
            window.saved_mode, window.object_address, window.active);
        if (nexus_v1_saturn_magic_window_apply(&window, &event, (uint16_t)enable,
                object, auxiliary) != 1) return 9;
        printf("exit %u %u %u %u %u\n", window.mode, window.flags,
            window.saved_mode, window.object_address, window.active);
    }
    printf("%d %d %d %u\n", event.id, event.argument1, event.argument2, target);
    free(dm);
    return 0;
}
