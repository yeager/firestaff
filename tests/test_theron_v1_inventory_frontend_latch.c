/* Private frontend callback integration test. The bridge seam is replaced by
 * a mapped authentic table, so no boot replay or synthetic game bytes are
 * needed. All frontend event/latch and physical nibble logic is real. */
#define theron_v1_native_boot_bridge_inventory test_bridge_inventory
#define theron_v1_native_boot_bridge_world_mode test_bridge_world
#define theron_v1_native_boot_bridge_cursor test_bridge_cursor
#define theron_v1_native_boot_bridge_pad test_bridge_pad
#define theron_v1_native_boot_bridge_gameplay_ready test_bridge_gameplay_ready
#include "../src/theron/theron_v1_native_frontend.c"
#include <assert.h>
#ifdef THERON_TEST_SDL_POINTER
#include "../src/engine/theron_native_sdl_pointer.h"
#include <SDL3/SDL.h>
#endif


typedef struct {
    TheronV1SceneColdMappedBus bus;
    TheronV1ScenePhysicalPad port;
    bool jp,world;
    TheronV1HostPointerCursor cursor;
} TestBridge;
TheronV1ScenePhysicalPad *test_bridge_pad(TheronV1NativeBootBridge *b)
{ return &((TestBridge *)b)->port; }
bool test_bridge_inventory(TheronV1NativeBootBridge *b,TheronV1HostInventoryView *v)
{ TestBridge *t=(TestBridge *)b; return theron_v1_host_inventory_read(&t->bus,t->jp,v); }
/* This fixture represents an already active dungeon, including inventory. */
bool test_bridge_gameplay_ready(const TheronV1NativeBootBridge *b)
{ return b!=NULL; }
bool test_bridge_world(const TheronV1NativeBootBridge *b)
{ return ((const TestBridge *)b)->world; }
TheronV1HostPointerCursor test_bridge_cursor(const TheronV1NativeBootBridge *b)
{ return ((const TestBridge *)b)->cursor; }

static uint8_t read_pad(TestBridge *t,TheronV1NativeFrontend *s,bool buttons,uint8_t held)
{
    t->port.select=buttons?0:1;
    t->port.held=held;
    t->port.sample_held=sample_pointer_pad;
    t->port.sample_context=s;
    uint8_t value=0;
    assert(theron_v1_scene_physical_pad_read(&t->port,0x1ff000u,&value));
    assert((value&0xf0u)==0x30u);
    return (uint8_t)(((~value)&15u) << (buttons?0u:4u));
}

int main(int argc,char **argv)
{
    if (argc!=2 || (strcmp(argv[1],"jp") && strcmp(argv[1],"us"))) return 2;
    bool jp=!strcmp(argv[1],"jp");
    uint8_t tables[2][128];
    if (fread(tables,1,sizeof tables,stdin)!=sizeof tables || fgetc(stdin)!=EOF) return 2;
    static uint8_t ram[8192], cd[THERON_COLD_BUS_CD_BYTES], backup[2048];
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
    const uint8_t mpr[8]={0xff,0xf8,0x80,0x6b,0,0,0,0};
    TestBridge t={.jp=jp};
    assert(theron_v1_scene_cold_bus_bind(&t.bus,&storage,mpr,false));
    unsigned base=3u*8192u, lut=(jp?0x77ceu:0x77dcu)&8191u;
    unsigned ptr=jp?0x7918u:0x7926u;
    cd[base+lut+30u]=(uint8_t)ptr;
    cd[base+lut+31u]=(uint8_t)(ptr>>8);
    memcpy(cd+base+(ptr&8191u),tables[0],20);
    ram[0x90d]=0x0f; ram[0x90e]=2; ram[0xdb]=1;
    unsigned d=jp?0u:1u, y=jp?0x59u:0x51u;
    ram[0xe3a+d]=0x48; ram[0xe7a+d]=(uint8_t)y;
    Theron_V1_Viewport v={0};
    v.fb.w=320; v.fb.h=200; v.native_vdc_frame_ready=1; v.native_vdc_frame_current=1;
    TheronV1NativeFrontend s={0};
    s.bridge=(TheronV1NativeBootBridge *)&t; s.viewport=&v;
    /* A complete click on the second marker edge survives directional
     * polls while the source cursor is moving. */
    assert(theron_v1_native_frontend_pointer_button(&s,0x5a+15,y+15,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&s,0x5a+15,y+15,false,false,true));
    assert(read_pad(&t,&s,false,0)==THERON_PAD_RIGHT);
    assert(s.pointer_pending==THERON_PAD_I);
    ram[0x90e]=3; ram[0xe3a+d]=0x5a;
    assert(read_pad(&t,&s,false,0)==0 && s.pointer_pending==THERON_PAD_I);
    assert(read_pad(&t,&s,true,0)==THERON_PAD_I && !s.pointer_pending);
    assert(read_pad(&t,&s,true,0)==0);
    /* Physical input wins and cancels a pending click. */
    assert(theron_v1_native_frontend_pointer_button(&s,0x5a+8,y+8,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&s,0x5a+8,y+8,false,false,true));
    assert(read_pad(&t,&s,false,THERON_PAD_LEFT)==THERON_PAD_LEFT && !s.pointer_pending);
    t.port.held=0;
    /* A frame becoming stale cannot deliver or revive a pending make. */
    assert(theron_v1_native_frontend_pointer_button(&s,0x5a+8,y+8,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&s,0x5a+8,y+8,false,false,true));
    v.native_vdc_frame_current=0;
    assert(read_pad(&t,&s,true,0)==0 && !s.pointer_pending);
    v.native_vdc_frame_current=1;
    assert(read_pad(&t,&s,true,0)==0);
    /* Hide the source marker while a click is pending. */
    assert(theron_v1_native_frontend_pointer_button(&s,0x5a+8,y+8,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&s,0x5a+8,y+8,false,false,true));
    ram[0x922]=1;
    assert(read_pad(&t,&s,true,0)==0 && !s.pointer_pending);
    /* Projected display: the second small inventory marker starts on an
     * active pixel that cannot be represented exactly by the intermediate
     * normalized active coordinate in the JP raster. Exercise the same
     * presented-point conversion used after SDL drawable mapping.
     */
    ram[0x922]=0; ram[0x90d]=0x10; ram[0x90e]=0;
    ptr=jp?0x793fu:0x794du;
    cd[base+lut+32u]=(uint8_t)ptr;
    cd[base+lut+33u]=(uint8_t)(ptr>>8);
    memcpy(cd+base+(ptr&8191u),tables[1],20);
    TheronV1InventoryTarget first,second;
    assert(theron_v1_host_inventory_target(0x10,0,tables[1],128,&first));
    assert(theron_v1_host_inventory_target(0x10,1,tables[1],128,&second));
    assert(first.sprite_x==12 && second.sprite_x==40);
    assert(second.sprite_y==(jp?102:94));
    ram[0xe3a+d]=(uint8_t)first.sprite_x;
    ram[0xe7a+d]=(uint8_t)first.sprite_y;
    v.native_projection.width=341; v.native_projection.height=232;
    v.native_projection.x=0; v.native_projection.y=19;
    v.native_projection.active_width=320; v.native_projection.active_height=224;
    TheronV1NativeFrontend projected={0};
    projected.bridge=(TheronV1NativeBootBridge *)&t; projected.viewport=&v;
    int nx,ny;
    assert(theron_v1_host_pointer_presented_point(76,jp?210:196,640,400,&nx,&ny));
    assert(nx*341/320==(int)second.sprite_x);
    assert(ny*232/200-19==(int)second.sprite_y);
    assert(theron_v1_native_frontend_pointer_button(&projected,nx,ny,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&projected,nx,ny,false,false,true));
    assert(read_pad(&t,&projected,false,0)==THERON_PAD_RIGHT);
    ram[0x90e]=1; ram[0xe3a+d]=(uint8_t)second.sprite_x;
    ram[0xe7a+d]=(uint8_t)second.sprite_y;
    assert(read_pad(&t,&projected,false,0)==0);
    assert(read_pad(&t,&projected,true,0)==THERON_PAD_I);
    assert(read_pad(&t,&projected,true,0)==0);
    /* Outside the projected active raster must never be a click. */
    assert(theron_v1_native_frontend_pointer_button(&projected,nx,0,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&projected,nx,0,false,false,true));
    assert(read_pad(&t,&projected,true,0)==0);
    /* SDL's content framebuffer can have more samples than 320x200.
     * Its exact pixel 209 lands at active Y=102 in JP. The legacy
     * normalized route rounds this to 101 and misses the marker.
     */
    ram[0x90e]=0;
    ram[0xe3a+d]=(uint8_t)first.sprite_x;
    ram[0xe7a+d]=(uint8_t)first.sprite_y;
    TheronV1NativeFrontend exact={0};
    exact.bridge=(TheronV1NativeBootBridge *)&t; exact.viewport=&v;
    int fy=jp?209:195;
    assert(76*341/640==(int)second.sprite_x);
    assert(fy*232/400-19==(int)second.sprite_y);
    int legacy_x,legacy_y;
    assert(theron_v1_host_pointer_presented_point(76,fy,640,400,&legacy_x,&legacy_y));
    TheronV1NativeFrontend legacy={0};
    legacy.bridge=(TheronV1NativeBootBridge *)&t; legacy.viewport=&v;
    assert(theron_v1_native_frontend_pointer_button(&legacy,legacy_x,legacy_y,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&legacy,legacy_x,legacy_y,false,false,true));
    assert(read_pad(&t,&legacy,false,0)==0);
    assert(theron_v1_native_frontend_pointer_motion_framebuffer(&exact,76,fy,640,400,true));
    assert(theron_v1_native_frontend_pointer_button_framebuffer(&exact,76,fy,640,400,false,true,true));
    assert(theron_v1_native_frontend_pointer_button_framebuffer(&exact,76,fy,640,400,false,false,true));
    assert(read_pad(&t,&exact,false,0)==THERON_PAD_RIGHT);
    ram[0x90e]=1; ram[0xe3a+d]=(uint8_t)second.sprite_x;
    ram[0xe7a+d]=(uint8_t)second.sprite_y;
    assert(read_pad(&t,&exact,true,0)==THERON_PAD_I);
    /* Two framebuffer pixels can share a legacy normalized coordinate.
     * Moving a released click between them must discard its old make.
     */
    assert(theron_v1_native_frontend_pointer_button_framebuffer(&exact,76,fy,640,400,false,true,true));
    assert(theron_v1_native_frontend_pointer_button_framebuffer(&exact,76,fy,640,400,false,false,true));
    assert(theron_v1_native_frontend_pointer_motion_framebuffer(&exact,77,fy,640,400,true));
    assert(read_pad(&t,&exact,true,0)==0);
    assert(theron_v1_native_frontend_pointer_motion_framebuffer(&exact,-1,-1,640,400,false));
#ifdef THERON_TEST_SDL_POINTER
    /* Exercise the same SDL-window mapping and dispatch adapter as the
     * production event loop. The dummy window retains a letterbox.
     */
    assert(SDL_SetHintWithPriority("SDL_VIDEO_DRIVER","dummy",SDL_HINT_OVERRIDE));
    assert(SDL_SetHintWithPriority("SDL_RENDER_DRIVER","software",SDL_HINT_OVERRIDE));
    assert(M11_Render_InitWithWindowMode(640,480,M11_SCALE_FIT,
        M11_WINDOW_MODE_WINDOWED)==M11_RENDER_OK);
    assert(M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_CONTENT)==M11_RENDER_OK);
    assert(M11_Render_SetIntegerScaling(0)==M11_RENDER_OK);
    static unsigned char frame[320*200];
    assert(M11_Render_PresentIndexedToResolution(frame,320,200,640,400)==M11_RENDER_OK);
    int ww,wh,dw,dh,rx,ry,rw,rh;
    assert(M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh));
    assert(M11_Render_ComputeDrawablePresentationRect(ww,wh,dw,dh,640,400,
        M11_SCALE_FIT,0,M11_DISPLAY_ASPECT_CONTENT,&rx,&ry,&rw,&rh)==M11_RENDER_OK);
    assert(ww==dw && wh==dh && rw==640 && rh==400 && ry>0);
    ram[0x90e]=0;
    ram[0xe3a+d]=(uint8_t)first.sprite_x;
    ram[0xe7a+d]=(uint8_t)first.sprite_y;
    TheronV1NativeFrontend sdl={0};
    sdl.bridge=(TheronV1NativeBootBridge *)&t; sdl.viewport=&v;
    /* Preserve the exact displayed pixel. The odd Y coordinate
     * cannot be recovered from a 320x200 normalized point. */
    int visible_y=jp?209:195;
    TheronNativeSdlPoint point=theron_native_sdl_point(rx+76,ry+visible_y);
    assert(point.x==76 && point.y==visible_y &&
           point.width==640 && point.height==400);
    assert(theron_native_sdl_motion(&sdl,point,true));
    assert(theron_native_sdl_button(&sdl,point,false,true,true));
    assert(theron_native_sdl_button(&sdl,point,false,false,true));
    assert(read_pad(&t,&sdl,false,0)==THERON_PAD_RIGHT);
    ram[0x90e]=1; ram[0xe3a+d]=(uint8_t)second.sprite_x;
    ram[0xe7a+d]=(uint8_t)second.sprite_y;
    assert(read_pad(&t,&sdl,true,0)==THERON_PAD_I);
    point=theron_native_sdl_point(rx+76,ry-1);
    assert(point.x<0 && point.y<0);
    assert(theron_native_sdl_button(&sdl,point,false,true,true));
    assert(theron_native_sdl_button(&sdl,point,false,false,true));
    assert(read_pad(&t,&sdl,true,0)==0);
    /* Modern retains the selected texture size. Exercise both UHD
     * and ultrawide through the actual SDL window mapping. */
    M11_Render_SetModernPresentationActive(1);
    for (unsigned mode=0;mode<2;mode++) {
        int target_h=mode?1080:2160;
        int aspect=mode?M11_DISPLAY_ASPECT_32_9:M11_DISPLAY_ASPECT_16_9;
        assert(M11_Render_SetDisplayAspectMode(aspect)==M11_RENDER_OK);
        assert(M11_Render_PresentIndexedToResolution(frame,320,200,3840,target_h)==M11_RENDER_OK);
        assert(M11_Render_ComputeDrawablePresentationRect(ww,wh,dw,dh,3840,target_h,
            M11_SCALE_FIT,0,aspect,&rx,&ry,&rw,&rh)==M11_RENDER_OK);
        assert(rw==640 && rh==(mode?180:360) && ry>0);
        int sx=(second.sprite_x*rw+340)/341;
        int sy=((second.sprite_y+19)*rh+231)/232;
        point=theron_native_sdl_point(rx+sx,ry+sy);
        assert(point.width==3840 && point.height==target_h);
        assert(point.x*341/point.width==(int)second.sprite_x);
        assert(point.y*232/point.height-19==(int)second.sprite_y);
        ram[0x90e]=0;
        ram[0xe3a+d]=(uint8_t)first.sprite_x;
        ram[0xe7a+d]=(uint8_t)first.sprite_y;
        TheronV1NativeFrontend modern={0};
        modern.bridge=(TheronV1NativeBootBridge *)&t; modern.viewport=&v;
        assert(theron_native_sdl_button(&modern,point,false,true,true));
        assert(theron_native_sdl_button(&modern,point,false,false,true));
        assert(read_pad(&t,&modern,false,0)==THERON_PAD_RIGHT);
        ram[0x90e]=1;
        ram[0xe3a+d]=(uint8_t)second.sprite_x;
        ram[0xe7a+d]=(uint8_t)second.sprite_y;
        assert(read_pad(&t,&modern,true,0)==THERON_PAD_I);
    }
    /* A 512-wide VDC mode has source rows that cannot be represented
     * exactly by the 200-row compatibility canvas. The visible first
     * world row must remain steerable at both modern aspect ratios. */
    ram[0x90d]=0;
    t.world=true;
    t.cursor=(TheronV1HostPointerCursor){90,46,true};
    v.native_projection.width=512; v.native_projection.height=232;
    v.native_projection.x=0; v.native_projection.y=0;
    v.native_projection.active_width=512; v.native_projection.active_height=224;
    for (unsigned mode=0;mode<2;mode++) {
        int target_h=mode?1080:2160;
        int aspect=mode?M11_DISPLAY_ASPECT_32_9:M11_DISPLAY_ASPECT_16_9;
        assert(M11_Render_SetDisplayAspectMode(aspect)==M11_RENDER_OK);
        assert(M11_Render_PresentIndexedToResolution(frame,320,200,3840,target_h)==M11_RENDER_OK);
        assert(M11_Render_ComputeDrawablePresentationRect(ww,wh,dw,dh,3840,target_h,
            M11_SCALE_FIT,0,aspect,&rx,&ry,&rw,&rh)==M11_RENDER_OK);
        int sx=(100*rw+511)/512, sy=(46*rh+231)/232;
        TheronNativeSdlPoint p=theron_native_sdl_point(rx+sx,ry+sy);
        assert(p.x*512/p.width==100 && p.y*232/p.height==46);
        TheronV1NativeFrontend world={0};
        world.bridge=(TheronV1NativeBootBridge *)&t; world.viewport=&v;
        assert(theron_native_sdl_motion(&world,p,true));
        assert(world.pointer_raster_x==100 && world.pointer_raster_y==46);
        assert(read_pad(&t,&world,false,0)==THERON_PAD_RIGHT);
        assert(theron_native_sdl_button(&world,p,false,true,true));
        assert(theron_native_sdl_button(&world,p,false,false,true));
        t.cursor.x=100;
        assert(read_pad(&t,&world,true,0)==THERON_PAD_I);
        t.cursor.x=90;
    }
    M11_Render_Shutdown();
#endif
    puts("PASS: native inventory frontend pointer latch");
    return 0;
}
