# CSB V1 Dungeon Audit

Audit date: 2026-08-31
Primary reference: local ReDMCSB WIP `DEFS.H`, `DUNGEON.C`, `MOVESENS.C`,
`GROUP.C`, `PROJEXPL.C`, and `DECOMPDU.C`.

## Current implementation status

| Surface | Native Firestaff boundary | Evidence | Status |
|---|---|---|---|
| CSB 24-level limit | `CSB_MAX_LEVELS == 24`, CSB world owns its level count | `csb_v1_decompdu_pc34_compat` | Bounded parser/world coverage |
| packed CSB dungeon data | source-faithful prefix decoder with bounds rejection | `csb_v1_decompdu_pc34_compat` | Covered for decoder inputs |
| end-game sensor raw route | raw F0426/F0445 start/end receipt gate | `csb_v1_f0426_f0445_startend_raw_pc34_compat` | Receipt verified; UI/capture parity open |
| version checker | CSB engine-version gate | `csb_v1_version_checker_pc34_compat` | Bounded gate verified |
| party/object/projectile teleporter chains | runtime movement chain and source rotation rules | `csb_v1_input_command_queue_binding`, `csb_v1_teleporter_rotation_runtime_pc34_compat`, `csb_v1_f0267_loaded_chain_pc34_compat` | Bounded runtime coverage |
| BUG0_69 direction guard | Lord Chaos direction is normalized before lookup | `csb_v1_lord_chaos_teleport_dir_pc34_compat`, `csb_v1_combat_bugfix_helpers_pc34_compat` | Covered |
| CSB projectile cadence | `+1` delay on all maps in CSB mode | `csb_v1_projectile_speed_pc34_compat` | Covered |

## Limits and next evidence

The old document incorrectly stated that the CSB loader was hard-coded to 14
levels and lacked DECOMPDU support. Both statements are obsolete. The current
coverage is deliberately bounded: it validates the parser and event mechanics,
not complete dungeon/campaign parity. Original-media captures must still prove
real CSB map traversal, endgame presentation, sensor sequences and save/reload
without substituting fixture data.

## F0267 off-party final-map admission

ReDMCSB MOVESENS.C F0267 checks F0139 after a teleporter chain.
A disallowed creature drops possessions through F0187/F0188 and is
deleted through F0189. The runtime now handles a single cross-map hop
between empty corridors, with both maps off the party, an isolated
teleporter and a possession-free group without fixed drops. It unlinks
the group, clears health and removes its pending group events.

The original F31E MINI contains C01 map 0 (6,30) to map 3 (2,18).
Its C04 type 11 is excluded by the destination map's creature list.
The focused `--original-f0267-map-admission` test relocates that group
to the approach square to control the trigger. A type 12 control is
accepted on the same map. The original C01 and map lists are unchanged.
This does not prove a natural route to the C01. The test fails against
the prior runtime, which leaves the excluded group alive at the target.
Occupied targets, fixed drops, party involvement and longer chains remain
outside this correction.

The same bounded route now accepts up to two flat carried C05–C08 or C10
objects, with distinct identities and a terminating Slot chain.
MOVESENS.C F0267:657–662 calls F0188 on the destination map before F0189
deletes the source group. GROUP.C F0188 randomizes the object's cell and
places it through F0267; SOUND.C F0064 discards the deferred thud on a
non-party map. The runtime snapshots the dungeon and profile before the
drop and restores both if placement or unlinking fails.

The `--original-f0267-excluded-slot` accumulator check authenticates F31E/J
MINI records, then controls one or two carried C05s and the source approach.
It checks the dropped cells and list order, RNG advance, group deletion and
event retirement. Malformed, cyclic and three-object chains are rejected.
A deliberately invalid destination-column index checks late rollback.
Both editions fail the two-object case with the previous runtime. This
does not establish a natural theft or teleporter route, longer chains,
fixed drops or occupied targets.

The same off-party route admits a centered single C06 screamer with an
empty Slot. GROUP.C F0186:597–603,610–643 selects one mandatory C10
and one optional C10, with random cells for the centered creature.
F0188:716–723 processes fixed drops before carried possessions.
The runtime preflights two free C10 records to avoid F0166 reclamation.
The `--original-f0267-fixed-screamer` check uses the original F31E/J
MINI map-7 screamer and C01 to map 6, with a controlled approach. It
checks both optional outcomes, cell and RNG order, deletion, event
retirement, and rollback on invalid destination insertion. Multi-creature
groups, carried items on a fixed-drop creature, and exhausted pools are
rejected. Other fixed-drop types and natural timing remain open.

The same route now admits two noncentered C06 screamers with an empty
Slot. F0188 processes the higher creature index first, using the F0262
rotated cells. The runtime requires four free C10 records before starting
to avoid reclaiming live records. The existing original F31E/J
`--original-f0267-fixed-screamer` check also moves the map-7 pair from
(21,20) to the C01 approach. It verifies the packed rotation, conditional
cell and optional-drop RNG order, linked drops and event retirement.
Larger groups and carried objects on fixed-drop creatures remain guarded.

The same route covers the original map-7 three- and four-screamer
groups at (23,23) and (21,22). The focused test checks all four group
sizes, using the original C01 and a controlled approach. The preflight
requires two unused C10 records per creature. F0188's descending order
and F0186's conditional random draws are preserved. Other fixed-drop
types and carried possessions on a fixed-drop creature remain guarded.

F0186 selects G0246 for C09 stone golem: one mandatory stone club.
The excluded-map F0267 path now accepts one centered C09 with an empty
Slot and one free C05 record. F0188 invokes the existing fixed-drop
materializer before unlinking the group. The original F31E/J MINI test
moves the map-1 golem to the map-7 C01 leading to map 6 and checks the
club, random cell, RNG state and event retirement. It also checks
exhausted weapons, an unsupported cell encoding and failed destination
insertion. Those paths preserve the group and RNG. Other golem layouts,
carried possessions and naturally timed crossings remain unverified.

F0186/G0245 specifies a falchion and wooden shield for C12 skeletons.
The bounded F0267 path now accepts one centered skeleton with an empty
Slot and one free record in each of the C05 and C06 pools. The original
F31E/J MINI test moves the map-3 skeleton to the map-7 C01 leading to
map 6. It verifies both linked items, their random cells and RNG state,
and event retirement. An exhausted shield pool, invalid cell layout and
late destination insertion failure preserve the group and RNG. Other
skeleton layouts and carried possessions remain unverified.

F0186/G0248 specifies four armour pieces and two swords for C18,
all cursed. The bounded F0267 path now accepts one centered C18 with
an empty Slot and at least two free C05 and four free C06 records.
The original F31E/J MINI test moves the map-8 group at (2,17) to the
map-7 C01 leading to map 6. It verifies all six linked items in source
order, curse bits, random cells, RNG and event retirement. Exhausting
either pool, an invalid cell layout and late insertion failure preserve
the group and RNG. Other layouts and carried possessions remain open.

F0186/G0253 specifies eight mandatory and two independently optional
dragon steaks for C24. F0267 now accepts one centered dragon with an
empty Slot and ten free C10 records, avoiding reclamation even when
both optional drops occur. The original F31E/J MINI test moves the
map-3 dragon at (5,9) to the map-7 C01 leading to map 6. Three seeds
cover both optional outcomes, cell and RNG ordering. Exhausted junk
pools, invalid cells and late insertion failure preserve the group and
RNG. Other dragon layouts and natural timing remain open.

F0186/G0249 specifies a mandatory boulder, an optional boulder and two
optional rocks for C07. F0267 now accepts one centered rock pile with
an empty Slot and two free C10 and two free C05 records. The original
F31E/J MINI test moves the map-7 group at (18,5) to the C01 leading to
map 6. Eight seeds cover all optional-drop combinations and verify item,
cell and RNG order. Exhausted pools, invalid cells and failed destination
insertion preserve the group and RNG. Other layouts and carried
possessions remain open.

F0186/G0252 specifies one mandatory and two optional worm rounds.
F0267 now accepts one noncentered C15 with an empty Slot and three free
C10 records. The original F31E/J MINI test moves the map-4 worm at
(21,18) to the map-7 C01 leading to map 6. It verifies the rotated cell,
conditional random cell selection, item order, RNG and event retirement.
Exhausted junk, a centered encoding and late insertion failure preserve
the group and RNG. Other layouts and natural timing remain open.

F0186/G0250 specifies one mandatory and one optional drumstick shank
for C04. F0267 now accepts one centered C04 with an empty Slot and two
free C10 records. The original F31E/J MINI test moves the map-1 group
at (6,18) to the map-7 C01 leading to map 6. It verifies both optional
outcomes, random cells, RNG and event retirement. Exhausted junk,
unsupported cell layout and late insertion failure preserve the group
and RNG. Other layouts and natural timing remain open.

F0267 also accepts a noncentered pair of C04 with an empty Slot,
preflighting four C10 records. The original F31E/J MINI test moves the
map-1 pair at (6,14) to the map-7 C01 leading to map 6. It verifies
rotated cells, descending F0188 order, independent optional shanks,
conditional RNG and event retirement. Exhausted junk, invalid cells
and late insertion failure preserve the group and RNG.

F0188 drops fixed possessions before the GROUP.Slot chain. F0267 now
also accepts one noncentered C09 with two flat C10 possessions, after
checking a free C05 for its mandatory club. The original F31E/J MINI
map-4 group at (8,0) supplies the two linked C10 records. A controlled
crossing verifies the club first, both original carried identities,
independent random cells and RNG state. Exhausted weapons, an invalid
Slot and late destination insertion failure preserve the group and RNG.
Other combined ownership shapes remain open.

F0267 also accepts a noncentered C18 pair carrying one flat C10.
F0188 drops each creature's six cursed G0248 items in descending
creature order before the carried object. The runtime preflights four
C05 and eight C06 records. The original F31E/J MINI group at map-7
(24,3) verifies item and cell order, curse bits, carried identity, RNG
and event retirement. Exhausted pools, an invalid Slot and late insertion
failure preserve the group and RNG. Other layouts remain open.

F0267 also accepts a noncentered four-C18 group carrying one flat C10.
The original map-7 group at (23,2) supplies the packed cells and Slot.
F0188 drops 24 cursed G0248 items in descending creature order before
the carried object. Preflight requires eight C05 and sixteen C06 records.
F31E/J MINI tests verify item, cell and RNG ordering, carried identity,
event retirement and failure rollback. Other layouts remain open.

F0267 also accepts a centered C12 carrying one flat C10. The original
map-3 (2,3) skeleton supplies the carried identity. F0188 emits the
G0245 falchion and shield before that object. The F31E/J MINI tests
verify order, random cells, RNG and event retirement, plus exhausted
weapon/armour pools, an invalid Slot and failed insertion rollback.
Other combined layouts and natural timing remain open.
