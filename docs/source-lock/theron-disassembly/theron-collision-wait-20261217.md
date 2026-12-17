# Theron collision wait continuation

$D18B (US $D199) pushes A, calls $E042, then repeatedly calls
$E045 until A is zero. The source pops the saved A, stores it at
$FA and computes an index using two ASL/ADC pairs. Carry participates
in each ADC. It loads five live bytes from bank $6B at $D02F..D033
(US $D03D..D041) plus the index, storing them at $FA/$FB/$F8/$F9/$FF.
It clears $FE and jumps to $E03C with A equal to the fifth byte,
X equal to the index and Y retained from the last call.

The split-phase adapter leaves the external calls, hardware timing,
stack preservation and CPU flags with the caller. The caller must
establish normal binary ALU mode at the final return and the live
bank mapping. A nonzero $E045 return requests another call without
assuming a deadline. An unavailable bank leaves the continuation
pending so the same return can be retried. The jump and its effects
remain caller-owned. No world movement is committed.

The reader checks the full JP/US BIN or ISO identity and instruction
spans. Tests exercise controlled return registers against authentic
regional table bytes.
