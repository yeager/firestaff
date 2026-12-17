#ifndef THERON_V1_MASTER_SCAN_CLOCK_H
#define THERON_V1_MASTER_SCAN_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

#define THERON_MASTER_TICKS_PER_LINE 1365u

typedef enum {
    THERON_CPU_CLOCK_LOW=0,
    THERON_CPU_CLOCK_HIGH=1
} TheronV1CpuClockSpeed;

typedef struct {
    uint64_t completed_lines;
    uint64_t elapsed_master;
    uint16_t phase;
    bool initialized, advancing;
} TheronV1MasterScanClock;

/* Called at each line boundary, after the clock has reached phase zero.
 * master_offset is measured from initialization. The callback may inspect
 * the clock but must not modify or reinitialize it. */
typedef void (*TheronV1MasterScanBoundary)(void *context,
    uint64_t completed_lines, uint64_t master_offset);

/* Supply the actual initial horizontal phase and line count. This does
 * not infer a frame origin, VCE state or an IRQ time. */
bool theron_v1_master_scan_init(TheronV1MasterScanClock *clock,
    uint16_t phase, uint64_t completed_lines);

/* Advance at one CPU speed for the entire interval (high = 3 master
 * ticks/cycle, low = 12). Split calls at speed changes. Overflow, invalid
 * input, insufficient boundary budget or missing callback on a crossing
 * reject the whole advance before any state change or callback.
 * Callbacks are line-level events and cannot supply subline IRQ timing. */
bool theron_v1_master_scan_advance_cpu(TheronV1MasterScanClock *clock,
    uint64_t cpu_cycles, TheronV1CpuClockSpeed speed, uint64_t boundary_budget,
    TheronV1MasterScanBoundary boundary, void *context);

/* The equivalent master-tick entry point for callers that already own
 * the master clock. The same preflight and callback rules apply. */
bool theron_v1_master_scan_advance(TheronV1MasterScanClock *clock,
    uint64_t master_ticks, uint64_t boundary_budget,
    TheronV1MasterScanBoundary boundary, void *context);
#endif
