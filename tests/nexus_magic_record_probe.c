#include "nexus_v1_magic_composer.h"
#include "nexus_v1_magic_skill.h"
#include "nexus_v1_magic_target.h"
#include "nexus_v1_magic_feedback.h"
#include "nexus_v1_magic_cast_event.h"
#include "nexus_v1_magic_row.h"
#include "nexus_v1_game.h"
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
    if ((argc != 3 && argc != 5 && argc != 6 && argc != 8 && argc != 10 && argc != 13) ||
        strlen(argv[2]) != 8) return 1;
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
    if (argc == 13 && strcmp(argv[3], "--timer-transition") == 0) {
        uint8_t row[0x116];
        uint8_t *dm = malloc(0x36b05u);
        Nexus_V1_MagicAwardLevels levels;
        uint16_t timer, value;
        uint32_t state, bias;
        unsigned long parsed[6];
        char *end;
        long offset = strtol(argv[5], &end, 0);
        FILE *ram, *source;
        if (*end || offset < 0 || !dm) { free(dm); return 16; }
        for (int i = 0; i < 6; ++i) {
            parsed[i] = strtoul(argv[7 + i], &end, 0);
            if (*end) { free(dm); return 16; }
        }
        if (parsed[0] > 65535 || parsed[1] > 255 || parsed[2] > 65535 ||
            parsed[3] > 255 || parsed[4] > UINT32_MAX || parsed[5] > UINT32_MAX) {
            free(dm); return 16;
        }
        timer = (uint16_t)parsed[0]; value = (uint16_t)parsed[2];
        state = (uint32_t)parsed[4]; bias = (uint32_t)parsed[5];
        ram = fopen(argv[4], "rb"); source = fopen(argv[6], "rb");
        if (!ram || !source || fseek(ram, offset, SEEK_SET) ||
            fread(row, 1, sizeof(row), ram) != sizeof(row) ||
            fread(dm, 1, 0x36b05u, source) != 0x36b05u) {
            if (ram) fclose(ram);
            if (source) fclose(source);
            free(dm); return 16;
        }
        fclose(ram); fclose(source);
        row[0x3d] = composer.cursor;
        memcpy(row + 0x3e, composer.actions, 4);
        if (!nexus_v1_magic_cast_row_apply_timer(row, sizeof(row), rhifix, sizeof(rhifix),
                dm, 0x36b05u, &timer, (uint8_t)parsed[1], value, (uint8_t)parsed[3],
                &state, bias, &levels)) { free(dm); return 16; }
        free(dm);
        printf("%u %u %d %d ", (unsigned)timer, state, levels.previous_level, levels.current_level);
        for (size_t i = 0; i < sizeof(row); ++i) printf("%02x", row[i]);
        putchar('\n');
        return 0;
    }
    if (argc == 6 && strcmp(argv[3], "--finish-row") == 0) {
        uint8_t row[0x43];
        char *end;
        long offset = strtol(argv[5], &end, 0);
        FILE *ram;
        if (*end || offset < 0) return 15;
        ram = fopen(argv[4], "rb");
        if (!ram || fseek(ram, offset, SEEK_SET) ||
            fread(row, 1, sizeof(row), ram) != sizeof(row)) {
            if (ram) fclose(ram);
            return 15;
        }
        fclose(ram);
        if (!nexus_v1_magic_cast_row_finish(row, sizeof(row))) return 15;
        for (size_t i = 0x3d; i < sizeof(row); ++i) printf("%02x", row[i]);
        putchar('\n');
        return 0;
    }
    if (argc == 10 && (strcmp(argv[3], "--priest-level") == 0 ||
                       strcmp(argv[3], "--wizard-level") == 0 ||
                       strcmp(argv[3], "--spell-award") == 0)) {
        uint8_t row[0x116];
        Nexus_V1_MagicAwardLevels levels;
        char *end;
        long offset = strtol(argv[5], &end, 0);
        unsigned long value, multiplier;
        uint32_t state, bias;
        FILE *ram;
        if (*end || offset < 0 || !result) return 14;
        value = strtoul(argv[6], &end, 0);
        if (*end || value > 65535) return 14;
        multiplier = strtoul(argv[7], &end, 0);
        if (*end || multiplier > 255) return 14;
        state = (uint32_t)strtoul(argv[8], &end, 0);
        if (*end) return 14;
        bias = (uint32_t)strtoul(argv[9], &end, 0);
        if (*end) return 14;
        ram = fopen(argv[4], "rb");
        if (!ram || fseek(ram, offset, SEEK_SET) || fread(row, 1, sizeof(row), ram) != sizeof(row)) {
            if (ram) fclose(ram);
            return 14;
        }
        fclose(ram);
        unsigned parent = strcmp(argv[3], "--priest-level") == 0 ? 2u : 3u;
        int applied;
        if (strcmp(argv[3], "--spell-award") == 0) {
            applied = nexus_v1_magic_spell_award(row, sizeof(row), &record,
                (uint8_t)multiplier, (uint16_t)value, 0, &state, bias, &levels);
        } else {
            if (record.header[5] < 4 || (record.header[5] - 4u) / 4u != parent ||
                !nexus_v1_magic_skill_award_levels(&record, row, sizeof(row),
                    (uint8_t)multiplier, (uint16_t)value, 0, &levels))
                return 14;
            applied = parent == 2u ?
                nexus_v1_magic_priest_level_up(row, sizeof(row), &levels, &state, bias) :
                nexus_v1_magic_wizard_level_up(row, sizeof(row), &levels, &state, bias);
        }
        if (!applied) return 14;
        printf("%u ", state);
        for (size_t i = 0; i < sizeof(row); ++i) printf("%02x", row[i]);
        putchar('\n');
        return 0;
    }
    if (argc == 8 && (strcmp(argv[3], "--award-base") == 0 ||
                      strcmp(argv[3], "--award-levels") == 0)) {
        uint8_t row[0x116];
        char *end;
        long offset = strtol(argv[5], &end, 0);
        unsigned long value, multiplier;
        FILE *ram;
        if (*end || offset < 0) return 13;
        value = strtoul(argv[6], &end, 0);
        if (*end || value > 65535) return 13;
        multiplier = strtoul(argv[7], &end, 0);
        if (*end || multiplier > 255) return 13;
        ram = fopen(argv[4], "rb");
        if (!result || !ram || fseek(ram, offset, SEEK_SET) ||
            fread(row, 1, sizeof(row), ram) != sizeof(row)) {
            if (ram) fclose(ram);
            return 13;
        }
        fclose(ram);
        Nexus_V1_MagicAwardLevels levels = {-1, -1};
        if (strcmp(argv[3], "--award-levels") == 0) {
            result = nexus_v1_magic_skill_award_levels(&record, row, sizeof(row),
                (uint8_t)multiplier, (uint16_t)value, 0, &levels);
        } else {
            result = nexus_v1_magic_skill_award_base(&record, row, sizeof(row),
                (uint8_t)multiplier, (uint16_t)value);
        }
        unsigned index = record.header[5], parent = index >= 4 ? (index - 4) / 4 : index;
        printf("%d ", result);
        for (unsigned i = 0; i < 8; ++i) printf("%02x", row[0x70 + index * 8 + i]);
        putchar(' ');
        for (unsigned i = 0; i < 8; ++i) printf("%02x", row[0x70 + parent * 8 + i]);
        if (strcmp(argv[3], "--award-levels") == 0)
            printf(" %d %d", levels.previous_level, levels.current_level);
        putchar('\n');
        return 0;
    }
    if (argc == 5 && strcmp(argv[3], "--effect2") == 0) {
        char *end;
        long skill = strtol(argv[4], &end, 10);
        uint16_t amount = 999;
        if (*end || skill < 0 || skill > 10000) return 12;
        result = nexus_v1_magic_spell_effect2_amount(&composer, &record, (int)skill, &amount);
        printf("%d %u\n", result, (unsigned)amount);
        return 0;
    }
    if (argc == 5 && strcmp(argv[3], "--skill-value") == 0) {
        char *end;
        unsigned long random_value = strtoul(argv[4], &end, 0);
        uint16_t value = 0;
        if (*end || random_value > UINT32_MAX || !result) return 11;
        result = nexus_v1_magic_spell_skill_value(&composer, &record,
                                                  (uint32_t)random_value, &value);
        printf("%d %u\n", result, (unsigned)value);
        return 0;
    }
    if (argc == 5 && strcmp(argv[3], "--reject") == 0) {
        Nexus_V1_MagicFeedback feedback = {999, 999};
        composer.cursor = 3;
        result = nexus_v1_magic_spell_reject(&composer,
            (Nexus_V1_MagicRejectionReason)atoi(argv[4]), &feedback);
        printf("%d %u %u %u ", result, (unsigned)feedback.duration,
               (unsigned)feedback.code, (unsigned)composer.cursor);
        for (unsigned i = 0; i < 4; ++i) printf("%02x", composer.actions[i]);
        putchar('\n');
        return 0;
    }
    if (argc == 6 && strcmp(argv[3], "--target") == 0) {
        uint8_t row[0x116], entries[2048], mode[4];
        Nexus_V1_MagicTarget target = {999, 999, 999};
        char *end;
        long offset = strtol(argv[5], &end, 0);
        FILE *ram = fopen(argv[4], "rb");
        if (!result || !ram || *end || offset < 0 ||
            fseek(ram, offset, SEEK_SET) || fread(row, 1, sizeof(row), ram) != sizeof(row) ||
            fseek(ram, 0x7985c, SEEK_SET) || fread(mode, 1, sizeof(mode), ram) != sizeof(mode) ||
            fseek(ram, 0x800f4, SEEK_SET) || fread(entries, 1, sizeof(entries), ram) != sizeof(entries)) {
            if (ram) fclose(ram);
            return 10;
        }
        fclose(ram);
        uint32_t global_mode = ((uint32_t)mode[0] << 24) | ((uint32_t)mode[1] << 16) |
                               ((uint32_t)mode[2] << 8) | mode[3];
        result = nexus_v1_magic_target_find(row, sizeof(row), global_mode,
                                             entries, sizeof(entries), &target);
        printf("%d %d %d %zu\n", result, target.index, target.global, target.offset);
        return 0;
    }
    if ((argc == 8 && (strcmp(argv[3], "--prepare") == 0 || strcmp(argv[3], "--prepare-rng") == 0 || strcmp(argv[3], "--cast-event") == 0 || strcmp(argv[3], "--cast-event-ignore") == 0 || strcmp(argv[3], "--row-cast-event") == 0)) ||
        (argc == 10 && strcmp(argv[3], "--effect5-cast") == 0)) {
        uint8_t row[0x116], rolls[256];
        size_t used = 0, count = 0, length = strlen(argv[6]);
        Nexus_V1_MagicSpellRecord prepared = {999, {0}};
        char *end;
        long offset = strtol(argv[5], &end, 0);
        int fixed;
        FILE *ram = fopen(argv[4], "rb");
        if (!ram || *end || offset < 0 || length % 2 || length / 2 > sizeof(rolls) ||
            fseek(ram, offset, SEEK_SET) || fread(row, 1, sizeof(row), ram) != sizeof(row) ||
            fseek(ram, 0x800c1, SEEK_SET) || (fixed = fgetc(ram)) == EOF) {
            if (ram) fclose(ram);
            return 7;
        }
        fclose(ram);
        for (size_t i = 0; i < length; i += 2) {
            unsigned value;
            if (sscanf(argv[6] + i, "%2x", &value) != 1) return 8;
            rolls[count++] = (uint8_t)value;
        }
        if (strcmp(argv[3], "--cast-event") == 0 || strcmp(argv[3], "--cast-event-ignore") == 0 || strcmp(argv[3], "--row-cast-event") == 0) {
            Nexus_V1_SaturnEvent event = {NEXUS_EV_DO_SPELL, 0, 0};
            Nexus_V1_MagicFeedback feedback = {999, 999};
            uint16_t value = 999;
            composer.cursor = 3;
            if (strcmp(argv[3], "--cast-event-ignore") == 0) event.id = NEXUS_EV_GO_SPELL;
            if (strcmp(argv[3], "--row-cast-event") == 0) {
                uint8_t before[sizeof(row)];
                row[0x3d] = composer.cursor;
                memcpy(row + 0x3e, composer.actions, 4);
                memcpy(before, row, sizeof(row));
                result = nexus_v1_magic_cast_row_prepare(&event, row, sizeof(row),
                    rhifix, sizeof(rhifix), (uint8_t)fixed, atoi(argv[7]), rolls,
                    count, &used, &prepared, &value, &feedback);
                if (memcmp(row, before, 0x3d) ||
                    memcmp(row + 0x42, before + 0x42, sizeof(row) - 0x42)) return 11;
                composer.cursor = row[0x3d];
                memcpy(composer.actions, row + 0x3e, 4);
                if (result == NEXUS_MAGIC_CAST_EVENT_SKILL_FAILED) {
                    Nexus_V1_MagicFeedback deferred = feedback;
                    if (!nexus_v1_magic_cast_row_reject(row, sizeof(row),
                            NEXUS_MAGIC_REJECT_SKILL, &deferred) ||
                        row[0x3d] || memcmp(row + 0x3e, "\x80\x80\x80\x80", 4) ||
                        deferred.duration != 120 || deferred.code != 1) return 12;
                }
            } else {
                result = nexus_v1_magic_cast_event_prepare(&event, &composer,
                    rhifix, sizeof(rhifix), row, sizeof(row), (uint8_t)fixed,
                    atoi(argv[7]), rolls, count, &used, &prepared, &value, &feedback);
            }
            printf("%d %zu %u %u %u %u %u ", result, used, prepared.index,
                   (unsigned)value, (unsigned)feedback.duration,
                   (unsigned)feedback.code, (unsigned)composer.cursor);
            for (unsigned i = 0; i < 4; ++i) printf("%02x", composer.actions[i]);
            putchar('\n');
            return 0;
        }
        if (strcmp(argv[3], "--prepare-rng") == 0) {
            uint16_t value = 999;
            result = nexus_v1_magic_spell_prepare_rng(&composer, rhifix, sizeof(rhifix),
                row, sizeof(row), (uint8_t)fixed, atoi(argv[7]), rolls, count,
                &used, &prepared, &value);
            printf("%d %zu %u %u\n", result, used, prepared.index, (unsigned)value);
            return 0;
        }
        result = nexus_v1_magic_spell_prepare(&composer, rhifix, sizeof(rhifix),
            row, sizeof(row), (uint8_t)fixed, atoi(argv[7]), rolls, count, &used, &prepared);
        if (argc == 10) {
            const size_t size = 0x36b05u;
            uint8_t *dm = malloc(size);
            uint16_t value = (uint16_t)strtoul(argv[9], NULL, 0), updated = value;
            int applied = 0;
            FILE *source = fopen(argv[8], "rb");
            if (!dm || !source || fread(dm, 1, size, source) != size) {
                if (source) fclose(source);
                free(dm);
                return 9;
            }
            fclose(source);
            if (result == NEXUS_MAGIC_PREPARE_READY)
                applied = nexus_v1_magic_spell_effect5_add(&composer, &prepared,
                                                          dm, size, value, &updated);
            free(dm);
            printf("%d %zu %d %u\n", result, used, applied, (unsigned)updated);
            return 0;
        }
        printf("%d %zu %u\n", result, used, prepared.index);
        return 0;
    }
    if (argc == 6 && strcmp(argv[3], "--skill-row") == 0) {
        uint8_t row[0x116];
        int fixed;
        char *end;
        long offset = strtol(argv[5], &end, 0);
        FILE *ram = fopen(argv[4], "rb");
        if (!result || !ram || *end || offset < 0 ||
            fseek(ram, offset, SEEK_SET) || fread(row, 1, sizeof(row), ram) != sizeof(row) ||
            fseek(ram, 0x800c1, SEEK_SET) || (fixed = fgetc(ram)) == EOF) {
            if (ram) fclose(ram);
            return 6;
        }
        fclose(ram);
        printf("%d\n", nexus_v1_magic_skill_level_from_row(&record, row, sizeof(row),
                                                           (uint8_t)fixed));
        return 0;
    }
    if (argc == 6 && strcmp(argv[3], "--effect5") == 0) {
        const size_t size = 0x36b05u;
        uint8_t *dm = malloc(size);
        uint16_t updated = 0;
        char *end;
        long timer = strtol(argv[5], &end, 10);
        FILE *source = fopen(argv[4], "rb");
        if (!result || !dm || !source || *end || timer < 0 || timer > 65535 ||
            fread(dm, 1, size, source) != size) {
            if (source) fclose(source);
            free(dm);
            return 5;
        }
        fclose(source);
        result = nexus_v1_magic_spell_effect5_add(&composer, &record, dm, size,
                                                 (uint16_t)timer, &updated);
        free(dm);
        printf("%d %u\n", result, (unsigned)updated);
        return 0;
    }
    if (argc == 6) {
        uint8_t rolls[256];
        size_t used = 0, count = 0, length = strlen(argv[5]);
        char *end;
        long skill = strtol(argv[3], &end, 10);
        if (*end || skill < 0 || skill > 10000) return 3;
        long aptitude = strtol(argv[4], &end, 10);
        if (*end || aptitude < 0 || aptitude > 255) return 3;
        if (length % 2 || length / 2 > sizeof(rolls)) return 3;
        for (size_t i = 0; i < length; i += 2) {
            unsigned value;
            if (sscanf(argv[5] + i, "%2x", &value) != 1) return 3;
            rolls[count++] = (uint8_t)value;
        }
        if (!result) return 4;
        result = nexus_v1_magic_spell_skill_check(&composer, &record, (int)skill,
            (uint8_t)aptitude, rolls, count, &used);
        printf("%d %zu\n", result, used);
        return 0;
    }
    printf("%d", result);
    if (result) {
        printf(" %u ", record.index);
        for (unsigned i = 0; i < sizeof(record.header); ++i) printf("%02x", record.header[i]);
    }
    putchar('\n');
    return 0;
}
