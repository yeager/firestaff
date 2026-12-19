#ifndef M11_THERON_NATIVE_CLOCK_H
#define M11_THERON_NATIVE_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

/* M11 host volume uses the 0..128 scale in audio_sdl_m11.c. */
static inline int m11_theron_native_host_volume(int volume)
{
    return volume < 0 ? 0 : volume > 128 ? 128 : volume;
}
static inline float m11_theron_native_host_gain(int volume)
{
    return (float)m11_theron_native_host_volume(volume)/128.0f;
}

/* The emulated master clock stops while the host is paused. */
typedef struct {
    uint64_t epoch_ns, pause_ns;
    bool started, paused;
} M11TheronNativeClock;

/* Called on each host update, including updates while paused. */
static inline bool m11_theron_native_clock_update(
    M11TheronNativeClock *clock,uint64_t now,bool paused)
{
    if (!clock) return false;
    if (paused) {
        if (clock->started && !clock->paused) {
            clock->pause_ns=now;
            clock->paused=true;
        }
        return false;
    }
    if (!clock->started) {
        clock->epoch_ns=now;
        clock->started=true;
    }
    if (clock->paused) {
        if (now>=clock->pause_ns) clock->epoch_ns+=now-clock->pause_ns;
        clock->paused=false;
    }
    return true;
}
#endif
