/* Host event-routing regression. Bridge responses describe only the host
 * interface; no guest RAM, game state, or gameplay result is fabricated. */
#define theron_v1_native_boot_bridge_pad test_bridge_pad
#define theron_v1_native_boot_bridge_inventory test_bridge_inventory
#define theron_v1_native_boot_bridge_world_mode test_bridge_world
#define theron_v1_native_boot_bridge_cursor test_bridge_cursor
#ifndef FRONTEND_FILE
#define FRONTEND_FILE "../src/theron/theron_v1_native_frontend.c"
#endif
#include FRONTEND_FILE
#include <assert.h>

static TheronV1ScenePhysicalPad test_pad;
static bool test_cursor_valid=true;
static unsigned test_cursor_x, test_cursor_y;
TheronV1ScenePhysicalPad *test_bridge_pad(TheronV1NativeBootBridge *b)
{ (void)b; return &test_pad; }
bool test_bridge_inventory(TheronV1NativeBootBridge *b,TheronV1HostInventoryView *v)
{ (void)b; memset(v,0,sizeof *v); return false; }
bool test_bridge_world(const TheronV1NativeBootBridge *b)
{ (void)b; return true; }
TheronV1HostPointerCursor test_bridge_cursor(const TheronV1NativeBootBridge *b)
{ (void)b; TheronV1HostPointerCursor c={0}; c.valid=test_cursor_valid;
  c.x=test_cursor_x; c.y=test_cursor_y; return c; }

static TheronV1NativeFrontend frontend(Theron_V1_Viewport *v)
{
    TheronV1NativeFrontend s={0};
    s.bridge=(TheronV1NativeBootBridge *)&test_pad;
    s.viewport=v;
    return s;
}
int main(void)
{
    Theron_V1_Viewport v={0};
    v.fb.w=320; v.fb.h=200;
    v.native_vdc_frame_ready=1; v.native_vdc_frame_current=1;
    TheronV1NativeFrontend s=frontend(&v);
    s.key_controls[0].bits=THERON_PAD_UP;
    pointer_framebuffer(&s,280,80,320,200,false,true,true);
    assert(s.pointer_chord==THERON_PAD_II);
    test_pad.select=0;
    uint8_t sample=sample_pointer_pad(&s,THERON_PAD_UP);
    assert((sample&(THERON_PAD_UP|THERON_PAD_II))==
        (THERON_PAD_UP|THERON_PAD_II));

    /* A chord queued against a current frame must not leak its pointer
     * button after that frame becomes stale. Independent keyboard makes
     * must still reach the physical port. */
    s=frontend(&v);
    assert(theron_v1_native_frontend_key_make(&s,1,THERON_PAD_I));
    assert(theron_v1_native_frontend_key_make(&s,2,THERON_PAD_UP));
    pointer_framebuffer(&s,280,80,320,200,false,true,true);
    v.native_vdc_frame_current=0;
    test_pad.select=0;
    sample=sample_pointer_pad(&s,THERON_PAD_UP);
    assert((sample&THERON_PAD_I) && !(sample&THERON_PAD_II));
    v.native_vdc_frame_current=1;

    /* The same cancellation applies when the mouse make came first. */
    s=frontend(&v);
    pointer_framebuffer(&s,100,80,320,200,false,true,true);
    assert(theron_v1_native_frontend_key_make(&s,3,THERON_PAD_UP));
    v.native_vdc_frame_current=0;
    sample=sample_pointer_pad(&s,0);
    assert(!(sample&THERON_PAD_II));
    v.native_vdc_frame_current=1;

    /* A complete chord on a current frame survives both host releases
     * and is consumed separately by the two physical nibble reads. */
    s=frontend(&v);
    assert(theron_v1_native_frontend_key_make(&s,4,THERON_PAD_UP));
    pointer_framebuffer(&s,100,80,320,200,false,true,true);
    pointer_framebuffer(&s,100,80,320,200,false,false,true);
    theron_v1_native_frontend_key_release(&s,4);
    test_pad.select=1;
    sample=sample_pointer_pad(&s,0);
    assert(sample&THERON_PAD_UP);
    test_pad.select=0;
    sample=sample_pointer_pad(&s,0);
    assert(sample&THERON_PAD_II);
    sample=sample_pointer_pad(&s,0);
    assert(!(sample&(THERON_PAD_UP|THERON_PAD_II)));

    /* A plain HUD click cannot steer or become a world click. */
    s=frontend(&v);
    pointer_framebuffer(&s,280,80,320,200,false,true,true);
    assert(!s.pointer_chord && !s.pointer_pending && !s.key_pending);
    /* Nor can a stale image, invalid cursor, or an outside-window click. */
    s=frontend(&v); s.key_controls[0].bits=THERON_PAD_UP;
    v.native_vdc_frame_current=0;
    pointer_framebuffer(&s,280,80,320,200,false,true,true);
    assert(!s.pointer_chord && !s.key_pending);
    v.native_vdc_frame_current=1; test_cursor_valid=false;
    s=frontend(&v); s.key_controls[0].bits=THERON_PAD_UP;
    pointer_framebuffer(&s,280,80,320,200,false,true,true);
    assert(!s.pointer_chord && !s.key_pending);
    test_cursor_valid=true;
    s=frontend(&v); s.key_controls[0].bits=THERON_PAD_UP;
    pointer_framebuffer(&s,320,80,320,200,false,true,true);
    assert(!s.pointer_chord && !s.key_pending);
    /* Turn-left is already held when forward makes. Even if both
     * release before the next poll, retain the complete overlap. */
    s=frontend(&v);
    assert(theron_v1_native_frontend_key_make(&s,21,THERON_PAD_II|THERON_PAD_LEFT));
    test_pad.select=1;
    (void)sample_pointer_pad(&s,THERON_PAD_II|THERON_PAD_LEFT);
    test_pad.select=0;
    (void)sample_pointer_pad(&s,THERON_PAD_II|THERON_PAD_LEFT);
    assert(theron_v1_native_frontend_key_make(&s,22,THERON_PAD_UP));
    theron_v1_native_frontend_key_release(&s,21);
    theron_v1_native_frontend_key_release(&s,22);
    test_pad.select=1;
    sample=sample_pointer_pad(&s,0);
    assert((sample&(THERON_PAD_UP|THERON_PAD_LEFT))==
        (THERON_PAD_UP|THERON_PAD_LEFT));
    test_pad.select=0;
    assert(sample_pointer_pad(&s,0)&THERON_PAD_II);
    /* Reverse order retains the same overlapping directions. */
    s=frontend(&v);
    assert(theron_v1_native_frontend_key_make(&s,31,THERON_PAD_UP));
    test_pad.select=1;
    (void)sample_pointer_pad(&s,THERON_PAD_UP);
    test_pad.select=0;
    (void)sample_pointer_pad(&s,THERON_PAD_UP);
    assert(theron_v1_native_frontend_key_make(&s,32,THERON_PAD_II|THERON_PAD_LEFT));
    theron_v1_native_frontend_key_release(&s,31);
    theron_v1_native_frontend_key_release(&s,32);
    test_pad.select=1;
    sample=sample_pointer_pad(&s,0);
    assert((sample&(THERON_PAD_UP|THERON_PAD_LEFT))==
        (THERON_PAD_UP|THERON_PAD_LEFT));
    test_pad.select=0;
    assert(sample_pointer_pad(&s,0)&THERON_PAD_II);
    /* Focus loss drops any unconsumed makes. */
    assert(theron_v1_native_frontend_key_make(&s,33,THERON_PAD_UP));
    assert(theron_v1_native_frontend_pad(&s,0,false));
    assert(!(sample_pointer_pad(&s,0)&(THERON_PAD_UP|THERON_PAD_II)));
    /* Keep right mouse held across two separate forward taps. After
     * the first chord has been read, the second direction can end
     * before the button nibble is read. It still owns Button II. */
    s=frontend(&v);
    assert(theron_v1_native_frontend_key_make(&s,41,THERON_PAD_UP));
    pointer_framebuffer(&s,100,80,320,200,false,true,true);
    test_pad.select=1;
    assert(sample_pointer_pad(&s,THERON_PAD_UP)&THERON_PAD_UP);
    test_pad.select=0;
    assert(sample_pointer_pad(&s,THERON_PAD_UP)&THERON_PAD_II);
    theron_v1_native_frontend_key_release(&s,41);
    assert(theron_v1_native_frontend_key_make(&s,41,THERON_PAD_UP));
    theron_v1_native_frontend_key_release(&s,41);
    test_pad.select=1;
    assert(sample_pointer_pad(&s,0)&THERON_PAD_UP);
    test_pad.select=0;
    assert(sample_pointer_pad(&s,0)&THERON_PAD_II);
    pointer_framebuffer(&s,100,80,320,200,false,false,true);
    assert(!(sample_pointer_pad(&s,0)&THERON_PAD_II));
    /* Mouse-only hover must resume after a stale scanout even if the
     * host has not moved the pointer. The stale frame owns no target. */
    s=frontend(&v);
    test_cursor_x=80; test_cursor_y=80;
    assert(theron_v1_native_frontend_pointer_motion_framebuffer(&s,100,80,320,200,true));
    assert(s.pointer.owned);
    v.native_vdc_frame_current=0;
    (void)sample_pointer_pad(&s,0);
    assert(!s.pointer.owned);
    assert(theron_v1_native_frontend_pointer_motion_framebuffer(&s,100,80,320,200,true));
    assert(!s.pointer.owned);
    v.native_vdc_frame_current=1;
    assert(theron_v1_native_frontend_pointer_motion_framebuffer(&s,100,80,320,200,true));
    assert(s.pointer.owned);
    sample=sample_pointer_pad(&s,0);
    assert((sample&THERON_PAD_RIGHT) && !(sample&(THERON_PAD_I|THERON_PAD_II)));
    /* Recovery does not turn a held stale click into a fresh make. */
    s=frontend(&v);
    pointer_framebuffer(&s,100,80,320,200,true,false,true);
    v.native_vdc_frame_current=0;
    (void)sample_pointer_pad(&s,0);
    v.native_vdc_frame_current=1;
    assert(theron_v1_native_frontend_pointer_motion_framebuffer(&s,100,80,320,200,true));
    sample=sample_pointer_pad(&s,0);
    assert(!(sample&(THERON_PAD_I|THERON_PAD_II)));
    pointer_framebuffer(&s,100,80,320,200,false,false,true);
    pointer_framebuffer(&s,100,80,320,200,true,false,true);
    assert(s.pointer_pending&THERON_PAD_I);
    /* Keyboard suppression must not reacquire stationary mouse
     * steering after the direction is released. */
    s=frontend(&v);
    assert(theron_v1_native_frontend_pointer_motion_framebuffer(&s,100,80,320,200,true));
    assert(s.pointer.owned);
    assert(sample_pointer_pad(&s,THERON_PAD_UP)&THERON_PAD_UP);
    assert(!s.pointer.owned);
    assert(theron_v1_native_frontend_pointer_motion_framebuffer(&s,100,80,320,200,true));
    assert(!s.pointer.owned);
    assert(!(sample_pointer_pad(&s,0)&THERON_PAD_RIGHT));
    return 0;
}
