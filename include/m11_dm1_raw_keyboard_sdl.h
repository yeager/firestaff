#ifndef M11_DM1_RAW_KEYBOARD_SDL_H
#define M11_DM1_RAW_KEYBOARD_SDL_H
/* Include the selected SDL2/SDL3 SDK before this adapter. */
#include "m11_game_view.h"
#include "dm1_v1_raw_keyboard_pc34_compat.h"

/* IBMIO.C F8088:405-573 remains a persistent program driver, independent
 * of SDL semantic shortcuts. No SDL repeat flag substitutes for G8059. */
typedef struct M11_Dm1RawKeyboardHost {
    DM1RawKeyboardPc34_Compat driver;
    M11_GameViewState *owner;
    SDL_Window *window;
    Uint32 windowId;
    int programActive;
    /* Keypad key that a held host movement key was pressed as (0 = none). */
    unsigned char movementAlias[256];
} M11_Dm1RawKeyboardHost;

/* The original PC 3.4 only moves the party with the keypad (COMMAND.C
 * G0459). Host movement keys (arrows, WASD, Q/E, Home/End and the player's
 * own bindings) are pressed as that keypad key, so they pass through the
 * same driver, ring and command list. Returns 0 for any other input. */
static inline unsigned m11_raw_keyboard_keypad_for_motion(M12_MenuInput input)
{
    switch (input) {
        case M12_MENU_INPUT_TURN_LEFT: return SDL_SCANCODE_KP_4;
        case M12_MENU_INPUT_UP: return SDL_SCANCODE_KP_5;
        case M12_MENU_INPUT_TURN_RIGHT: return SDL_SCANCODE_KP_6;
        case M12_MENU_INPUT_STRAFE_LEFT: return SDL_SCANCODE_KP_1;
        case M12_MENU_INPUT_DOWN: return SDL_SCANCODE_KP_2;
        case M12_MENU_INPUT_STRAFE_RIGHT: return SDL_SCANCODE_KP_3;
        default: return 0;
    }
}
/* A break always releases the key its own make pressed, also when the
 * meaning of the host key has changed in between (inventory, renaming).
 * Alt and Ctrl keep the original words: Alt with an arrow moves the mouse. */
static inline unsigned m11_raw_keyboard_movement_usb(M11_Dm1RawKeyboardHost *host,
    unsigned usb, int down, M12_MenuInput motion)
{
    unsigned alias;
    if (usb >= 256u) return usb;
    if (!down) {
        alias = host->movementAlias[usb];
        host->movementAlias[usb] = 0;
        return alias ? alias : usb;
    }
    if (host->movementAlias[usb]) return host->movementAlias[usb];
    if (usb >= SDL_SCANCODE_KP_1 && usb <= SDL_SCANCODE_KP_6) return usb;
    if (host->driver.modifiers & 0x0c00u) return usb;
    alias = m11_raw_keyboard_keypad_for_motion(motion);
    if (!alias) return usb;
    host->movementAlias[usb] = (unsigned char)alias;
    return alias;
}

static inline int m11_raw_keyboard_event_data(const SDL_Event *event,
    Uint32 *windowId, unsigned *usb, int *down)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (event->type != SDL_EVENT_KEY_DOWN && event->type != SDL_EVENT_KEY_UP) return 0;
    *usb = (unsigned)event->key.scancode;
    *down = event->type == SDL_EVENT_KEY_DOWN;
#else
    if (event->type != SDL_KEYDOWN && event->type != SDL_KEYUP) return 0;
    *usb = (unsigned)event->key.keysym.scancode;
    *down = event->type == SDL_KEYDOWN;
#endif
    *windowId = event->key.windowID;
    return 1;
}
#if SDL_VERSION_ATLEAST(3, 0, 0)
static inline bool SDLCALL m11_raw_keyboard_cut_filter(void *user, SDL_Event *event)
#else
static inline int SDLCALL m11_raw_keyboard_cut_filter(void *user, SDL_Event *event)
#endif
{
    M11_Dm1RawKeyboardHost *host = user;
    Uint32 windowId;
    unsigned usb;
    int down;
    /* SDL_FilterEvents holds its queue mutex. Only pure driver operations
     * occur here; foreign windows and non-key events remain in FIFO order. */
    if (!m11_raw_keyboard_event_data(event, &windowId, &usb, &down) ||
        windowId != host->windowId) return 1;
    usb = m11_raw_keyboard_movement_usb(host, usb, down, M12_MENU_INPUT_NONE);
    (void)DM1RawKeyboard_UsbPc34(&host->driver, usb, down);
    return 0;
}
/* Actual SDL queue-cut control, separate from authenticated M11 admission.
 * Call on the owning main thread only. No gameplay or presentation occurs. */
static inline void m11_raw_keyboard_cut_queued(M11_Dm1RawKeyboardHost *host)
{
    SDL_PumpEvents();
    SDL_FilterEvents(m11_raw_keyboard_cut_filter, host);
    DM1RawKeyboard_DiscardPc34(&host->driver);
}
/* Read-only stable ownership, not keyboard focus: ordinary F0357 may flush
 * its own queued driver input while the window has lost foreground focus. */
static inline int m11_raw_keyboard_admit_discard(void *user, const M11_GameViewState *owner)
{
    const M11_Dm1RawKeyboardHost *host=user;
    return host && host->owner==owner && host->programActive && host->window &&
        host->windowId && SDL_GetWindowFromID(host->windowId)==host->window &&
        host->driver.count<=10u && host->driver.readIndex<10u &&
        host->driver.writeIndex<10u;
}
static inline void m11_raw_keyboard_discard(void *user, const M11_GameViewState *owner)
{
    M11_Dm1RawKeyboardHost *host=user;
    (void)owner; /* admitted stable for this synchronous call */
    m11_raw_keyboard_cut_queued(host);
}
static inline int m11_raw_keyboard_cut(void *user, const M11_GameViewState *owner, int stage)
{
    M11_Dm1RawKeyboardHost *host = user;
    if (!host || host->owner != owner || !host->programActive ||
        !host->window || !host->windowId || SDL_GetKeyboardFocus() != host->window ||
        stage < M11_DM1_F0444_INPUT_CHAMPION_WAIT ||
        stage > M11_DM1_RAW_CUT_F0357) return 0;
    /* COMMAND.C F0357:1324-1326. Pump before the finite queue cut, then
     * discard only ring contents, never modifier/down/keyboard-mouse bits.
     * SDL dc058260 SDL_events.c SDL_FilterEvents visits head->next under
     * the queue mutex; events admitted after that cut are later input. */
    m11_raw_keyboard_cut_queued(host);
    return 1;
}
static inline int m11_raw_keyboard_take(void *user, const M11_GameViewState *owner, uint16_t *word)
{
    M11_Dm1RawKeyboardHost *host = user;
    if (!host || host->owner != owner || !host->programActive ||
        !host->window || SDL_GetKeyboardFocus() != host->window) return 0;
    return DM1RawKeyboard_TakePc34(&host->driver, word);
}

static inline int m11_raw_keyboard_count(void *user, const M11_GameViewState *owner, unsigned *out)
{
    const M11_Dm1RawKeyboardHost *host = user;
    if (!host || !out || host->owner != owner || !host->programActive || host->driver.count > 10u) return 0;
    *out = host->driver.count;
    return 1;
}

#endif
