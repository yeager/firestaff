# Stage-two return projection

The verified stage-two instruction sequence at $4090 calls CD_READ,
compares A with zero and retries on failure. On success it loads A/X/Y
from $278A/$278B/$278C, increments Y, clears $26FF, and uses forward
overlapping TII to clear $2700..$37FF before jumping to $3800.
The source listing is
`docs/source-lock/theron-disassembly/theron-us-stage2-huc6280.asm:162-181`.
The original-media handoff checks the corresponding regional instruction
bytes and the one-sector MODE1 payload.

The existing post-E98A capture contract independently records the
$4090 transaction, its return to $4093, and the System Card IRQ2
state. See `docs/source-lock/tqr_v1_post_e98a_controller_transfer_2026-07-13.md`.
It does not capture the live $278A..$278C bytes or the entire RAM window.
The caller supplies those bytes, the completed record and CD status.
The projection stops before BRK at $3800. It does not execute System
Card code or model transient stack writes, IRQ entry, CPU timing, or
later manifest consumers. The caller must authenticate the complete
media before supplying its MD5.
