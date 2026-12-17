#include "theron_v1_startup_bat_call.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define BAT_CALL_TAG UINT32_C(0x42415443)

static bool source_ok(const TheronV1StartupBatCallSource *s)
{
    return s && s->tag==BAT_CALL_TAG &&
        memchr(s->track02_md5,0,sizeof s->track02_md5) &&
        (s->jp ? scene_media_jp(s->track02_md5) :
         (!strcmp(s->track02_md5,THERON_TRACK02_MD5_US_BIN) ||
          scene_media_us_iso(s->track02_md5)));
}

bool theron_v1_startup_bat_call_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1StartupBatCallSource *out)
{
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    static const uint8_t wrapper[]={0x85,0xd8,0x84,0xd9,0x68,0x7a,0x85,0xd4,
        0x84,0xd5,0x18,0x69,0x02,0x42,0x69,0x00,0x48,0x5a,0x43,0x40,0x48,
        0xa0,0x01,0xb1,0xd4};
    static const uint8_t loop[]={0xa0,0x10,0x44,0x36,0xf0,0x0a,0x5a,0x44,
        0x56,0x68,0x18,0x69,0x08,0xa8,0x80,0xf2};
    static const uint8_t dma[]={0x78,0x03,0x10,0x13,0x00,0x23,0x00,0x03,
        0x11,0x13,0x40,0x23,0x06,0x03,0x12,0x13,0x3f,0x23,0x06,0x03,0x02,0x58};
    uint8_t bytes[sizeof wrapper], call[5], expected[5]={0x20,0,0,0,0xb8};
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    size_t base=jp?0x81800u:0x82000u;
    expected[1]=jp?0xddu:0xe3u; expected[2]=0x45u; expected[3]=jp?0x68u:0xa3u;
    size_t bat=base+5u*8192u+((jp?0xd868u:0xd8a3u)&8191u);
    if (!scene_media_copy_user(track,size,md5,base+(0x41a7u&8191u),call,sizeof call) ||
        memcmp(call,expected,sizeof call) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x45ddu:0x45e3u)&8191u),
            bytes,sizeof wrapper) || memcmp(bytes,wrapper,sizeof wrapper) ||
        !scene_media_copy_user(track,size,md5,bat,bytes,sizeof loop) ||
        memcmp(bytes,loop,sizeof loop) ||
        !scene_media_copy_user(track,size,md5,bat+19u,bytes,sizeof dma) ||
        memcmp(bytes,dma,sizeof dma)) return false;
    TheronV1StartupBatCallSource result={.tag=BAT_CALL_TAG,.jp=jp};
    if (!scene_media_copy_user(track,size,md5,bat,result.code,sizeof result.code))
        return false;
    memcpy(result.track02_md5,md5,33u);
    *out=result;
    return true;
}

bool theron_v1_startup_bat_call_resolve(const TheronV1StartupBatCallSource *s,
    uint16_t pc,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *bus,
    TheronV1StartupBatCall *out)
{
    if (!source_ok(s) || pc!=0x41a7u || !mpr || mpr[2]!=0x68u ||
        !bus || !bus->peek || !out || bus->peek(bus->context,0x2000u)!=0x68u)
        return false;
    uint8_t expected[5]={0x20,s->jp?0xddu:0xe3u,0x45,
        s->jp?0x68u:0xa3u,0xb8};
    for (unsigned i=0;i<5;++i)
        if (bus->peek(bus->context,(uint16_t)(pc+i))!=expected[i]) return false;
    *out=(TheronV1StartupBatCall){s->jp?0xd868u:0xd8a3u,0x6du,mpr[6]};
    return true;
}

bool theron_v1_startup_bat_call_enter(const TheronV1StartupBatCallSource *s,
    const TheronV1StartupBatCall *call,uint16_t pc,const uint8_t mpr[8],
    const TheronV1HostCpuIrqBus *bus,Theron_V1_StartupDisplay *display,
    const TheronV1SceneAssets *assets,Theron_V1_VdcDevice *vdc,
    TheronV1StartupBatWait *wait,const TheronV1SceneVblankWaitSource *timer,
    bool *irq_enabled)
{
    if (!source_ok(s) || !call || !mpr || !bus || !bus->peek ||
        !display || !assets || !assets->ready || !vdc || !wait || !timer ||
        !timer->ready || timer->jp!=s->jp || !irq_enabled ||
        wait->wait.phase || wait->display_phase ||
        display->phase!=THERON_STARTUP_DISPLAY_WAIT_BAT_CALL ||
        !memchr(display->track02_md5,0,sizeof display->track02_md5) ||
        !memchr(assets->track02_md5,0,sizeof assets->track02_md5) ||
        strcmp(s->track02_md5,display->track02_md5) ||
        strcmp(s->track02_md5,assets->track02_md5) ||
        call->target!=(s->jp?0xd868u:0xd8a3u) || pc!=call->target ||
        call->bank!=0x6du || mpr[6]!=call->bank || mpr[2]!=0x68u)
        return false;
    for (unsigned i=0;i<sizeof s->code;++i)
        if (bus->peek(bus->context,(uint16_t)(pc+i))!=s->code[i]) return false;
    uint16_t table=s->jp?0x483eu:0x4844u;
    for (unsigned i=0;i<sizeof assets->bat_init.entries;++i)
        if (bus->peek(bus->context,(uint16_t)(table+i))!=
            ((const uint8_t *)assets->bat_init.entries)[i]) return false;
    if (bus->peek(bus->context,(uint16_t)(table+sizeof assets->bat_init.entries)) ||
        bus->peek(bus->context,(uint16_t)(table+sizeof assets->bat_init.entries+1u)))
        return false;
    if (!theron_v1_startup_display_bat_call(display,assets,vdc)) return false;
    return theron_v1_startup_bat_wait_enter(wait,display,timer,irq_enabled)==
        THERON_VBLANK_WAIT_SAMPLE;
}

TheronV1SceneVblankWaitResult theron_v1_startup_bat_call_after_wait(
    TheronV1StartupBatWait *wait,Theron_V1_StartupDisplay *display,
    const TheronV1SceneVblankWaitSource *timer,const TheronV1SceneClock *clock,
    bool *irq_enabled,const TheronV1SceneAssets *assets,Theron_V1_VdcDevice *vdc)
{
    if (!wait || !display || display->phase!=THERON_STARTUP_DISPLAY_WAIT_BAT_COPY ||
        wait->display_phase!=display->phase || !timer || !timer->ready ||
        !clock || !irq_enabled || !assets || !assets->ready || !vdc ||
        !memchr(display->track02_md5,0,sizeof display->track02_md5) ||
        !memchr(assets->track02_md5,0,sizeof assets->track02_md5) ||
        strcmp(display->track02_md5,assets->track02_md5) ||
        timer->jp!=scene_media_jp(display->track02_md5))
        return THERON_VBLANK_WAIT_INVALID;
    TheronV1SceneVblankWait next=wait->wait;
    bool enabled=*irq_enabled;
    TheronV1SceneVblankWaitResult r=
        theron_v1_scene_vblank_wait_poll(timer,&next,clock,&enabled);
    if (r==THERON_VBLANK_WAIT_DONE) {
        /* $D87B/$D8B6 SEI precedes the DMA register writes;
         * CLI precedes the second JSR $4526/$452C. */
        bool previous=*irq_enabled;
        *irq_enabled=false;
        if (!theron_v1_startup_display_bat_wait(display,assets,vdc,next.first,next.last)) {
            *irq_enabled=previous;
            return THERON_VBLANK_WAIT_INVALID;
        }
        enabled=true;
    }
    if (r==THERON_VBLANK_WAIT_PENDING || r==THERON_VBLANK_WAIT_DONE) {
        wait->wait=next;
        *irq_enabled=enabled;
    }
    return r;
}
