# Classic creature owner receipt for Modern art work

ReDMCSB `DUNVIEW.C` F0115 traverses the compact Thing chain and defers C04
creatures until the floor-object pass. Firestaff already published the real
PC34 creature bitmap ID, selected G0221/G0222 palette checksum, mirror flag,
and destination rectangle after a successful classic blit. The receipt now
also carries the C04 Thing from the same F0115 group candidate and its source
map/cell. The new fields are read-only and do not change bitmap selection,
placement, rendering, or game state.

The first public route's Mummy group is `0x10a9` at map 1 `(6,2)`; that route
remains classic because its nearby source sensor prevents safe Modern scene
admission. The owner receipt makes a later source-art binding able to check
that a displayed sprite belongs to the intended live group. A test-only
Mummy probe has no world group, so its `groupThing` remains zero.

The original PC34 `GRAPHICS.DAT` creature corpus and test-only Mummy material
receipt passed `test_m11_dm1_creature_host_presentation_receipt` with the
original-media directory. This change does not add a Modern creature sprite
or claim DOSBox-X visual parity for a creature encounter. The public Mummy
pose still needs an emulator capture and a source-visible mask comparison.
