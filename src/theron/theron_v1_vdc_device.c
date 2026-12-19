#include "theron_v1_vdc_device.h"
#include "theron_v1_vdc_background.h"
#include "theron_v1_vdc_sprites.h"

#include <string.h>

static bool unavailable(const Theron_V1_VdcDevice *d,unsigned a)
{ return (d->unavailable[a>>3u] & (1u<<(a&7u)))!=0; }
static void availability(Theron_V1_VdcDevice *d,unsigned a,bool missing)
{
    if (a>=THERON_V1_VDC_VRAM_WORDS || unavailable(d,a)==missing) return;
    uint8_t mask=(uint8_t)(1u<<(a&7u));
    if (missing) { d->unavailable[a>>3u]|=mask; ++d->unavailable_words; }
    else { d->unavailable[a>>3u]&=(uint8_t)~mask; --d->unavailable_words; }
}
bool theron_v1_vdc_device_range_available(const Theron_V1_VdcDevice *d,unsigned first,unsigned count)
{
    if (!d || first>THERON_V1_VDC_VRAM_WORDS || count>THERON_V1_VDC_VRAM_WORDS-first)
        return false;
    for (unsigned i=0;i<count;i++) if (unavailable(d,first+i)) return false;
    return true;
}
bool theron_v1_vdc_device_mark_unavailable(Theron_V1_VdcDevice *d,unsigned first,unsigned count)
{
    if (!d || first>THERON_V1_VDC_VRAM_WORDS || count>THERON_V1_VDC_VRAM_WORDS-first)
        return false;
    for (unsigned i=0;i<count;i++) availability(d,first+i,true);
    if (!first && count==THERON_V1_VDC_VRAM_WORDS) {
        d->vwr_low_unavailable=true;
        d->vrr.valid=false;
    }
    return true;
}

void theron_v1_vdc_device_init(Theron_V1_VdcDevice *device)
{
    if (device) {
        memset(device, 0, sizeof(*device));
        theron_v1_vdc_vrr_init(&device->vrr);
    }
}

void theron_v1_vdc_device_set_vwr_observer(Theron_V1_VdcDevice *device,
    Theron_V1_VdcVwrObserver observer, void *context)
{
    if (!device) return;
    device->vwr_observer = observer;
    device->vwr_observer_context = context;
}

bool theron_v1_vdc_device_write(Theron_V1_VdcDevice *device, uint8_t port,
                                 uint8_t value, uint16_t *address)
{
    uint16_t committed_address = 0;
    if (!device) return false;
    bool load_marr = device->ports.selected == 1u && (port & 3u) == 3u;
    bool vwr = device->ports.selected == 2u;
    /* PCE Fast VDC_Write drains VRAM DMA before a mapped VWR high
     * byte commits. An unknown source must never become a fabricated word. */
    if (vwr && (port&3u)==3u && device->ports.registers[0]<THERON_V1_VDC_VRAM_WORDS &&
        !theron_v1_vdc_device_finish_dma(device)) return false;
    if (vwr && (port&3u)==2u) device->vwr_low_unavailable=false;
    if (device->ports.selected == 0x13u && ((port & 3u) == 2u || (port & 3u) == 3u))
        theron_v1_vdc_satb_written(&device->sat_dma);
    bool committed = theron_v1_vdc_dma_write_port(&device->ports, &device->dma,
                                        device->vram, port, value, &committed_address);
    /* BYR writes reload BG_YMoo on both byte ports, even if the
     * register value is unchanged (Mednafen HuC6270 VDC::Write). */
    if (device->ports.selected==8u && ((port&3u)==2u || (port&3u)==3u)) {
        device->ports.registers[8]&=0x1ffu;
        device->background_y_counter=device->ports.registers[8];
    }
    if (committed) {
        availability(device,committed_address,vwr && device->vwr_low_unavailable);
        if (address) *address = committed_address;
        if (device->vwr_observer && !unavailable(device,committed_address)) {
            unsigned byte = 2u * committed_address;
            uint16_t word = (uint16_t)device->vram[byte] |
                            ((uint16_t)device->vram[byte + 1u] << 8u);
            device->vwr_observer(device->vwr_observer_context, committed_address, word);
        }
    }
    if (load_marr) {
        unsigned a=device->ports.registers[1];
        theron_v1_vdc_vrr_marr_loaded(&device->vrr, &device->ports, device->vram);
        if (a<THERON_V1_VDC_VRAM_WORDS && unavailable(device,a)) device->vrr.valid=false;
    }
    return committed;
}

bool theron_v1_vdc_device_read_vrr(Theron_V1_VdcDevice *device,
                                    uint8_t port, uint8_t *value)
{
    if (!device) return false;
    bool ok=theron_v1_vdc_vrr_read(&device->vrr, &device->ports, device->vram, port, value);
    if (ok && (port&3u)==3u && device->ports.selected==2u &&
        unavailable(device,device->ports.registers[1]&0x7fffu)) device->vrr.valid=false;
    return ok;
}

Theron_V1_VdcDmaStep theron_v1_vdc_device_dma_cycle(Theron_V1_VdcDevice *device)
{
    if (!device) return THERON_V1_DMA_INVALID;
    unsigned source=device->ports.registers[0x10], dest=device->ports.registers[0x11];
    if (device->dma.running && !device->dma.write_phase &&
        source<THERON_V1_VDC_VRAM_WORDS && unavailable(device,source))
        return THERON_V1_DMA_INVALID;
    Theron_V1_VdcDmaStep result=theron_v1_vdc_dma_cycle(&device->ports,&device->dma,device->vram);
    if ((result==THERON_V1_DMA_WRITE || result==THERON_V1_DMA_COMPLETE) &&
        dest<THERON_V1_VDC_VRAM_WORDS) availability(device,dest,false);
    return result;
}

bool theron_v1_vdc_device_finish_dma(Theron_V1_VdcDevice *device)
{
    if (!device) return false;
    /* LENR is 16 bits and decreases after each write. At most 65536
     * read/write pairs can remain, including a partially completed pair. */
    for (unsigned i=0;device->dma.running && i<131072u;i++)
        if (theron_v1_vdc_device_dma_cycle(device)==THERON_V1_DMA_INVALID) return false;
    return !device->dma.running;
}

Theron_V1_VdcSatResult theron_v1_vdc_device_vblank(Theron_V1_VdcDevice *device)
{
    if (!device) return THERON_V1_SAT_DMA_INVALID;
    unsigned base=device->ports.registers[0x13];
    if ((device->sat_dma.pending || (device->ports.registers[0x0f]&0x10u)) &&
        !theron_v1_vdc_device_range_available(device,base,256u))
        return THERON_V1_SAT_DMA_INVALID;
    return theron_v1_vdc_sat_dma_vblank(&device->sat_dma, &device->ports,
                                       device->vram, device->sat);
}

void theron_v1_vdc_device_scanline_end(Theron_V1_VdcDevice *device)
{
    if (device)
        theron_v1_vdc_sat_dma_scanline(&device->sat_dma, device->ports.registers[0x0f]);
}

bool theron_v1_vdc_device_render_line(const Theron_V1_VdcDevice *device,
    unsigned int y, uint16_t scroll_x, uint16_t scroll_y,
    unsigned int width, uint16_t *pixels)
{
    static const unsigned bat_widths[4] = {32u, 64u, 128u, 128u};
    unsigned bat_width, bat_height, sy;
    uint16_t cr, mwr;
    if (!device || !pixels || !width || width > 1024u || y >= 1024u) return false;
    cr = device->ports.registers[5];
    mwr = device->ports.registers[9];
    bat_width = bat_widths[(mwr >> 4u) & 3u];
    bat_height = (mwr & 0x40u) ? 64u : 32u;
    sy = ((unsigned)scroll_y + y) & (bat_height * 8u - 1u);
    for (unsigned x = 0; x < width; ++x) {
        /* With only sprites enabled the HuC6270 emits the sprite
         * backdrop (VCE index $100), whose color can differ from BG $000.
         * With both layers disabled the backdrop is BG $000. */
        uint16_t pixel = (cr & 0xc0u)==0x40u ? 0x100u : 0u;
        if (cr & 0x80u) {
            unsigned sx = ((unsigned)scroll_x + x) & (bat_width * 8u - 1u);
            uint16_t bat = (uint16_t)((sy >> 3u) * bat_width + (sx >> 3u));
            if (device->unavailable_words) {
                if (unavailable(device,bat)) return false;
                unsigned entry=(unsigned)device->vram[2u*bat] |
                    ((unsigned)device->vram[2u*bat+1u]<<8u);
                if (!(entry&0x0800u)) {
                    unsigned word=(entry&0x07ffu)*16u+(sy&7u);
                    if (unavailable(device,word) || unavailable(device,word+8u))
                        return false;
                }
            }
            (void)theron_v1_vdc_background_pixel(device->vram, bat, sx & 7u,
                                               sy & 7u, &pixel);
            /* HuC6270 MWR CM=3 selects one pair of tile planes.
             * The selected upper pair retains bits 2 and 3. */
            if ((mwr & 3u)==3u) {
                unsigned mask=(mwr & 0x80u) ? 0x0cu : 0x03u;
                pixel=(uint16_t)((pixel & 0xf0u) | (pixel & mask));
                if (!(pixel & 0x0fu)) pixel=0;
            }
        }
        pixels[x] = pixel;
    }
    if (cr & 0x40u)
        return theron_v1_vdc_sprite_scanline_checked(device->vram, device->sat,
            mwr,y,width,pixels,device->unavailable_words ? device->unavailable : NULL);
    return true;
}

bool theron_v1_vdc_device_render_frame(const Theron_V1_VdcDevice *device,
    uint16_t scroll_x, uint16_t scroll_y, unsigned int width,
    unsigned int height, uint16_t *pixels, size_t stride, size_t pixel_count)
{
    if (!device || !pixels || !width || width > 1024u || !height ||
        height > 1024u || stride < width || pixel_count < width ||
        (size_t)(height - 1u) > (pixel_count - width) / stride)
        return false;
    for (unsigned y = 0; y < height; ++y)
        if (!theron_v1_vdc_device_render_line(device, y, scroll_x, scroll_y,
                                               width, pixels + (size_t)y * stride))
            return false;
    return true;
}
