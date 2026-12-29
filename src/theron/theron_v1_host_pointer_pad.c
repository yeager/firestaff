#include "theron_v1_host_pointer_pad.h"
#include "theron_v1_host_pad_adapter.h"

bool theron_v1_host_pointer_presented_point(int x,int y,int width,int height,
    int *out_x,int *out_y)
{
    if (!out_x || !out_y || width<=0 || height<=0 ||
        x<0 || y<0 || x>=width || y>=height) return false;
    *out_x=(int)((uint64_t)(unsigned)x*320u/(unsigned)width);
    *out_y=(int)((uint64_t)(unsigned)y*200u/(unsigned)height);
    return true;
}

bool theron_v1_host_pointer_world_mode(const uint8_t *ram,size_t size,
    bool sprite_owner_active)
{
    return ram && size==8192u && sprite_owner_active && !ram[0x90d];
}

TheronV1HostPointerCursor theron_v1_host_pointer_cursor(
    const uint8_t *ram,size_t size,bool jp,bool sprite_owner_active)
{
    TheronV1HostPointerCursor cursor={0};
    if (!ram || size!=8192u || !sprite_owner_active ||
        ram[0x90d] || ram[0x922]) return cursor;
    unsigned d=jp?0u:1u;
    cursor.x=ram[0xe3a+d]+((unsigned)(ram[0xeba+d]&1u)<<8u);
    cursor.y=ram[0xe7a+d];
    /* $D5C1's mode-zero cursor region. Other modes own separate behavior. */
    cursor.valid=cursor.x<222u && cursor.y>=46u && cursor.y<182u;
    return cursor;
}

/* The pad adapter converts normalized coordinates back with floor().
 * Choose the representable coordinate whose reconstructed raster position
 * is closest to the requested pixel. Flooring twice biases the pointer
 * toward the top left, especially at inventory target boundaries. */
static int nearest_normalized(int pixel,int extent,int normalized_extent)
{
    int upper=(pixel*normalized_extent+extent-1)/extent;
    if (upper>=normalized_extent) upper=normalized_extent-1;
    if (upper<=0) return 0;
    int lower=upper-1;
    int upper_pixel=upper*extent/normalized_extent;
    int lower_pixel=lower*extent/normalized_extent;
    int upper_error=upper_pixel>pixel ? upper_pixel-pixel : pixel-upper_pixel;
    int lower_error=lower_pixel>pixel ? lower_pixel-pixel : pixel-lower_pixel;
    return lower_error<=upper_error ? lower : upper;
}

bool theron_v1_host_pointer_normalize_raster(int x,int y,int width,int height,
    int *out_x,int *out_y)
{
    if (!out_x || !out_y || width<=0 || width>1024 || height<=0 || height>1024 ||
        x<0 || y<0 || x>=width || y>=height) return false;
    *out_x=nearest_normalized(x,width,320);
    *out_y=nearest_normalized(y,height,200);
    return true;
}

bool theron_v1_host_pointer_unproject(int x,int y,int width,int height,
    int active_x,int active_y,int active_width,int active_height,
    int *out_x,int *out_y)
{
    if (!out_x || !out_y || x<0 || x>=320 || y<0 || y>=200 ||
        width<=0 || width>1024 || height<=0 || height>1024 ||
        active_width<=0 || active_width>1024 || active_height<=0 || active_height>1024 ||
        active_x< -1024 || active_x>1024 || active_y< -1024 || active_y>1024)
        return false;
    int ax=x*width/320-active_x, ay=y*height/200-active_y;
    return theron_v1_host_pointer_normalize_raster(ax,ay,active_width,
        active_height,out_x,out_y);
}

uint8_t theron_v1_host_pointer_world_make(uint8_t delivered,
    uint8_t previous, uint8_t current, bool same_target)
{
    if (!delivered || !same_target) return 0;
    return (uint8_t)(current & (uint8_t)~previous & (uint8_t)~delivered &
        (THERON_PAD_I|THERON_PAD_II));
}

uint8_t theron_v1_host_pointer_world_buttons(uint8_t delivered,
    uint8_t physical_buttons,uint8_t sampled,bool button_read)
{
    uint8_t held=physical_buttons&(THERON_PAD_I|THERON_PAD_II);
    return (uint8_t)(held & (delivered | (button_read ? sampled : 0u)));
}

void theron_v1_host_pointer_pad_release(TheronV1HostPointerPad *p)
{
    if (p) *p=(TheronV1HostPointerPad){0};
}

void theron_v1_host_pointer_pad_event(TheronV1HostPointerPad *p,int x,int y,
    int width,int height,bool left,bool right)
{
    if (!p) return;
    if (width<=0 || height<=0 || width>1024 || height>1024 ||
        x<0 || y<0 || x>=width || y>=height) {
        theron_v1_host_pointer_pad_release(p);
        return;
    }
    *p=(TheronV1HostPointerPad){x,y,width,height,left,right,true};
}

uint8_t theron_v1_host_pointer_pad_sample(TheronV1HostPointerPad *p,
    TheronV1HostPointerCursor cursor,int raster_width,int raster_height,uint8_t held)
{
    if (!p) return held;
    if (held || !cursor.valid) {
        theron_v1_host_pointer_pad_release(p);
        return held;
    }
    if (!p->owned) return held;
    if (p->width<=0 || p->height<=0 || p->width>1024 || p->height>1024 ||
        p->x<0 || p->y<0 || p->x>=p->width || p->y>=p->height) {
        theron_v1_host_pointer_pad_release(p);
        return held;
    }
    if (raster_width<=0 || raster_height<=0 || raster_width>1024 ||
        raster_height>1024 || cursor.x>511u || cursor.y>255u) {
        theron_v1_host_pointer_pad_release(p);
        return held;
    }
    /* Invert the nearest-neighbor indexing in m11_theron_native_present.
     * Its destination is the event raster, its source is viewport->fb. */
    unsigned x=(unsigned)((uint64_t)(unsigned)p->x*(unsigned)raster_width/
        (unsigned)p->width);
    unsigned y=(unsigned)((uint64_t)(unsigned)p->y*(unsigned)raster_height/
        (unsigned)p->height);
    if (x>=222u || y<46u || y>=182u) {
        theron_v1_host_pointer_pad_release(p);
        return held;
    }
    /* The source has up to four pixels per IRQ in this mode. A two-pixel
     * deadband prevents alternating around a target after a four-pixel step.
     * Never synthesize a click while the cursor is still travelling. */
    int dx=(int)x-(int)cursor.x,dy=(int)y-(int)cursor.y;
    uint8_t bits=0;
    if (dx>2) bits|=THERON_PAD_RIGHT;
    else if (dx< -2) bits|=THERON_PAD_LEFT;
    if (dy>2) bits|=THERON_PAD_DOWN;
    else if (dy< -2) bits|=THERON_PAD_UP;
    if (!bits) {
        if (p->left) bits|=THERON_PAD_I;
        if (p->right) bits|=THERON_PAD_II;
    }
    return bits;
}
