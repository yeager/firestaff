# System Card IRQ2 prefix

At $E736, BBS0 $F5 selects $E733 when set. The clear path saves A/X/Y
and calls $E742. The latter reads $1802 and $1803, ANDs them, ORs $F2,
stores the result and branches on bit 2 to $E7B3 or continues at $E74F.
The source bytes are checked by the optional System Card source test.
The existing post-E98A capture contract independently observes $E736,
$E742 and $E74C with the controller-state values. See
`docs/source-lock/tqr_v1_post_e98a_controller_transfer_2026-07-13.md`.

The native projection accepts live CPU, stack and hardware samples. It
ends at the selected branch target. It does not execute System Card code,
simulate controller timing or predict subsequent reads. Runtime requires
no ROM. The optional source test requires an independently supplied ROM
and checks its full MD5 before inspecting the source bytes.
