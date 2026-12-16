#include "theron_v1_scene_a097_calls.h"
#include "theron_v1_scene_media_internal.h"

#define CALLS_TAG UINT32_C(0x41303943)

bool theron_v1_scene_a097_calls_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneA097CallsSource *out)
{
    TheronV1SceneA097CallsSource next = {0};
    if (!out || !theron_v1_scene_a097_read(track,size,md5,&next.prelude) ||
        !theron_v1_scene_a000_read(track,size,md5,&next.calls)) return false;
    size_t base = (scene_media_jp(md5) ? 0x81800u : 0x82000u) +
        8u*8192u + 0xc6u;
    for (unsigned i=0;i<5u;++i) {
        uint8_t bytes[8];
        if (!scene_media_copy_user(track,size,md5,base+8u*i,bytes,sizeof bytes) ||
            bytes[0]!=0x20u || bytes[1]!=0 || bytes[2]!=0xa0u ||
            bytes[5]!=0x8eu || bytes[7]!=0x27u || bytes[6]<2u ||
            bytes[6]>6u) return false;
        next.offsets[i]=(uint8_t)(bytes[6]-2u);
    }
    next.tag=CALLS_TAG;
    *out=next;
    return true;
}

bool theron_v1_scene_a097_calls_begin(TheronV1SceneA097Calls *s,
    const TheronV1SceneA097CallsSource *source, TheronV1SceneA097Ram *ram,
    uint8_t base, bool decimal)
{
    if (!s || s->active || s->next || !source || source->tag!=CALLS_TAG)
        return false;
    if (theron_v1_scene_a097_begin(&s->prelude,&source->prelude,ram,base,decimal)
        != THERON_A097_CALL_FIRST_A000) return false;
    s->active=true;
    return true;
}

bool theron_v1_scene_a097_calls_resume(TheronV1SceneA097Calls *s,
    const TheronV1SceneA097CallsSource *source, TheronV1SceneA097Ram *ram,
    uint8_t x)
{
    if (!s || !s->active || s->next>=5u || !source || source->tag!=CALLS_TAG ||
        !ram || !ram->ram_2702 || ram->ram_size<0xbdu ||
        source->offsets[s->next]>=5u) return false;
    if (s->next==0u) {
        if (theron_v1_scene_a097_after_first(&s->prelude,ram,x)
            != THERON_A097_CALL_SECOND_A000) return false;
    } else {
        ram->ram_2702[source->offsets[s->next]]=x;
    }
    ++s->next;
    if (s->next==5u) s->active=false;
    return true;
}
