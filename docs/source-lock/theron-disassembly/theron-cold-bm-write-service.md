# Cold System Card BM_WRITE service

The cold service admits $E051 only when the bounded BM_WRITE preflight
accepts the live $20F8–$20FF arguments. It supports a nonempty replacement
ending at the current record end. Creation and resizing remain unsupported.
An invalid HUBM signature follows the firmware's failure return.

System Card 3 ($E051 → $F955) pushes the $F957 return and calls $FC32.
The $FC49 mapping routine saves the MPRs, enables backup RAM and
restores the incoming A. A signature failure calls $FC7F from $FC42
with $F957 still on the stack. After the wait, $FC44 discards that
frame and returns $FF. Successful writes reach $FC7F with A=$00.
The service projects the active stack frames, restored mappings, backup
latch, caller-visible A/X and the sourced C/V bits. Y is preserved on
signature failure and becomes 3 on success.

The $FCAC setup selects VDC register 5 with bit 3 set. At $FCB8,
LDA $0000 / AND #$20 / BNE waits while bit 5 is set. At $FCBF,
the corresponding BEQ waits while bit 5 is clear. The service performs
one live status read per poll. The caller must advance the line/audio
clock between polls as appropriate. The controller's service advance
API accounts for caller-supplied elapsed master ticks and preserves
frame boundaries and backpressure. No instruction duration, polling
interval or IRQ is inferred by this service.

The bounded projection does not reproduce all BIOS scratch RAM writes,
intermediate stack contents or instruction timing. It is not a general
System Card executor. The original game's creation request is not
admitted by the existing-record case. The tests use authentic BRAM
copies with controlled arguments and VDC status transitions.
