# Theron cold display initialization

The normal startup at JP $68:4006–402C and US $68:4006–402C sets
the SATB shadow to $7F00, calls System Card $E09F and $E09C with
$10, installs the IRQ callback through $E05D, and calls $E08A,
$E07B, $E090 and $E07B in that order. The callback address is
$42BC in JP and $42BF in US. The first six startup bytes differ
between revisions and are outside the projection.

The System Card vectors resolve to $E40B, $E3F8, $F034, $E3E2,
$E3B5 and $E3E8. The first two write SATB and DCR. The callback
setter writes $2202–03. $E3E2 sets bit 7 of $F3 and $E3E8 sets
bit 6. The normal $E3B5 wait polls $2241. The VBlank handler at
$E873 writes CR from $F3–F4, increments $2241 and writes BXR/BYR
from $220C–0F and $2210–11. The projection takes the existing
shadows from the caller and exposes the two wait boundaries.

This is a bounded normal-path projection, not a System Card emulator.
The caller owns VBlank delivery, IRQ enablement, SAT DMA and all other
writers. The caller must provide the ordinary interrupt-enabled path
($F3 bit 3 set, $F5 bit 1 clear) and account for changes outside
the projection. Geometry setup, other BIOS paths and game IRQ callback
execution are outside this helper. The source verifier accepts the
original raw JP/US BIN images and the headered System Card
3 firmware. Set FIRESTAFF_THERON_TRACK02_JP_RAW,
FIRESTAFF_THERON_TRACK02_RAW and THERON_SYSTEM_CARD to run the optional
source checks.
