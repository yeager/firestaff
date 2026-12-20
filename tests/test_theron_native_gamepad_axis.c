#include "theron_native_gamepad_axis.h"
#undef NDEBUG
#include <assert.h>
#include <string.h>

/* Model the frontend's key identity contract, including pending makes that
 * survive release until the source reads the corresponding pad nibble. */
struct TheronV1NativeFrontend {
    bool down[2][256];
    uint8_t pending;
    unsigned makes;
};

bool theron_v1_native_frontend_key_make(TheronV1NativeFrontend *s,
    unsigned key,uint8_t bits)
{
    unsigned n=key-THERON_NATIVE_AXIS_KEY_BASE,axis=n/256u,code=n%256u;
    assert(axis<2 && code==bits);
    if (!s->down[axis][code]) {
        s->down[axis][code]=true;
        s->pending|=bits;
        ++s->makes;
    }
    return true;
}
void theron_v1_native_frontend_key_release(TheronV1NativeFrontend *s,unsigned key)
{
    unsigned n=key-THERON_NATIVE_AXIS_KEY_BASE;
    assert(n/256u<2);
    s->down[n/256u][n%256u]=false;
}

int main(void)
{
    TheronV1NativeFrontend s={0};
    assert(theron_native_axis_edge(&s,0,THERON_PAD_UP));
    assert(theron_native_axis_edge(&s,0,THERON_PAD_UP));
    assert(s.makes==1 && s.pending==THERON_PAD_UP);
    assert(theron_native_axis_edge(&s,0,0));
    assert(!s.down[0][THERON_PAD_UP] && s.pending==THERON_PAD_UP);
    assert(theron_native_axis_edge(&s,0,THERON_PAD_DOWN));
    assert(theron_native_axis_edge(&s,1,THERON_PAD_II|THERON_PAD_LEFT));
    assert(s.makes==3 && (s.pending&THERON_PAD_DOWN));
    assert(theron_native_axis_edge(&s,0,0));
    assert(s.down[1][THERON_PAD_II|THERON_PAD_LEFT]);
    assert(theron_native_axis_edge(&s,1,THERON_PAD_II|THERON_PAD_RIGHT));
    assert(!s.down[1][THERON_PAD_II|THERON_PAD_LEFT] &&
        s.down[1][THERON_PAD_II|THERON_PAD_RIGHT] && s.makes==4);
    assert(theron_native_axis_edge(&s,1,0));
    assert(!s.down[1][THERON_PAD_II|THERON_PAD_RIGHT]);
    assert(!theron_native_axis_edge(&s,32,THERON_PAD_UP));
    assert(!theron_native_axis_edge(NULL,0,0));
    return 0;
}
