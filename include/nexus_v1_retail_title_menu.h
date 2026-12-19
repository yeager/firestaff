#ifndef NEXUS_V1_RETAIL_TITLE_MENU_H
#define NEXUS_V1_RETAIL_TITLE_MENU_H

#include "nexus_v1_title_menu_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Evidence-bounded reducer for the Japanese retail title-menu observations
 * retained in docs/nexus/nexus_startup.md. This models menu selection and semantic
 * actions and shared option geometry. Pixel rendering belongs to the renderer.
 */
typedef enum {
    NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME = 0,
    NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE = 1,
    NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION = 2
} Nexus_V1_RetailTitleMenuSelection;

typedef enum {
    NEXUS_V1_RETAIL_TITLE_MENU_INPUT_OPEN = 0,
    NEXUS_V1_RETAIL_TITLE_MENU_INPUT_DOWN = 1,
    NEXUS_V1_RETAIL_TITLE_MENU_INPUT_UP = 2,
    NEXUS_V1_RETAIL_TITLE_MENU_INPUT_ACCEPT = 3,
    NEXUS_V1_RETAIL_TITLE_MENU_INPUT_LEFT = 4,
    NEXUS_V1_RETAIL_TITLE_MENU_INPUT_RIGHT = 5,
    NEXUS_V1_RETAIL_TITLE_MENU_INPUT_BACK = 6,
    NEXUS_V1_RETAIL_TITLE_MENU_INPUT_UNSUPPORTED = 7
} Nexus_V1_RetailTitleMenuInput;

typedef enum {
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_INVALID = 0,
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_MENU_OPENED = 1,
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED = 2,
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED = 3,
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_START_NEW_GAME = 4,
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_NO_CONTINUE_SAVE = 5,
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SHOW_LOAD_PANEL = 6,
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SHOW_CONFIGURATION = 7,
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT = 8,
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CHANGED = 9,
    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_CONFIGURATION_CLOSED = 10
} Nexus_V1_RetailTitleMenuResult;

typedef enum {
    NEXUS_V1_RETAIL_CONFIGURATION_MUSIC = 0,
    NEXUS_V1_RETAIL_CONFIGURATION_SOUND = 1,
    NEXUS_V1_RETAIL_CONFIGURATION_LEVEL = 2,
    NEXUS_V1_RETAIL_CONFIGURATION_MONSTER_GAUGE = 3,
    NEXUS_V1_RETAIL_CONFIGURATION_EXIT = 4
} Nexus_V1_RetailConfigurationRow;

/* Retail Configuration option sprite positions in native screen coordinates.
 * The pointer uses their horizontal extents within the corresponding row. */
typedef enum {
    NEXUS_V1_CONFIG_MUSIC_ON,
    NEXUS_V1_CONFIG_MUSIC_OFF,
    NEXUS_V1_CONFIG_SOUND_MONO,
    NEXUS_V1_CONFIG_SOUND_STEREO,
    NEXUS_V1_CONFIG_LEVEL_NORMAL,
    NEXUS_V1_CONFIG_LEVEL_EASY,
    NEXUS_V1_CONFIG_GAUGE_ON,
    NEXUS_V1_CONFIG_GAUGE_OFF,
    NEXUS_V1_CONFIG_OPTION_COUNT
} Nexus_V1_RetailConfigurationOptionId;

typedef struct {
    int x, y, width, height;
} Nexus_V1_RetailConfigurationOption;

extern const Nexus_V1_RetailConfigurationOption
    nexus_v1_retail_configuration_options[NEXUS_V1_CONFIG_OPTION_COUNT];

typedef struct {
    int menu_active;
    Nexus_V1_RetailTitleMenuSelection selection;
    int configuration_active;
    Nexus_V1_RetailConfigurationRow configuration_row;
    int music_enabled;
    int stereo_enabled;
    int easy_level_enabled;
    int monster_gauge_enabled;
    Nexus_V1_TitleMenuMarkerClock marker_clock;
} Nexus_V1_RetailTitleMenuState;

/* The cold-boot capture shows NEW GAME selected initially. */
void nexus_v1_retail_title_menu_init(Nexus_V1_RetailTitleMenuState *state);

/*
 * OPEN begins at the observed start prompt. Down and Up navigate only between
 * observed retail choices. Accept actions reflect retained retail
 * observations; `continue_save_available` must be derived
 * by the caller from real save media, never inferred by this reducer.
 * Unsupported directions and unobserved movement beyond CONFIGURATION leave
 * state unchanged and return UNVERIFIED_INPUT.
 * On Configuration, Left and Right select the corresponding visible option.
 * Repeating the same direction leaves the setting unchanged.
 */
Nexus_V1_RetailTitleMenuResult nexus_v1_retail_title_menu_reduce(
    Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_RetailTitleMenuInput input,
    int continue_save_available);

/* Enter the source-authenticated regional retail Configuration page. */
Nexus_V1_RetailTitleMenuResult
nexus_v1_retail_title_menu_enter_configuration(
    Nexus_V1_RetailTitleMenuState *state);

/* Select a source-bound title row from authenticated retail sprite rectangles
 * in 320x224 Saturn screen coordinates. `configuration_renderable` is true
 * only for a region whose selected Configuration sprites are source-bound. */
/* Select using the current regional DM.BIN layout in emission order.
 * Marker sprites are excluded from hit testing. Invalid or overlapping
 * label rectangles leave the state unchanged. */
Nexus_V1_RetailTitleMenuResult nexus_v1_retail_title_menu_select_layout_pointer(
    Nexus_V1_RetailTitleMenuState *state,
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count, int x, int y);

Nexus_V1_RetailTitleMenuResult nexus_v1_retail_title_menu_select_pointer(
    Nexus_V1_RetailTitleMenuState *state,
    int x,
    int y,
    int configuration_renderable);

Nexus_V1_RetailTitleMenuResult
nexus_v1_retail_title_menu_select_configuration_pointer(
    Nexus_V1_RetailTitleMenuState *state,
    int x,
    int y);

#ifdef __cplusplus
}
#endif

#endif
