#include "theron_v1_scene_a097_tail.h"

static bool valid_ram(const TheronV1SceneA097Ram *ram)
{
    return ram && ram->ram_2702 && ram->ram_size>=0xbdu;
}

bool theron_v1_scene_a097_tail_begin(TheronV1SceneA097Tail *s,
    const TheronV1SceneA097CallsSource *source,
    const TheronV1SceneA097Calls *calls, TheronV1SceneA097Ram *ram, uint8_t x)
{
    if (!s || s->active || s->next || !source || source->tag!=UINT32_C(0x41303943) ||
        !calls || calls->active || calls->next!=5u || !valid_ram(ram))
        return false;
    /* $A0EE..A0FA: BNE skips both writes when X is nonzero. */
    if (!x) {
        ram->ram_2702[0x15]=0x4f;
        ram->ram_2702[0x12]=0x90;
    }
    s->next=5u;
    s->active=true;
    return true;
}

bool theron_v1_scene_a097_tail_resume(TheronV1SceneA097Tail *s,
    TheronV1SceneA097Ram *ram, uint8_t x)
{
    if (!s || !s->active || (s->next!=5u && s->next!=6u) || !valid_ram(ram))
        return false;
    if (s->next==5u) {
        ram->ram_2702[6]=x; /* $2708 */
        if (!x) {
            ram->ram_2702[0x14]=ram->ram_2702[0x15]=0x3f;
            ram->ram_2702[0x11]=ram->ram_2702[0x12]=0xa0;
        }
    } else {
        ram->ram_2702[9]=x; /* $270B */
        if (!x) {
            ram->ram_2702[0x13]=ram->ram_2702[0x14]=ram->ram_2702[0x15]=0x1f;
            ram->ram_2702[0x10]=ram->ram_2702[0x11]=ram->ram_2702[0x12]=0xc0;
        }
    }
    ++s->next;
    if (s->next==7u) s->active=false;
    return true;
}
