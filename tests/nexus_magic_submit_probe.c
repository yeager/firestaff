#include "nexus_v1_magic_composer.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    Nexus_V1_MagicComposer composer;
    Nexus_V1_SaturnEventQueue queue = {0};
    Nexus_V1_SaturnEvent event = {0};
    uint16_t previous, current;
    uint32_t attributes;
    int result, popped;
    if (argc != 5) return 1;
    composer.cursor = (uint8_t)strtoul(argv[1], NULL, 0);
    for (unsigned i = 0; i < 4; ++i) composer.actions[i] = 0x80;
    previous = (uint16_t)strtoul(argv[2], NULL, 0);
    current = (uint16_t)strtoul(argv[3], NULL, 0);
    attributes = (uint32_t)strtoul(argv[4], NULL, 0);
    if (composer.cursor && (previous & 0x0200U) && !(current & 0x0200U)) {
        Nexus_V1_MagicComposer original = composer;
        Nexus_V1_SaturnEventQueue full = {0};
        uint32_t original_attributes = attributes;
        full.count = NEXUS_V1_SATURN_EVENT_CAPACITY;
        if (nexus_v1_magic_composer_submit(&composer, &full, previous, current,
                &attributes) != -2 || composer.cursor != original.cursor ||
            attributes != original_attributes || full.count != NEXUS_V1_SATURN_EVENT_CAPACITY)
            return 2;
        full.read_cursor = NEXUS_V1_SATURN_EVENT_CAPACITY;
        if (nexus_v1_magic_composer_submit(&composer, &full, previous, current,
                &attributes) != -1) return 3;
    }
    result = nexus_v1_magic_composer_submit(&composer, &queue, previous, current, &attributes);
    popped = nexus_v1_saturn_event_pop(&queue, &event);
    printf("%d %u %u %d %d %d %d\n", result, composer.cursor, attributes,
        popped, event.id, event.argument1, event.argument2);
    return 0;
}
