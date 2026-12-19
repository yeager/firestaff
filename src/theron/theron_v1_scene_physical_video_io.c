#include "theron_v1_scene_physical_video_io.h"

static bool io_offset(uint32_t physical,uint16_t *offset)
{
    if (physical>0x1fffffu || (physical>>13)!=0xffu) return false;
    *offset=(uint16_t)(physical&0x1fffu);
    return true;
}
bool theron_v1_scene_physical_video_io_bind(TheronV1ScenePhysicalVideoIo *s,
    TheronV1SceneColdMappedBus *cold,TheronV1VdcDisplayClock *display,
    TheronV1VcePalettePorts *vce,uint8_t *control,TheronColdBusReadOther read,
    TheronColdBusWriteOther write,void *context)
{
    if (!s || !cold || !cold->bound || !display || !display->device ||
        !vce || vce->address>=THERON_V1_VCE_COLORS || !control) return false;
    *s=(TheronV1ScenePhysicalVideoIo){cold,display,vce,control,read,write,context};
    return true;
}
bool theron_v1_scene_physical_video_io_read(void *context,uint32_t physical,
    uint8_t *value)
{
    TheronV1ScenePhysicalVideoIo *s=context;
    if (!s || !s->cold || !s->cold->bound || !s->display ||
        !s->display->device || !s->vce || !s->vce_control || !value || physical>0x1fffffu) return false;
    uint16_t offset;
    if (io_offset(physical,&offset)) {
        /* HuC6270 registers mirror every four bytes in $0000-$03FF. */
        if (offset<0x400u) {
            uint8_t port=(uint8_t)(offset&3u);
            if (port==0) return theron_v1_vdc_display_status_read(s->display,value);
            /* PCE Fast VDC_Read returns bit 6 on port 1 for dot clocks
             * 1 and 2, and zero for dot clock 0. */
            if (port==1) {
                *value=(*s->vce_control & 3u) ? 0x40u : 0u;
                return true;
            }
            if (port==2 || port==3)
                return theron_v1_vdc_device_read_vrr(s->display->device,port,value);
        }
        /* VCE_Read masks A with 7 throughout the $0400-$07FF
         * selection window. Unreadable ports return $FF. */
        if (offset>=0x400u && offset<0x800u) {
            uint8_t port=(uint8_t)(offset&7u);
            if (port==4 || port==5)
                return theron_v1_vce_palette_read(s->vce,port,value);
            *value=0xffu;
            return true;
        }
        /* $1803 disables backup RAM on a read. Its data belongs to
         * the CD controller, so require a successful external read. */
        if (offset==0x1803u) {
            uint8_t result;
            if (!s->read_fallback ||
                !s->read_fallback(s->fallback_context,physical,&result)) return false;
            if (!theron_v1_scene_cold_bus_set_backup(s->cold,false)) return false;
            *value=result;
            return true;
        }
    }
    return s->read_fallback && s->read_fallback(s->fallback_context,physical,value);
}
bool theron_v1_scene_physical_video_io_write(void *context,uint32_t physical,
    uint8_t value)
{
    TheronV1ScenePhysicalVideoIo *s=context;
    if (!s || !s->cold || !s->cold->bound || !s->display ||
        !s->display->device || !s->vce || !s->vce_control || physical>0x1fffffu)
        return false;
    uint16_t offset;
    if (io_offset(physical,&offset)) {
        /* HuC6270 registers mirror every four bytes in $0000-$03FF. */
        if (offset<0x400u) {
            uint8_t port=(uint8_t)(offset&3u);
            if (port==1) return true; /* unused port */
            if (s->display->device->ports.selected>=32u) return false;
            /* The return value reports a VRAM commit, not whether the
             * register write was accepted. */
            return theron_v1_vdc_display_write(s->display,port,value);
        }
        /* HuC6260 is selected throughout $0400-$07FF. Its low three
         * address bits select the mirrored register (PCEdev CPU memory map). */
        if (offset>=0x400u && offset<0x800u) {
            uint8_t port=(uint8_t)(offset&7u);
            if (port==0) { *s->vce_control=value; return true; }
            if (port>=2 && port<=5) return theron_v1_vce_palette_write(s->vce,port,value);
            return true; /* unused VCE register */
        }
        /* $1807 bit 7 sets the enable latch. A clear bit does not clear it. */
        if (offset==0x1807u)
            return !(value&0x80u) || theron_v1_scene_cold_bus_set_backup(s->cold,true);
    }
    return s->write_fallback && s->write_fallback(s->fallback_context,physical,value);
}
