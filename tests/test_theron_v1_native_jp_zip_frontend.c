/* Test-only access to the live frontend bus and mixer without a public debug API.
 * No firmware, save state or injected CPU/RAM state is used. */
#include "../src/theron/theron_v1_native_frontend.c"
#include "theron_v1_native_cdda.h"
#include "theron_v1_cd_toc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int16_t probe_clip(int64_t n)
{ return n>32767?32767:n< -32768?-32768:(int16_t)n; }
static bool rd(void *ctx,uint32_t a,uint8_t *v)
{ (void)ctx; if(a<0x1fe000u || a>0x1fffffu) return false; *v=0; return true; }
static bool wr(void *ctx,uint32_t a,uint8_t v)
{ (void)ctx; (void)v; return a>=0x1fe000u && a<=0x1fffffu; }
#include "theron_v1_native_jp_zip.h"
#include "theron_v1_cd_subchannel.h"
#include "theron_v1_scene_joypad_irq_source.h"
/* Outputs of Mednafen CDAccess_Image::MakeSubPQ for the original JP
 * Rev 1 CUE layout, at every track boundary and stored INDEX 00 boundary.
 * Only Q[1..5], Q[7..9] are returned by PC Engine READ SUBCHANNEL Q.
 * These are protocol test vectors, not a physical subchannel dump. */
static void check_jp_q(const TheronV1CdToc *toc)
{
    static const struct { uint32_t lba; uint8_t q[8]; } vectors[]={
        {0u,{0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00}},
        {1u,{0x01, 0x01, 0x00, 0x00, 0x01, 0x00, 0x02, 0x01}},
        {74u,{0x01, 0x01, 0x00, 0x00, 0x74, 0x00, 0x02, 0x74}},
        {75u,{0x01, 0x01, 0x00, 0x01, 0x00, 0x00, 0x03, 0x00}},
        {3365u,{0x01, 0x01, 0x00, 0x44, 0x65, 0x00, 0x46, 0x65}},
        {3366u,{0x02, 0x00, 0x00, 0x02, 0x73, 0x00, 0x46, 0x66}},
        {3589u,{0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x49, 0x64}},
        {3590u,{0x02, 0x01, 0x00, 0x00, 0x00, 0x00, 0x49, 0x65}},
        {3591u,{0x02, 0x01, 0x00, 0x00, 0x01, 0x00, 0x49, 0x66}},
        {6810u,{0x02, 0x01, 0x00, 0x42, 0x70, 0x01, 0x32, 0x60}},
        {6811u,{0x03, 0x00, 0x00, 0x01, 0x74, 0x01, 0x32, 0x61}},
        {6960u,{0x03, 0x00, 0x00, 0x00, 0x00, 0x01, 0x34, 0x60}},
        {6961u,{0x03, 0x01, 0x00, 0x00, 0x00, 0x01, 0x34, 0x61}},
        {6962u,{0x03, 0x01, 0x00, 0x00, 0x01, 0x01, 0x34, 0x62}},
        {19611u,{0x03, 0x01, 0x02, 0x48, 0x50, 0x04, 0x23, 0x36}},
        {19612u,{0x04, 0x01, 0x00, 0x00, 0x00, 0x04, 0x23, 0x37}},
        {19613u,{0x04, 0x01, 0x00, 0x00, 0x01, 0x04, 0x23, 0x38}},
        {26341u,{0x04, 0x01, 0x01, 0x29, 0x54, 0x05, 0x53, 0x16}},
        {26342u,{0x05, 0x01, 0x00, 0x00, 0x00, 0x05, 0x53, 0x17}},
        {26343u,{0x05, 0x01, 0x00, 0x00, 0x01, 0x05, 0x53, 0x18}},
        {31831u,{0x05, 0x01, 0x01, 0x13, 0x14, 0x07, 0x06, 0x31}},
        {31832u,{0x06, 0x01, 0x00, 0x00, 0x00, 0x07, 0x06, 0x32}},
        {31833u,{0x06, 0x01, 0x00, 0x00, 0x01, 0x07, 0x06, 0x33}},
        {34506u,{0x06, 0x01, 0x00, 0x35, 0x49, 0x07, 0x42, 0x06}},
        {34507u,{0x07, 0x01, 0x00, 0x00, 0x00, 0x07, 0x42, 0x07}},
        {34508u,{0x07, 0x01, 0x00, 0x00, 0x01, 0x07, 0x42, 0x08}},
        {48223u,{0x07, 0x01, 0x03, 0x02, 0x66, 0x10, 0x44, 0x73}},
        {48224u,{0x08, 0x01, 0x00, 0x00, 0x00, 0x10, 0x44, 0x74}},
        {48225u,{0x08, 0x01, 0x00, 0x00, 0x01, 0x10, 0x45, 0x00}},
        {61062u,{0x08, 0x01, 0x02, 0x51, 0x13, 0x13, 0x36, 0x12}},
        {61063u,{0x09, 0x01, 0x00, 0x00, 0x00, 0x13, 0x36, 0x13}},
        {61064u,{0x09, 0x01, 0x00, 0x00, 0x01, 0x13, 0x36, 0x14}},
        {67994u,{0x09, 0x01, 0x01, 0x32, 0x31, 0x15, 0x08, 0x44}},
        {67995u,{0x10, 0x01, 0x00, 0x00, 0x00, 0x15, 0x08, 0x45}},
        {67996u,{0x10, 0x01, 0x00, 0x00, 0x01, 0x15, 0x08, 0x46}},
        {76591u,{0x10, 0x01, 0x01, 0x54, 0x46, 0x17, 0x03, 0x16}},
        {76592u,{0x11, 0x01, 0x00, 0x00, 0x00, 0x17, 0x03, 0x17}},
        {76593u,{0x11, 0x01, 0x00, 0x00, 0x01, 0x17, 0x03, 0x18}},
        {87828u,{0x11, 0x01, 0x02, 0x29, 0x61, 0x19, 0x33, 0x03}},
        {87829u,{0x12, 0x01, 0x00, 0x00, 0x00, 0x19, 0x33, 0x04}},
        {87830u,{0x12, 0x01, 0x00, 0x00, 0x01, 0x19, 0x33, 0x05}},
        {101621u,{0x12, 0x01, 0x03, 0x03, 0x67, 0x22, 0x36, 0x71}},
        {101622u,{0x13, 0x01, 0x00, 0x00, 0x00, 0x22, 0x36, 0x72}},
        {101623u,{0x13, 0x01, 0x00, 0x00, 0x01, 0x22, 0x36, 0x73}},
        {109305u,{0x13, 0x01, 0x01, 0x42, 0x33, 0x24, 0x19, 0x30}},
        {109306u,{0x14, 0x01, 0x00, 0x00, 0x00, 0x24, 0x19, 0x31}},
        {109307u,{0x14, 0x01, 0x00, 0x00, 0x01, 0x24, 0x19, 0x32}},
        {111806u,{0x14, 0x01, 0x00, 0x33, 0x25, 0x24, 0x52, 0x56}},
        {111807u,{0x15, 0x01, 0x00, 0x00, 0x00, 0x24, 0x52, 0x57}},
        {111808u,{0x15, 0x01, 0x00, 0x00, 0x01, 0x24, 0x52, 0x58}},
        {125787u,{0x15, 0x01, 0x03, 0x06, 0x30, 0x27, 0x59, 0x12}},
        {125788u,{0x16, 0x01, 0x00, 0x00, 0x00, 0x27, 0x59, 0x13}},
        {125789u,{0x16, 0x01, 0x00, 0x00, 0x01, 0x27, 0x59, 0x14}},
        {136257u,{0x16, 0x01, 0x02, 0x19, 0x44, 0x30, 0x18, 0x57}},
        {136258u,{0x17, 0x01, 0x00, 0x00, 0x00, 0x30, 0x18, 0x58}},
        {136259u,{0x17, 0x01, 0x00, 0x00, 0x01, 0x30, 0x18, 0x59}},
        {169163u,{0x17, 0x01, 0x07, 0x18, 0x55, 0x37, 0x37, 0x38}},
        {169164u,{0x18, 0x01, 0x00, 0x00, 0x00, 0x37, 0x37, 0x39}},
        {169165u,{0x18, 0x01, 0x00, 0x00, 0x01, 0x37, 0x37, 0x40}},
        {174974u,{0x18, 0x01, 0x01, 0x17, 0x35, 0x38, 0x54, 0x74}},
        {174975u,{0x19, 0x00, 0x00, 0x02, 0x73, 0x38, 0x55, 0x00}},
        {175198u,{0x19, 0x00, 0x00, 0x00, 0x00, 0x38, 0x57, 0x73}},
        {175199u,{0x19, 0x01, 0x00, 0x00, 0x00, 0x38, 0x57, 0x74}},
        {175200u,{0x19, 0x01, 0x00, 0x00, 0x01, 0x38, 0x58, 0x00}},
        {178270u,{0x19, 0x01, 0x00, 0x40, 0x71, 0x39, 0x38, 0x70}},
    };
    TheronV1CdToc bad=*toc;
    bad.tracks[1].start_lba++;
    assert(!theron_v1_cd_subchannel_open_jp_original(&bad));
    TheronV1CdSubchannel *sub=theron_v1_cd_subchannel_open_jp_original(toc);
    assert(sub);
    uint8_t reply[10]={0};
    theron_v1_cd_subchannel_reply(sub,3,reply);
    assert(reply[0]==3);
    for(unsigned i=1;i<10;i++) assert(!reply[i]);
    for(size_t i=0;i<sizeof vectors/sizeof vectors[0];i++) {
        theron_v1_cd_subchannel_observe(sub,0,vectors[i].lba);
        theron_v1_cd_subchannel_reply(sub,2,reply);
        assert(reply[0]==2 && !reply[1] && !memcmp(reply+2,vectors[i].q,8));
    }
    theron_v1_cd_subchannel_close(sub);
}

#include "firestaff_theron_media_classify.h"
/* Exercise the host fallback without inventing a source cursor. No
 * instruction or bus operation is performed by this test. */
static void check_pointer_without_cursor(void)
{
    Theron_V1_Viewport vp={0};
    TheronV1NativeFrontend s={0};
    s.viewport=&vp;
    s.bridge=(TheronV1NativeBootBridge *)&s;
    theron_v1_native_frontend_pointer(&s,150,100,true,false,true);
    assert(sample_pointer_pad_read(&s,THERON_PAD_UP,(TheronV1HostPointerCursor){0},true)==(THERON_PAD_UP|THERON_PAD_I));
    theron_v1_native_frontend_pointer(&s,150,100,false,true,true);
    assert(sample_pointer_pad_read(&s,0,(TheronV1HostPointerCursor){0},true)==THERON_PAD_II);
    theron_v1_native_frontend_pointer(&s,-1,-1,true,true,true);
    assert(sample_pointer_pad_read(&s,0,(TheronV1HostPointerCursor){0},true)==0);
    theron_v1_native_frontend_pointer(&s,150,100,true,true,false);
    assert(sample_pointer_pad_read(&s,0,(TheronV1HostPointerCursor){0},true)==0);
    s.bridge=NULL;
    assert(sample_pointer_pad(&s,THERON_PAD_RUN)==THERON_PAD_RUN);
}

/* A steer-origin press cannot become a physical click when the source
 * cursor leaves the supported mode. A direct-origin press stays direct. */
static void check_pointer_button_latch(void)
{
    Theron_V1_Viewport vp={0};
    vp.fb.w=320; vp.fb.h=200;
    TheronV1NativeFrontend s={0};
    s.viewport=&vp;
    s.bridge=(TheronV1NativeBootBridge *)&s;
    TheronV1HostPointerCursor valid={120,100,true},target={150,100,true},invalid={0};
    theron_v1_native_frontend_pointer(&s,150,100,true,false,true);
    assert(sample_pointer_pad_at(&s,0,valid)==THERON_PAD_RIGHT);
    assert(sample_pointer_pad_at(&s,THERON_PAD_UP,invalid)==THERON_PAD_UP);
    assert(sample_pointer_pad_at(&s,0,valid)==0);
    theron_v1_native_frontend_pointer(&s,150,100,false,false,true);
    assert(sample_pointer_pad_at(&s,0,valid)==THERON_PAD_RIGHT);
    theron_v1_native_frontend_pointer(&s,150,100,true,false,true);
    assert(sample_pointer_pad_at(&s,0,valid)==THERON_PAD_RIGHT);
    assert(sample_pointer_pad_read(&s,0,target,true)==THERON_PAD_I);
    theron_v1_native_frontend_pointer(&s,150,100,false,false,true);
    assert(sample_pointer_pad_at(&s,0,invalid)==0);
    theron_v1_native_frontend_pointer(&s,150,100,true,true,true);
    assert(sample_pointer_pad_at(&s,0,invalid)==(THERON_PAD_I|THERON_PAD_II));
    assert(sample_pointer_pad_at(&s,THERON_PAD_UP,valid)==
        (THERON_PAD_UP|THERON_PAD_I|THERON_PAD_II));
    theron_v1_native_frontend_pointer(&s,-1,-1,false,false,false);
    assert(sample_pointer_pad_at(&s,0,valid)==0);
}

/* A short click must survive the source cursor's travel until the
 * button nibble is actually read. Keyboard takeover cancels it. */
static void check_short_pointer_click(void)
{
    Theron_V1_Viewport vp={0}; vp.fb.w=320; vp.fb.h=200;
    TheronV1NativeFrontend s={0}; s.viewport=&vp;
    s.bridge=(TheronV1NativeBootBridge *)&s;
    TheronV1HostPointerCursor far={100,100,true},target={150,100,true},invalid={0};
    /* Both host edges can occur before any source pad sample. */
    theron_v1_native_frontend_pointer(&s,150,100,true,false,true);
    theron_v1_native_frontend_pointer(&s,150,100,false,false,true);
    assert(sample_pointer_pad_read(&s,0,far,false)==THERON_PAD_RIGHT);
    assert(sample_pointer_pad_read(&s,0,target,true)==THERON_PAD_I);
    assert(sample_pointer_pad_read(&s,0,target,true)==0);
    theron_v1_native_frontend_pointer(&s,150,100,false,true,true);
    theron_v1_native_frontend_pointer(&s,150,100,false,false,true);
    assert(sample_pointer_pad_read(&s,0,invalid,true)==THERON_PAD_II);
    assert(sample_pointer_pad_read(&s,0,invalid,true)==0);
    /* A physical hold is not requeued after its first button read. */
    theron_v1_native_frontend_pointer(&s,150,100,true,false,true);
    assert(sample_pointer_pad_read(&s,0,target,true)==THERON_PAD_I);
    assert(sample_pointer_pad_read(&s,0,target,true)==THERON_PAD_I);
    theron_v1_native_frontend_pointer(&s,150,100,false,false,true);
    assert(sample_pointer_pad_read(&s,0,target,true)==0);
    theron_v1_native_frontend_pointer(&s,150,100,true,false,true);
    assert(sample_pointer_pad_read(&s,0,far,false)==THERON_PAD_RIGHT);
    theron_v1_native_frontend_pointer(&s,150,100,false,false,true);
    assert(sample_pointer_pad_read(&s,0,far,false)==THERON_PAD_RIGHT);
    assert(sample_pointer_pad_read(&s,0,target,false)==THERON_PAD_I);
    assert(sample_pointer_pad_read(&s,0,target,true)==THERON_PAD_I);
    assert(sample_pointer_pad_read(&s,0,target,true)==0);
    theron_v1_native_frontend_pointer(&s,150,100,true,false,true);
    assert(sample_pointer_pad_read(&s,0,far,false)==THERON_PAD_RIGHT);
    theron_v1_native_frontend_pointer(&s,150,100,false,false,true);
    assert(sample_pointer_pad_read(&s,THERON_PAD_UP,far,true)==THERON_PAD_UP);
    assert(sample_pointer_pad_read(&s,0,target,true)==0);
}

static void check_pointer_motion_leave(void)
{
    Theron_V1_Viewport vp={0}; vp.fb.w=320; vp.fb.h=200;
    TheronV1NativeFrontend s={0}; s.viewport=&vp;
    s.bridge=(TheronV1NativeBootBridge *)&s;
    TheronV1HostPointerCursor cursor={110,100,true};
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,false,true,true));
    assert(sample_pointer_pad_read(&s,0,cursor,true)==THERON_PAD_I);
    assert(theron_v1_native_frontend_pointer_motion(&s,-1,-1,true));
    assert(theron_v1_native_frontend_pointer_motion(&s,110,100,true));
    assert(sample_pointer_pad_read(&s,0,cursor,true)==0);
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,false,false,true));
    assert(sample_pointer_pad_read(&s,0,cursor,true)==0);
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,false,true,true));
    assert(sample_pointer_pad_read(&s,0,cursor,true)==THERON_PAD_I);
    assert(theron_v1_native_frontend_pointer_button(&s,110,100,false,false,true));
}
/* The bounded cursor cannot reach points outside the source's mode-zero
 * region. A held press there must not become a click after re-entry. */
static void check_pointer_target_bounds(void)
{
    Theron_V1_Viewport vp={0}; vp.fb.w=320; vp.fb.h=200;
    TheronV1NativeFrontend s={0}; s.viewport=&vp;
    s.bridge=(TheronV1NativeBootBridge *)&s;
    TheronV1HostPointerCursor cursor={150,100,true};
    assert(pointer_target_supported(&s,221,46,221,46));
    assert(pointer_target_supported(&s,221,181,221,181));
    assert(!pointer_target_supported(&s,222,100,222,100));
    assert(!pointer_target_supported(&s,150,45,150,45));
    assert(!pointer_target_supported(&s,150,182,150,182));
    theron_v1_native_frontend_pointer(&s,230,100,true,false,true);
    assert(sample_pointer_pad_read(&s,0,cursor,true)==0);
    assert(!s.pointer_pending && s.pointer_button_mode==POINTER_BUTTON_BLOCKED);
    theron_v1_native_frontend_pointer(&s,150,100,true,false,true);
    assert(sample_pointer_pad_read(&s,0,cursor,true)==0);
    theron_v1_native_frontend_pointer(&s,150,100,false,false,true);
    theron_v1_native_frontend_pointer(&s,150,100,true,false,true);
    assert(sample_pointer_pad_read(&s,0,cursor,true)==THERON_PAD_I);
    /* With no live cursor, physical button behavior remains available. */
    theron_v1_native_frontend_pointer(&s,230,100,false,false,true);
    assert(sample_pointer_pad_read(&s,0,cursor,true)==0);
    theron_v1_native_frontend_pointer(&s,230,100,false,true,true);
    assert(sample_pointer_pad_read(&s,0,(TheronV1HostPointerCursor){0},true)==THERON_PAD_II);
    vp.fb.w=256; vp.fb.h=232;
    assert(pointer_target_supported(&s,276,40,276,40));
    assert(!pointer_target_supported(&s,278,40,278,40));
    assert(!pointer_target_supported(&s,150,157,150,157));
}

/* Host-only event state. A focus loss followed by regain before the next
 * source read must not replay a pending key make or pointer click. */
static void check_focus_loss(void)
{
    TheronV1NativeFrontend s={0};
    s.power.bound=true;
    s.key_pending=THERON_PAD_I|THERON_PAD_UP;
    s.pointer_pending=THERON_PAD_II;
    s.pointer_seen=s.pointer_left=s.pointer_right=true;
    s.pointer_button_mode=POINTER_BUTTON_STEER;
    s.pointer.owned=true;
    s.power.pad.held=THERON_PAD_UP;
    assert(theron_v1_native_frontend_pad(&s,0,false));
    assert(!s.key_pending && !s.pointer_pending && !s.pointer_seen);
    assert(!s.pointer_left && !s.pointer_right && !s.pointer.owned);
    assert(s.pointer_button_mode==POINTER_BUTTON_IDLE && !s.power.pad.held);
    assert(theron_v1_native_frontend_pad(&s,THERON_PAD_LEFT,true));
    assert(s.power.pad.held==THERON_PAD_LEFT && !s.key_pending);
}

/* Host-only firmware input state. A complete key tap before the game
 * handoff must be visible to the firmware's actual standard-pad reads. */
static void check_power_key_taps(void)
{
    TheronV1NativeFrontend s={0};
    s.power.bound=true;
    s.mouse=true; /* The firmware still owns a standard pad. */
    assert(bind_power_keys(&s));
    uint8_t value=0;
    assert(theron_v1_native_frontend_key_make(&s,1,THERON_PAD_RUN));
    theron_v1_native_frontend_key_release(&s,1);
    assert(theron_v1_native_frontend_key_make(&s,2,THERON_PAD_UP));
    theron_v1_native_frontend_key_release(&s,2);
    assert(theron_v1_scene_physical_pad_read(&s.power.pad,0x1ff000,&value));
    assert(value==0x37 && s.key_pending==THERON_PAD_UP);
    s.power.pad.select=1;
    assert(theron_v1_scene_physical_pad_read(&s.power.pad,0x1ff000,&value));
    assert(value==0x3e && !s.key_pending);
    assert(theron_v1_scene_physical_pad_read(&s.power.pad,0x1ff000,&value));
    assert(value==0x3f);
    assert(theron_v1_native_frontend_key_make(&s,3,THERON_PAD_SELECT));
    assert(theron_v1_native_frontend_pad(&s,0,false));
    assert(!s.key_pending);
    s.power.pad.select=0;
    assert(theron_v1_scene_physical_pad_read(&s.power.pad,0x1ff000,&value));
    assert(value==0x3f);
}

/* Firmware title clicks use the same physical Run switch as the
 * desktop title sampler. A complete click must survive until its nibble
 * is actually read. No game state or media is fabricated here. */
static void check_power_title_click(void)
{
    TheronV1NativeFrontend s={0};
    s.power.bound=true;
    assert(bind_power_keys(&s));
    uint8_t value=0;
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,false,false,true));
    s.power.pad.select=1;
    assert(theron_v1_scene_physical_pad_read(&s.power.pad,0x1ff000,&value));
    assert(value==0x3f && s.key_pending==THERON_PAD_RUN);
    s.power.pad.select=0;
    assert(theron_v1_scene_physical_pad_read(&s.power.pad,0x1ff000,&value));
    assert(value==0x37 && !s.key_pending);
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,true,true,true));
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,true,false,true));
    assert(theron_v1_scene_physical_pad_read(&s.power.pad,0x1ff000,&value));
    assert(value==0x3d && !s.key_pending);
    assert(theron_v1_native_frontend_pointer_button(&s,-1,100,false,true,true));
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,false,true,false));
    assert(!s.key_pending);
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,false,true,true));
    assert(theron_v1_native_frontend_pad(&s,0,false));
    assert(!s.key_pending);
}

/* Button II + direction is the original game's turn chord. Exercise
 * ordered host edges, including complete clicks between pad reads. */
static void check_direction_chords(void)
{
    TheronV1NativeFrontend s={0};
    s.bridge=(TheronV1NativeBootBridge *)&s;
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,true,true,true));
    assert(theron_v1_native_frontend_key_make(&s,10,THERON_PAD_LEFT));
    theron_v1_native_frontend_key_release(&s,10);
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,true,false,true));
    assert(s.key_pending==(THERON_PAD_LEFT|THERON_PAD_II));
    /* The source combines the two active-low nibbles. */
    TheronV1SceneJoypadIrq irq={0};
    uint8_t bits=s.key_pending;
    (void)theron_v1_scene_pad_latch(&irq,(uint8_t)(~(bits>>4)&15u),
        (uint8_t)(~bits&15u));
    assert(irq.input_28b8==bits);
    TheronV1SceneSpriteIrq sprites={0};
    assert(theron_v1_scene_joypad_post(&irq,&sprites)==THERON_JOYPAD_CALL_CC4D);
    assert(irq.zp_cd==THERON_PAD_LEFT);

    /* Reverse order, including two physical keys bound to one direction. */
    memset(&s,0,sizeof s); s.bridge=(TheronV1NativeBootBridge *)&s;
    assert(theron_v1_native_frontend_key_make(&s,10,THERON_PAD_RIGHT));
    assert(theron_v1_native_frontend_key_make(&s,11,THERON_PAD_RIGHT));
    theron_v1_native_frontend_key_release(&s,10);
    s.key_pending=0; /* The direction nibble was already read. */
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,true,true,true));
    theron_v1_native_frontend_key_release(&s,11);
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,true,false,true));
    assert(s.key_pending==(THERON_PAD_RIGHT|THERON_PAD_II));

    /* A released direction followed by a click is not a chord. */
    memset(&s,0,sizeof s); s.bridge=(TheronV1NativeBootBridge *)&s;
    assert(theron_v1_native_frontend_key_make(&s,10,THERON_PAD_LEFT));
    theron_v1_native_frontend_key_release(&s,10);
    assert(theron_v1_native_frontend_pointer_button(&s,150,100,true,true,true));
    assert(s.key_pending==THERON_PAD_LEFT);

    /* Focus loss drops both queued chords and held identities. */
    s.bridge=NULL; s.power.bound=true;
    assert(theron_v1_native_frontend_pad(&s,0,false));
    assert(!s.key_pending && !s.pointer_pending && !s.pointer_seen);
    for (unsigned i=0;i<32;i++) assert(!s.key_controls[i].bits);
}

/* Button II and a direction can overlap entirely between source reads.
 * The first make may already have been consumed before the second make. */
static void check_keyboard_turn_overlap(void)
{
    TheronV1NativeFrontend s={0};
    s.bridge=(TheronV1NativeBootBridge *)&s;
    assert(theron_v1_native_frontend_key_make(&s,10,THERON_PAD_II));
    s.key_pending=0; /* The source already read the first make. */
    assert(theron_v1_native_frontend_key_make(&s,11,THERON_PAD_LEFT));
    theron_v1_native_frontend_key_release(&s,10);
    theron_v1_native_frontend_key_release(&s,11);
    assert(s.key_pending==(THERON_PAD_II|THERON_PAD_LEFT));
    TheronV1SceneJoypadIrq irq={0};
    (void)theron_v1_host_pad_latch(&irq,s.key_pending);
    assert(irq.input_28b8==(THERON_PAD_II|THERON_PAD_LEFT));
    memset(&s,0,sizeof s); s.bridge=(TheronV1NativeBootBridge *)&s;
    assert(theron_v1_native_frontend_key_make(&s,11,THERON_PAD_LEFT));
    s.key_pending=0;
    assert(theron_v1_native_frontend_key_make(&s,10,THERON_PAD_II));
    theron_v1_native_frontend_key_release(&s,11);
    theron_v1_native_frontend_key_release(&s,10);
    assert(s.key_pending==(THERON_PAD_II|THERON_PAD_LEFT));
    memset(&s,0,sizeof s); s.bridge=(TheronV1NativeBootBridge *)&s;
    assert(theron_v1_native_frontend_key_make(&s,10,THERON_PAD_II));
    s.key_pending=0;
    theron_v1_native_frontend_key_release(&s,10);
    assert(theron_v1_native_frontend_key_make(&s,11,THERON_PAD_LEFT));
    assert(s.key_pending==THERON_PAD_LEFT);
    theron_v1_native_frontend_key_release(&s,11);
    assert(theron_v1_native_frontend_key_make(&s,12,THERON_PAD_RIGHT));
    assert(theron_v1_native_frontend_key_make(&s,13,THERON_PAD_RIGHT));
    theron_v1_native_frontend_key_release(&s,12);
    s.key_pending=0;
    assert(theron_v1_native_frontend_key_make(&s,10,THERON_PAD_II));
    assert(s.key_pending==(THERON_PAD_II|THERON_PAD_RIGHT));
}

static void check_debug_snapshot(void)
{
    TheronV1NativeSnapshot snap;
    memset(&snap,0xa5,sizeof snap);
    assert(!theron_v1_native_frontend_snapshot(NULL,&snap));
    assert(!snap.cpu_valid && !snap.phase_valid && !snap.boundary && !snap.failed);
    assert(!theron_v1_native_frontend_snapshot(NULL,NULL));
    assert(!theron_v1_native_boot_bridge_snapshot(NULL,&snap));
    TheronV1NativeFrontend s={0};
    assert(!theron_v1_native_frontend_snapshot(&s,&snap));
    s.machine.bound=true; s.power.bound=true; s.power.bus.bound=true;
    s.power.cpu=(TheronV1ColdCpu){.pc=0x4567,.a=1,.x=2,.y=3,.p=4,.sp=5};
    for (unsigned i=0;i<8;i++) s.power.bus.mpr[i]=(uint8_t)(0x80u+i);
    s.boundary=true; s.vector=0x1234; s.machine.irq_depth=1;
    assert(theron_v1_native_frontend_snapshot(&s,&snap));
    assert(snap.cpu_valid && snap.phase_valid && snap.phase==THERON_NATIVE_PHASE_POWER);
    assert(snap.cpu.pc==0x4567 && snap.cpu.a==1 && snap.cpu.x==2 &&
        snap.cpu.y==3 && snap.cpu.p==4 && snap.cpu.sp==5);
    assert(snap.irq_active && snap.boundary && snap.vector==0x1234);
    for (unsigned i=0;i<8;i++) assert(snap.mpr[i]==0x80u+i);
    s.power.handed_off=true;
    assert(theron_v1_native_frontend_snapshot(&s,&snap) && !snap.cpu_valid);
    assert(s.power.cpu.pc==0x4567 && s.power.bus.mpr[7]==0x87);
}

int main(int argc,char **argv)
{
    check_debug_snapshot();
    check_direction_chords();
    check_focus_loss();
    check_power_key_taps();
    check_power_title_click();
    check_short_pointer_click();
    check_pointer_motion_leave();
    check_keyboard_turn_overlap();
    check_pointer_target_bounds();
    check_pointer_without_cursor();
    check_pointer_button_latch();
    if (argc==2 && !strcmp(argv[1],"--pointer-only")) return 0;
    const char *zip=argc==2 ? argv[1] : getenv("FIRESTAFF_THERON_JP_ZIP");
    if (!zip || !zip[0]) return 77;
    FirestaffTheronMediaStatus status;
    assert(!FirestaffTheronMedia_ClassifyZip(zip,&status));
    assert(status.launch_candidate && strstr(status.track02_path,"(Track 02).bin"));
    TheronV1NativeJpZip z={0};
    assert(theron_v1_native_jp_zip_open(zip,&z));
    check_jp_q(&z.toc);
    assert(z.toc.count==19 && z.toc.leadout==178271u);
    TheronV1CdMedia *m2=theron_v1_cd_media_open(z.track02,z.size02,THERON_TRACK02_MD5_JP_BIN);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(z.track19,z.size19,
        "27d54f58154662885bb67d5967e5111e");
    assert(m2 && m19);
    uint8_t bad_cue[2363]; memcpy(bad_cue,z.cue,sizeof bad_cue); bad_cue[0]^=1;
    TheronV1CdToc unchanged=z.toc;
    assert(!theron_v1_jp_original_toc(bad_cue,sizeof bad_cue,m2,m19,&unchanged));
    assert(unchanged.leadout==z.toc.leadout);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    Theron_V1_Viewport vp={0}; vp.initialized=1; vp.fb.data=malloc(1);
    assert(vp.fb.data); vp.fb.w=vp.fb.h=vp.fb.stride=1;
    TheronV1NativeFrontendConfig c={
        .track02=z.track02,.track19=z.track19,.size02=z.size02,.size19=z.size19,
        .md5_02=THERON_TRACK02_MD5_JP_BIN,.md5_19="27d54f58154662885bb67d5967e5111e",
        .toc=&z.toc,.storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,rd,wr,NULL},
        .viewport=&vp,.audio_rate=44100,.direct_start=true,.mouse=false,
        .jp_audio13=z.audio13,.jp_size13=z.size13,.jp_audio17=z.audio17,.jp_size17=z.size17
    };
    TheronV1NativeFrontendConfig invalid=c; invalid.cue="invalid.cue";
    assert(!theron_v1_native_frontend_open(&invalid));
    TheronV1NativeFrontend *s=theron_v1_native_frontend_open(&c); assert(s);
    unsigned step=0;
    TheronV1NativeFrontendResult r=THERON_FRONTEND_STEP;
    while(!s->bridge && step++<20000000u && r==THERON_FRONTEND_STEP) {
        r=theron_v1_native_frontend_step(s,200);
        if(r==THERON_FRONTEND_AUDIO || r==THERON_FRONTEND_FRAME) {
            int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
            do {
                memset(samples,0,sizeof samples);
            } while(theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX));
            if(r==THERON_FRONTEND_FRAME) {
                assert(theron_v1_native_frontend_pad(s,0,true));
                assert(theron_v1_native_frontend_next_frame(s));
            }
            r=THERON_FRONTEND_STEP;
        }
    }
    assert(s->bridge && r==THERON_FRONTEND_STEP && s->cd.cdda);
    /* Controlled device-level commands on the real frontend after its genuine
     * cold handoff. This tests routing, not retail game command selection. */
    for(unsigned track_index=0;track_index<2;track_index++) {
        unsigned track=track_index?17u:13u;
        uint8_t cmd[10]={0xd8,0,(uint8_t)(track==17?0x17:0x13),0,0,0,0,0,0,0x80};
        for(unsigned pass=0;pass<2;pass++) {
            if(pass) { cmd[0]=0xd9; cmd[1]=3; cmd[2]=track==17?0x18:0x14; }
            assert(theron_v1_cd_drive_write(&s->cd,0x1ff800u,0));
            for(unsigned i=0;i<10;i++) {
                uint8_t v;
                assert(theron_v1_cd_drive_read(&s->cd,0x1ff800u,&v) && v==0xd0);
                assert(theron_v1_cd_drive_write(&s->cd,0x1ff801u,cmd[i]));
                assert(theron_v1_cd_drive_write(&s->cd,0x1ff802u,0xe0));
                assert(theron_v1_cd_drive_write(&s->cd,0x1ff802u,0x60));
            }
            uint8_t v;
            assert(theron_v1_cd_drive_read(&s->cd,0x1ff801u,&v) && v==0);
            for(unsigned i=0;i<2;i++) {
                assert(theron_v1_cd_drive_write(&s->cd,0x1ff802u,0xe0));
                assert(theron_v1_cd_drive_write(&s->cd,0x1ff802u,0x60));
            }
        }
        TheronV1NativeCdda *cd=s->cd.cdda;
        assert(cd->live.mode==THERON_CDDA_SEEK_PLAY);
        unsigned checked=0,nonzero=0;
        for(unsigned chunk=0;chunk<2000;chunk++) {
            const uint64_t ticks=50000u;
            assert(theron_v1_cd_drive_advance(&s->cd,ticks));
            assert(theron_v1_adpcm_schedule_advance(&s->audio,ticks)==THERON_V1_ADPCM_ADVANCE_OK);
            int16_t out[2];
            while((out[0]=0,out[1]=0,theron_v1_native_frontend_mix(s,out,1))) {
                TheronV1AdpcmDma *dma=s->audio.clocked;
                assert(dma && dma->mix_sample==0);
                if(cd->mix.mode!=THERON_CDDA_PLAYING) continue;
                uint64_t tick=dma->mix_tick;
                uint64_t sample=tick*16093u/(UINT64_C(37500)*209u);
                assert(sample>=cd->mix.sector*588u);
                uint64_t offset=(sample-cd->mix.sector*588u)*4u;
                assert(offset+4u<=cd->bytes[track_index]);
                const uint8_t *p=cd->audio[track_index]+offset;
                int16_t l=(int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
                int16_t rr=(int16_t)((uint16_t)p[2]|((uint16_t)p[3]<<8));
                int16_t pl,pr; theron_v1_psg_sample(&s->psg,&pl,&pr);
                unsigned gain=(dma->fade_mix.control&0x0au)==0x08u ?
                    theron_v1_adpcm_fade_gain(dma,tick,true) : 30000u;
                int16_t cl=probe_clip((int64_t)l*gain/30000);
                int16_t cr=probe_clip((int64_t)rr*gain/30000);
                assert(out[0]==mix_sample(cl,pl) && out[1]==mix_sample(cr,pr));
                checked++; if(l || rr) nonzero++;
            }
        }
        fprintf(stderr,"track %u checked=%u nonzero=%u\n",track,checked,nonzero);
        assert(checked>1000 && nonzero>0);
    }
    theron_v1_native_frontend_close(s);
    free(vp.fb.data); free(ram); free(cd); theron_v1_native_jp_zip_close(&z);
    return 0;
}
