#include "nexus_v1_retail_title_menu.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void check(int condition, const char *description)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", description);
        ++failures;
    }
}

static void check_configuration_option_edges(void)
{
    static const struct {
        int x, width, y;
        Nexus_V1_RetailConfigurationRow row;
        int value;
    } cases[] = {
        {175, 24, 70, NEXUS_V1_RETAIL_CONFIGURATION_MUSIC, 1},
        {205, 32, 70, NEXUS_V1_RETAIL_CONFIGURATION_MUSIC, 0},
        {174, 64, 95, NEXUS_V1_RETAIL_CONFIGURATION_SOUND, 0},
        {243, 56, 95, NEXUS_V1_RETAIL_CONFIGURATION_SOUND, 1},
        {175, 56, 115, NEXUS_V1_RETAIL_CONFIGURATION_LEVEL, 0},
        {236, 40, 115, NEXUS_V1_RETAIL_CONFIGURATION_LEVEL, 1},
        {175, 24, 140, NEXUS_V1_RETAIL_CONFIGURATION_MONSTER_GAUGE, 1},
        {204, 32, 140, NEXUS_V1_RETAIL_CONFIGURATION_MONSTER_GAUGE, 0}
    };
    size_t i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        int edge;
        for (edge = 0; edge < 4; ++edge) {
            Nexus_V1_RetailTitleMenuState state;
            int *setting;
            int x = edge == 0 ? cases[i].x - 1 :
                    edge == 1 ? cases[i].x :
                    edge == 2 ? cases[i].x + cases[i].width - 1 :
                                cases[i].x + cases[i].width;
            Nexus_V1_RetailTitleMenuResult result;
            nexus_v1_retail_title_menu_init(&state);
            state.menu_active = 1;
            state.configuration_active = 1;
            state.selection = NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION;
            state.configuration_row = cases[i].row;
            switch (cases[i].row) {
            case NEXUS_V1_RETAIL_CONFIGURATION_MUSIC: setting = &state.music_enabled; break;
            case NEXUS_V1_RETAIL_CONFIGURATION_SOUND: setting = &state.stereo_enabled; break;
            case NEXUS_V1_RETAIL_CONFIGURATION_LEVEL: setting = &state.easy_level_enabled; break;
            default: setting = &state.monster_gauge_enabled; break;
            }
            *setting = !cases[i].value;
            result = nexus_v1_retail_title_menu_select_configuration_pointer(
                &state, x, cases[i].y);
            if (edge == 1 || edge == 2) {
                check(result == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CHANGED &&
                      *setting == cases[i].value, "Configuration option includes sprite edges");
            } else {
                check(result == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED &&
                      *setting != cases[i].value, "Configuration option excludes adjacent pixels");
            }
        }
    }
}

static void check_configuration_option_vertical_edges(void)
{
    unsigned row, side, edge;
    for (row = 0; row < 4U; ++row) for (side = 0; side < 2U; ++side)
        for (edge = 0; edge < 4U; ++edge) {
            Nexus_V1_RetailTitleMenuState state;
            const Nexus_V1_RetailConfigurationOption *option =
                &nexus_v1_retail_configuration_options[row * 2U + side];
            int *setting;
            int y = edge == 0U ? option->y - 1 : edge == 1U ? option->y :
                    edge == 2U ? option->y + option->height - 1 :
                                 option->y + option->height;
            int value = row == 0U || row == 3U ? !side : (int)side;
            nexus_v1_retail_title_menu_init(&state);
            state.menu_active = state.configuration_active = 1;
            state.selection = NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION;
            state.configuration_row = (Nexus_V1_RetailConfigurationRow)row;
            switch (row) {
            case 0: setting = &state.music_enabled; break;
            case 1: setting = &state.stereo_enabled; break;
            case 2: setting = &state.easy_level_enabled; break;
            default: setting = &state.monster_gauge_enabled; break;
            }
            *setting = !value;
            (void)nexus_v1_retail_title_menu_select_configuration_pointer(
                &state, option->x + option->width / 2, y);
            check(*setting == ((edge == 1U || edge == 2U) ? value : !value),
                  "Configuration options use their visible vertical bounds");
        }
}

int main(void)
{
    Nexus_V1_RetailTitleMenuState state;

    check_configuration_option_edges();
    check_configuration_option_vertical_edges();
    nexus_v1_retail_title_menu_init(&state);
    check(state.selection == NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME,
          "retail title menu initializes with New Game selected");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_OPEN,
              0) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_MENU_OPENED &&
              state.menu_active,
          "Start opens the retail menu with New Game selected");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT,
              0) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_START_NEW_GAME,
          "accepting New Game selects the observed new-game route");

    nexus_v1_retail_title_menu_init(&state);
    check(nexus_v1_retail_title_menu_reduce(
              &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_OPEN, 0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_MENU_OPENED,
          "Start opens menu before navigation");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN,
              0) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE,
          "one Down selects Continue");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_UP,
              0) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME,
          "Up from Continue returns to New Game");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN,
              0) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE,
          "Down from New Game returns to Continue");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT,
              0) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_NO_CONTINUE_SAVE &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE,
          "Continue without a real save leaves the selection unchanged");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT,
              1) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SHOW_LOAD_PANEL,
          "Continue with a caller-confirmed save opens the load panel");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN,
              0) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION,
          "a second Down selects Configuration");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_UP,
              0) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE,
          "Up from Configuration returns to Continue");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN,
              0) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION,
          "Down from Continue returns to Configuration");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT,
              0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SHOW_CONFIGURATION,
          "accepting Configuration opens the observed configuration page");
    check(nexus_v1_retail_title_menu_reduce(
              &state,
              NEXUS_V1_RETAIL_TITLE_MENU_INPUT_UNSUPPORTED,
              0) == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION,
          "unverified input does not invent a transition");

    nexus_v1_retail_title_menu_init(&state);
    check(nexus_v1_retail_title_menu_select_pointer(&state, 150, 153, 1) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT &&
              !state.menu_active,
          "pointer cannot select before the retail menu opens");
    check(nexus_v1_retail_title_menu_reduce(
              &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_OPEN, 0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_MENU_OPENED,
          "open retail menu before pointer selection");
    check(nexus_v1_retail_title_menu_select_pointer(&state, 150, 153, 1) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME,
          "authentic New Game text rectangle selects the first row");
    check(nexus_v1_retail_title_menu_select_pointer(&state, 150, 165, 1) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE,
          "authentic Continue text rectangle selects the second row");
    check(nexus_v1_retail_title_menu_select_pointer(&state, 150, 168, 1) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED,
          "pointer includes the Continue row's last pixel");
    check(nexus_v1_retail_title_menu_select_pointer(&state, 150, 177, 0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE,
          "Configuration pointer stays gated without a regional selected renderer");
    check(nexus_v1_retail_title_menu_select_pointer(&state, 150, 177, 1) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION,
          "source-bound Configuration row accepts pointer selection");
    check(nexus_v1_retail_title_menu_enter_configuration(&state) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SHOW_CONFIGURATION &&
              state.configuration_active &&
              state.configuration_row == NEXUS_V1_RETAIL_CONFIGURATION_MUSIC &&
              state.music_enabled && state.stereo_enabled &&
              !state.easy_level_enabled && state.monster_gauge_enabled,
          "English Configuration page opens with captured retail defaults");
    {
        unsigned char before[sizeof(state)];
        memcpy(before, &state, sizeof(state));
        check(nexus_v1_retail_title_menu_select_pointer(&state, 150, 153, 1) ==
                  NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT &&
              memcmp(&state, before, sizeof(state)) == 0,
              "title rows cannot be selected behind Configuration");
        state.music_enabled = 2;
        {
            unsigned char invalid[sizeof(state)];
            memcpy(invalid, &state, sizeof(state));
            check(nexus_v1_retail_title_menu_select_configuration_pointer(&state, 180, 70) ==
                      NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT &&
                  memcmp(&state, invalid, sizeof(state)) == 0,
                  "invalid settings cannot be changed through the pointer");
        }
        memcpy(&state, before, sizeof(state));
        state.menu_active = 0;
        {
            unsigned char inactive[sizeof(state)];
            memcpy(inactive, &state, sizeof(state));
            check(nexus_v1_retail_title_menu_select_configuration_pointer(&state, 180, 70) ==
                      NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT &&
                  memcmp(&state, inactive, sizeof(state)) == 0,
                  "an inactive title menu cannot receive Configuration clicks");
        }
        memcpy(&state, before, sizeof(state));
        state.selection = NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME;
        {
            unsigned char invalid[sizeof(state)];
            memcpy(invalid, &state, sizeof(state));
            check(nexus_v1_retail_title_menu_reduce(
                      &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT, 0) ==
                      NEXUS_V1_RETAIL_TITLE_MENU_RESULT_INVALID &&
                  nexus_v1_retail_title_menu_select_configuration_pointer(&state, 180, 70) ==
                      NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT &&
                  memcmp(&state, invalid, sizeof(state)) == 0,
                  "Configuration requires the Configuration title selection");
        }
        memcpy(&state, before, sizeof(state));
    }
    check(nexus_v1_retail_title_menu_select_configuration_pointer(
              &state, 100, 83) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.configuration_row == NEXUS_V1_RETAIL_CONFIGURATION_SOUND &&
              state.music_enabled && state.stereo_enabled,
          "Sound row owns its first pointer scanline without changing Music");
    check(nexus_v1_retail_title_menu_reduce(
              &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_UP, 0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.configuration_row == NEXUS_V1_RETAIL_CONFIGURATION_MUSIC,
          "Up from the Sound pointer boundary returns to Music");
    check(nexus_v1_retail_title_menu_reduce(
              &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_RIGHT, 0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CHANGED &&
              !state.music_enabled,
          "Right changes Music from the captured ON setting");
    check(nexus_v1_retail_title_menu_reduce(
              &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN, 0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.configuration_row == NEXUS_V1_RETAIL_CONFIGURATION_SOUND,
          "Down moves Configuration focus from Music to Sound");
    check(nexus_v1_retail_title_menu_reduce(
              &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT, 0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CHANGED &&
              !state.stereo_enabled,
          "Accept changes Sound from captured Stereo to Mono");
    check(nexus_v1_retail_title_menu_reduce(
              &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN, 0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              nexus_v1_retail_title_menu_reduce(
                  &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN, 0) ==
                  NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              nexus_v1_retail_title_menu_reduce(
                  &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN, 0) ==
                  NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED &&
              state.configuration_row == NEXUS_V1_RETAIL_CONFIGURATION_EXIT,
          "Down reaches the authentic Exit row after the four settings");
    check(nexus_v1_retail_title_menu_reduce(
              &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT, 0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CLOSED &&
              !state.configuration_active && state.menu_active &&
              state.selection == NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION,
          "Accept on Exit returns to the title Configuration row");
    check(nexus_v1_retail_title_menu_enter_configuration(&state) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SHOW_CONFIGURATION &&
              !state.music_enabled && !state.stereo_enabled,
          "reopening Configuration preserves changed settings in runtime state");
    check(nexus_v1_retail_title_menu_select_configuration_pointer(
              &state, 260, 115) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CHANGED &&
              state.configuration_row == NEXUS_V1_RETAIL_CONFIGURATION_LEVEL &&
              state.easy_level_enabled,
          "mouse selects the authentic Easy option by its retail sprite bounds");
    check(nexus_v1_retail_title_menu_select_configuration_pointer(
              &state, 40, 185) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CLOSED &&
              !state.configuration_active,
          "mouse activates the source-bound Exit row");
    check(nexus_v1_retail_title_menu_enter_configuration(&state) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SHOW_CONFIGURATION &&
              nexus_v1_retail_title_menu_reduce(
                  &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_LEFT, 0) ==
                  NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CHANGED &&
              state.music_enabled &&
              nexus_v1_retail_title_menu_reduce(
                  &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_LEFT, 0) ==
                  NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED,
          "Left selects Music On and repeated input leaves it selected");
    check(nexus_v1_retail_title_menu_reduce(
              &state, NEXUS_V1_RETAIL_TITLE_MENU_INPUT_BACK, 0) ==
              NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CLOSED &&
              !state.configuration_active && state.menu_active,
          "B returns from Configuration to the retail title menu");

    {
        unsigned row, side;
        for (row = 0; row < 4U; ++row) for (side = 0; side < 2U; ++side) {
            Nexus_V1_RetailTitleMenuState keyboard = state, pointer = state;
            const Nexus_V1_RetailConfigurationOption *option =
                &nexus_v1_retail_configuration_options[row * 2U + side];
            keyboard.configuration_active = pointer.configuration_active = 1;
            keyboard.configuration_row = pointer.configuration_row =
                (Nexus_V1_RetailConfigurationRow)row;
            (void)nexus_v1_retail_title_menu_reduce(&keyboard, side ?
                NEXUS_V1_RETAIL_TITLE_MENU_INPUT_RIGHT : NEXUS_V1_RETAIL_TITLE_MENU_INPUT_LEFT, 0);
            (void)nexus_v1_retail_title_menu_select_configuration_pointer(&pointer,
                option->x + option->width / 2, option->y + option->height / 2);
            check(keyboard.music_enabled == pointer.music_enabled &&
                  keyboard.stereo_enabled == pointer.stereo_enabled &&
                  keyboard.easy_level_enabled == pointer.easy_level_enabled &&
                  keyboard.monster_gauge_enabled == pointer.monster_gauge_enabled,
                  "keyboard and pointer select the same Configuration option");
        }
    }

    if (failures != 0) {
        fprintf(stderr, "test_nexus_v1_retail_title_menu: %d failure(s)\n",
                failures);
        return 1;
    }
    puts("ok: evidence-bounded Nexus retail title-menu reducer");
    return 0;
}
