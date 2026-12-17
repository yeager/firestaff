# High-speed wait horizon

The PC Engine physical scanline spans 1,365 master clocks. The HuC6280
high-speed CPU uses three master clocks per CPU cycle. These are the
fixed VCE line period and CPU speed ratio, as reflected by the PCE
reference's vce.cpp HSync periods (237 + 1128) and huc6280.h CPU speed clock conversion.
The caller supplies the live master phase relative to the same physical
line boundary as the VDC scan clock.

The bounded wait advance stops strictly before that boundary and before
the independently supplied next-event deadline. It rejects active DMA,
pending IRQs, incomplete VBlank, unknown phase and low speed. The caller
must establish the deadline for all other events, including unmodeled
VDC events, timer/CD IRQs, bus stalls and speed changes. It must advance
hardware and update CPU interrupt latches for the consumed cycles.
The existing VDC scan clock does not supply subline phase or external
deadlines. This adapter cannot establish those on its own and does not
run a host frame or deliver an IRQ.
