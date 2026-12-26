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

An isolated CPU/hidden-GL scene fixture now samples the same authenticated
T448 sprite mask against wall solids decoded from the original dungeon map.
With the Mummy mesh present, both backends report wall material at all 1,880
source-opaque pixel locations and zero CPU/GPU object-mask mismatches. The
fixture simplifies other map cell types and does not prove full-frame
presentation, door behavior, or live renderer admission. The normal host
presenter still declines this pose; the original-frame fallback stays active.

A normal V2.2 host probe draws this pose in Modern mode before attempting
presentation. The first rejection is the nearby button-door eligibility
guard in `m11_present_dm1_modern_scene`. T447 has a separately authenticated
button treatment, while T448 does not. The T448 host rejection probe checks
that this unsupported door state continues to fall back. The bounded wall
geometry result above is therefore insufficient to admit the full pose.

The guarded door is the raw `0x98` door at map-1 `(6,1)`, one square to the
side of the T448 party at `(5,0,S)`. Its Thing `0x0014` has the button bit.
Temporarily replacing every nontransparent original G315 button pixel, then
redrawing and restoring the bitmap, changes **zero** source-frame pixels.
The missing T448 button receipt is therefore an absent draw, rather than a
missing material for a visible button. A private exemption for this exact
off-center door advances to a separate unsupported sensor guard; it does not
admit the host. No door or sensor guard was relaxed in production.

That next guard first encounters wall Sensor Thing `0x8c03` at `(3,4)`.
The matching original F0107 wall-sensor draw receipt is valid for map 1,
party `(5,0,S)`, with zero entries and no overflow. A private exemption for
only `0x8c03` reaches another sensor, `0x0e6e` at `(6,4)`. Four sensors lie
in the host's visible-cell enumeration: `0x8c03` at `(3,4)`, `0x8c01` at
`(5,4)`, and `0x0e6e`/`0x0e6d` at `(6,4)`. Changing each ornament ordinal
individually and redrawing the original PC34 frame changes zero pixels for
all four. The test restores each sensor and redraws the original frame
before checking the normal host rejection. No sensor exemption or live GPU
admission follows from this one-pose evidence.

In a private exact-pose trial exempting the off-center button and all four
undrawn sensors, the next rejection is a wall-cell object, Thing `0x144c`
at `(6,4)` (Thing type 5). Its source placement and visibility remain
unverified. This is another reason to retain the host fallback.

Thing `0x144c` is a weapon (type 5), subtype 9, in wall square `0x10` at
`(6,4)`. The same-frame F0115 alcove receipt is invalid. Temporarily
changing only this weapon subtype, redrawing the original PC34 frame, then
restoring it changes zero of 64,000 indexed pixels. In a private exact-pose
trial that exempts the source-absent button, sensors, and this weapon, the
presenter reaches the final creature ownership check. Clearing 1,880
creature-owner pixels identified by the later wall writer map admits the CPU
presenter. This scratch result does not validate normal GPU presentation or
the remaining full-frame RGB and HUD, so production admission remains closed.
