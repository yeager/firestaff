#include "theron_v1_timing_debug.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    char line[256], small[4];
    TheronV1SceneClock source = {0}, original_source;
    TheronV1VdcDisplayClock display = {0}, original_display;

    assert(theron_v1_format_host_idle_timing(line, sizeof line, 7, NULL, NULL));
    assert(strcmp(line, "THERON timing host_idle_tick=7 source_clock=unbound vdc_clock=unbound") == 0);
    source.phase = THERON_SCENE_CLOCK_WAIT;
    source.timer_28b7 = 255;
    source.irq.stage = 2;
    display.scan.line = 240;
    display.scan.active = true;
    display.status = 32;
    display.irq_asserted = true;
    original_source = source;
    original_display = display;
    assert(theron_v1_format_host_idle_timing(line, sizeof line, 8, &source, &display));
    assert(strcmp(line, "THERON timing host_idle_tick=8 source_clock=phase=3,timer=255,irq_stage=2 vdc_clock=line=240,active=1,status=32,irq=1") == 0);
    assert(memcmp(&source, &original_source, sizeof source) == 0);
    assert(memcmp(&display, &original_display, sizeof display) == 0);
    assert(!theron_v1_format_host_idle_timing(small, sizeof small, 9, NULL, NULL));
    assert(small[0] == '\0');
    assert(!theron_v1_format_host_idle_timing(NULL, sizeof line, 9, NULL, NULL));
    assert(!theron_v1_format_host_idle_timing(line, 0, 9, NULL, NULL));
    return 0;
}
