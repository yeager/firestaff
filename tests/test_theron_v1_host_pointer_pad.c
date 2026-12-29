#include "theron_v1_host_pointer_pad.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_scene_joypad_irq_source.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check_presented_point(void)
{
    int x,y;
    assert(theron_v1_host_pointer_presented_point(0,0,320,200,&x,&y) && x==0 && y==0);
    assert(theron_v1_host_pointer_presented_point(479,299,960,600,&x,&y) && x==159 && y==99);
    assert(theron_v1_host_pointer_presented_point(959,599,960,600,&x,&y) && x==319 && y==199);
    assert(theron_v1_host_pointer_presented_point(127,99,256,200,&x,&y) && x==158 && y==99);
    assert(!theron_v1_host_pointer_presented_point(-1,0,320,200,&x,&y));
    assert(!theron_v1_host_pointer_presented_point(320,0,320,200,&x,&y));
    assert(!theron_v1_host_pointer_presented_point(0,0,0,200,&x,&y));
    assert(!theron_v1_host_pointer_presented_point(0,0,320,200,NULL,&y));
}

/* Compare with every representable coordinate, using the same floor
 * reconstruction as the presenter-to-pad adapter. Include wide rasters,
 * clipped projections and the lower/right edges. */
static void check_exact_raster(void)
{
    int x,y;
    /* At 4K the first active row of a 341x232 projection starting
     * at y=19 can fall outside after a 200-row intermediate conversion.
     * The displayed row itself must remain a valid target. */
    assert(!theron_v1_host_pointer_unproject(0,177*200/2160,341,232,
        0,19,341,200,&x,&y));
    assert(theron_v1_host_pointer_normalize_raster(0,0,341,200,&x,&y));
    assert(x==0 && y==0);
    assert(!theron_v1_host_pointer_normalize_raster(0,-1,341,200,&x,&y));
    assert(!theron_v1_host_pointer_normalize_raster(341,0,341,200,&x,&y));
    for (int i=0;i<341;i++) {
        assert(theron_v1_host_pointer_normalize_raster(i,0,341,200,&x,&y));
        int error=abs(x*341/320-i);
        for (int j=0;j<320;j++) assert(error<=abs(j*341/320-i));
    }
}

static void check_unproject_round_trip(void)
{
    static const int sizes[][2]={{256,224},{320,200},{341,232},{512,240}};
    for (unsigned i=0;i<sizeof sizes/sizeof sizes[0];++i) {
        int w=sizes[i][0],h=sizes[i][1];
        for (int x=0;x<320;++x) for (int y=0;y<200;++y) {
            int nx,ny, ax=x*w/320-7,ay=y*h/200-11;
            if (ax<0 || ay<0 || ax>=w || ay>=h) continue;
            assert(theron_v1_host_pointer_unproject(x,y,w,h,7,11,w,h,&nx,&ny));
            assert(nx>=0 && nx<320 && ny>=0 && ny<200);
            int dx=nx*w/320-ax,dy=ny*h/200-ay;
            if (dx<0) dx=-dx;
            if (dy<0) dy=-dy;
            for (int n=0;n<320;++n) {
                int d=n*w/320-ax;
                if (d<0) d=-d;
                assert(dx<=d);
            }
            for (int n=0;n<200;++n) {
                int d=n*h/200-ay;
                if (d<0) d=-d;
                assert(dy<=d);
            }
        }
    }
}

static void check_cursor(void)
{
    uint8_t ram[8192]={0};
    /* Observed JP original-state positions and SAT[0] coordinates.
     * Source X is $2E3A, Y is $2E7A. */
    ram[0xe3a]=0xf2; ram[0xe7a]=0x62;
    TheronV1HostPointerCursor c=theron_v1_host_pointer_cursor(ram,sizeof ram,true,true);
    assert(theron_v1_host_pointer_world_mode(ram,sizeof ram,true));
    assert(!theron_v1_host_pointer_world_mode(ram,sizeof ram,false));
    assert(!theron_v1_host_pointer_world_mode(ram,sizeof ram-1,true));
    assert(!theron_v1_host_pointer_world_mode(NULL,sizeof ram,true));
    assert(!c.valid && c.x==242 && c.y==98); /* outside mode zero */
    ram[0xe3a]=0x78; ram[0xe7a]=0xb6;
    c=theron_v1_host_pointer_cursor(ram,sizeof ram,true,true);
    assert(!c.valid && c.x==120 && c.y==182); /* boundary excluded */
    ram[0xe7a]=0x78;
    c=theron_v1_host_pointer_cursor(ram,sizeof ram,true,true);
    assert(c.valid && c.x==120 && c.y==120);
    assert(!theron_v1_host_pointer_cursor(ram,sizeof ram,true,false).valid);
    assert(!theron_v1_host_pointer_cursor(ram,sizeof ram-1,true,true).valid);
    ram[0x90d]=1;
    assert(!theron_v1_host_pointer_world_mode(ram,sizeof ram,true));
    assert(!theron_v1_host_pointer_cursor(ram,sizeof ram,true,true).valid);
    ram[0x90d]=0; ram[0x922]=1;
    assert(theron_v1_host_pointer_world_mode(ram,sizeof ram,true));
    assert(!theron_v1_host_pointer_cursor(ram,sizeof ram,true,true).valid);
    memset(ram,0,sizeof ram);
    ram[0xe3b]=0x34; ram[0xe7b]=0x44;
    c=theron_v1_host_pointer_cursor(ram,sizeof ram,false,true);
    assert(c.valid && c.x==0x34 && c.y==0x44);
    ram[0xebb]=1;
    assert(!theron_v1_host_pointer_cursor(ram,sizeof ram,false,true).valid);
}

static void check_controls(void)
{
    TheronV1HostPointerPad p={0};
    TheronV1HostPointerCursor c={120,120,true};
    /* Render target (640,400) and raw raster (320,200). */
    theron_v1_host_pointer_pad_event(&p,300,220,640,400,true,true);
    assert(theron_v1_host_pointer_pad_sample(&p,c,320,200,0)==
        (THERON_PAD_RIGHT|THERON_PAD_UP));
    c=(TheronV1HostPointerCursor){150,110,true};
    assert(theron_v1_host_pointer_pad_sample(&p,c,320,200,0)==
        (THERON_PAD_I|THERON_PAD_II));
    c.x=152; c.y=108;
    assert(theron_v1_host_pointer_pad_sample(&p,c,320,200,0)==
        (THERON_PAD_I|THERON_PAD_II));
    c.x=153;
    assert(theron_v1_host_pointer_pad_sample(&p,c,320,200,0)==THERON_PAD_LEFT);
    assert(theron_v1_host_pointer_pad_sample(&p,c,320,200,THERON_PAD_UP)==THERON_PAD_UP);
    assert(!p.owned && !theron_v1_host_pointer_pad_sample(&p,c,320,200,0));
    theron_v1_host_pointer_pad_event(&p,300,220,640,400,true,false);
    c.valid=false;
    assert(!theron_v1_host_pointer_pad_sample(&p,c,320,200,0) && !p.owned);
    c.valid=true;
    theron_v1_host_pointer_pad_event(&p,500,220,640,400,true,false);
    assert(!theron_v1_host_pointer_pad_sample(&p,c,320,200,0) && !p.owned);
    theron_v1_host_pointer_pad_event(&p,300,20,640,400,true,false);
    assert(!theron_v1_host_pointer_pad_sample(&p,c,320,200,0) && !p.owned);
    theron_v1_host_pointer_pad_event(&p,-1,20,640,400,true,false);
    assert(!p.owned);
    theron_v1_host_pointer_pad_event(&p,300,220,640,400,true,false);
    assert(!theron_v1_host_pointer_pad_sample(&p,c,0,200,0) && !p.owned);
    /* Held direction is a level, never an invented timer or repeat. */
    theron_v1_host_pointer_pad_event(&p,300,220,640,400,false,false);
    c=(TheronV1HostPointerCursor){120,120,true};
    for (unsigned i=0;i<1000;i++)
        assert(theron_v1_host_pointer_pad_sample(&p,c,320,200,0)==
            (THERON_PAD_RIGHT|THERON_PAD_UP));
}

/* The source mode-zero table advances by at most four horizontal and
 * three vertical pixels per IRQ. This checks only the controller's bounded
 * convergence, not a replacement implementation of the game's movement. */
static void check_bounds(void)
{
    for (unsigned held=1;held<256;held++) {
        TheronV1HostPointerPad p={0};
        theron_v1_host_pointer_pad_event(&p,120,120,320,200,true,true);
        assert(theron_v1_host_pointer_pad_sample(&p,
            (TheronV1HostPointerCursor){120,120,true},320,200,(uint8_t)held)==held);
        assert(!p.owned);
    }
    for (int tx=0;tx<222;tx++) for (int ty=46;ty<182;ty++) {
        TheronV1HostPointerPad p={0};
        theron_v1_host_pointer_pad_event(&p,tx,ty,320,200,true,false);
        int x=120,y=120;
        unsigned n=0;
        for (;n<300;n++) {
            uint8_t bits=theron_v1_host_pointer_pad_sample(&p,
                (TheronV1HostPointerCursor){(unsigned)x,(unsigned)y,true},320,200,0);
            if (bits&THERON_PAD_I) break;
            assert(!(bits&15u));
            x+=(bits&THERON_PAD_RIGHT)?4:(bits&THERON_PAD_LEFT)?-4:0;
            y+=(bits&THERON_PAD_DOWN)?3:(bits&THERON_PAD_UP)?-3:0;
            if (x<0) x=0;
            if (x>221) x=221;
            if (y<46) y=46;
            if (y>181) y=181;
        }
        assert(n<300 && x>=tx-2 && x<=tx+2 && y>=ty-2 && y<=ty+2);
    }
}

static void check_world_second_button(void)
{
    uint8_t down=THERON_PAD_II;
    assert(theron_v1_host_pointer_world_make(down,THERON_PAD_II,
        THERON_PAD_I|THERON_PAD_II,true)==THERON_PAD_I);
    assert(!theron_v1_host_pointer_world_make(down,THERON_PAD_II,
        THERON_PAD_I|THERON_PAD_II,false));
    assert(!theron_v1_host_pointer_world_make(down,THERON_PAD_I|THERON_PAD_II,
        THERON_PAD_I|THERON_PAD_II,true));
    /* Only the button nibble acknowledges the second make. */
    assert(theron_v1_host_pointer_world_buttons(down,THERON_PAD_I|THERON_PAD_II,
        THERON_PAD_I,false)==THERON_PAD_II);
    down=theron_v1_host_pointer_world_buttons(down,THERON_PAD_I|THERON_PAD_II,
        THERON_PAD_I,true);
    assert(down==(THERON_PAD_I|THERON_PAD_II));
    assert(theron_v1_host_pointer_world_buttons(down,THERON_PAD_I,0,false)==
        THERON_PAD_I);
    TheronV1SceneSpriteIrq sprites={0};
    TheronV1SceneJoypadIrq pad={.last_291d=THERON_PAD_II,.input_28b8=down};
    assert(theron_v1_scene_joypad_post(&pad,&sprites)==THERON_JOYPAD_CALL_CC4D);
}

static void check_world_button_hold(void)
{
    uint8_t down=theron_v1_host_pointer_world_buttons(0,THERON_PAD_I,
        THERON_PAD_I,false);
    assert(!down); /* A direction-nibble read cannot acknowledge I. */
    down=theron_v1_host_pointer_world_buttons(down,THERON_PAD_I,THERON_PAD_I,true);
    assert(down==THERON_PAD_I);
    /* Moving the host pointer while I is held must not issue a direction
     * nibble in place of I. The original source sees no second edge. */
    TheronV1SceneSpriteIrq sprites={0};
    TheronV1SceneJoypadIrq pad={.last_291d=THERON_PAD_I,.input_28b8=down};
    assert(theron_v1_scene_joypad_begin(&pad,&sprites)==THERON_JOYPAD_POST_READY);
    assert(theron_v1_scene_joypad_post(&pad,&sprites)==THERON_JOYPAD_DONE);
    down=theron_v1_host_pointer_world_buttons(down,0,0,false);
    assert(!down);
    pad.input_28b8=down;
    assert(theron_v1_scene_joypad_post(&pad,&sprites)==THERON_JOYPAD_CALL_CC4D);
    theron_v1_scene_joypad_finish(&pad);
    down=theron_v1_host_pointer_world_buttons(down,THERON_PAD_I,THERON_PAD_I,true);
    pad.input_28b8=down;
    assert(theron_v1_scene_joypad_post(&pad,&sprites)==THERON_JOYPAD_CALL_CC4D);
    assert(theron_v1_host_pointer_world_buttons(THERON_PAD_II,THERON_PAD_II,0,false)==
        THERON_PAD_II);
}

/* A held mouse target must not survive a change of source mode.
 * Returning to mode zero requires a fresh host event. */
static void check_mode_transition_release(void)
{
    uint8_t ram[8192]={0};
    TheronV1HostPointerPad pointer={0};
    ram[0xe3a]=120; ram[0xe7a]=120;
    for (unsigned transition=0;transition<3;transition++) {
        theron_v1_host_pointer_pad_event(&pointer,120,120,320,200,true,false);
        TheronV1HostPointerCursor cursor=
            theron_v1_host_pointer_cursor(ram,sizeof ram,true,true);
        assert(cursor.valid);
        assert(theron_v1_host_pointer_pad_sample(&pointer,cursor,320,200,0)==THERON_PAD_I);
        if (transition==0) ram[0x90d]=1;
        if (transition==1) ram[0x922]=1;
        cursor=theron_v1_host_pointer_cursor(ram,sizeof ram,true,transition!=2);
        assert(!cursor.valid);
        assert(!theron_v1_host_pointer_pad_sample(&pointer,cursor,320,200,0));
        assert(!pointer.owned);
        ram[0x90d]=ram[0x922]=0;
        cursor=theron_v1_host_pointer_cursor(ram,sizeof ram,true,true);
        assert(cursor.valid);
        assert(!theron_v1_host_pointer_pad_sample(&pointer,cursor,320,200,0));
    }
}

int main(void)
{
    check_mode_transition_release();
    check_world_second_button();
    check_world_button_hold();
    check_presented_point();
    check_exact_raster(); check_unproject_round_trip(); check_cursor(); check_controls(); check_bounds();
    puts("PASS: bounded Theron host pointer to physical pad");
    return 0;
}
