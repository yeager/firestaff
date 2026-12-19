#include "../src/theron/theron_v1_native_irq_history.h"
#include "theron_v1_scene_host_irq.h"
#include <assert.h>
int main(void)
{
    uint8_t previous=4;
    /* CLI executes, then its clock debt crosses a frame. */
    theron_v1_native_irq_history_update(&previous,4,0,false,false,false);
    assert(previous==4);
    theron_v1_native_irq_history_update(&previous,0,0,true,false,false);
    assert(previous==4);
    assert(!theron_v1_cpu_irq_vector((TheronV1CpuIrqSample){previous,2,2}));
    /* The next actual instruction makes CLI visible. */
    theron_v1_native_irq_history_update(&previous,0,0,false,false,false);
    assert(theron_v1_cpu_irq_vector((TheronV1CpuIrqSample){previous,2,2})==0xfff8);
    /* SEI has the inverse delay. */
    theron_v1_native_irq_history_update(&previous,0,4,false,false,false);
    theron_v1_native_irq_history_update(&previous,4,4,true,false,false);
    assert(previous==0);
    /* IRQ entry and intermediate steps must not replace the sample.
     * RTI completion makes the restored P immediately visible. */
    theron_v1_native_irq_history_update(&previous,4,4,false,false,true);
    theron_v1_native_irq_history_update(&previous,4,4,false,true,true);
    assert(previous==0);
    theron_v1_native_irq_history_update(&previous,4,4,false,true,false);
    assert(previous==4);
    return 0;
}
