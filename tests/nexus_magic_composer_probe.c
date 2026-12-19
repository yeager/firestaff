#include "nexus_v1_magic_composer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    Nexus_V1_MagicComposer composer;
    unsigned char bytes[5];
    char *end;
    unsigned long action, applied;
    int result;
    if (argc != 4 || strlen(argv[1]) != 10) return 2;
    for (size_t i = 0; i < sizeof(bytes); ++i) {
        unsigned value;
        if (sscanf(argv[1] + i * 2, "%2x", &value) != 1) return 2;
        bytes[i] = (unsigned char)value;
    }
    action = strtoul(argv[2], &end, 10);
    if (*end || action > 255) return 2;
    applied = strtoul(argv[3], &end, 10);
    if (*end || applied > 1) return 2;
    composer.cursor = bytes[0];
    memcpy(composer.actions, bytes + 1, 4);
    result = nexus_v1_magic_composer_append(&composer, (unsigned)action, (int)applied);
    printf("%d %02x", result, composer.cursor);
    for (size_t i = 0; i < 4; ++i) printf("%02x", composer.actions[i]);
    putchar('\n');
    return 0;
}
