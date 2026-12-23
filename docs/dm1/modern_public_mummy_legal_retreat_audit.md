# Public PC34 first-Mummy legal retreat audit

The opt-in `m11_dm1_pc34_mummy_legal_retreat_audit` follows the unchanged
original-media public route to tick 447. A single legal strafe right while
facing south moves the party from map 1 `(6,0,S)` to `(5,0,S)` at tick 448;
champion HP is 31. No creature, party, map, or timeline state is relocated.
The diagnostic route bypasses only the two preexisting Hall plate and hurt
audio assertions, as in the T447 art fixture.

The source F0115 C04 owner remains group Thing `0x10a9` at map 1 `(6,1)`.
The selected bitmap is still graphic 613, mirror 0, depth palette checksum
`91b980b6`, but its projected rectangle changes from `(80,62) 64×82` to
`(47,62) 64×82`. The projected RGBA copy has 1,880 opaque pixels. A diagnostic indexed
rectangle captured immediately after F0115 blits the creature matches all
1,880 source opaque pixels. The final Classic frame retains 970 matching
pixels; 910 are overwritten later in the same source frame. All 910 final
indices remain in VGA bank 16, ruling out a bank-conversion mismatch. Their
bounding box is x55–103, y63–143. An opt-in `FIRESTAFF_DM1_CREATURE_OVERDRAW_AUDIT` per-square source-stage trace records a
single subsequent change: F0128 phase 4, the F0104 wall-material callback
for square 15 (D1C), map 1 `(5,1)` directly ahead of the party. That wall
replaces 1,261 raw indexed texels in the creature's opaque rectangle. Of
those, 910 have different final RGB; the rest resolve to equal displayed
colors. No later stage changes this rectangle. Thus the occluder is the D1C
front wall, not the door frame.

This is an authenticated new *projection* and a partial final visibility
receipt. A full sprite overlay would incorrectly cover 910 source pixels.
The live Modern creature gate stays closed.

This pose has not been synchronized to a DOSBox-X capture. ReDMCSB
`DUNVIEW.C` F0115 supplies the creature draw, G0221/G0222 the depth
palette, and `VIDEODRV.C` F8161/F8151 the VGA bank-16 presentation.
