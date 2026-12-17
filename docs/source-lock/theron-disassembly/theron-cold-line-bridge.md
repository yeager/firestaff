# Cold CPU and line-clock bridge

The bridge previews the source-checked next cold instruction and checks
the line-clock budget and counters before executing it. Each successful
instruction advances the clock using the explicitly supplied CPU speed.
A frame boundary can split a CPU cycle. The remaining master ticks stay
in the bridge until the caller starts the next frame and drains them.
The last CPU outcome remains available across that boundary.

A device or callback failure can occur after the CPU instruction and
some clock work have committed. The bridge latches this failure and
requires reconstruction from a known state. The callback must not
modify the CPU or clock owners. This is instruction-level scheduling.
Bus subcycles, stalls, speed changes within instructions, interrupt
acceptance and BIOS execution remain caller owned.
