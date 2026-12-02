#include "config_m12.h"

#include <stdio.h>
#include <string.h>

static int check(int condition, const char* message) {
    if (condition) {
        return 1;
    }
    fprintf(stderr, "FAIL: %s\n", message);
    return 0;
}

int main(void) {
    static const char expected[] = "Speakers \"USB\" \\ DAC";
    static const char* const presentation_aliases[] = { "v20", "v21", "v22" };
    M12_Config config;
    M12_Config loaded;
    int ok = 1;

    M12_Config_SetDefaults(&config);
    snprintf(config.audioDeviceName, sizeof(config.audioDeviceName), "%s",
             expected);
    snprintf(config.gameVersionId[0], sizeof(config.gameVersionId[0]),
             "%s", "dm1-pc34-stable-id");

    ok &= check(M12_Config_Save(&config), "save escaped audio device name");
    ok &= check(M12_Config_Load(&loaded, NULL), "load saved config");
    ok &= check(strcmp(loaded.audioDeviceName, expected) == 0,
                 "first load preserves quotes and backslashes");
    ok &= check(strcmp(loaded.gameVersionId[0], "dm1-pc34-stable-id") == 0,
                 "first load preserves stable version IDs");

    ok &= check(M12_Config_Save(&loaded), "save loaded config again");
    ok &= check(M12_Config_Load(&config, NULL), "reload saved config");
    ok &= check(strcmp(config.audioDeviceName, expected) == 0,
                 "repeated save/load preserves the original value");
    ok &= check(strcmp(config.gameVersionId[0], "dm1-pc34-stable-id") == 0,
                 "repeated save/load preserves stable version IDs");

    for (int i = 0; i < 3; ++i) {
        FILE* config_file = fopen(config.path, "w");
        if (!config_file) {
            ok &= check(0, "open config for presentation alias check");
            break;
        }
        fprintf(config_file, "presentation_mode = \"%s\"\n",
                presentation_aliases[i]);
        fclose(config_file);
        ok &= check(M12_Config_Load(&loaded, NULL),
                    "load presentation mode alias");
        ok &= check(loaded.graphicsIndex == i + 1,
                    presentation_aliases[i]);
    }

    remove(config.path);
    return ok ? 0 : 1;
}
