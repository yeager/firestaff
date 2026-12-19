#include "../src/engine/m11_theron_native_clock.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    M11TheronNativeClock c={0};
    assert(!m11_theron_native_clock_update(&c,100,true) && !c.started);
    assert(m11_theron_native_clock_update(&c,200,false) && c.epoch_ns==200);
    assert(m11_theron_native_clock_update(&c,250,false) && c.epoch_ns==200);
    assert(!m11_theron_native_clock_update(&c,300,true));
    assert(!m11_theron_native_clock_update(&c,800,true) && c.pause_ns==300);
    assert(m11_theron_native_clock_update(&c,1300,false) && c.epoch_ns==1200);
    assert(1300-c.epoch_ns==100);
    assert(!m11_theron_native_clock_update(&c,1400,true));
    assert(m11_theron_native_clock_update(&c,1450,false) && c.epoch_ns==1250);
    assert(1450-c.epoch_ns==200);
    return 0;
}
