# Theron scene square dispatch

After the square scan returns at $5553, $5555 branches to $555A for
family zero and jumps to $5629 for other families. The adapter checks
the returned tile against live $47/$48/$B9 and projects the source
writes up to the first continuation. The US addresses are two bytes
later. The zero-family path selects unshifted directional bits for
$B6..$B8, clears $27AB/$BB and stops at $55B1.

Other families can update $47, $BA, $BB and the directional bits.
The adapter stops before $5678, $568D, $56D1, $56ED or $5705 as
selected by the source. It leaves the subsequent routines, CPU flags,
registers and timing to the caller. Work RAM must alias MPR1 and
decimal mode must be clear.

The optional real-media test authenticates JP/US BIN/ISO and interprets
the source instructions through these boundaries for every tile and
direction byte. It compares all work RAM and the selected continuation.
These control-flow inputs exercise source branches and do not establish
that every combination occurs in gameplay.
