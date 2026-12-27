# Original PC34 first Mummy T447 visibility

The public input route in `test_m11_dm1_pc34_first_monster_combat_real.c`
reaches map 1 party `(6,0,S)` at game tick 447. A temporary read-only probe
at that point compared the final 320×200 indexed source viewport with the
same world after suppressing ornaments on four nearby Sensor Things. The
route inputs, dungeon archive, and creature state were unchanged. Three
unrelated existing route assertions were bypassed only for this probe; all
temporary edits were restored afterward. No captured private media is in Git.

The Modern host's broad five-cell cone encounters Sensor `0x8c03` at `(3,4)`
(ordinal 12), Sensor `0x8c01` at `(5,4)` (ordinal 12), and Sensors `0x0e6e`
and `0x0e6d` at `(6,4)` (ordinals 6 and 7). The F0107 wall-sensor draw receipt
has **zero entries** at T447. Suppressing all four ordinals together changes
**zero final viewport pixels**. The previously reported five surviving sensor
pixels belong to a different party pose, `(6,1,S)`; they are not a T447
overlay contract. A sensor overlay at T447 would invent visible source art.

The nearest source cell `(6,1)` is an open door, raw `0x98`, containing
DoorThing `0x0014` with `button=1` and Group `0x10a9` (the Mummy). F0110
selects original G315 (16×19), with D1C source zone `(163,38)–(178,56)`
relative to the viewport. Toggling only the button bit to zero in a paired
source render changes **46 final viewport pixels**, bounded by absolute
screen `(163,77)–(170,89)`. Its full source rectangle is partly covered by
the Mummy and later scene layers. The button therefore remains a genuine
visual blocker for a Modern-only T447 presentation until its source pixels
and ordering are reproduced.

Other cone Things include items at `(6,3)` and `(8,3)`, closed vertical doors
at `(4,5)` and `(6,5)`, and distant things at `(8,5)` and `(10,5)`. The broad
host guard remains conservative; this receipt alone does not establish their
final visibility. No gameplay, host guard, or renderer gate changed.

A hidden GL fixture loads original G315 and projects its native D1C rectangle
through the shared camera. The decoded button has **60** opaque C10-masked
source pixels; at 2× scale, the GL material-ID mask has **240** pixels with
zero mismatches against nearest sampling of that source alpha. The authentic
T447 paired button toggle changes **46** native final indices. The other
14 source-opaque pixels already match the background index: 13 use source
index 13 and final index 29, and one uses source index 1 and final index 17.
All 60 opaque source pixels therefore survive; no later draw masks them at
this pose. The fixture's neutral tint is only a mask probe, not an approved
color binding. It must not be used to relax the host guard.
