#ifndef THERON_NATIVE_GAMEPAD_AXIS_H
#define THERON_NATIVE_GAMEPAD_AXIS_H

#include "theron_v1_host_pad_adapter.h"

typedef struct TheronV1NativeFrontend TheronV1NativeFrontend;
bool theron_v1_native_frontend_key_make(TheronV1NativeFrontend *,unsigned,uint8_t);
void theron_v1_native_frontend_key_release(TheronV1NativeFrontend *,unsigned);

/* Axis events can contain a complete excursion before SDL's held-state
 * snapshot is sampled. Give each axis/mapped direction its own make
 * identity, so a return to neutral cannot release another control. */
enum { THERON_NATIVE_AXIS_KEY_BASE=0x20000u, THERON_NATIVE_AXIS_LIMIT=32u };

static inline unsigned theron_native_axis_key(unsigned axis,unsigned bits)
{ return THERON_NATIVE_AXIS_KEY_BASE+axis*256u+bits; }

static inline bool theron_native_axis_edge(TheronV1NativeFrontend *native,
    unsigned axis,uint8_t bits)
{
    static const uint8_t directions[]={
        THERON_PAD_UP,THERON_PAD_DOWN,THERON_PAD_LEFT,THERON_PAD_RIGHT,
        THERON_PAD_II|THERON_PAD_LEFT,THERON_PAD_II|THERON_PAD_RIGHT
    };
    if (!native || axis>=THERON_NATIVE_AXIS_LIMIT) return false;
    bool supported=bits==0;
    for (unsigned i=0;i<sizeof directions/sizeof directions[0];++i) {
        if (directions[i]==bits) supported=true;
        else theron_v1_native_frontend_key_release(native,theron_native_axis_key(axis,directions[i]));
    }
    return supported && (!bits || theron_v1_native_frontend_key_make(native,
        theron_native_axis_key(axis,bits),bits));
}
#endif
