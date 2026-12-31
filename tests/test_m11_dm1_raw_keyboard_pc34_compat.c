/* Source/SDL controls; no FUSE, GameWon or rendered END receipt is forged. */
#include <stdio.h>
#include <string.h>
#if defined(DM1_RAW_KEYBOARD_TEST_SDL2)
#include <SDL.h>
#else
#include <SDL3/SDL.h>
#endif
#include "m11_dm1_raw_keyboard_sdl.h"
#include "dm1_v1_f0361_keyboard_pc34_compat.h"
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"raw keyboard line %d: %s\n",__LINE__,#x); return 0; } } while (0)
#if SDL_VERSION_ATLEAST(3,0,0)
#define FIRST_EVENT SDL_EVENT_FIRST
#define LAST_EVENT SDL_EVENT_LAST
#define USER_EVENT SDL_EVENT_USER
#else
#define FIRST_EVENT SDL_FIRSTEVENT
#define LAST_EVENT SDL_LASTEVENT
#define USER_EVENT SDL_USEREVENT
#endif
static int driver_cases(void)
{
    DM1RawKeyboardPc34_Compat s;
    uint16_t word;
    DM1RawKeyboard_InitPc34(&s);
    CHECK(DM1RawKeyboard_UsbPc34(&s,60,1));
    CHECK(s.count==1 && DM1RawKeyboard_TakePc34(&s,&word) && word==61);
    DM1RawKeyboard_DiscardPc34(&s);
    CHECK(DM1RawKeyboard_UsbPc34(&s,60,1) && s.count==0);
    CHECK(DM1RawKeyboard_UsbPc34(&s,60,0) && DM1RawKeyboard_UsbPc34(&s,60,1));
    CHECK(DM1RawKeyboard_TakePc34(&s,&word) && word==61);
    CHECK(DM1RawKeyboard_UsbPc34(&s,61,1) && DM1RawKeyboard_TakePc34(&s,&word) && word==62);
    CHECK(DM1RawKeyboard_UsbPc34(&s,62,1) && DM1RawKeyboard_TakePc34(&s,&word) && word==63);
    CHECK(DM1RawKeyboard_UsbPc34(&s,66,1) && DM1RawKeyboard_TakePc34(&s,&word) && word==67);
    /* A host popup/IME event owns only its own character admission. An
     * older source word survives; the host key still gets make/break state. */
    DM1RawKeyboard_InitPc34(&s);
    CHECK(DM1RawKeyboard_UsbPc34(&s,60,1));
    CHECK(DM1RawKeyboard_UsbForOwnerPc34(&s,30,1,0) && s.count==1);
    CHECK(DM1RawKeyboard_TakePc34(&s,&word) && word==61 && s.count==0);
    CHECK(DM1RawKeyboard_UsbPc34(&s,30,1) && s.count==0);
    CHECK(DM1RawKeyboard_UsbForOwnerPc34(&s,30,0,0));
    CHECK(DM1RawKeyboard_UsbPc34(&s,30,1));
    CHECK(DM1RawKeyboard_TakePc34(&s,&word) && word==2);
    DM1RawKeyboard_InitPc34(&s);
    CHECK(DM1RawKeyboard_UsbPc34(&s,225,1) && s.count==0);
    CHECK(DM1RawKeyboard_UsbPc34(&s,229,1) && s.count==0);
    CHECK(DM1RawKeyboard_UsbPc34(&s,224,1) && s.count==0);
    CHECK(DM1RawKeyboard_UsbPc34(&s,226,1) && s.count==0);
    CHECK(DM1RawKeyboard_UsbPc34(&s,59,1) && DM1RawKeyboard_UsbPc34(&s,59,1));
    CHECK(s.count==0 && s.mouseSpeedIndex==2);
    CHECK(DM1RawKeyboard_UsbPc34(&s,58,1) && s.mouseSpeedIndex==1 && s.count==0);
    DM1RawKeyboard_DiscardPc34(&s);
    CHECK(s.modifiers==0xce00 && s.mouseSpeedIndex==1);
    DM1RawKeyboard_InitPc34(&s);
    CHECK(DM1RawKeyboard_UsbPc34(&s,226,1));
    CHECK(DM1RawKeyboard_UsbPc34(&s,82,1) && DM1RawKeyboard_UsbPc34(&s,82,1));
    CHECK(s.count==0 && s.mouseDirections==1 && s.mouseMask==1 && !(s.down[4]&256));
    CHECK(DM1RawKeyboard_UsbPc34(&s,226,0));
    CHECK(DM1RawKeyboard_UsbPc34(&s,82,1) && DM1RawKeyboard_TakePc34(&s,&word) && word==0x1048);
    CHECK(DM1RawKeyboard_UsbPc34(&s,82,0) && s.mouseDirections==0 && s.mouseMask==0);
    DM1RawKeyboard_InitPc34(&s);
    for (unsigned usb=4;usb<15;usb++) CHECK(DM1RawKeyboard_UsbPc34(&s,usb,1));
    CHECK(s.count==10);
    DM1RawKeyboard_DiscardPc34(&s);
    CHECK(DM1RawKeyboard_UsbPc34(&s,14,1) && s.count==0);
    DM1RawKeyboard_BytePc34(&s,224);
    CHECK(s.modifiers==0x1000);
    DM1RawKeyboard_DiscardPc34(&s);
    CHECK(s.modifiers==0x1000);
    DM1RawKeyboard_BytePc34(&s,77);
    CHECK(DM1RawKeyboard_TakePc34(&s,&word) && word==0x104d && s.modifiers==0);
    CHECK(!DM1RawKeyboard_UsbPc34(&s,230,1) && !DM1RawKeyboard_UsbPc34(&s,0,1));
    CHECK(s.count==0);
    return 1;
}
static int push_key(unsigned usb, int down, Uint32 windowId, Uint64 timestamp, int repeat)
{
    SDL_Event e;
    memset(&e,0,sizeof(e));
#if SDL_VERSION_ATLEAST(3,0,0)
    e.type=down?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP;
    e.key.scancode=(SDL_Scancode)usb;
    e.key.repeat=repeat!=0;
#else
    e.type=down?SDL_KEYDOWN:SDL_KEYUP;
    e.key.keysym.scancode=(SDL_Scancode)usb;
    e.key.repeat=(Uint8)repeat;
#endif
    e.key.windowID=windowId;
    e.common.timestamp=timestamp;
    /* Preserve declared zero/equal timestamps through the actual SDL queue. */
    return SDL_PeepEvents(&e,1,SDL_ADDEVENT,FIRST_EVENT,LAST_EVENT)==1;
}
static int queue_case(void)
{
    M11_Dm1RawKeyboardHost host;
    static M11_GameViewState foreignOwner;
    SDL_Event event;
    uint16_t word;
    Uint32 windowId;
    unsigned usb;
    int down;
    memset(&host,0,sizeof(host));
    host.windowId=77; /* Declared queue-control owner, not a rendered M11 owner. */
#if SDL_VERSION_ATLEAST(3,0,0)
    CHECK(SDL_Init(SDL_INIT_EVENTS));
#else
    CHECK(SDL_Init(SDL_INIT_EVENTS)==0);
#endif
    SDL_FlushEvents(FIRST_EVENT,LAST_EVENT);
    CHECK(push_key(60,1,77,0,0));
    memset(&event,0,sizeof(event));event.type=USER_EVENT;event.user.code=123;
    CHECK(SDL_PushEvent(&event)>0);
    CHECK(push_key(61,1,88,0,0));
    CHECK(push_key(60,1,77,0,1));
    m11_raw_keyboard_cut_queued(&host);
    CHECK(host.driver.count==0 && (host.driver.down[3]&(1u<<13)));
    CHECK(SDL_PollEvent(&event) && event.type==USER_EVENT && event.user.code==123);
    CHECK(SDL_PollEvent(&event) &&
        m11_raw_keyboard_event_data(&event,&windowId,&usb,&down) &&
        windowId==88 && usb==61 && down==1);
    CHECK(!SDL_PollEvent(&event));
    CHECK(push_key(60,1,77,0,1));
    CHECK(SDL_PollEvent(&event));
    CHECK(m11_raw_keyboard_event_data(&event,&windowId,&usb,&down));
    CHECK(DM1RawKeyboard_UsbPc34(&host.driver,usb,down) && host.driver.count==0);
    /* SDL3 SDL_events.c (dc05826), SDL_WaitEventTimeoutNS:1723-1737:
     * the sentinel ends this repeat batch before the next make/break pair. */
    CHECK(!SDL_PollEvent(&event));
    CHECK(push_key(60,0,77,1,0) && push_key(60,1,77,1,0));
    for(int i=0;i<2;i++) {
        CHECK(SDL_PollEvent(&event));
        CHECK(m11_raw_keyboard_event_data(&event,&windowId,&usb,&down));
        CHECK(DM1RawKeyboard_UsbPc34(&host.driver,usb,down));
    }
    CHECK(DM1RawKeyboard_TakePc34(&host.driver,&word) && word==61);
    CHECK(!m11_raw_keyboard_cut(&host,NULL,M11_DM1_F0444_INPUT_CHAMPION_WAIT));
    host.programActive=1;
    CHECK(!m11_raw_keyboard_take(&host,&foreignOwner,&word));
    CHECK(host.driver.count==0); /* Stale/foreign owner cannot read the driver. */
    SDL_Quit();
    return 1;
}
/* Arrows, WASD and Q/E reach the party as the original keypad words. */
static int movement_alias_case(void)
{
    static const struct { M12_MenuInput input; unsigned usb; uint16_t word; int command; } rows[] = {
        {M12_MENU_INPUT_UP,SDL_SCANCODE_UP,0x4c,3}, {M12_MENU_INPUT_UP,SDL_SCANCODE_W,0x4c,3},
        {M12_MENU_INPUT_DOWN,SDL_SCANCODE_DOWN,0x50,5}, {M12_MENU_INPUT_DOWN,SDL_SCANCODE_S,0x50,5},
        {M12_MENU_INPUT_STRAFE_LEFT,SDL_SCANCODE_LEFT,0x4f,6}, {M12_MENU_INPUT_STRAFE_RIGHT,SDL_SCANCODE_D,0x51,4},
        {M12_MENU_INPUT_TURN_LEFT,SDL_SCANCODE_Q,0x4b,1}, {M12_MENU_INPUT_TURN_RIGHT,SDL_SCANCODE_END,0x4d,2}
    };
    M11_Dm1RawKeyboardHost host;
    uint16_t word;
    memset(&host,0,sizeof(host));
    for (unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++) {
        unsigned usb=m11_raw_keyboard_movement_usb(&host,rows[i].usb,1,rows[i].input);
        CHECK(DM1RawKeyboard_UsbPc34(&host.driver,usb,1));
        CHECK(DM1RawKeyboard_TakePc34(&host.driver,&word) && word==rows[i].word);
        CHECK(DM1F0361_CommandPc34(DM1_F0361_INTERFACE_PC34,word)==rows[i].command);
        CHECK(DM1F0361_CommandPc34(DM1_F0361_INVENTORY_PC34,word)==0);
        /* A held key does not repeat, as in the original driver. */
        usb=m11_raw_keyboard_movement_usb(&host,rows[i].usb,1,rows[i].input);
        CHECK(DM1RawKeyboard_UsbPc34(&host.driver,usb,1) && host.driver.count==0);
        /* The break finds its make even when the key now means nothing. */
        usb=m11_raw_keyboard_movement_usb(&host,rows[i].usb,0,M12_MENU_INPUT_NONE);
        CHECK(DM1RawKeyboard_UsbPc34(&host.driver,usb,0));
    }
    for (unsigned i=0;i<10;i++) CHECK(host.driver.down[i]==0);
    /* No movement meaning (renaming a champion): the letter stays a letter. */
    CHECK(m11_raw_keyboard_movement_usb(&host,SDL_SCANCODE_W,1,M12_MENU_INPUT_NONE)==SDL_SCANCODE_W);
    /* The keypad is the original's own, and Alt keeps mouse and Alt-S. */
    CHECK(m11_raw_keyboard_movement_usb(&host,SDL_SCANCODE_KP_4,1,M12_MENU_INPUT_UP)==SDL_SCANCODE_KP_4);
    CHECK(DM1RawKeyboard_UsbPc34(&host.driver,SDL_SCANCODE_LALT,1));
    CHECK(m11_raw_keyboard_movement_usb(&host,SDL_SCANCODE_S,1,M12_MENU_INPUT_DOWN)==SDL_SCANCODE_S);
    CHECK(m11_raw_keyboard_movement_usb(&host,SDL_SCANCODE_UP,1,M12_MENU_INPUT_UP)==SDL_SCANCODE_UP);
    return 1;
}
/* Selected SDL library ownership: no keyboard focus is needed to discard
 * this live window's queued keys, but a stale/mismatched owner is rejected. */
static int liveness_case(void)
{
    static M11_GameViewState owner;
    M11_Dm1RawKeyboardHost host;
    memset(&host,0,sizeof(host));
#if SDL_VERSION_ATLEAST(3,0,0)
    CHECK(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS));
    SDL_Window *window=SDL_CreateWindow("raw-owner",32,32,SDL_WINDOW_HIDDEN);
    SDL_Window *other=SDL_CreateWindow("raw-other",32,32,SDL_WINDOW_HIDDEN);
#else
    CHECK(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)==0);
    SDL_Window *window=SDL_CreateWindow("raw-owner",0,0,32,32,SDL_WINDOW_HIDDEN);
    SDL_Window *other=SDL_CreateWindow("raw-other",0,0,32,32,SDL_WINDOW_HIDDEN);
#endif
    CHECK(window && other);
    host.owner=&owner;host.programActive=1;host.window=window;host.windowId=SDL_GetWindowID(window);
    DM1RawKeyboard_InitPc34(&host.driver);
    CHECK(m11_raw_keyboard_admit_discard(&host,&owner));
    CHECK(push_key(60,1,host.windowId,0,0));
    m11_raw_keyboard_discard(&host,&owner);
    CHECK(!host.driver.count);
    CHECK(DM1RawKeyboard_UsbPc34(&host.driver,60,1)&&!host.driver.count);
    host.window=other;
    CHECK(!m11_raw_keyboard_admit_discard(&host,&owner));
    host.window=window;
    Uint32 stale=host.windowId;
    SDL_DestroyWindow(window);host.windowId=stale;
    CHECK(!m11_raw_keyboard_admit_discard(&host,&owner));
    SDL_DestroyWindow(other);SDL_Quit();return 1;
}
static int negative_m11(void)
{
    static M11_GameViewState view, before;
    M11_GameView_Init(&view);
    memcpy(&before,&view,sizeof(before));
    CHECK(!M11_GameView_Dm1RawKeyboardIdentity(&view));
    CHECK(!M11_GameView_Dm1RawKeyboardOwnsInput(&view));
    CHECK(M11_GameView_HandleDm1RawKeyboard(&view)==M11_GAME_INPUT_IGNORED);
    CHECK(!memcmp(&before,&view,sizeof(view)));
    M11_GameView_Shutdown(&view);
    return 1;
}
int main(void)
{
    return driver_cases() && movement_alias_case() && queue_case() && liveness_case() && negative_m11() ? 0 : 1;
}
