#undef NDEBUG
#include <assert.h>
/* Test the actual frontend callbacks with a controlled world cursor.
 * The bridge shims do not execute guest code or replace game data. */
#define theron_v1_native_boot_bridge_world_mode test_world_mode
#define theron_v1_native_boot_bridge_cursor test_world_cursor
#define theron_v1_native_boot_bridge_inventory test_world_inventory
#define theron_v1_native_boot_bridge_pad test_world_pad
#define theron_v1_native_boot_bridge_stage test_world_stage
#define theron_v1_native_power_on_pad test_power_pad
#include "../src/theron/theron_v1_native_frontend.c"
TheronV1NativeColdStage2 *theron_v1_native_boot_bridge_stage(TheronV1NativeBootBridge *b) { (void)b; return NULL; }
static TheronV1ScenePhysicalPad test_port;
static TheronV1HostPointerCursor test_cursor={110,100,true};
bool theron_v1_native_boot_bridge_world_mode(const TheronV1NativeBootBridge *b) { return b!=NULL; }
TheronV1HostPointerCursor theron_v1_native_boot_bridge_cursor(const TheronV1NativeBootBridge *b) { (void)b; return test_cursor; }
bool theron_v1_native_boot_bridge_inventory(TheronV1NativeBootBridge *b,TheronV1HostInventoryView *v) { (void)b; *v=(TheronV1HostInventoryView){0}; return false; }
TheronV1ScenePhysicalPad *theron_v1_native_boot_bridge_pad(TheronV1NativeBootBridge *b) { (void)b; return &test_port; }
TheronV1ScenePhysicalPad *theron_v1_native_power_on_pad(TheronV1NativePowerOn *p) { (void)p; return &test_port; }
int main(void) {
    Theron_V1_Viewport vp={0}; vp.fb.w=320; vp.fb.h=200;
    TheronV1NativeFrontend s={0}; s.viewport=&vp; s.bridge=(TheronV1NativeBootBridge *)&s;
    vp.native_vdc_frame_ready=1; vp.native_vdc_frame_current=1;
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,true,true,true));
    assert(sample_pointer_pad(&s,0)==THERON_PAD_II);
    assert(s.pointer_world_down==THERON_PAD_II);
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,false,true,true));
    assert(sample_pointer_pad_read(&s,0,test_cursor,false)==THERON_PAD_II);
    assert(sample_pointer_pad(&s,0)==(THERON_PAD_I|THERON_PAD_II));
    assert(s.pointer_world_down==(THERON_PAD_I|THERON_PAD_II));
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,false,false,true));
    assert(sample_pointer_pad(&s,0)==THERON_PAD_II);
    assert(theron_v1_native_frontend_pointer_button(&s,140,100,false,true,true));
    assert(sample_pointer_pad(&s,0)==THERON_PAD_II);
    assert(theron_v1_native_frontend_pointer_button(&s,140,100,true,false,true));
    assert(sample_pointer_pad(&s,0)==0);
    /* A complete second tap between source reads survives once. */
    memset(&s,0,sizeof s); s.viewport=&vp; s.bridge=(TheronV1NativeBootBridge *)&s;
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,true,true,true));
    assert(sample_pointer_pad(&s,0)==THERON_PAD_II);
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,false,false,true));
    assert(sample_pointer_pad_read(&s,0,test_cursor,false)==THERON_PAD_II);
    assert(sample_pointer_pad(&s,0)==(THERON_PAD_I|THERON_PAD_II));
    assert(sample_pointer_pad(&s,0)==THERON_PAD_II);
    /* If both release before the next read, the second tap still survives. */
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,true,false,true));
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,false,false,true));
    assert(sample_pointer_pad(&s,0)==THERON_PAD_I);
    assert(sample_pointer_pad(&s,0)==0);
    puts("PASS native frontend world chord callbacks");
}
