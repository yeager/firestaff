#include "nexus_v1_magic_composer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    Nexus_V1_MagicComposer composer = {0};
    Nexus_V1_MagicSpellRecord record;
    uint8_t rhifix[5448];
    FILE *file;
    int result;
    if (argc != 3 || strlen(argv[2]) != 8) return 1;
    file = fopen(argv[1], "rb");
    if (!file || fread(rhifix, 1, sizeof(rhifix), file) != sizeof(rhifix) ||
        fgetc(file) != EOF) return 2;
    fclose(file);
    for (unsigned i = 0; i < 4; ++i) {
        unsigned value;
        if (sscanf(argv[2] + i * 2, "%2x", &value) != 1) return 3;
        composer.actions[i] = (uint8_t)value;
    }
    memset(&record, 0, sizeof(record));
    result = nexus_v1_magic_spell_record(&composer, rhifix, sizeof(rhifix), &record);
    printf("%d", result);
    if (result) {
        printf(" %u ", record.index);
        for (unsigned i = 0; i < sizeof(record.header); ++i) printf("%02x", record.header[i]);
    }
    putchar('\n');
    return 0;
}
