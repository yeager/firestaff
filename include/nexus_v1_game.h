
#ifndef NEXUS_V1_GAME_H
#define NEXUS_V1_GAME_H
#include <stdint.h>
#include <stddef.h>
#include "nexus_v1_dungeon.h"
#include "nexus_v1_saturn_event.h"

/* Nexus V1 game state — ties together DM1 logic + Nexus 3D assets. */

/* DMWeb identifies LEV00.DGN as the title-sequence entrance image and
 * LEV01.DGN as the Hall of Champions where the game starts.  Keep this
 * distinction explicit so a title asset cannot become a playable map. */
#define NEXUS_V1_TITLE_LEVEL 0
#define NEXUS_V1_FIRST_PLAYABLE_LEVEL 1
#define NEXUS_V1_RETAIL_START_TABLE_OFFSET 0x39550U
#define NEXUS_V1_RETAIL_START_TABLE_ENTRY_COUNT 16
#define NEXUS_V1_RETAIL_START_TABLE_ENTRY_SIZE 8U

typedef struct {
    int level;
    int enabled;
    int x;
    int y;
    uint16_t retail_heading;
    int party_dir;
} Nexus_V1_RetailStartEntry;

typedef enum {
    NEXUS_V1_DUNGEON_START_MISSING = 0,
    NEXUS_V1_DUNGEON_START_READY = 1,
    NEXUS_V1_DUNGEON_START_BLOCKED_LEVEL = 2,
    NEXUS_V1_DUNGEON_START_BLOCKED_COORDINATE = 3,
    NEXUS_V1_DUNGEON_START_BLOCKED_CELL = 4,
    NEXUS_V1_DUNGEON_START_BLOCKED_DIRECTION = 5,
    NEXUS_V1_DUNGEON_START_BLOCKED_SCENE = 6
} Nexus_V1_DungeonStartStatus;

typedef struct {
    Nexus_V1_DungeonStartStatus status;
    int level;
    int requested_x;
    int requested_y;
    int requested_dir;
    int party_x;
    int party_y;
    int party_dir;
    int square_type;
    uint16_t collision_ref;
    uint16_t post_grid_0x30_ref;
    int dmweb_container;
    int dgn_cell_consumed;
    int blocks_runtime;
    int fallback_visuals_permitted;
    /* Immutable retail New Game placement, when established by the launcher. */
    int saturn_initial_placement_bound;
    uint8_t saturn_initial_placement[16];
} Nexus_V1_DungeonStartReceipt;

typedef struct Nexus_V1_GameState {
    int debug_enabled;
    int current_level;
    int party_x, party_y, party_dir;
    int champion_count;
    int tick_count;        /* total game ticks since start */
    int game_started;
    int needs_redraw;
    const char *data_dir;
    char level_path[512];
    Nexus_V1_DungeonStartReceipt dungeon_start;
    /* Once the party leaves the initial cell, its initial subcell pose no
     * longer describes the live party, even if it later returns there. */
    int saturn_start_cell_departed;
    /* A source-owned continuous pose, bound only while the grid pose agrees. */
    int saturn_live_pose_bound;
    /* Once a source pose is bound, rendering requires a fresh source pose
     * after any grid or direction change. */
    int saturn_live_pose_required;
    int saturn_live_level, saturn_live_direction;
    uint8_t saturn_live_placement[16];
    int32_t saturn_live_height;
    uint16_t saturn_live_heading;
    Nexus_V1_SaturnEventQueue saturn_events;
} Nexus_V1_GameState;

void nexus_v1_game_init(Nexus_V1_GameState *state, const char *data_dir);
void nexus_v1_game_init_with_debug(Nexus_V1_GameState *state,
                                  const char *data_dir, int debug_enabled);
int nexus_v1_game_load_level(Nexus_V1_GameState *state, int level);
/* Parse one entry from the authentic DM.BIN start table. The caller must
 * authenticate DM.BIN before passing its bytes. Direction is resolved only
 * for cardinal headings established by the retail vector producer and
 * paired movement captures. */
int nexus_v1_game_parse_retail_start_entry(
    const uint8_t *dm_bin, size_t dm_bin_size, int level,
    Nexus_V1_RetailStartEntry *out_entry);
/* Retail New Game stores this vertical offset at SH-2 0x06021090. */
#define NEXUS_V1_RETAIL_NEW_GAME_VERTICAL_OFFSET 0xe666
/* Construct the initial placement observed for the retail New Game route.
 * The caller authenticates DM.BIN. Output is unchanged on failure. */
int nexus_v1_game_retail_new_game_placement(const uint8_t *dm_bin,
    size_t dm_bin_size, uint8_t placement[16]);
int nexus_v1_game_resolve_dungeon_start(
    const Nexus_V1_Level *level,
    int requested_level,
    int requested_x,
    int requested_y,
    int requested_dir,
    Nexus_V1_DungeonStartReceipt *out_receipt);
int nexus_v1_game_apply_dungeon_start(
    Nexus_V1_GameState *state,
    const Nexus_V1_DungeonStartReceipt *receipt);
/* Synchronize the authoritative grid pose without reviving the initial
 * subcell placement after a departure. Turning preserves that placement. */
void nexus_v1_game_sync_pose(Nexus_V1_GameState *state, int level,
                            int x, int y, int direction);
/* Bind a source placement and its independently owned height and heading to
 * the current grid pose. The caller supplies source state. Invalid input
 * leaves the game unchanged. Grid or direction changes invalidate the bind. */
int nexus_v1_game_bind_saturn_pose(Nexus_V1_GameState *state,
    const uint8_t *placement, size_t size, int32_t height, uint16_t heading);
/* Resolve the terrain height from the active DGN and add the separately
 * owned vertical offset before binding the source pose. */
int nexus_v1_game_bind_saturn_pose_from_level(Nexus_V1_GameState *state,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *placement,
    size_t placement_size, int32_t vertical_offset, uint16_t heading);
/* Advance a bound source placement using caller-owned travel timing and
 * collision scratch. The caller authenticates the level and DM.BIN. Return
 * 1 after committing a clear step, 0 for a collision, or -1 for invalid
 * input. A collision leaves the game unchanged. The response is written only
 * after the source collision dispatch succeeds. Sliding remains caller-owned. */
int nexus_v1_game_advance_saturn_pose(Nexus_V1_GameState *state,
    const Nexus_V1_Level *level, const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, uint16_t travel_angle,
    int32_t remaining, int32_t rate, int32_t ticks, int32_t probe_scale,
    int32_t vertical_offset, const uint16_t retained_secondary[5],
    uint16_t scratch, uint32_t *response);
/* Execute the source's single collision retry using the caller-owned actor
 * record. Its placement must describe the same pose as state. Return 0 when
 * no retry is requested or the retry collides, 1 on commit, and -1 for invalid
 * inputs. A failed retry leaves the pose unchanged. */
int nexus_v1_game_retry_saturn_pose(Nexus_V1_GameState *state,
    const Nexus_V1_Level *level, const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, uint32_t collision_response,
    const uint8_t *actor, size_t actor_size, int32_t travel_scale,
    int32_t vertical_offset, const uint16_t retained_secondary[5],
    uint16_t scratch, uint32_t *response);
const char *nexus_v1_dungeon_start_status_name(
    Nexus_V1_DungeonStartStatus status);

/* CDDA level mapping is not authenticated. The retail disc declares tracks
 * 2-9, but no level selector or host playback route is source-bound yet. */
int nexus_v1_cd_track_for_level(int level);

/* Event system — 61 event types from DM.BIN yam\event.c.
 * String table at DM.BIN 0x036D04-0x037024. */
typedef enum {
    NEXUS_EV_NO_EVENT = 0,
    NEXUS_EV_SOFT_RESET,
    NEXUS_EV_DEBUG,
    NEXUS_EV_GO_FORWARD,
    NEXUS_EV_GO_BACKWARD,
    NEXUS_EV_GO_RIGHT,
    NEXUS_EV_GO_LEFT,
    NEXUS_EV_TURN_LEFT,
    NEXUS_EV_TURN_RIGHT,
    NEXUS_EV_CHG_VIEW,
    NEXUS_EV_GET_ITEM,
    NEXUS_EV_CANCEL,
    NEXUS_EV_INVENTORY,
    NEXUS_EV_EXIT_INV,
    NEXUS_EV_CHG_EXTINFO,
    NEXUS_EV_LEV_BOX,
    NEXUS_EV_SET_LEAD,
    NEXUS_EV_GO_3DVIEW,
    NEXUS_EV_SELECT_3DVIEW,
    NEXUS_EV_EXIT_3DVIEW,
    NEXUS_EV_FINDNEXT_3DVIEW,
    NEXUS_EV_GO_SPELL,
    NEXUS_EV_EXIT_SPELL,
    NEXUS_EV_MODE_CHG,
    NEXUS_EV_GO_MAP,
    NEXUS_EV_REST_PARTY,
    NEXUS_EV_WAKE_UP,
    NEXUS_EV_PAUSE_GAME,
    NEXUS_EV_RESUME_GAME,
    NEXUS_EV_DYNAMIC,
    NEXUS_EV_GETITEM,
    NEXUS_EV_SPELL,
    NEXUS_EV_DO_SPELL,
    NEXUS_EV_SPELL_CMD,
    NEXUS_EV_INV_SLOT,
    NEXUS_EV_CHG_PLAYER,
    NEXUS_EV_LOCKON,
    NEXUS_EV_INV_SEL,
    NEXUS_EV_OK,
    NEXUS_EV_RING_SELECT,
    NEXUS_EV_LIST_BOX,
    NEXUS_EV_SUBSQ,
    NEXUS_EV_MOUSE_EXIT,
    NEXUS_EV_MOTION_CHG,
    NEXUS_EV_INV_EQUIP,
    NEXUS_EV_PBOX,
    NEXUS_EV_MOUSE_CLICK,
    NEXUS_EV_EXIT,
    NEXUS_EV_CHG_SPD,
    NEXUS_EV_WIN_OK,
    NEXUS_EV_ANL_MOV,
    NEXUS_EV_ANL_MOV2,
    NEXUS_EV_ANL_RING,
    NEXUS_EV_ANL_LOOK,
    NEXUS_EV_PLRSET,
    NEXUS_EV_SAVE,
    NEXUS_EV_SAVELOAD,
    NEXUS_EV_WAIT,
    NEXUS_EV_SEMI_AUTO,
    NEXUS_EV_TITLE,
    NEXUS_EV_CONFIG,
    NEXUS_EV_COUNT
} Nexus_EventType;

typedef struct {
    Nexus_EventType type;
    int param1;
    int param2;
} Nexus_Event;

/* A valid event type is not a dispatch receipt.  The retail Saturn event
 * owner, SLEV callback and SDDRVS state writes are still uncaptured. */
#define NEXUS_V1_EVENT_DISPATCH_UNBOUND (-2)

const char *nexus_v1_event_name(Nexus_EventType ev);

/* Verify the DM.BIN event-name string pool without admitting dispatch
 * semantics. Source: European retail DM.BIN 0x036D04..0x03702F. */
int nexus_v1_event_table_receipt(const uint8_t *dm_bin, int dm_bin_size,
                                 int *out_event_count);

int nexus_v1_event_dispatch(Nexus_V1_GameState *state, const Nexus_Event *ev);

/* Event names are a DM.BIN receipt only.  No event→NEXUS_CMD_* mapping is
 * admitted until the Saturn event owner and command queue are captured. */
int nexus_v1_event_to_command(Nexus_EventType ev);

#endif
