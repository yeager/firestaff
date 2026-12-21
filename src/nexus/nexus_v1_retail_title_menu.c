#include "nexus_v1_retail_title_menu.h"

/* Sprite geometry used by the regional retail Configuration renderer. */
const Nexus_V1_RetailConfigurationOption
nexus_v1_retail_configuration_options[NEXUS_V1_CONFIG_OPTION_COUNT] = {
    {175, 67, 24, 13}, {205, 66, 32, 14},
    {174, 89, 64, 12}, {243, 89, 56, 12},
    {175, 111, 56, 13}, {236, 111, 40, 13},
    {175, 134, 24, 13}, {204, 133, 32, 14}
};

static int configuration_option_contains_point(
    Nexus_V1_RetailConfigurationOptionId option, int x, int y)
{
    const Nexus_V1_RetailConfigurationOption *rect =
        &nexus_v1_retail_configuration_options[option];
    return x >= rect->x && x < rect->x + rect->width &&
           y >= rect->y && y < rect->y + rect->height;
}

static int retail_title_menu_state_valid(const Nexus_V1_RetailTitleMenuState *state)
{
    return state &&
        state->selection >= NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME &&
        state->selection <= NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION &&
        (state->menu_active == 0 || state->menu_active == 1) &&
        (state->configuration_active == 0 || state->configuration_active == 1) &&
        (!state->configuration_active ||
         (state->menu_active &&
          state->selection == NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION)) &&
        state->configuration_row >= NEXUS_V1_RETAIL_CONFIGURATION_MUSIC &&
        state->configuration_row <= NEXUS_V1_RETAIL_CONFIGURATION_EXIT &&
        (state->music_enabled == 0 || state->music_enabled == 1) &&
        (state->stereo_enabled == 0 || state->stereo_enabled == 1) &&
        (state->easy_level_enabled == 0 || state->easy_level_enabled == 1) &&
        (state->monster_gauge_enabled == 0 || state->monster_gauge_enabled == 1);
}

void nexus_v1_retail_title_menu_init(Nexus_V1_RetailTitleMenuState *state)
{
    if (state) {
        state->menu_active = 0;
        state->selection = NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME;
        state->configuration_active = 0;
        state->configuration_row = NEXUS_V1_RETAIL_CONFIGURATION_MUSIC;
        state->music_enabled = 1;
        state->stereo_enabled = 1;
        state->easy_level_enabled = 0;
        state->monster_gauge_enabled = 1;
        state->marker_clock.frame = 1;
        state->marker_clock.timer = 4;
    }
}

Nexus_V1_RetailTitleMenuResult
nexus_v1_retail_title_menu_enter_configuration(
    Nexus_V1_RetailTitleMenuState *state)
{
    if (!retail_title_menu_state_valid(state) || state->menu_active != 1 ||
        state->selection != NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION) {
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_INVALID;
    }
    state->configuration_active = 1;
    state->configuration_row = NEXUS_V1_RETAIL_CONFIGURATION_MUSIC;
    return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SHOW_CONFIGURATION;
}

Nexus_V1_RetailTitleMenuResult nexus_v1_retail_title_menu_reduce(
    Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_RetailTitleMenuInput input,
    int continue_save_available)
{
    if (!retail_title_menu_state_valid(state)) {
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_INVALID;
    }

    if (state->configuration_active) {
        if (input == NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN) {
            if (state->configuration_row < NEXUS_V1_RETAIL_CONFIGURATION_EXIT) {
                state->configuration_row =
                    (Nexus_V1_RetailConfigurationRow)(
                        state->configuration_row + 1);
                return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED;
            }
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED;
        }
        if (input == NEXUS_V1_RETAIL_TITLE_MENU_INPUT_UP) {
            if (state->configuration_row > NEXUS_V1_RETAIL_CONFIGURATION_MUSIC) {
                state->configuration_row =
                    (Nexus_V1_RetailConfigurationRow)(
                        state->configuration_row - 1);
                return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED;
            }
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED;
        }
        if (input == NEXUS_V1_RETAIL_TITLE_MENU_INPUT_BACK) {
            state->configuration_active = 0;
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CLOSED;
        }
        if (input != NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT &&
            input != NEXUS_V1_RETAIL_TITLE_MENU_INPUT_LEFT &&
            input != NEXUS_V1_RETAIL_TITLE_MENU_INPUT_RIGHT) {
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
        }
        if (state->configuration_row == NEXUS_V1_RETAIL_CONFIGURATION_EXIT) {
            if (input == NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT) {
                state->configuration_active = 0;
                return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CLOSED;
            }
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED;
        }
        /* Directional input selects the corresponding visible option.
         * Accept retains the existing toggle behavior. */
        if (input == NEXUS_V1_RETAIL_TITLE_MENU_INPUT_LEFT ||
            input == NEXUS_V1_RETAIL_TITLE_MENU_INPUT_RIGHT) {
            int right = input == NEXUS_V1_RETAIL_TITLE_MENU_INPUT_RIGHT;
            int *setting = NULL;
            int value = right;
            switch (state->configuration_row) {
            case NEXUS_V1_RETAIL_CONFIGURATION_MUSIC:
                setting = &state->music_enabled; value = !right; break;
            case NEXUS_V1_RETAIL_CONFIGURATION_SOUND:
                setting = &state->stereo_enabled; break;
            case NEXUS_V1_RETAIL_CONFIGURATION_LEVEL:
                setting = &state->easy_level_enabled; break;
            case NEXUS_V1_RETAIL_CONFIGURATION_MONSTER_GAUGE:
                setting = &state->monster_gauge_enabled; value = !right; break;
            default: break;
            }
            if (!setting) return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_INVALID;
            if (*setting == value) return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED;
            *setting = value;
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CHANGED;
        }
        switch (state->configuration_row) {
        case NEXUS_V1_RETAIL_CONFIGURATION_MUSIC:
            state->music_enabled = !state->music_enabled;
            break;
        case NEXUS_V1_RETAIL_CONFIGURATION_SOUND:
            state->stereo_enabled = !state->stereo_enabled;
            break;
        case NEXUS_V1_RETAIL_CONFIGURATION_LEVEL:
            state->easy_level_enabled = !state->easy_level_enabled;
            break;
        case NEXUS_V1_RETAIL_CONFIGURATION_MONSTER_GAUGE:
            state->monster_gauge_enabled = !state->monster_gauge_enabled;
            break;
        case NEXUS_V1_RETAIL_CONFIGURATION_EXIT:
        default:
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_INVALID;
        }
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CHANGED;
    }

    if (input == NEXUS_V1_RETAIL_TITLE_MENU_INPUT_OPEN) {
        if (!state->menu_active) {
            state->menu_active = 1;
            state->selection = NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME;
            /* First visible New Game marker in the retained Ymir trace. */
            state->marker_clock.frame = 1;
            state->marker_clock.timer = 4;
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_MENU_OPENED;
        }
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED;
    }
    if (!state->menu_active) {
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    }

    if (input == NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN) {
        if (state->selection == NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME) {
            state->selection = NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE;
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED;
        }
        if (state->selection == NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE) {
            state->selection = NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION;
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED;
        }
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    }
    if (input == NEXUS_V1_RETAIL_TITLE_MENU_INPUT_UP) {
        if (state->selection == NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION) {
            state->selection = NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE;
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED;
        }
        if (state->selection == NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE) {
            state->selection = NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME;
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED;
        }
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    }

    if (input != NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT) {
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    }

    switch (state->selection) {
    case NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME:
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_START_NEW_GAME;
    case NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE:
        return continue_save_available
                   ? NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SHOW_LOAD_PANEL
                   : NEXUS_V1_RETAIL_TITLE_MENU_RESULT_NO_CONTINUE_SAVE;
    case NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION:
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SHOW_CONFIGURATION;
    default:
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_INVALID;
    }
}

Nexus_V1_RetailTitleMenuResult
nexus_v1_retail_title_menu_select_configuration_pointer(
    Nexus_V1_RetailTitleMenuState *state,
    int x,
    int y)
{
    Nexus_V1_RetailConfigurationRow row;
    static const int row_right_edge[] = {258, 319, 295, 257, 92};
    int row_changed;
    if (!retail_title_menu_state_valid(state) || state->menu_active != 1 ||
        state->configuration_active != 1 || x < 0 ||
        x >= 320 || y < 0 || y >= 224) {
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    }
    if (y >= 60 && y < 83) {
        row = NEXUS_V1_RETAIL_CONFIGURATION_MUSIC;
    } else if (y >= 83 && y < 106) {
        row = NEXUS_V1_RETAIL_CONFIGURATION_SOUND;
    } else if (y >= 106 && y < 127) {
        row = NEXUS_V1_RETAIL_CONFIGURATION_LEVEL;
    } else if (y >= 127 && y < 152) {
        row = NEXUS_V1_RETAIL_CONFIGURATION_MONSTER_GAUGE;
    } else if (y >= 179 && y < 196) {
        row = NEXUS_V1_RETAIL_CONFIGURATION_EXIT;
    } else {
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    }
    if (x < 10 || x >= row_right_edge[row]) {
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    }
    if (row == NEXUS_V1_RETAIL_CONFIGURATION_EXIT) {
        state->configuration_row = row;
        state->configuration_active = 0;
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CLOSED;
    }
    row_changed = state->configuration_row != row;
    state->configuration_row = row;
#define SELECT_VALUE(field, value) \
    do { \
        if ((field) != (value)) { \
            (field) = (value); \
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CHANGED; \
        } \
    } while (0)
    if (row == NEXUS_V1_RETAIL_CONFIGURATION_MUSIC &&
        configuration_option_contains_point(NEXUS_V1_CONFIG_MUSIC_ON, x, y)) {
        SELECT_VALUE(state->music_enabled, 1);
    } else if (row == NEXUS_V1_RETAIL_CONFIGURATION_MUSIC &&
               configuration_option_contains_point(NEXUS_V1_CONFIG_MUSIC_OFF, x, y)) {
        SELECT_VALUE(state->music_enabled, 0);
    } else if (row == NEXUS_V1_RETAIL_CONFIGURATION_SOUND &&
               configuration_option_contains_point(NEXUS_V1_CONFIG_SOUND_MONO, x, y)) {
        SELECT_VALUE(state->stereo_enabled, 0);
    } else if (row == NEXUS_V1_RETAIL_CONFIGURATION_SOUND &&
               configuration_option_contains_point(NEXUS_V1_CONFIG_SOUND_STEREO, x, y)) {
        SELECT_VALUE(state->stereo_enabled, 1);
    } else if (row == NEXUS_V1_RETAIL_CONFIGURATION_LEVEL &&
               configuration_option_contains_point(NEXUS_V1_CONFIG_LEVEL_NORMAL, x, y)) {
        SELECT_VALUE(state->easy_level_enabled, 0);
    } else if (row == NEXUS_V1_RETAIL_CONFIGURATION_LEVEL &&
               configuration_option_contains_point(NEXUS_V1_CONFIG_LEVEL_EASY, x, y)) {
        SELECT_VALUE(state->easy_level_enabled, 1);
    } else if (row == NEXUS_V1_RETAIL_CONFIGURATION_MONSTER_GAUGE &&
               configuration_option_contains_point(NEXUS_V1_CONFIG_GAUGE_ON, x, y)) {
        SELECT_VALUE(state->monster_gauge_enabled, 1);
    } else if (row == NEXUS_V1_RETAIL_CONFIGURATION_MONSTER_GAUGE &&
               configuration_option_contains_point(NEXUS_V1_CONFIG_GAUGE_OFF, x, y)) {
        SELECT_VALUE(state->monster_gauge_enabled, 0);
    }
#undef SELECT_VALUE
    return row_changed ? NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED
                       : NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED;
}

Nexus_V1_RetailTitleMenuResult nexus_v1_retail_title_menu_select_layout_pointer(
    Nexus_V1_RetailTitleMenuState *state,
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count, int x, int y)
{
    const Nexus_V1_TitleMenuLayoutSprite *labels[3] = {NULL, NULL, NULL};
    size_t i;
    int row, hit = -1;
    unsigned marker_flags = 0;
    uint16_t marker_id = 0;
    if (!retail_title_menu_state_valid(state) || !layout || count != NEXUS_V1_TITLE_MENU_SPRITE_COUNT ||
        state->menu_active != 1 || state->configuration_active != 0 ||
        state->selection < NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME ||
        state->selection > NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION ||
        x < 0 || x >= 320 || y < 0 || y >= 224)
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    for (i = 0; i < count; ++i) {
        const Nexus_V1_TitleMenuLayoutSprite *sprite = &layout[i];
        if (sprite->sprite_id >= 0x336U && sprite->sprite_id <= 0x344U) {
            unsigned flag;
            if (sprite->width != 24U || sprite->height != 24U ||
                (sprite->control_flags != 0 && sprite->control_flags != 0x10U) ||
                (marker_id && marker_id != sprite->sprite_id))
                return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
            flag = sprite->control_flags ? 2U : 1U;
            if (marker_flags & flag)
                return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
            marker_flags |= flag;
            marker_id = sprite->sprite_id;
            continue;
        }
        if (sprite->sprite_id < 0x330U || sprite->sprite_id > 0x335U)
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
        row = (sprite->sprite_id - 0x330U) / 2U;
        /* These dimensions match the corresponding TITLE.BIN descriptors. */
        if (labels[row] || (sprite->sprite_id & 1U) !=
                (unsigned)(row == (int)state->selection) ||
            sprite->control_flags != 0U ||
            sprite->width != (row == 2 ? 104U : 64U) || sprite->height != 8U)
            return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
        labels[row] = sprite;
    }
    if (marker_flags != 3U) return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    for (row = 0; row < 3; ++row) {
        const Nexus_V1_TitleMenuLayoutSprite *a = labels[row];
        int other;
        if (!a) return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
        for (other = 0; other < row; ++other) {
            const Nexus_V1_TitleMenuLayoutSprite *b = labels[other];
            if (a->x < (int)b->x + b->width && b->x < (int)a->x + a->width &&
                a->y < (int)b->y + b->height && b->y < (int)a->y + a->height)
                return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
        }
        if (x >= a->x && x < (int)a->x + a->width &&
            y >= a->y && y < (int)a->y + a->height) hit = row;
    }
    if (hit < 0) return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    if ((int)state->selection == hit)
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED;
    state->selection = (Nexus_V1_RetailTitleMenuSelection)hit;
    return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED;
}

Nexus_V1_RetailTitleMenuResult nexus_v1_retail_title_menu_select_pointer(
    Nexus_V1_RetailTitleMenuState *state,
    int x,
    int y,
    int configuration_renderable)
{
    Nexus_V1_RetailTitleMenuSelection selection;

    if (!retail_title_menu_state_valid(state) || state->menu_active != 1 || state->configuration_active != 0 ||
        x < 0 || y < 0 ||
        state->selection < NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME ||
        state->selection > NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION) {
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    }

    /* These row bounds are the VDP1 text command extents retained by
     * verify_nexus_title_sprite_screenshot.py. The Ymir screenshot is 2x the
     * 320x224 native coordinate space. */
    if (y >= 153 && y < 161 && x >= 129 && x < 193) {
        selection = NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME;
    } else if (y >= 165 && y < 173 && x >= 128 && x < 192) {
        selection = NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE;
    } else if (configuration_renderable && y >= 177 && y < 185 &&
               x >= 109 && x < 213) {
        selection = NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION;
    } else {
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT;
    }

    if (state->selection == selection) {
        return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED;
    }
    state->selection = selection;
    return NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED;
}
