/* Window, keyboard, mouse, touch and game controller for the native rules of
 * Dungeon Master Nexus. The pointer of the original follows the mouse. */

#include "nexus_play_host_m11.h"

#include "firestaff_audio_device.h"
#include "fs_portable_compat.h"
#include "nexus_v1_play_session.h"
#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

enum { TAPS = 8 };

typedef struct Host {
    uint8_t *rgba;
    struct { uint16_t buttons; int frames, gap; } taps[TAPS]; /* short presses in turn */
    int tap_count;
    uint16_t quick;              /* a key that went down: seen even if it is up again */
    int quick_left;
    int quarter;
    int point, x, y;             /* the mouse moved to x, y */
    int pick;                    /* a click on a button or a list */
    int click;                   /* waits for the pointer to come on */
    int quit, leave;
    Uint64 due;                  /* nanoseconds: the next interval */
    SDL_Gamepad *gamepad;
    int flicked;                 /* the right stick has turned and is not back yet */
    SDL_FingerID finger;         /* the first finger down, in parts of the window */
    float from_x, from_y, at_x, at_y;
    int fingers, most, dragged;
    int still, rested;           /* how long the fingers have lain still, and that it did something */
    long autotest_frames;
    SDL_AudioStream *speaker;
    float gain;
} Host;

static void tap(Host *h, uint16_t buttons)
{
    if (h->tap_count == TAPS) return;
    h->taps[h->tap_count].buttons = buttons;
    h->taps[h->tap_count].frames = 4;
    h->taps[h->tap_count].gap = 3;
    h->tap_count++;
}

static uint16_t held_key(SDL_Scancode key)
{
    switch (key) {
    case SDL_SCANCODE_UP: case SDL_SCANCODE_W: case SDL_SCANCODE_KP_8: return NEXUS_V1_PLAY_UP;
    case SDL_SCANCODE_DOWN: case SDL_SCANCODE_S: case SDL_SCANCODE_KP_2: case SDL_SCANCODE_KP_5: return NEXUS_V1_PLAY_DOWN;
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_KP_7: return NEXUS_V1_PLAY_LEFT;
    case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_KP_9: return NEXUS_V1_PLAY_RIGHT;
    case SDL_SCANCODE_A: case SDL_SCANCODE_KP_4: return NEXUS_V1_PLAY_X | NEXUS_V1_PLAY_LEFT;
    case SDL_SCANCODE_D: case SDL_SCANCODE_KP_6: return NEXUS_V1_PLAY_X | NEXUS_V1_PLAY_RIGHT;
    case SDL_SCANCODE_LSHIFT: case SDL_SCANCODE_RSHIFT: return NEXUS_V1_PLAY_X;
    case SDL_SCANCODE_SPACE: return NEXUS_V1_PLAY_A;
    case SDL_SCANCODE_I: case SDL_SCANCODE_TAB: return NEXUS_V1_PLAY_B;
    case SDL_SCANCODE_C: return NEXUS_V1_PLAY_C;
    case SDL_SCANCODE_M: return NEXUS_V1_PLAY_Y;
    case SDL_SCANCODE_V: return NEXUS_V1_PLAY_Z;
    case SDL_SCANCODE_1: return NEXUS_V1_PLAY_L;
    case SDL_SCANCODE_2: return NEXUS_V1_PLAY_R;
    case SDL_SCANCODE_P: return NEXUS_V1_PLAY_START;
    default: return 0;
    }
}

/* Keys that share a button stay down until all of them are up. */
static uint16_t keyboard(void)
{
    int count = 0, i;
    const bool *down = SDL_GetKeyboardState(&count);
    uint16_t all = 0;
    for (i = 0; down && i < count; i++) if (down[i]) all |= held_key((SDL_Scancode)i);
    return all;
}

static uint16_t pad_button(int button)
{
    switch (button) {
    case SDL_GAMEPAD_BUTTON_SOUTH: return NEXUS_V1_PLAY_A;
    case SDL_GAMEPAD_BUTTON_EAST: return NEXUS_V1_PLAY_B;
    case SDL_GAMEPAD_BUTTON_WEST: return NEXUS_V1_PLAY_X;
    case SDL_GAMEPAD_BUTTON_NORTH: return NEXUS_V1_PLAY_Y;
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return NEXUS_V1_PLAY_C;
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return NEXUS_V1_PLAY_Z;
    case SDL_GAMEPAD_BUTTON_START: return NEXUS_V1_PLAY_START;
    case SDL_GAMEPAD_BUTTON_DPAD_UP: return NEXUS_V1_PLAY_UP;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return NEXUS_V1_PLAY_DOWN;
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return NEXUS_V1_PLAY_LEFT;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return NEXUS_V1_PLAY_RIGHT;
    default: return 0;
    }
}

static uint16_t controller(SDL_Gamepad *g)
{
    uint16_t all = 0;
    int i, x, y;
    if (!g) return 0;
    for (i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; i++)
        if (SDL_GetGamepadButton(g, (SDL_GamepadButton)i)) all |= pad_button(i);
    x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX); y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
    if (x < -16000) all |= NEXUS_V1_PLAY_LEFT;
    if (x > 16000) all |= NEXUS_V1_PLAY_RIGHT;
    if (y < -16000) all |= NEXUS_V1_PLAY_UP;
    if (y > 16000) all |= NEXUS_V1_PLAY_DOWN;
    if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 12000) all |= NEXUS_V1_PLAY_L;
    if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 12000) all |= NEXUS_V1_PLAY_R;
    return all;
}

/* Not in the original, which has buttons for them: a click on a name or the
 * bars under it makes that champion the leader, and a click on CHANGE in the
 * inventory turns the page or the automatic attack. Places in 320 by 224. */
static int label(Host *h, const Nexus_V1_PlayState *now)
{
    int who = (h->x - 14) / 64, in = h->x - 14 - who * 64, i, steps = 0;
    if (now->film || now->title || now->paused || now->games || now->choosing || !now->champions) return 0;
    if (h->x >= 14 && in < 52 && (h->y < 12 || (h->y < 46 && in < 20))) {
        if (who >= now->champions || !(now->living >> who & 1)) return 0;
        for (i = now->leader; i != who && steps < 4; i = (i + 1) % now->champions) steps += now->living >> i & 1;
        while (steps-- > 0) tap(h, NEXUS_V1_PLAY_R);
        return 1;
    }
    if (!now->panel || !now->ring) return 0;
    if (h->x >= 130 && h->x < 145 && h->y >= 142 && h->y < 190) { tap(h, NEXUS_V1_PLAY_Y); return 1; }
    if (h->x >= 146 && h->x < 259 && h->y >= 160 && h->y < 189) { tap(h, NEXUS_V1_PLAY_X); return 1; }
    return 0;
}

/* What a click does where the original has no pointer: accept or go back. */
static void click(Host *h, const Nexus_V1_PlayState *now, int right)
{
    if (!right && label(h, now)) return;
    if (now->film) tap(h, NEXUS_V1_PLAY_START);
    else if (now->menu) { if (right) tap(h, NEXUS_V1_PLAY_B); else h->pick = 1; }
    else if (now->pointer) tap(h, now->panel ? (right ? NEXUS_V1_PLAY_B : NEXUS_V1_PLAY_A)
                                             : (right ? NEXUS_V1_PLAY_Z : NEXUS_V1_PLAY_C));
    else if (now->title) tap(h, right ? NEXUS_V1_PLAY_B : NEXUS_V1_PLAY_START | NEXUS_V1_PLAY_A);
    else if (now->choosing || now->magic || now->panel) tap(h, right ? NEXUS_V1_PLAY_B : NEXUS_V1_PLAY_A);
    else if (right) tap(h, NEXUS_V1_PLAY_A);
    else { tap(h, NEXUS_V1_PLAY_Z); h->click = 30; }
}

static void escape(Host *h, const Nexus_V1_PlayState *now)
{
    if (now->film) tap(h, NEXUS_V1_PLAY_START);
    else if (now->title) h->leave = 1;
    else if (now->paused) h->leave = 1;
    else if (now->pointer && !now->panel) tap(h, NEXUS_V1_PLAY_Z);
    else if (now->pointer) tap(h, NEXUS_V1_PLAY_B);
    else if (now->choosing || now->magic || now->panel) tap(h, NEXUS_V1_PLAY_B);
    else tap(h, NEXUS_V1_PLAY_START);
}

static void mouse_at(Host *h, float wx, float wy)
{
    int x, y;
    if (!M11_Render_MapWindowToFramebuffer((int)wx, (int)wy, &x, &y)) return;
    h->point = 1; h->x = x; h->y = y;
}

/* A finger: a tap is a click, with two fingers a right click and with three
 * Escape. The original has no buttons to touch for walking, so a finger that
 * is drawn up, down or to a side and held there is its direction pad. A finger
 * that lies still opens the inventory, two fingers the letters of a spell. */
enum { DRAG = 6,                 /* hundredths of the window height */
       STILL = 36 };             /* display intervals */

static int drag_x(const Host *h)
{
    int w = 0, hh = 0;
    SDL_GetWindowSize(M11_Render_GetWindow(), &w, &hh);
    return hh > 0 ? (int)((h->at_x - h->from_x) * 100.0f * (float)w / (float)hh) : 0;
}

static int drag_y(const Host *h) { return (int)((h->at_y - h->from_y) * 100.0f); }

static void finger_at(Host *h, const SDL_TouchFingerEvent *f)
{
    int w = 0, hh = 0;
    SDL_GetWindowSize(M11_Render_GetWindow(), &w, &hh);
    h->at_x = f->x; h->at_y = f->y;
    mouse_at(h, f->x * (float)w, f->y * (float)hh);
}

static void finger(Host *h, const Nexus_V1_PlayState *now, Uint32 type, const SDL_TouchFingerEvent *f)
{
    if (type == SDL_EVENT_FINGER_DOWN) {
        if (!h->fingers++) {
            h->finger = f->fingerID; h->most = 1; h->dragged = h->rested = 0;
            h->from_x = f->x; h->from_y = f->y;
            finger_at(h, f);
        }
        if (h->fingers > h->most) h->most = h->fingers;
        h->still = 0;
    } else if (type == SDL_EVENT_FINGER_MOTION) {
        if (!h->fingers || f->fingerID != h->finger) return;
        finger_at(h, f);
        if (h->dragged || h->rested || h->most > 1 || (abs(drag_x(h)) < DRAG && abs(drag_y(h)) < DRAG)) return;
        h->dragged = 1;
        if (now->pointer && !now->panel) tap(h, NEXUS_V1_PLAY_Z); /* put the pointer away and walk */
    } else if (h->fingers && !--h->fingers && type == SDL_EVENT_FINGER_UP && !h->dragged && !h->rested) {
        if (h->most > 2) escape(h, now);
        else click(h, now, h->most == 2);
    }
}

static void fingers_still(Host *h, const Nexus_V1_PlayState *now)
{
    if (!h->fingers || h->fingers != h->most || h->most > 2 || h->dragged || h->rested || ++h->still < STILL) return;
    if (now->film || now->title || now->paused || now->panel || now->choosing || now->magic || now->menu ||
        !now->champions) return;
    h->rested = 1;
    if (now->pointer) tap(h, NEXUS_V1_PLAY_Z);       /* put the pointer away first */
    tap(h, h->most == 2 ? NEXUS_V1_PLAY_Y : NEXUS_V1_PLAY_B);
}

static uint16_t finger_pad(const Host *h, const Nexus_V1_PlayState *now)
{
    uint16_t all = 0;
    int x, y;
    if (!h->fingers || !h->dragged || now->pointer || now->title || now->menu) return 0;
    x = drag_x(h); y = drag_y(h);
    if (abs(x) >= DRAG && abs(x) * 2 > abs(y)) all |= x < 0 ? NEXUS_V1_PLAY_LEFT : NEXUS_V1_PLAY_RIGHT;
    if (abs(y) >= DRAG && abs(y) * 2 > abs(x)) all |= y < 0 ? NEXUS_V1_PLAY_UP : NEXUS_V1_PLAY_DOWN;
    return all;
}

/* The right stick makes the quarter turns that Q and E make. */
static void flick(Host *h)
{
    int x = h->gamepad ? SDL_GetGamepadAxis(h->gamepad, SDL_GAMEPAD_AXIS_RIGHTX) : 0;
    if (abs(x) < 12000) h->flicked = 0;
    else if (abs(x) > 20000 && !h->flicked) { h->flicked = 1; h->quarter = x < 0 ? -1 : 1; }
}

static void open_gamepad(Host *h)
{
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    if (ids && count > 0) h->gamepad = SDL_OpenGamepad(ids[0]);
    SDL_free(ids);
}

static void events(Host *h, const Nexus_V1_PlayState *now)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_EVENT_QUIT: h->quit = 1; break;
        case SDL_EVENT_WINDOW_RESIZED: M11_Render_HandleResize(e.window.data1, e.window.data2); break;
        case SDL_EVENT_KEY_DOWN:
            if (e.key.repeat) break;
            if (held_key(e.key.scancode)) { h->quick = held_key(e.key.scancode); h->quick_left = 3; }
            switch (e.key.scancode) {
            case SDL_SCANCODE_ESCAPE: escape(h, now); break;
            case SDL_SCANCODE_F11: M11_Render_ToggleFullscreen(); break;
            case SDL_SCANCODE_RETURN:
                if (e.key.mod & SDL_KMOD_ALT) { M11_Render_ToggleFullscreen(); break; }
                /* fall through */
            case SDL_SCANCODE_KP_ENTER: tap(h, now->title ? NEXUS_V1_PLAY_START | NEXUS_V1_PLAY_A : NEXUS_V1_PLAY_A); break;
            case SDL_SCANCODE_BACKSPACE: tap(h, NEXUS_V1_PLAY_B); break;
            case SDL_SCANCODE_Q: h->quarter = -1; break;
            case SDL_SCANCODE_E: h->quarter = 1; break;
            default: break;
            }
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (e.motion.which == SDL_TOUCH_MOUSEID) break;
            mouse_at(h, e.motion.x, e.motion.y); break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (e.button.which == SDL_TOUCH_MOUSEID) break;
            mouse_at(h, e.button.x, e.button.y);
            if (e.button.button == SDL_BUTTON_LEFT) click(h, now, 0);
            else if (e.button.button == SDL_BUTTON_RIGHT) click(h, now, 1);
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            if (e.wheel.y > 0) tap(h, NEXUS_V1_PLAY_UP);
            else if (e.wheel.y < 0) tap(h, NEXUS_V1_PLAY_DOWN);
            break;
        case SDL_EVENT_FINGER_DOWN: case SDL_EVENT_FINGER_MOTION:
        case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED:
            finger(h, now, e.type, &e.tfinger);
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
            if (!h->gamepad) h->gamepad = SDL_OpenGamepad(e.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if (h->gamepad && SDL_GetGamepadID(h->gamepad) == e.gdevice.which) {
                SDL_CloseGamepad(h->gamepad);
                h->gamepad = NULL;
                open_gamepad(h);
            }
            break;
        default: break;
        }
    }
}

static void present(Host *h, const Nexus_V1_PlayVideo *v)
{
    int i, n = v->width * v->height;
    for (i = 0; i < n; i++) {
        uint32_t c = v->rgb[i];
        h->rgba[i * 4] = (uint8_t)(c >> 16); h->rgba[i * 4 + 1] = (uint8_t)(c >> 8);
        h->rgba[i * 4 + 2] = (uint8_t)c; h->rgba[i * 4 + 3] = 255;
    }
    M11_Render_PresentRGBA(h->rgba, v->width, v->height);
}

static int interval(void *user, const Nexus_V1_PlayVideo *video, const Nexus_V1_PlayState *now,
                    Nexus_V1_PlayInput *in)
{
    Host *h = user;
    const Uint64 step = 1000000000ull / 60u;
    Uint64 t = SDL_GetTicksNS();
    if (video->width > 0 && video->height > 0) present(h, video);
    events(h, now);
    if (h->autotest_frames && !--h->autotest_frames) h->leave = 1;
    if (h->quit || h->leave) return 1;

    in->held = SDL_GetKeyboardFocus() ? keyboard() : 0;
    in->held |= controller(h->gamepad) | finger_pad(h, now);
    flick(h);
    fingers_still(h, now);
    if (h->quick_left) { h->quick_left--; in->held |= h->quick; }
    if (h->tap_count) {
        if (h->taps[0].frames > 0) { h->taps[0].frames--; in->held |= h->taps[0].buttons; }
        else if (h->taps[0].gap > 0) h->taps[0].gap--;
        else { h->tap_count--; memmove(h->taps, h->taps + 1, sizeof h->taps[0] * (size_t)h->tap_count); }
    }
    in->quarter = h->quarter; h->quarter = 0;
    if (h->pick) { in->pick = 1; in->x = h->x; in->y = h->y; h->pick = 0; }
    if (h->point && now->pointer) { in->point = 1; in->x = h->x; in->y = h->y; h->point = 0; }
    if (h->click && now->pointer) {                  /* the pointer came on for a click */
        in->point = 1; in->x = h->x; in->y = h->y;
        if (h->click < 20) { h->click = 0; tap(h, NEXUS_V1_PLAY_C); }
    }
    if (h->click) h->click--;

    t = SDL_GetTicksNS();
    if (!h->due || t > h->due + step * 6u) h->due = t;   /* do not run after lost time */
    h->due += step;
    if (h->due > t) SDL_DelayNS(h->due - t);
    return 0;
}

static void sound(void *user, const int16_t *pairs, int count)
{
    enum { PART = 735 * 4 };                         /* bytes in an interval */
    static const uint8_t silence[PART * 3];
    Host *h = user;
    int waiting;
    if (!h->speaker) return;
    waiting = SDL_GetAudioStreamQueued(h->speaker);
    if (waiting > PART * 8) return;                  /* the clocks drift: skip one */
    if (waiting < PART / 2) SDL_PutAudioStreamData(h->speaker, silence, PART * 3);
    SDL_PutAudioStreamData(h->speaker, pairs, count * 4);
}

static void open_speaker(Host *h)
{
    const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, 44100 };
    if (!Firestaff_AudioDevice_PreparePlayback()) return;
    h->speaker = SDL_OpenAudioDeviceStream(Firestaff_AudioDevice_ResolvePlayback(), &spec, NULL, NULL);
    if (!h->speaker) return;
    SDL_SetAudioStreamGain(h->speaker, h->gain);
    SDL_ResumeAudioStreamDevice(h->speaker);
}

M11_NexusPlayResult M11_NexusPlay_Run(const char *path, int master, int music, int effects)
{
    Nexus_V1_PlayHost host = {0};
    Nexus_V1_PlayEnd end;
    Host *h = calloc(1, sizeof *h);
    const char *frames = getenv("FIRESTAFF_NEXUS_PLAY_FRAMES");
    char saves[FSP_PATH_MAX];
    int quit;
    if (!h) return M11_NEXUS_PLAY_NOT_STARTED;
    h->rgba = malloc((size_t)NEXUS_V1_PLAY_MAX_W * NEXUS_V1_PLAY_MAX_H * 4u);
    if (!h->rgba) { free(h); return M11_NEXUS_PLAY_NOT_STARTED; }
    if (frames) h->autotest_frames = atol(frames);
    open_gamepad(h);
    host.user = h; host.interval = interval;
    h->gain = (float)master / 128.0f;
    if (master > 0 && (music > 0 || effects > 0)) open_speaker(h);
    if (h->speaker) host.sound = sound;
    host.music_volume = music; host.effect_volume = effects;
    if (FSP_GetUserDataDir(saves, sizeof saves) && FSP_JoinPath(saves, sizeof saves, saves, "saves") &&
        FSP_JoinPath(saves, sizeof saves, saves, "nexus")) host.save_folder = saves;
    end = nexus_v1_play_session(path, &host);
    if (h->speaker) SDL_DestroyAudioStream(h->speaker);
    if (h->gamepad) SDL_CloseGamepad(h->gamepad);
    quit = h->quit;
    free(h->rgba); free(h);
    M11_Render_DiscardPresentationTexture();
    if (end == NEXUS_V1_PLAY_NO_MEDIA) return M11_NEXUS_PLAY_NOT_STARTED;
    return quit ? M11_NEXUS_PLAY_QUIT : M11_NEXUS_PLAY_TO_LAUNCHER;
}
