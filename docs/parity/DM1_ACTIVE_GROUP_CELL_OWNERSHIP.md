# DM1 active-group cell ownership audit

Date: 2026-09-06. Status: incomplete parity, source/static evidence only.

## Original contract

ReDMCSB `DUNGEON.C` F0145 (1264-1280) interprets C04.Cells as an
ACTIVE_GROUP index on the party map and returns that active record's Cells.
F0146 writes the active record on that map, or the C04 byte off-map.
F0147 (1296-1314) returns packed active Directions on the party map and
the repeated-direction lookup for C04.Direction off-map. F0176 in
`GROUP.C:88-103` consumes these effective values for occupied-cell selection.

## Current native representation

`memory_tick_orchestrator_pc34_compat.c` does not consistently retain this
raw union representation. The creature tick initializes activeGroup.cells
from group->cells, applies behavior.updatedGroupCells back into group->cells,
then mirrors it into ai->groupCells. `orch_write_raw_group_compat` writes
group->cells directly to raw C04 byte 5. Packed directions are separately
held in pc34ActiveGroupDirections; the direction setter mirrors the primary
direction into C04 and retains the packed value for active ticks.

Therefore a blind F0145-style dereference of decoded group->cells would
interpret packed positions as an active-record index. Conversely, directly
using this byte from an original live memory capture can mistake an index
for positions. Current projectile footprint tests exercise normalized groups,
not authentic live ACTIVE_GROUP imports. Their success does not settle this
representation boundary.

## Current Firestaff status (2026-12-09)

The CSB V1 `F0176` effective-cell accessor now resolves the single live owner
by exact group Thing identity and party-map coordinates in
`CSB_V1_RuntimeActiveGroupState`; it no longer indexes Firestaff's compact
host array using raw C04 byte 5. The Atari ST original-media campaign test
verifies that M11 pointer PUNCH reduces a live C04 from 411 to 399 after the
group is active. This closes that CSB read path only. The broader raw union
transition, other CSB active-group readers/writers, DM1 consumers, and
cross-platform activation semantics remain open.

## Required next evidence and implementation

Additional admission/removal evidence: original GROUP.C F0183:434-435
copies C04.Cells into ACTIVE_GROUP.Cells and replaces the union byte with
ActiveGroupIndex. F0184:473 restores Cells. Native generated admission
(`orch_add_generated_group_active_state_compat`) instead records the group
index in ai.reserved0 and copies normalized cells into ai.groupCells.
The map-rebuild removal path constructs temporary active records from
ai.groupCells before F0817c removes them. Creature ticks also write
group->cells back to ai.groupCells. These separate writers must be audited
for stale mirrors on damage/removal; replacing only the projectile reader
would not establish the original state-transition contract.

1. Trace fresh admission, party-map transitions, group removal and capture
   import to distinguish normalized decoded state from original C04 bytes.
2. Extend the explicit group-to-active-record mapping and effective
   cell/direction accessors beyond the CSB F0176 read path above. Do not infer
   active status merely from a byte value or a matching AI position.
3. Test an active record whose index differs from its packed cells, alongside
   an off-map group with identical raw byte 5. Verify F0176 targeting,
   F0190 survivor compaction, F0208 movement and raw serialization together.
4. Pair those transitions with original runtime captures. Savegame work
   remains deferred; neither synthetic RAM fixtures nor helper metadata
   substitute for original capture parity.

Follow-up: a source-shaped lethal projectile hit to slot zero reproduced a
stale ai.groupCells mirror after survivor compaction. The projectile damage
consumer now copies the surviving normalized cells into the active mirror.
The regression passes, but it does not repair the original raw union model.
The same projectile regression now verifies distinct survivor directions and
aspect bytes, and the projectile consumer shifts these before aftermath.
Other damage consumers, raw byte ownership and cross-platform activation
semantics remain open.
