#include "theron_v1_huc_timer.h"

/* Reference timing follows HuC6280::TimerSync and TimerWrite in
 * beetle-pce-libretro/mednafen/pce/huc6280.cpp. The one-master-tick
 * reload phase is observable when the load register changes near underflow. */
enum { TIMER_PERIOD = 1024 * 3 };

void theron_v1_huc_timer_init(TheronV1HucTimer *t)
{
    if (t) *t=(TheronV1HucTimer){.divider=TIMER_PERIOD,.initialized=true};
}

bool theron_v1_huc_timer_advance(TheronV1HucTimer *t,uint64_t ticks)
{
    if (!t || !t->initialized || !t->divider || t->divider>TIMER_PERIOD) return false;
    while (ticks) {
        if (ticks<t->divider) {
            t->divider-=(uint16_t)ticks;
            break;
        }
        ticks-=t->divider;
        if (t->reload_pending) {
            t->value=t->load;
            t->reload_pending=false;
            t->divider=TIMER_PERIOD-1;
            /* A complete period returns to this same reload phase. */
            if (t->enabled) {
                uint64_t period=(uint64_t)(t->load+1u)*TIMER_PERIOD;
                if (ticks>=period) {
                    ticks%=period;
                    t->irq_pending=true;
                }
            }
        } else if (t->enabled && t->value==0) {
            t->reload_pending=true;
            t->irq_pending=true;
            t->divider=1;
        } else {
            if (t->enabled) --t->value;
            t->divider=TIMER_PERIOD;
            if (!t->enabled && ticks>=TIMER_PERIOD)
                ticks%=TIMER_PERIOD;
        }
    }
    return true;
}

bool theron_v1_huc_timer_read(const TheronV1HucTimer *t,uint8_t reg,
    uint8_t open_bus,uint8_t *value)
{
    if (!t || !t->initialized || reg>1 || !value) return false;
    *value=(uint8_t)(t->value|(open_bus&0x80u));
    return true;
}

bool theron_v1_huc_timer_write(TheronV1HucTimer *t,uint8_t reg,uint8_t value)
{
    if (!t || !t->initialized || reg>1) return false;
    if (!reg) t->load=value&0x7fu;
    else {
        bool enabled=(value&1u)!=0;
        if (enabled && !t->enabled) {
            t->divider=TIMER_PERIOD;
            t->value=t->load;
        }
        t->enabled=enabled;
    }
    return true;
}

bool theron_v1_huc_timer_pending(const TheronV1HucTimer *t)
{
    return t && t->initialized && t->irq_pending;
}

void theron_v1_huc_timer_ack(TheronV1HucTimer *t)
{
    if (t && t->initialized) t->irq_pending=false;
}
