# T448 source wall writer diagnostic

The opt-in `FIRESTAFF_DM1_CREATURE_WALL_WRITER_DIAGNOSTIC=1` records the
last relevant writer at each native viewport pixel while the original PC34
F0115 and F0104 blits run. Value 2 means a creature wrote the pixel; value 1
means a later opaque wall blit wrote over it. The diagnostic is independent of
the Modern presentation path and is not used to admit a mesh.

The legal T448 strafe-right pose in the original DOS EN v3.4 archive draws
G613 at `(47,62)` with 1,880 opaque pixels. The focused probe
`FIRESTAFF_DM1_MUMMY_RETREAT_PROBE=1
FIRESTAFF_DM1_T448_WALL_WRITER_PROBE=1` reports 1,880 later wall writes:
910 have a different final RGB value and 970 have the same RGB value as the
Mummy sprite. Thus RGB equality alone cannot establish final source ownership.
The older final-index status marks 1,261 changed pixels; it also cannot
identify all opaque writes because 619 wall writes leave the index unchanged.

The writer page is captured only when requested, validates the current map,
party position, direction and tick on copy, and remains separate from the
static surface owner page. The T448 live Modern mesh gate stays closed until
the physical wall depth and final object masks match this source ordering.
