# Stage-three BRK entry

The stage-two return loads the original sector at $3800 and jumps there.
The first two bytes are BRK $ff. The HuC6280 BRK consumes the signature
byte, pushes $3802 high then low, pushes P with B set and T clear, sets I,
clears D and fetches the IRQ2 vector at $FFF6/$FFF7. The source-owned
projection stops before executing the vector target.

The Track 02 source and IRQ2 protocol are documented in
`docs/source-lock/tqr_v1_track02_ipl_loader_2026-07-11.md`.
The HuC6280 operation is also consistent with Mednafen 1.32.1
`src/pce_fast/huc6280_ops.inc` BRK and the CPU PUSH macro.
The existing post-E98A capture records the $4090 read and $E736
IRQ2 entry. It does not record the stack writes. The test uses an explicit
vector and CPU/stack inputs, and authentic JP/US sector bytes. No live
stack, vector mapping, timing, System Card execution, or later branch is
inferred from the capture.
