# T448 source wall writer diagnostic

The opt-in `FIRESTAFF_DM1_CREATURE_WALL_WRITER_DIAGNOSTIC=1` records the
last relevant writer at each native viewport pixel while the original PC34
F0115 and F0104 blits run. Value 2 means a creature wrote the pixel; value 1
means a later opaque wall blit wrote over it. The same producer also supplies
the guarded T448 host trial described below.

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
static surface owner page. The default T448 live Modern mesh gate remains
closed; the explicit trial below checks physical wall depth and object masks.

An isolated CPU/hidden-GL scene fixture now samples the same authenticated
T448 sprite mask against wall solids decoded from the original dungeon map.
With the Mummy mesh present, both backends report wall material at all 1,880
source-opaque pixel locations and zero CPU/GPU object-mask mismatches. The
fixture simplifies other map cell types and does not prove full-frame
presentation, door behavior, or live renderer admission. The host presenter
declines this pose when the exact-pose trial is disabled.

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
admit the host. The default door and sensor guards remain in place.

That next guard first encounters wall Sensor Thing `0x8c03` at `(3,4)`.
The matching original F0107 wall-sensor draw receipt is valid for map 1,
party `(5,0,S)`, with zero entries and no overflow. A private exemption for
only `0x8c03` reaches another sensor, `0x0e6e` at `(6,4)`. Four sensors lie
in the host's visible-cell enumeration: `0x8c03` at `(3,4)`, `0x8c01` at
`(5,4)`, and `0x0e6e`/`0x0e6d` at `(6,4)`. Changing each ornament ordinal
individually and redrawing the original PC34 frame changes zero pixels for
all four. The test restores each sensor and redraws the original frame
before checking the normal host rejection. This one-pose evidence is one
condition of the guarded trial below.

In a private exact-pose trial exempting the off-center button and all four
undrawn sensors, the next rejection is a wall-cell object, Thing `0x144c`
at `(6,4)` (Thing type 5). Its source placement and visibility remain
unverified at that stage of the investigation.

Thing `0x144c` is a weapon (type 5), subtype 9, in wall square `0x10` at
`(6,4)`. The same-frame F0115 alcove receipt is invalid. Temporarily
changing only this weapon subtype, redrawing the original PC34 frame, then
restoring it changes zero of 64,000 indexed pixels. In a private exact-pose
trial that exempts the source-absent button, sensors, and this weapon, the
presenter reaches the final creature ownership check. Clearing 1,880
creature-owner pixels identified by the later wall writer map admits the CPU
presenter. That scratch result did not yet validate GPU presentation or the
remaining full-frame RGB and HUD; the guarded trial below adds those checks.

## Guarded T448 host trial

`FIRESTAFF_DM1_MODERN_T448_SIDE_WALL=1` now enables only this exact T448
pose, and only with the opt-in source Mummy mesh, TAA off and GPU presenter
off. The normal V2.2 source draw captures the later F0104 writer page. The
host requires the original G613 receipt and 1,880 source-opaque pixels all
written by the later wall, exact nearby door and weapon states, a valid empty
wall-sensor receipt, and no alcove item receipt. Only then does it exempt
the source-absent button, four sensors and wall weapon, and reconcile final
creature ownership. Other poses and missing receipts keep the original
presentation fallback.

The original PC34 T448 host probe renders the same frame through hidden GL
and CPU: GPU calls/success/mesh `1/1/1`, full 448×272 material and object
mask mismatches `0`, 640×400 HUD mismatches `0`, and CPU/GPU viewport RGB
mean absolute error `0.414/255`. Injecting GPU render failure gives a
byte-exact full-frame CPU fallback. Modern CPU versus original source
viewport RGB mean absolute error remains `40.410/255`; the opt-in does not
claim source RGB parity or general nearby-door support.
