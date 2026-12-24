# Modern projectile draw receipts

ReDMCSB `DUNVIEW.C F0115 C2900` projects the PC34 C14 projectile bitmap
after selecting its object or native projectile material. With
`FIRESTAFF_DM1_MODERN_PROJECTILE_DRAWS=1`, the opt-in Modern presenter
consumes the bounded same-frame source draw list. Each receipt must match
an active live C14 slot and its current map square. The source rectangle
and RGBA cutout become a foreground camera-facing primitive in F0115 draw
order. A current source ownership page and
`FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP=1` are required.

The presenter rejects list overflow, invalid or duplicate C14 slots,
stale map positions, invalid rectangles, and insufficient bounded sprite
storage. It suppresses generic projectile billboards, then compares the
entire rendered projectile material mask to the source cutout union at
doubled resolution after either CPU or GPU rendering. Any disagreement
falls back to Classic. Without the flag, the existing exact T448/T449 and
Arrow bindings remain active. Existing host visual-state admission guards
continue to apply.

Original PC34 media verifies:

| Source frame | Source identity | Exact doubled mask |
| --- | --- | ---: |
| Public fireball T448 and T449, `(6,0,S)` | C14 slot 0, G523, 54×13 | 1,752 pixels each |
| Thrown Arrow T11 and T12, `(11,5,W)` | C14 slot 0, G455, 22×11 | 348 pixels each |
| Arrow and Dagger T13, `(7,5,E)` | C14 slots 0/1, G455/G458 | 688 pixels combined |

The original-media Arrow route passes CPU and hidden GPU host owner checks
with zero mismatches; its Screamer also retains the 8,056-pixel source
mask, and the Arrow reduces Screamer HP from 56 to 31 before moving to
the group owner. The public fireball route passes CPU host masks and the
isolated GPU source mask with zero mismatches. The simultaneous Arrow/Dagger frame uses normal floor pickup, inventory
selection and two pointer throws. Its C14 Things `0x9415` and `0x9416` occupy
squares `(8,5)` and `(7,5)`; the ordered RGBA hashes are `53944ed6` and
`14346414`. CPU and hidden OpenGL both match all 688 doubled source pixels,
all compared owner IDs, and the Classic pixels outside the viewport. A retired
T450 projectile frame remains on Classic. Other simultaneous combinations
and default admission remain unverified.
