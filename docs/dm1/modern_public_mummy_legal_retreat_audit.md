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
`(47,62) 64×82`. The projected RGBA copy has 1,880 opaque pixels. At the
new final Classic frame, 970 of those pixels have identical RGB; 910 do not.
Thus this is an authenticated new *projection* and a partial final visibility
receipt, not evidence that a complete sprite overlay would reproduce the
final viewport. The difference needs a draw-order or occlusion attribution
before any Modern binding. The live Modern creature gate stays closed.

This pose has not been synchronized to a DOSBox-X capture. ReDMCSB
`DUNVIEW.C` F0115 supplies the creature draw, G0221/G0222 the depth
palette, and `VIDEODRV.C` F8161/F8151 the VGA bank-16 presentation.
