#include "nexus_v1_saturn_event.h"
#include "nexus_v1_game.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    Nexus_V1_SaturnEventQueue queue = {0};
    Nexus_V1_SaturnEvent event;
    unsigned previous, current, enable, active;
    uint32_t target;
    uint8_t *dm;
    FILE *file;
    long size;
    int result;
    if (argc != 6) return 1;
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
    if (nexus_v1_saturn_magic_dispatch(&event, (uint16_t)enable, 0) !=
            NEXUS_V1_MAGIC_DISPATCH_ENTER ||
        nexus_v1_saturn_magic_dispatch(&event, (uint16_t)enable, active) !=
            NEXUS_V1_MAGIC_DISPATCH_EXIT ||
        nexus_v1_saturn_magic_dispatch(&event, 0, active) !=
            NEXUS_V1_MAGIC_DISPATCH_IGNORE ||
        nexus_v1_saturn_magic_dispatch(NULL, (uint16_t)enable, active) !=
            NEXUS_V1_MAGIC_DISPATCH_INVALID) return 6;
    printf("%d %d %d %u\n", event.id, event.argument1, event.argument2, target);
    free(dm);
    return 0;
}
