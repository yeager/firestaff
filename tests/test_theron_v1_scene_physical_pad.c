#include "theron_v1_scene_physical_pad.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static uint8_t main_ram[8192],cd_ram[THERON_COLD_BUS_CD_BYTES],backup[2048];
static bool read_other(void *ctx,uint32_t a,uint8_t *v)
{ if (a!=0x1fe000u) return false; *v=*(uint8_t *)ctx; return true; }
static bool write_other(void *ctx,uint32_t a,uint8_t v)
{ if (a!=0x1fe000u) return false; *(uint8_t *)ctx=v; return true; }
static uint8_t sample_held(void *context,uint8_t held)
{ return (uint8_t)(held|*(const uint8_t *)context); }
static uint64_t mouse_time(void *context)
{ return *(uint64_t *)context; }
int main(void)
{
    uint8_t other=0,v=0;
    TheronV1ScenePhysicalPad p;
    theron_v1_scene_physical_pad_bind(&p,0,read_other,write_other,&other);
    for (unsigned held=0;held<256;held++) {
        p.held=(uint8_t)held;
        for (unsigned sel=0;sel<4;sel++) {
            assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,1));
            assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,3));
            assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,(uint8_t)sel));
            assert(theron_v1_scene_physical_pad_read(&p,0x1ff000u,&v));
            unsigned nibble=(sel&1u) ? held>>4 : held&15u;
            assert(v==(uint8_t)(0x30u|((~nibble)&15u)));
        }
    }
    /* SEL rising advances the tap, while SEL+CLR resets it. Other ports
     * have no held buttons, even when port one has a button held. */
    p.held=8;
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,1));
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,3));
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,1));
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,0));
    for (unsigned port=0;port<5;port++) {
        assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,1));
        assert(theron_v1_scene_physical_pad_read(&p,0x1ff000u,&v) &&
            v==(port<4 ? 0x3f : 0x30));
        assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,0));
    }
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,1));
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,3));
    /* The host adapter is sampled on the guest read, with no mutation of
     * the underlying keyboard state and no effect on the mouse protocol. */
    uint8_t extra=0x81;
    p.held=0x02; p.sample_held=sample_held; p.sample_context=&extra;
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,0));
    assert(theron_v1_scene_physical_pad_read(&p,0x1ff000u,&v) && v==0x3c);
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,1));
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,3));
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,1));
    assert(theron_v1_scene_physical_pad_read(&p,0x1ff000u,&v) && v==0x37);
    assert(p.held==0x02);
    p.sample_held=NULL; p.sample_context=NULL;
    assert(theron_v1_scene_physical_pad_write(&p,0x1fe000u,0x53));
    assert(theron_v1_scene_physical_pad_read(&p,0x1fe000u,&v) && v==0x53);
    assert(!theron_v1_scene_physical_pad_read(&p,0x200000u,&v));
    assert(!theron_v1_scene_physical_pad_write(&p,0x1ff001u,0));
    uint8_t mpr[]={0xff,0xf8,0x80,0xff,0,0,0,0};
    TheronV1SceneColdBusStorage storage={main_ram,sizeof main_ram,cd_ram,sizeof cd_ram,
        backup,sizeof backup,NULL,0,theron_v1_scene_physical_pad_read,
        theron_v1_scene_physical_pad_write,&p};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    p.held=0x81;
    assert(theron_v1_scene_cold_bus_write(&bus,0x1000,1));
    assert(theron_v1_scene_cold_bus_write(&bus,0x1000,3));
    assert(theron_v1_scene_cold_bus_write(&bus,0x1000,1));
    assert(theron_v1_scene_cold_bus_read(&bus,0x7000,&v) && v==0x37);
    assert(theron_v1_scene_cold_bus_write(&bus,0x7000,0));
    assert(theron_v1_scene_cold_bus_read(&bus,0x1000,&v) && v==0x3e);
    assert(theron_v1_scene_cold_bus_write(&bus,0,0x42));
    assert(theron_v1_scene_cold_bus_read(&bus,0,&v) && v==0x42);
    /* The serial mouse uses the same physical port and preserves its
     * packet across reads. A reversed clock must not alter its latches. */
    uint64_t time=30001;
    assert(!theron_v1_scene_physical_pad_mouse_update(&p,1,1,0));
    assert(theron_v1_scene_physical_pad_enable_mouse(&p,mouse_time,&time));
    assert(!theron_v1_scene_physical_pad_enable_mouse(&p,mouse_time,&time));
    /* SDL3 reports float relative deltas. Preserve sub-count motion across
     * polls, including reversal, and never carry it across focus or detach. */
    {
        TheronV1ScenePhysicalPad q=p;
        assert(theron_v1_scene_physical_pad_mouse_relative(&q,0.5f,-0.5f,0));
        assert(q.mouse.pending_x==0 && q.mouse.pending_y==0);
        assert(theron_v1_scene_physical_pad_mouse_relative(&q,0.5f,-0.5f,0));
        assert(q.mouse.pending_x==1 && q.mouse.pending_y==-1);
        assert(theron_v1_scene_physical_pad_mouse_relative(&q,0.75f,-0.75f,0));
        assert(theron_v1_scene_physical_pad_mouse_relative(&q,-0.5f,0.5f,0));
        assert(q.mouse_fraction_x==0.25 && q.mouse_fraction_y==-0.25);
        assert(theron_v1_scene_physical_pad_mouse_button(&q,1,false,false));
        assert(q.mouse_fraction_x==0 && q.mouse_fraction_y==0);
        assert(q.mouse.pending_x==0 && q.mouse.pending_y==0);
        assert(theron_v1_scene_physical_pad_mouse_relative(&q,0.75f,-0.75f,0));
        assert(q.mouse.pending_x==0 && q.mouse.pending_y==0);
        assert(theron_v1_scene_physical_pad_mouse_relative(&q,40000.0f,-40000.0f,0));
        assert(q.mouse.pending_x==32767 && q.mouse.pending_y==-32768);
        assert(q.mouse_fraction_x==0 && q.mouse_fraction_y==0);
        assert(theron_v1_scene_physical_pad_mouse_relative(&q,NAN,INFINITY,0));
        assert(q.mouse.pending_x==32767 && q.mouse.pending_y==-32768);
        assert(theron_v1_scene_physical_pad_mouse_relative(&q,0.5f,-0.5f,0));
        theron_v1_scene_physical_pad_disable_mouse(&q);
        assert(q.mouse_fraction_x==0 && q.mouse_fraction_y==0);
        assert(!theron_v1_scene_physical_pad_mouse_relative(&q,1,1,0));
    }
    assert(theron_v1_scene_physical_pad_mouse_update(&p,20,-35,0x0a));
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,0));
    assert(theron_v1_scene_physical_pad_read(&p,0x1ff000u,&v) && v==0x35);
    assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,3));
    assert(theron_v1_scene_physical_pad_read(&p,0x1ff000u,&v) && v==0x3e);
    --time;
    assert(!theron_v1_scene_physical_pad_write(&p,0x1ff000u,0));
    assert(p.select==3 && p.mouse.clr);
    /* A complete host click can occur between guest reads. Only the
     * mouse button nibble consumes its make. Motion and other tap ports
     * must leave it untouched. */
    TheronV1ScenePhysicalPad mouse;
    theron_v1_scene_physical_pad_bind(&mouse,0,NULL,NULL,NULL);
    time=60002;
    assert(theron_v1_scene_physical_pad_enable_mouse(&mouse,mouse_time,&time));
    assert(theron_v1_scene_physical_pad_mouse_button(&mouse,1,true,true));
    assert(theron_v1_scene_physical_pad_mouse_button(&mouse,1,false,true));
    assert(theron_v1_scene_physical_pad_mouse_button(&mouse,2,true,true));
    assert(theron_v1_scene_physical_pad_mouse_button(&mouse,2,false,true));
    assert(theron_v1_scene_physical_pad_mouse_update(&mouse,8,-9,0));

    assert(theron_v1_scene_physical_pad_write(&mouse,0x1ff000u,3));
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v));
    assert(mouse.mouse_pending==3);
    assert(theron_v1_scene_physical_pad_write(&mouse,0x1ff000u,0));
    mouse.read_index=1;
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3f);
    assert(mouse.mouse_pending==3);
    mouse.read_index=0;
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3c);
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3f);
    /* Repeated reads at SEL high advance the live packet, without
     * requiring a CLR edge. Other multitap ports do not consume it. */
    assert(theron_v1_scene_physical_pad_mouse_update(&mouse,20,-35,0));
    time=100000;
    assert(theron_v1_scene_physical_pad_write(&mouse,0x1ff000u,3));
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3e);
    mouse.read_index=1;
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3f);
    mouse.read_index=0;
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3c);
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x32);
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x33);
    assert(theron_v1_scene_physical_pad_write(&mouse,0x1ff000u,0));
    /* Keyboard makes survive pointer focus loss and are read only from
     * the button nibble, independently of physical mouse makes. */
    assert(theron_v1_scene_physical_pad_mouse_key_make(&mouse,1));
    assert(theron_v1_scene_physical_pad_mouse_key_make(&mouse,2));
    assert(theron_v1_scene_physical_pad_mouse_key_make(&mouse,4));
    assert(theron_v1_scene_physical_pad_mouse_key_make(&mouse,8));
    assert(!theron_v1_scene_physical_pad_mouse_key_make(&mouse,3));
    assert(!theron_v1_scene_physical_pad_mouse_key_make(&mouse,16));
    assert(theron_v1_scene_physical_pad_mouse_button(&mouse,1,false,false));
    assert(mouse.mouse_key_pending==15 && !mouse.mouse_pending);
    assert(theron_v1_scene_physical_pad_write(&mouse,0x1ff000u,3));
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v));
    assert(mouse.mouse_key_pending==15);
    assert(theron_v1_scene_physical_pad_write(&mouse,0x1ff000u,0));
    mouse.read_index=0;
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x30);
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3f);

    /* Held buttons remain asserted after the pending make is consumed. */
    assert(theron_v1_scene_physical_pad_mouse_button(&mouse,2,true,true));
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3d);
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3d);
    assert(theron_v1_scene_physical_pad_mouse_button(&mouse,2,false,true));
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3f);
    assert(theron_v1_scene_physical_pad_mouse_button(&mouse,1,true,true));
    assert(theron_v1_scene_physical_pad_mouse_button(&mouse,2,false,false));
    assert(theron_v1_scene_physical_pad_read(&mouse,0x1ff000u,&v) && v==0x3f);
    assert(!theron_v1_scene_physical_pad_mouse_button(&mouse,4,true,true));
    assert(theron_v1_scene_physical_pad_mouse_button(&mouse,1,true,true));
    theron_v1_scene_physical_pad_disable_mouse(&mouse);
    assert(!mouse.mouse_pending);
    assert(!theron_v1_scene_physical_pad_mouse_button(&mouse,1,true,true));
    /* Focus loss drops unlatched host motion and mouse makes. A packet
     * already latched on SEL-high and independent keyboard makes survive. */
    {
        TheronV1ScenePhysicalPad focus={0};
        uint64_t now=10001;
        assert(theron_v1_scene_physical_pad_enable_mouse(&focus,mouse_time,&now));
        assert(theron_v1_scene_physical_pad_mouse_update(&focus,200,-200,1));
        assert(theron_v1_scene_physical_pad_write(&focus,0x1ff000u,3));
        assert(theron_v1_scene_physical_pad_read(&focus,0x1ff000u,&v) && v==0x38);
        assert(focus.mouse.pending_x==73 && focus.mouse.pending_y==-73);
        uint16_t packet=focus.mouse.shift;
        assert(theron_v1_scene_physical_pad_mouse_button(&focus,2,true,true));
        assert(theron_v1_scene_physical_pad_mouse_key_make(&focus,4));
        assert(theron_v1_scene_physical_pad_mouse_button(&focus,1,false,false));
        assert(!focus.mouse.pending_x && !focus.mouse.pending_y &&
            !focus.mouse.buttons && !focus.mouse_pending && focus.mouse_key_pending==4 &&
            focus.mouse.shift==packet);
        assert(theron_v1_scene_physical_pad_read(&focus,0x1ff000u,&v) && v==0x31);
        assert(theron_v1_scene_physical_pad_read(&focus,0x1ff000u,&v) && v==0x37);
        assert(theron_v1_scene_physical_pad_read(&focus,0x1ff000u,&v) && v==0x3f);
        now=20002;
        assert(theron_v1_scene_physical_pad_read(&focus,0x1ff000u,&v) && v==0x30);
        assert(!focus.mouse.shift && focus.mouse_key_pending==4);
        assert(theron_v1_scene_physical_pad_write(&focus,0x1ff000u,0));
        assert(theron_v1_scene_physical_pad_read(&focus,0x1ff000u,&v) && v==0x3b);
    }
    /* SDL can still report a held button when focus returns, even
     * though its make belonged to an overlay or another window. Only an
     * accepted make may restore a mouse level. Keyboard/gamepad levels
     * remain independent and a quick accepted click still survives a read. */
    {
        TheronV1ScenePhysicalPad q={0};
        uint64_t now=10001;
        assert(theron_v1_scene_physical_pad_enable_mouse(&q,mouse_time,&now));
        assert(theron_v1_scene_physical_pad_mouse_button(&q,2,true,true));
        assert(theron_v1_scene_physical_pad_mouse_host_buttons(&q,4)==6);
        assert(theron_v1_scene_physical_pad_mouse_button(&q,1,false,false));
        /* Host snapshot may still say left is down. No make was
         * accepted in this focus interval. */
        assert(theron_v1_scene_physical_pad_mouse_host_buttons(&q,4)==4);
        assert(theron_v1_scene_physical_pad_mouse_relative(&q,0,0,
            theron_v1_scene_physical_pad_mouse_host_buttons(&q,4)));
        assert(theron_v1_scene_physical_pad_read(&q,0x1ff000u,&v) && v==0x3b);
        assert(theron_v1_scene_physical_pad_mouse_button(&q,1,true,true));
        assert(theron_v1_scene_physical_pad_mouse_button(&q,1,false,true));
        assert(theron_v1_scene_physical_pad_mouse_host_buttons(&q,4)==4);
        assert(theron_v1_scene_physical_pad_mouse_relative(&q,0,0,
            theron_v1_scene_physical_pad_mouse_host_buttons(&q,4)));
        assert(theron_v1_scene_physical_pad_read(&q,0x1ff000u,&v) && v==0x3a);
        assert(theron_v1_scene_physical_pad_read(&q,0x1ff000u,&v) && v==0x3b);
        assert(theron_v1_scene_physical_pad_mouse_button(&q,1,true,true));
        assert(theron_v1_scene_physical_pad_mouse_host_buttons(&q,4)==5);
        theron_v1_scene_physical_pad_disable_mouse(&q);
        assert(theron_v1_scene_physical_pad_enable_mouse(&q,mouse_time,&now));
        assert(theron_v1_scene_physical_pad_mouse_host_buttons(&q,4)==4);
    }
    /* The hardware writes payload bytes before updating its directory
     * checksum. An interrupted open latch must not reach host storage. */
    uint8_t committed[THERON_COLD_BUS_BACKUP_BYTES];
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0xf7));
    assert(!theron_v1_scene_cold_bus_track_backup(&bus,backup,sizeof backup));
    assert(!theron_v1_scene_cold_bus_track_backup(&bus,committed,sizeof committed-1));
    assert(theron_v1_scene_cold_bus_track_backup(&bus,committed,sizeof committed));
    assert(!theron_v1_scene_cold_bus_track_backup(&bus,committed,sizeof committed));
    assert(theron_v1_scene_cold_bus_write(&bus,0x8000,0x11));
    assert(backup[0]==0 && committed[0]==0);
    assert(theron_v1_scene_cold_bus_set_backup(&bus,true));
    assert(theron_v1_scene_cold_bus_write(&bus,0x8020,0x41));
    assert(backup[0x20]==0x41 && committed[0x20]==0 && bus.backup_dirty);
    assert(theron_v1_scene_cold_bus_write(&bus,0x8012,0x7e));
    assert(committed[0x12]==0);
    /* Closing after checksum publishes the complete transaction. */
    assert(theron_v1_scene_cold_bus_set_backup(&bus,false));
    assert(!bus.backup_dirty && !memcmp(committed,backup,sizeof committed));
    assert(theron_v1_scene_cold_bus_set_backup(&bus,true));
    assert(theron_v1_scene_cold_bus_write(&bus,0x8020,0x42));
    /* A later interrupted transaction leaves the last complete image. */
    assert(backup[0x20]==0x42 && committed[0x20]==0x41);
    assert(theron_v1_scene_cold_bus_set_backup(&bus,true));
    assert(committed[0x20]==0x41);
    return 0;
}
