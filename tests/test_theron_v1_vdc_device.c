#include "theron_v1_vdc_device.h"
#include "theron_v1_vdc_vce_frame.h"
#include "theron_v1_palette.h"

#include <assert.h>
#include <stdio.h>

static Theron_V1_VdcDevice device;
static uint16_t pixels[320];
static uint16_t frame[3 * 20];
static unsigned observed;
static uint16_t observed_address, observed_word;

static void observe_vwr(void *context, uint16_t address, uint16_t word)
{
    assert(context == &observed);
    ++observed;
    observed_address = address;
    observed_word = word;
}

static void reg(unsigned index, unsigned value)
{
    theron_v1_vdc_device_write(&device, 0, (uint8_t)index, NULL);
    theron_v1_vdc_device_write(&device, 2, (uint8_t)value, NULL);
    theron_v1_vdc_device_write(&device, 3, (uint8_t)(value >> 8), NULL);
}

int main(void)
{
    theron_v1_vdc_device_init(&device);
    theron_v1_vdc_device_set_vwr_observer(&device, observe_vwr, &observed);
    /* BAT word 0 points to pattern 1, whose first pixel has plane 0 set. */
    reg(0, 0);
    theron_v1_vdc_device_write(&device, 0, 2, NULL);
    theron_v1_vdc_device_write(&device, 2, 1, NULL);
    theron_v1_vdc_device_write(&device, 3, 0, NULL);
    assert(observed == 1 && observed_address == 0 && observed_word == 1);
    reg(0, 16);
    theron_v1_vdc_device_write(&device, 0, 2, NULL);
    theron_v1_vdc_device_write(&device, 2, 0x80, NULL);
    theron_v1_vdc_device_write(&device, 3, 0, NULL);
    assert(observed == 2 && observed_address == 16 && observed_word == 0x80);
    theron_v1_vdc_device_set_vwr_observer(&device, NULL, NULL);
    reg(5, 0x80);
    assert(theron_v1_vdc_device_render_line(&device, 0, 0, 0, 16, pixels));
    assert(pixels[0] == 1 && pixels[1] == 0);
    assert(theron_v1_vdc_device_render_line(&device, 0, 1, 0, 16, pixels));
    assert(pixels[0] == 0);
    for (unsigned i = 0; i < 60; ++i) frame[i] = 0xffffu;
    assert(theron_v1_vdc_device_render_frame(&device, 1, 0, 16, 3, frame, 20, 56));
    for (unsigned y = 0; y < 3; ++y) {
        assert(theron_v1_vdc_device_render_line(&device, y, 1, 0, 16, pixels));
        for (unsigned x = 0; x < 16; ++x) assert(frame[y * 20 + x] == pixels[x]);
        for (unsigned x = 16; x < 20; ++x) assert(frame[y * 20 + x] == 0xffffu);
    }
    assert(!theron_v1_vdc_device_render_frame(&device, 1, 0, 16, 3, frame, 20, 55));
    assert(!theron_v1_vdc_device_render_frame(&device, 1, 0, 16, 3, frame, 15, 60));
    assert(!theron_v1_vdc_device_render_frame(&device, 1, 0, 16, 0, frame, 20, 60));

    /* MWR CM=3 selects the lower or upper pair of background planes.
     * The palette remains intact and transparent pixels stay clear. */
    {
        Theron_V1_VdcDevice *m=&device;
        theron_v1_vdc_device_init(m);
        m->ports.registers[5]=0x80;
        m->ports.registers[9]=3;
        m->vram[0]=1; m->vram[1]=0x20;
        m->vram[32]=0x80; m->vram[33]=0x80;
        m->vram[48]=0x80; m->vram[49]=0x80;
        assert(theron_v1_vdc_device_render_line(m,0,0,0,8,pixels));
        assert(pixels[0]==0x23 && pixels[1]==0);
        m->ports.registers[9]=0x83;
        assert(theron_v1_vdc_device_render_line(m,0,0,0,8,pixels));
        assert(pixels[0]==0x2c && pixels[1]==0);
        m->vram[48]=m->vram[49]=0;
        assert(theron_v1_vdc_device_render_line(m,0,0,0,8,pixels));
        assert(pixels[0]==0);
        m->ports.registers[9]=0;
        assert(theron_v1_vdc_device_render_line(m,0,0,0,8,pixels));
        assert(pixels[0]==0x23);
    }
    theron_v1_vdc_device_init(&device);
    /* A SATB write schedules transfer and the copied sprite wins the mix. */
    device.vram[0xfe00] = 64;
    device.vram[0xfe02] = 32;
    device.vram[0xfe06] = 0x80;
    device.vram[0] = 0x80;
    device.vram[1] = 0x80;
    reg(0x13, 0x7f00);
    assert(theron_v1_vdc_device_vblank(&device) == THERON_V1_SAT_DMA_COPIED);
    reg(5, 0x40);
    assert(theron_v1_vdc_device_render_line(&device, 0, 0, 0, 16, pixels));
    assert(pixels[0] == 0x101);
    reg(0x0f, 1);
    theron_v1_vdc_device_scanline_end(&device);
    theron_v1_vdc_device_scanline_end(&device);
    assert(device.sat_dma.irq_pending);
    reg(0x10, 0);
    reg(0x11, 1);
    reg(0x12, 0);
    assert(theron_v1_vdc_device_dma_cycle(&device) == THERON_V1_DMA_READ);
    assert(theron_v1_vdc_device_dma_cycle(&device) == THERON_V1_DMA_COMPLETE);
    assert(device.vram[2] == 0x80);
    {
        uint8_t value;
        device.vram[0] = 0x34; device.vram[1] = 0x12;
        device.vram[2] = 0x78; device.vram[3] = 0x56;
        reg(1, 0);
        assert(device.ports.registers[1] == 0);
        theron_v1_vdc_device_write(&device, 0, 2, NULL);
        assert(theron_v1_vdc_device_read_vrr(&device, 2, &value) && value == 0x34);
        assert(theron_v1_vdc_device_read_vrr(&device, 3, &value) && value == 0x12);
        assert(device.ports.registers[1] == 1);
        assert(theron_v1_vdc_device_read_vrr(&device, 2, &value) && value == 0x78);
        /* A partial MARR write preserves the loaded high byte.
         * The increment is sampled when the high VRR byte is read. */
        reg(5, 0);
        reg(1, 0x00ff);
        assert(device.ports.registers[1] == 0x00ff);
        theron_v1_vdc_device_write(&device,0,1,NULL);
        theron_v1_vdc_device_write(&device,2,0x10,NULL);
        assert(device.ports.registers[1] == 0x0010);
        theron_v1_vdc_device_write(&device,3,0,NULL);
        assert(device.ports.registers[1] == 0x0010);
        reg(5, 0x0800);
        theron_v1_vdc_device_write(&device,0,2,NULL);
        assert(theron_v1_vdc_device_read_vrr(&device,3,&value));
        assert(device.ports.registers[1] == 0x0030);
        reg(1,0x00ff);
        assert(device.ports.registers[1] == 0x00ff);
        theron_v1_vdc_device_write(&device,0,2,NULL);
        assert(theron_v1_vdc_device_read_vrr(&device,3,&value));
        assert(device.ports.registers[1] == 0x011f);
        theron_v1_vdc_device_write(&device,0,1,NULL);
        theron_v1_vdc_device_write(&device,2,0x10,NULL);
        assert(device.ports.registers[1] == 0x0110);
        theron_v1_vdc_device_write(&device,3,0,NULL);
        assert(device.ports.registers[1] == 0x0010);
        /* Prefetch wraps the VRAM address while MARR remains 16-bit. */
        reg(5,0);
        reg(1,0x7fff);
        assert(device.ports.registers[1]==0x7fff);
        theron_v1_vdc_device_write(&device,0,2,NULL);
        assert(theron_v1_vdc_device_read_vrr(&device,3,&value));
        assert(device.ports.registers[1]==0x8000);
        assert(theron_v1_vdc_device_read_vrr(&device,2,&value) && value==0x34);
        assert(theron_v1_vdc_device_mark_unavailable(&device,0,1));
        reg(1,0x7fff);
        theron_v1_vdc_device_write(&device,0,2,NULL);
        assert(theron_v1_vdc_device_read_vrr(&device,3,&value));
        assert(!theron_v1_vdc_device_read_vrr(&device,2,&value));
        reg(5, 0);
        reg(1, 0x8000);
        assert(!theron_v1_vdc_device_read_vrr(&device, 2, &value));
    }
    assert(!theron_v1_vdc_device_render_line(&device, 0, 0, 0, 1025, pixels));
    /* HuC6270 selects the sprite backdrop when BG is off and sprites
     * are enabled. Empty SAT entries must leave that VCE index intact. */
    theron_v1_vdc_device_init(&device);
    device.ports.registers[5]=0x40;
    assert(theron_v1_vdc_device_render_line(&device,0,0,0,16,pixels));
    for (unsigned x=0;x<16;++x) assert(pixels[x]==0x100);
    device.ports.registers[5]=0;
    assert(theron_v1_vdc_device_render_line(&device,0,0,0,16,pixels));
    for (unsigned x=0;x<16;++x) assert(pixels[x]==0);
    /* Scan publication samples both VRAM and VCE at each line. */
    {
        TheronV1VceScanFrame scan={0};
        TheronV1VcePalettePorts vce;
        uint32_t rgba[40], published[40];
        theron_v1_vdc_device_init(&device);
        theron_v1_vce_palette_init(&vce);
        device.ports.registers[5]=0x80;
        device.vram[0]=1; device.vram[32]=0x80; device.vram[34]=0x80;
        vce.colors[1]=7;
        for (unsigned i=0;i<40;++i) rgba[i]=published[i]=0xdeadbeefu;
        assert(!theron_v1_vce_scan_begin(&scan,rgba,20,35,16,2));
        assert(theron_v1_vce_scan_begin(&scan,rgba,20,36,16,2));
        assert(!theron_v1_vce_scan_begin(&scan,rgba,20,36,16,2));
        assert(!theron_v1_vce_scan_finish(&scan));
        assert(!theron_v1_vce_scan_publish(&scan,published,20,36));
        assert(published[0]==0xdeadbeefu);
        TheronV1VceScanFrame broken=scan;
        broken.width=1025;
        assert(!theron_v1_vce_scan_line(&broken,&device,&vce,0,0));
        broken=scan; broken.stride=0;
        assert(!theron_v1_vce_scan_line(&broken,&device,&vce,0,0));
        broken=scan; broken.capacity=15;
        assert(!theron_v1_vce_scan_line(&broken,&device,&vce,0,0));
        assert(theron_v1_vce_scan_line(&scan,&device,&vce,0,0));
        assert(rgba[0]==tqr_bgr333_to_rgba(7));
        /* Change the next row's pattern and the live palette. */
        device.vram[34]=0x40; vce.colors[1]=0x38;
        assert(theron_v1_vce_scan_line(&scan,&device,&vce,0,1));
        assert(rgba[21]==tqr_bgr333_to_rgba(0x38));
        assert(rgba[20]==tqr_bgr333_to_rgba(0));
        assert(rgba[16]==0xdeadbeefu && rgba[36]==0xdeadbeefu);
        assert(!theron_v1_vce_scan_line(&scan,&device,&vce,0,2));
        assert(!theron_v1_vce_scan_publish(&scan,published,20,36));
        assert(theron_v1_vce_scan_finish(&scan));
        assert(!theron_v1_vce_scan_begin(&scan,rgba,20,36,16,2));
        assert(!theron_v1_vce_scan_publish(&scan,rgba,20,36));
        assert(!theron_v1_vce_scan_publish(&scan,published,20,35));
        assert(published[0]==0xdeadbeefu);
        assert(theron_v1_vce_scan_publish(&scan,published,20,36));
        assert(!theron_v1_vce_scan_publish(&scan,published,20,36));
        assert(published[0]==rgba[0] && published[21]==rgba[21] &&
            published[16]==0xdeadbeefu);
        assert(!theron_v1_vce_scan_finish(&scan));
        assert(theron_v1_vce_scan_begin(&scan,rgba,20,36,16,2));
        assert(theron_v1_vce_scan_line(&scan,&device,&vce,0,0));
        assert(theron_v1_vce_scan_line(&scan,&device,&vce,0,1));
        assert(theron_v1_vce_scan_finish(&scan));
        theron_v1_vce_scan_abort(&scan);
        assert(!scan.active && !scan.pixels);
    }
    /* Unknown words outside the actual fetch set cannot affect this line. */
    theron_v1_vdc_device_init(&device);
    device.ports.registers[5]=0x80;
    device.vram[0]=1; device.vram[32]=0x80;
    assert(theron_v1_vdc_device_mark_unavailable(&device,0x7fff,1));
    assert(theron_v1_vdc_device_render_line(&device,0,0,0,8,pixels));
    assert(pixels[0]==1);
    assert(theron_v1_vdc_device_mark_unavailable(&device,24,1));
    assert(!theron_v1_vdc_device_render_line(&device,0,0,0,8,pixels));
    theron_v1_vdc_device_init(&device);
    device.ports.registers[5]=0x80;
    assert(theron_v1_vdc_device_mark_unavailable(&device,0,1));
    assert(!theron_v1_vdc_device_render_line(&device,0,0,0,8,pixels));
    /* Visible sprite pattern words are guarded independently of BG. */
    theron_v1_vdc_device_init(&device);
    device.ports.registers[5]=0x40;
    device.sat[0]=64; device.sat[2]=32; device.sat[6]=0x80;
    device.vram[0]=0x80; device.vram[1]=0x80;
    assert(theron_v1_vdc_device_mark_unavailable(&device,0x7fff,1));
    assert(theron_v1_vdc_device_render_line(&device,0,0,0,8,pixels));
    assert(pixels[0]==0x101);
    assert(theron_v1_vdc_device_mark_unavailable(&device,16,1));
    assert(!theron_v1_vdc_device_render_line(&device,0,0,0,8,pixels));
    device.sat[2]=0; /* entirely left of the visible area */
    assert(theron_v1_vdc_device_render_line(&device,0,0,0,8,pixels));
    /* PCE Fast VDC_SetPixelFormat default colorburst removal.
     * This is a hardware-mode variation across the complete VCE domain. */
    for (unsigned c=0;c<512;++c) {
        unsigned r=((c>>3)&7u)*36u, g=((c>>6)&7u)*36u, b=(c&7u)*36u;
        unsigned luma=(unsigned)(0.5+0.300*r+0.589*g+0.111*b);
        uint32_t gray=0xff000000u|(luma<<16)|(luma<<8)|luma;
        assert(theron_v1_vce_color_rgba((uint16_t)c,0x80)==gray);
        assert(theron_v1_vce_color_rgba((uint16_t)c,0x07)==tqr_bgr333_to_rgba(c));
    }
    {
        TheronV1VceScanFrame scan={0};
        TheronV1VcePalettePorts vce;
        uint32_t rgba[4];
        theron_v1_vdc_device_init(&device);
        theron_v1_vce_palette_init(&vce);
        vce.colors[0]=0x1c0;
        assert(theron_v1_vce_scan_begin(&scan,rgba,2,4,2,2));
        assert(theron_v1_vce_scan_line_control(&scan,&device,&vce,0,0,0));
        assert(theron_v1_vce_scan_line_control(&scan,&device,&vce,0,1,0x80));
        assert(rgba[0]==tqr_bgr333_to_rgba(0x1c0));
        assert(rgba[2]==theron_v1_vce_color_rgba(0x1c0,0x80));
        assert(rgba[0]!=rgba[2] && rgba[2]==rgba[3]);
        assert(theron_v1_vce_scan_finish(&scan));
    }
    /* Omitted firmware VRAM is never exposed as a zero-filled image. */
    theron_v1_vdc_device_init(&device);
    assert(theron_v1_vdc_device_mark_unavailable(&device,0,THERON_V1_VDC_VRAM_WORDS));
    assert(device.unavailable_words==THERON_V1_VDC_VRAM_WORDS);
    /* Disabled layers do not fetch VRAM; enabled BG must read the BAT. */
    assert(theron_v1_vdc_device_render_line(&device,0,0,0,16,pixels));
    device.ports.registers[5]=0x80;
    assert(!theron_v1_vdc_device_render_line(&device,0,0,0,16,pixels));
    reg(1,0);
    theron_v1_vdc_device_write(&device,0,2,NULL);
    uint8_t unknown;
    assert(!theron_v1_vdc_device_read_vrr(&device,2,&unknown));
    reg(0,0);
    theron_v1_vdc_device_write(&device,0,2,NULL);
    theron_v1_vdc_device_write(&device,3,0x12,NULL);
    assert(!theron_v1_vdc_device_range_available(&device,0,1));
    reg(0,0);
    theron_v1_vdc_device_write(&device,0,2,NULL);
    theron_v1_vdc_device_write(&device,2,0x34,NULL);
    theron_v1_vdc_device_write(&device,3,0x12,NULL);
    assert(theron_v1_vdc_device_range_available(&device,0,1));
    assert(!theron_v1_vdc_device_range_available(&device,0,2));
    reg(1,0);
    theron_v1_vdc_device_write(&device,0,2,NULL);
    assert(theron_v1_vdc_device_read_vrr(&device,2,&unknown) && unknown==0x34);
    assert(theron_v1_vdc_device_read_vrr(&device,3,&unknown) && unknown==0x12);
    assert(!theron_v1_vdc_device_read_vrr(&device,2,&unknown));
    puts("PASS: native VDC device");
    return 0;
}
