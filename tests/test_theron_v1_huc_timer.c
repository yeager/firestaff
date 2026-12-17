#include "theron_v1_huc_timer.h"
#include <assert.h>
#include <stdint.h>

static void same(const TheronV1HucTimer *a,const TheronV1HucTimer *b)
{
    assert(a->divider==b->divider && a->load==b->load && a->value==b->value);
    assert(a->enabled==b->enabled && a->reload_pending==b->reload_pending);
    assert(a->irq_pending==b->irq_pending && a->initialized==b->initialized);
}

int main(void)
{
    TheronV1HucTimer t={0},a,b;
    uint8_t value=0;
    assert(!theron_v1_huc_timer_advance(&t,1));
    theron_v1_huc_timer_init(&t);
    assert(theron_v1_huc_timer_write(&t,0,0x82));
    assert(theron_v1_huc_timer_write(&t,1,1));
    assert(theron_v1_huc_timer_read(&t,0,0x80,&value) && value==0x82);
    assert(theron_v1_huc_timer_advance(&t,3071) && t.value==2 && !t.irq_pending);
    assert(theron_v1_huc_timer_advance(&t,1) && t.value==1);
    assert(theron_v1_huc_timer_advance(&t,3072) && t.value==0 && !t.irq_pending);
    assert(theron_v1_huc_timer_advance(&t,3072) && t.reload_pending && t.irq_pending);
    assert(theron_v1_huc_timer_write(&t,0,5));
    assert(theron_v1_huc_timer_advance(&t,1) && t.value==5 && !t.reload_pending);
    theron_v1_huc_timer_ack(&t);
    assert(!theron_v1_huc_timer_pending(&t));
    assert(theron_v1_huc_timer_write(&t,1,0));
    a=t;
    assert(theron_v1_huc_timer_advance(&t,UINT64_MAX) && t.value==5 && !t.irq_pending);
    b=a;
    assert(theron_v1_huc_timer_advance(&b,UINT64_MAX/2));
    assert(theron_v1_huc_timer_advance(&b,UINT64_MAX-UINT64_MAX/2));
    same(&t,&b);
    assert(theron_v1_huc_timer_write(&t,1,1) && t.value==5 && t.divider==3072);
    a=t; b=t;
    assert(theron_v1_huc_timer_advance(&a,UINT64_MAX));
    assert(theron_v1_huc_timer_advance(&b,UINT64_MAX/2));
    assert(theron_v1_huc_timer_advance(&b,UINT64_MAX-UINT64_MAX/2));
    same(&a,&b);
    assert(theron_v1_huc_timer_pending(&a));
    assert(!theron_v1_huc_timer_read(&a,2,0,&value));
    assert(!theron_v1_huc_timer_write(&a,2,0));
    return 0;
}
