# Theron US cold scene shadows

The authenticated US Track 02 source initializes $2E3A at $4195 and clears
the selected $2958/$2CFC entries at $D4AE. The first draw at $C815 uses
the US stage text RAM and the caller-owned VDC and neighbor flags.

The bounded helper requires the source draw gate, selected stage zero,
mode one and matching world and profile state. It leaves timing, IRQs
and subsequent draws to the caller. The separate presentation helper publishes the pending draw at a qualified
active display start. The caller owns clock advancement and frame stability.

The test loads authentic US BIN and ISO, initializes the source display
and stage, and checks the draw and rejection paths. JP and US use separate
source signatures and shadow tags.
