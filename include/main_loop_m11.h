#ifndef FIRESTAFF_MAIN_LOOP_M11_H
#define FIRESTAFF_MAIN_LOOP_M11_H

#include "menu_startup_m12.h"
#include "audio_sdl_m11.h"
#include "gamepad_config_m12.h"

#include <stddef.h>
#include <stdint.h>

/*
 * main_loop_m11 — M11 Phase A stub.
 *
 * Phase A only needs a tiny driver: open a window, pump events for a
 * bounded duration, then close. The full semi-fixed timestep main loop
 * (tick orchestrator + render interpolation + audio pump) arrives in
 * Phase I.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct M11_GameViewState;

/* Focused original-media probe for the production opt-in Modern presenter. */
int M11_MainLoop_TestPresentDm1ModernScene(
    const struct M11_GameViewState *view, const unsigned char *indexed);
/* Present through the host and round-trip one source point through mouse and touch. */
int M11_MainLoop_TestPresentDm1ModernGameFrame(
    const struct M11_GameViewState *view,int sourceX,int sourceY);
int M11_MainLoop_TestCopyDm1ModernMaterialIds(uint16_t *ids, size_t capacity);
/* CPU/full-readback diagnostic, two floats per viewport pixel. */
int M11_MainLoop_TestCopyDm1ModernVelocity(float *velocity, size_t capacity);

/* Emit host, CPU, display, and renderer diagnostics for --debug. */
void M11_Debug_LogHardware(void);

/* Options passed to the Phase-A stub loop. */
typedef struct {
    int windowWidth;       /* Default: 640 */
    int windowHeight;      /* Default: 400 */
    int scaleMode;         /* M11_SCALE_* */
    int scaleModeOverride; /* Non-zero when --scale-mode was supplied. */
    int presentationModeOverride; /* M12_PRESENTATION_V*, -1 keeps config. */
    int windowModeOverride; /* M11_WINDOW_MODE_*, -1 keeps config. */
    int vsyncOverride;      /* 0/1, -1 keeps config. */
    int musicEnabledOverride; /* 0/1, -1 keeps the saved launcher choice. */
    int languageOverride;   /* M12 UI-language index, -1 keeps saved/AUTO policy. */
    int durationMs;        /* <0 = run until exit, 0 = close
                              immediately after one present. */
    int presentEveryMs;    /* How often to present during the loop.
                              Default 16 (≈60Hz). */
    const char* script;    /* Optional comma-separated input script:
                              up,down,left,right,enter,action,esc and click:x:y.
                              A click emits press and release. waitN / wait:N
                              pauses later tokens for N loop frames; boot-probe
                              mode advances N source frames. */
    const char* dataDir;   /* Optional override for asset detection.
                              Falls back to FIRESTAFF_DATA. */
    const char* savePath;  /* Optional validated save to resume after launch. */
    /* Launch the separate original Atari R1 CSB Utility Disk Hint Oracle. */
    int csbHintOracle;
    /* Open the verified FM Towns C06 CSB Utility Disk directly. */
    int csbFmtownsUtilityDisk;
    /* Explicit hash-verified PC-English GRAPHICS.DAT companion for a
       Japanese DM2 FM Towns launch.  The boot layer consumes it only in RAM;
       it is never extracted beside the selected game media. */
    const char* dm2EnglishCompanionPath;
    const char* gameId;    /* Optional game to pre-select: dm1, csb, dm2,
                              nexus, theron. Overrides auto-detection. */
    int architectureOverride; /* M12_ARCH_*; -1 keeps the saved/menu choice.
                                 --fm-towns is the shorthand for
                                 M12_ARCH_FM_TOWNS. */
    int csbFmtownsJapanese; /* Select the verified CSB F31J package rather
                               than the architecture's default F31E row. */
    int dm1FmtownsJapanese; /* Select the verified DM1 JDM.EXP/JDATA package
                               rather than the default EDM.EXP/DATA row. */
    int directLaunch;      /* Non-zero when --game should bypass M12. */
    int menuRequested;     /* --menu wins over --game regardless of CLI order. */
    int bootProbe;         /* Non-zero for deterministic --game boot smoke:
                              prepare/open selected-entry startup, then exit. */
    int bootProbeFrames;   /* Optional M11 idle frames to advance before
                              the boot-probe receipt is printed. */
    const char* bootProbeExpectPhase; /* Optional exact startupPhase expected
                                         after boot-probe frames/script. */
    int bootProbeExpectRuntime; /* Require startup inactive + level loaded. */
    int bootProbeExpectParty;   /* Require exact party x,y,dir receipt. */
    int bootProbeExpectPartyX;
    int bootProbeExpectPartyY;
    int bootProbeExpectPartyDir;
    int bootProbeExpectChampions; /* Require exact champion/party count. */
    int bootProbeExpectChampionCount;
    int bootProbeExpectLevelLoaded; /* -1 ignore, otherwise exact 0/1. */
    const char* bootProbeExpectAssetMd5; /* Optional exact boot asset MD5. */
    int bootProbeExpectMap; /* Require exact receipt map/level index. */
    int bootProbeExpectMapIndex;
    int bootProbeExpectRuntimeTickMin; /* Require runtimeTick >= this value. */
    int bootProbeExpectRuntimeTickMax; /* Require runtimeTick <= this value. */
    int bootProbeExpectStartupActive; /* -1 ignore, otherwise exact 0/1. */
    int bootProbeExpectStartupFrameMin; /* Require startupFrame >= value. */
    int bootProbeExpectStartupFrameMax; /* Require startupFrame <= value. */
    const char* bootProbeExpectStartupAnimation; /* Optional exact animation id. */
    int bootProbeExpectStartupAnimationActive; /* -1 ignore, otherwise exact. */
    int bootProbeExpectTitleFrameMin; /* Require startupTitleFrame >= value. */
    int bootProbeExpectTitleFrameMax; /* Require startupTitleFrame <= value. */
    int bootProbeExpectTitleFrameBoundary; /* Exact startupTitleFrameMax. */
    int bootProbeExpectTitleReady; /* -1 ignore, otherwise exact 0/1. */
    int bootProbeExpectDm1HoCFullGraphics; /* Require complete DM1 HoC receipt. */
    int bootProbeExpectDm1HoCReleaseAppCapture; /* Require launcher/release HoC route. */
    int verbose;
    int debug;
    int debugFullRedraw;
    int retroAchievementsEnabled;
    int showFpsOverlay;
    int retroAchievementsHardcore;
    const char* retroAchievementsUser;
    const char* retroAchievementsToken;
    const char* retroAchievementsEndpoint;
    int theronNativeMouse; /* Explicit physical PCE mouse opt-in. */
} M11_PhaseA_Options;

void M11_PhaseA_SetDefaultOptions(M11_PhaseA_Options* opts);

/* Run the Phase-A proof-of-life loop. Returns 0 on clean shutdown, non-
   zero on error. Safe to call multiple times (each call initialises +
   tears down the render module). */
int  M11_PhaseA_Run(const M11_PhaseA_Options* opts);
void M11_ApplyStartupMenuRuntime(M12_StartupMenuState* menuState);

/* Validate a boot-probe input script without opening SDL or game data.
   Returns the number of unrecognized tokens. If firstInvalidOut is not NULL,
   the first invalid token is copied there as a NUL-terminated string. */
int M11_BootProbeScript_Validate(const char* script,
                                 char* firstInvalidOut,
                                 size_t firstInvalidOutSize);

/* Prepare the same selected-entry launch request used by CLI --game.
   This is the testable half of direct launch: --game may bypass the visible
   M12 menu, but it must still select a hash-available game entry and enter
   M11 through M12_StartupMenu_GetLaunchIntent() /
   M11_GameView_OpenSelectedMenuEntry(), not through a per-game shortcut. */
int M11_PrepareDirectLaunchForGame(M12_StartupMenuState* menuState,
                                   const char* gameId);

/* Map a point from the active presented game surface back to the source
   320x200 DM1 framebuffer. Original's selected host target and V2.1/V2.2
   pass their presentation resolution here before source-locked mouse-zone
   dispatch; source-sized Original remains a no-op. */
int M11_MapPresentedGamePointToSourceForPresentation(int presentationMode,
                                                     int presentationWidth,
                                                     int presentationHeight,
                                                     int* x,
                                                     int* y);

/* Map a point from the source-locked 320x200 DM1 framebuffer out to
   the active presented game surface. The inverse of
   M11_MapPresentedGamePointToSourceForPresentation(), used by touch
   overlay hit-tests, HUD button bounds, and mouse cursor positions
   that need to land on the *presented* surface (V2.0 = 640x400;
   Original host targets and V2.1/V2.2 = user-selected
   320x200..7680x2160). Source-sized V1 Original is a pass-through;
   selected targets require positive extents. */
int M11_MapSourcePointToPresentedForPresentation(int presentationMode,
                                                 int presentationWidth,
                                                 int presentationHeight,
                                                 int* x,
                                                 int* y);

/* Translate the launcher gamepad action vocabulary into the shared M11
   input tokens.  The live SDL event path uses these tokens for every game;
   CSB then consumes them through its source-backed COMMAND.C dispatcher. */
M12_MenuInput M11_GamepadActionToMenuInput(M12_InputAction action,
                                           int gameplayActive);
/* Add currently held configured gamepad controls to the Theron pad
 * snapshot. The caller owns focus and the source IRQ sampling boundary. */
uint8_t M11_TheronHeldGamepadPad(const M12_GamepadStatus *status,
    const M12_GamepadMap *map, uint8_t held);
/* Axes that can drive the native Theron standard pad when configured
 * with a movement or turn role. Other roles remain inactive. */
const SDL_GamepadAxis *M11_TheronGamepadMovementAxes(size_t *count);
M12_MenuInput M11_GamepadAxisToMenuInput(SDL_GamepadAxis axis,
                                         M12_AxisRole role,
                                         int processedValue,
                                         int gameplayActive);
/* Route horizontal arrows to launcher views that edit a selected value.
 * Active game input keeps its existing movement mapping. */
M12_MenuInput M11_StartupHorizontalKeyInput(
    int keycode,
    const M12_StartupMenuState* menuState,
    int gameplayActive,
    int textEditingActive);

/* Theron host controls. W/S are forward/backward, A/D are the original
   lower-panel left/right steps during startup/menu routing. Dungeon keyboard
   movement follows DM1: arrows/A/D strafe, Q/E/Home/End turn, and the keypad
   uses the same direction layout. Mouse button 1/2 are Button I/II, and a
   short/long touch is the same Button I/II pair. */
M12_MenuInput M11_TheronNavigationInputFromScancode(int scancode);
/* Nexus D-pad-compatible turn aliases, restricted by the caller to Nexus. */
M12_MenuInput M11_NexusMovementInputFromScancode(int scancode);
/* Enumerate the configured primary and secondary movement bindings. */
enum { M11_NEXUS_MOTION_BINDING_COUNT = 12 };
int M11_NexusMotionBindingScancode(int index);
/* Return/Space are title-menu Accept only while the Nexus title is active. */
M12_MenuInput M11_NexusStartupMenuInputFromScancode(int scancode,
                                                    int title_active);
M12_MenuInput M11_NexusLeaderInputFromScancode(int scancode, int shift_down);
M12_MenuInput M11_NexusPointerInputFromScancode(int scancode);
/* Map a host pointer direction to the retail cursor vector index. */
int M11_NexusPointerDirectionFromInput(M12_MenuInput input, unsigned *direction);
M12_MenuInput M11_NexusPointerInputFromDirections(int up, int down,
                                                  int left, int right);
M12_MenuInput M11_NexusPointerToggleInputFromScancode(int scancode);
M12_MenuInput M11_NexusStartInputFromScancode(int scancode);
/* Shift plus a vertical movement key controls the Nexus camera. */
int M11_NexusViewSelectorFromScancode(int scancode, int shift_down);
/* Translate a Nexus movement control into the native mechanics command. */
int M11_NexusMovementCommandFromInput(M12_MenuInput input);
M12_MenuInput M11_NexusMovementPadInputAt(
    int x, int y, int x1, int y1, int x2, int y2);
M12_MenuInput M11_TheronNavigationInputFromKeycode(int keycode);
uint8_t M11_TheronNativeControlBitFromScancode(int scancode);
M12_MenuInput M11_TheronGameplayInputFromScancode(int scancode);
M12_MenuInput M11_TheronHeldMotionInputFromScancode(int scancode,
                                                    int buttonIIHeld);
/* Poll the Theron held-motion aliases from a caller-provided SDL keyboard
   state. This keeps the SDL event-loop poller testable without SDL globals. */
M12_MenuInput M11_TheronHeldMotionInputFromKeyboardState(
    const uint8_t* keys, int keyCount, int buttonIIHeld);
M12_MenuInput M11_TheronGameplayInputFromKeycode(int keycode);
M12_MenuInput M11_TheronGameplayInputFromScancodeWithButtonII(
    int scancode, int buttonIIHeld);
M12_MenuInput M11_TheronGameplayInputFromKeycodeWithButtonII(
    int keycode, int buttonIIHeld);
M12_MenuInput M11_TheronMouseButtonToInput(int button);
M12_MenuInput M11_TheronControlPanelInputWithButtonII(
    M12_MenuInput input, int buttonIIHeld);
M12_MenuInput M11_TheronTouchButtonInput(int longPress);

typedef enum {
    M11_THERON_START_HOLD_NONE = 0,
    M11_THERON_START_HOLD_KEYBOARD = 1,
    M11_THERON_START_HOLD_MOUSE = 2,
    M11_THERON_START_HOLD_GAMEPAD = 3
} M11_TheronStartHoldSource;

typedef struct {
    uint32_t started_ms;
    uint32_t device_id;
    M11_TheronStartHoldSource source;
    int code;
    int pointer_x;
    int pointer_y;
    M12_MenuInput input;
} M11_TheronStartHoldState;

void M11_TheronStartHoldReset(M11_TheronStartHoldState* state);
void M11_TheronStartHoldBegin(M11_TheronStartHoldState* state,
                              M11_TheronStartHoldSource source,
                              uint32_t device_id,
                              int code,
                              M12_MenuInput input,
                              uint32_t now_ms,
                              int pointer_x,
                              int pointer_y);
M12_MenuInput M11_TheronStartHoldEnd(M11_TheronStartHoldState* state,
                                     M11_TheronStartHoldSource source,
                                     uint32_t device_id,
                                     int code,
                                     uint32_t now_ms);

/* Apply the launcher's 0..128 host volumes to a temporary intro owner
 * before it queues source audio. NULL menu leaves the audio defaults intact. */
int M11_ApplyIntroAudioPreferences(M11_AudioState* audio,
                                   const M12_StartupMenuState* menu);

/* Bind only the authenticated SONG.DAT beside the selected GRAPHICS.DAT.
 * Missing/incompatible companions clear any opportunistic Init binding. */
int M11_BindIntroSongForSelectedGraphics(M11_AudioState* audio,
                                          const char* graphicsPath);

/* Headless video has no desktop focus; all other drivers honor the setting. */
int M11_FocusPauseRequired(int enabled, int hasFocus, const char* videoDriver);

/* Resolve whether the configured gamepad map may consume SDL controller
   events for a launcher input mode. `configuredEnabled` preserves an
   operator's persisted gamepad.toml choice; M12 modes 1 (keyboard/mouse) and
   2 (touch) additionally suppress the controller route. */
int M11_GamepadEnabledForInputMode(int inputModeIndex, int configuredEnabled);

/* Held keyboard/gamepad movement is sampled at the source input boundary,
   rather than relying on host autorepeat events.  DM1 and CSB share the
   ReDMCSB GAMELOOP.C command-wait loop; other game runtimes own different
   input clocks. */
int M11_InputSourceSupportsHeldMotion(const char* sourceId, int active);
int M11_InputHeldMotionSampleReady(int useElapsedClock, int sourceReady,
                                   uint32_t elapsedMs, uint32_t intervalMs);
/* Whether a movement key pressed at PRESSEDMS and still down repeats at NOWMS. */
int M11_InputHeldMotionRepeats(uint64_t pressedMs, uint64_t nowMs);
/* 1 when a stick leaves the middle to a side it was not held on. */
int M11_GamepadAxisEdge(int8_t *held, int processedValue);
int M11_GamepadTriggerHeld(int held, int rawValue);
/* How far the right stick moves the pointer, in window points. */
float M11_GamepadPointerStep(int processedValue, uint32_t elapsedMs, int windowHeight);
/* How far a place dx,dy away is for a push in direction stepX,stepY, straight
 * ahead counting much less than sideways; negative when it does not lie that way. */
float M11_GamepadJumpCost(float dx, float dy, int stepX, int stepY);
/* The hero whose weapon a face button stands for: 0 to 3 clockwise from the
 * left button, or -1. */
int M11_GamepadWeaponButton(int button);
int M11_InputHeldMotionCandidateIndex(int last, int offset, int count);
/* Resolve CSB gameplay movement through the configured host bindings. Returns
   1 for a movement key (including a deliberately unbound default key). */
int M11_CsbMotionInputForScancode(SDL_Scancode scancode, int amiga,
                                   M12_MenuInput *outInput);

/* V1 original and V2.0 filtered both present the source-locked 320x200 glyph
   layer.  They must stay nearest-neighbor so small original glyphs such as DM1
   wall inscriptions remain readable when the window is enlarged. */
int M11_ResolveGameScaleFilterForPresentation(int presentationMode,
                                              int requestedScaleFilter);

/* Source-locked game presentation geometry: drives the three-way choice in
   m11_present_game_frame() between PresentScaledIndexed (V20_FILTERED),
   PresentIndexedToResolution (V21_UPSCALED / V22_MODERN with valid extents),
   and Present (V1_ORIGINAL or V21/V22 without user-selected extents).

   The two helpers are promoted from static so the launcher→game handoff
   contract is regression-testable without an SDL window, and they take
   raw mode + extents (matching the existing M11_MapPresentedGamePointTo
   SourceForPresentation contract) so they can be linked from
   input-mapping tests/probes without dragging m11_game_view.h into
   main_loop_m11.h.

   ReDMCSB: COMMAND.C:1379-1449 F0358 / 1641-1660 F0359 mouse-row + primary
            click dispatch against a 320x200 source zone;
            src/engine/main_loop_m11.c (m11_game_indexed_presentation_scale +
            m11_game_presentation_target);
            src/ui/menu_startup_m12.c M12_PresentationMode_AllowsResolutionChoice.

   Returns the integer nearest-source-framebuffer scale factor the present
   path should use (1 for V1/V21/V22, 2 for V20_FILTERED).
   presentationMode is one of M12_PRESENTATION_V*.  Any unknown mode is
   treated as V1 (scale 1). */
int M11_GameView_PresentationIndexedScale(int presentationMode);

/* Returns 1 when the resolved presentation target differs from the
   default 320x200 source framebuffer (i.e. the caller should hand off to
   PresentIndexedToResolution with the user-selected presentationWidth /
   presentationHeight); returns 0 when the default Present path applies.

   V20_FILTERED always resolves to (640x400) here even though it returns 0,
   because the present loop short-circuits V20 via the indexed-scale
   contract above.  V21_UPSCALED / V22_MODERN require
   presentationWidth > 0 AND presentationHeight > 0 to be considered "user
   picked a non-default resolution"; when either is non-positive the
   helpers resolve to (320x200) and return 0 (default Present path).

   V1_ORIGINAL and unknown modes always resolve to (320x200) and return 0.

   outW/outH receive the resolved target (320x200, 640x400, or the
   user-selected resolution) — NULL outW/outH is safe. */
int M11_GameView_PresentationTarget(int presentationMode,
                                    int presentationWidth,
                                    int presentationHeight,
                                    int* outW,
                                    int* outH);

/* The same target for a live view. Modern in DM1, CSB and DM2 keeps the
   original 320x200 proportions: it gets the largest 8:5 surface inside the
   selected resolution. Every other mode and game uses the full selection. */
int M11_GameView_PresentationTargetForView(const struct M11_GameViewState *view,
                                           int *outW, int *outH);

/* Source-locked entrance wait policy: interactive builds must not auto-enter
   after launcher handoff; only headless/autotest runs may use a timeout. */
int M11_Entrance_ShouldAutoEnterForTimeout(int allowHeadlessTimeout,
                                           int autoEnterAfterMs,
                                           uint64_t elapsedMs);

/* Wrap-safe deadline check shared by the frame loop and synchronous startup
   event pumps. A negative duration means the run is unbounded. */
int M11_RunDurationHasElapsed(int durationMs,
                              uint32_t startedAtMs,
                              uint32_t nowMs);

enum M11_EntranceRuntimeCommandId {
    M11_ENTRANCE_RUNTIME_COMMAND_NONE = 0,
    M11_ENTRANCE_RUNTIME_COMMAND_ENTER_DUNGEON = 200,
    M11_ENTRANCE_RUNTIME_COMMAND_ENTER_BONUS_DUNGEON = 201,
    M11_ENTRANCE_RUNTIME_COMMAND_RESUME = 202,
    M11_ENTRANCE_RUNTIME_COMMAND_DRAW_CREDITS = 203,
    M11_ENTRANCE_RUNTIME_COMMAND_QUIT = 216
};

/* Source-locked entrance/menu pointer dispatch. Coordinates are already in
   the 320x200 DM1 framebuffer space; buttonMask uses ReDMCSB mouse masks. */
int M11_Entrance_DispatchSourceLockedPointerCommand(int framebufferX,
                                                    int framebufferY,
                                                    unsigned int buttonMask);

/* Runtime keyboard guard for the current click-only entrance semantics. */
int M11_Entrance_DispatchSourceLockedKeyCommand(int keyCode);

/* Resolve the save path used by the DM1 entrance RESUME button.  The launcher
   may already have a validated quick-resume path; use it for DM1 before
   falling back to the historical source-id quicksave filename. */
int M11_Entrance_ResolveDm1ResumeSavePath(const char* sourceId,
                                          int quickResumeAvailable,
                                          const char* quickResumeGameId,
                                          const char* quickResumeSavePath,
                                          char* outPath,
                                          size_t outPathBytes);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_MAIN_LOOP_M11_H */
