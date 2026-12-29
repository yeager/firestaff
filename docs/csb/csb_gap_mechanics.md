# CSB V1 Mechanics Audit

Audit date: 2026-08-31
Primary reference: local ReDMCSB WIP `Toolchains/Common/Source`
Scope: native Firestaff CSB V1 mechanics. Game archives are consumed in
memory; no emulator or extracted-game-data dependency is implied.

## Result

This page replaces the May 2026 speculative gap list. The items below have
the implementation/evidence status shown below. Passing a unit or bounded runtime test
does **not** claim a complete original-media playthrough or visual parity.

| ReDMCSB delta | Firestaff implementation | Regression evidence | Status |
|---|---|---|---|
| 24-level CSB world | `CSB_MAX_LEVELS`, CSB dungeon world and loader | `csb_v1_decompdu_pc34_compat` | Bounded implementation verified |
| compressed dungeon stream | `csb_v1_decompdu_pc34_compat.c` bit-packed decoder with explicit bounds checks | `csb_v1_decompdu_pc34_compat` | Bounded implementation verified |
| ZOKATHRA object creation | Source requires C51 junk allocation, not a fireball or DM1 no-op | ReDMCSB `MENU.C:1994–2027`; `csb_zokathra_spell_record_original_E/J` authenticate F31 G0487 and exercise C51 transit | Bounded native cast verified; natural cast capture remains open |
| Grey Lord | CSB Grey Lord proximity/attack classification helper | `csb_v1_grey_lord_combat_pc34_compat` | Bounded implementation verified |
| CHANGE7_24 reincarnation | source-family vitals/stat/RNG path | `csb_v1_champion_per_stat_parity_pc34_compat`, `csb_v1_reincarnation_media_branch_pc34_compat` | Covered at runtime boundary |
| CHANGE7_20 projectile cadence | CSB normalization keeps `+1` on every map | `csb_v1_projectile_speed_pc34_compat` | Scheduler verified |
| BUG0_69 teleporter access | CSB defaults to the CSB expansion: Lord Chaos, Lord Order, Grey Lord and Materializer | `csb_v1_graphics_extras_pc34_compat`, `csb_v1_lord_chaos_teleport_dir_pc34_compat` | Fixed 2026-08-31 |

## Source notes

- ReDMCSB `CHAMPION.C:F0306` is compiler/package-sensitive. CSB Atari ST,
  FM Towns and Amiga take first-operand-first arithmetic; this is selected at
  native handoff, not exposed as a presentation option.
- `PROJEXPL.C:F0219` distinguishes DM1's non-party-map delay from CSB's
  normalization. The Firestaff scheduler retains that difference.
- `GROUP.C` CHANGE7_19 / BUG0_69 requires a valid direction before indexing.
  The Firestaff direction gate is tested separately from the CSB teleporter
  eligibility rule.

## Remaining evidence limits

The supplied Atari, Amiga and FM Towns archives now pass boot and launcher
handoff checks. Still required for broad mechanics completion are authentic
long-route captures that include a CSB Grey Lord encounter, ZOKATHRA cast,
teleporter traversal, save/cold-resume, and end-game transition. Those captures
must be derived from real media; no synthetic campaign data can earn the
remaining parity credit.

### F0275 champion mirror followed by a wall sensor

ReDMCSB MOVESENS.C F0275 continues its sensor list after calling
REVIVE.C F0280 for C127. F0280 sets the first leader before returning,
so a following C001 on the same cell can trigger even on the first recruit.
The M11 CSB mirror route now resumes the live wall-sensor pass after the
selected C127 and advances the source tick when a later sensor triggers.

The original FM Towns F31E and F31J full DUNGEON.DAT files each contain
six C127/C001 same-cell pairs. The focused original-media test checks two
pairs, including distinct remote door targets, no-leader and wrong-ordinal
rejection, one-shot disabling, and no repeated C001 effect. The test controls
the post-F0280 leader state. It does not establish a complete live UI
recruitment or emulator timing comparison. Other editions and arbitrary
modified sensor chains remain outside this regression.

### F0276 wall-cell occupancy by projectiles and explosions

ReDMCSB MOVESENS.C F0276:1641–1655 classifies every Thing above
C04_GROUP in the clicked wall cell as an object, including C14 and C15.
DUNGEON.C F0141 returns no object-info index for those types, so F0032
reports type -1. They suppress C001 when a held object crosses that cell,
and count as a different type for C003. The native wall arrival scan now
includes them.

The original F31E MINI wall-rotation test uses a real C001 and C10 record,
with a controlled unused C15 linked into the same cell. The C001 rotates
when unobstructed and remains in place with the C15 present. The latter
fails on the previous scan. This checks sensor classification, not a
naturally reached explosion on a wall or a live projectile lifecycle.

### F0190 death smoke follows possession drops

ReDMCSB GROUP.C F0190:831–917 calls F0186 or F0188 and F0189
before F0213 creates smoke. The native bridge now follows that order for
both final and partial group kills. A deferred drop sound can therefore
claim the last timeline slot before the smoke's C25 advance event.

The focused original F31E MINI test uses an in-memory original C04 record
with a controlled Animated Armour type, one hit point and a two-slot
timeline. It verifies the group is removed, smoke exists, and the drop
sound rather than the smoke advance owns the available slot. The previous
ordering fails this check. This is a controlled capacity boundary, not a
claim of natural queue exhaustion or emulator timing parity.

### F0252 Lord Chaos retry into a closed door

ReDMCSB TIMELINE.C F0252:1537–1565 uses PROJEXPL.C F0223:951–952
to admit a random neighboring square by type. C00 door squares are
admitted regardless of door state. F0267 then checks party/group
occupancy rather than the ordinary movement door collision rule.

The native retry now admits a closed door with a solitary C00 record.
Mixed door lists retain the conservative retry fallback. A focused F31E
MINI test uses an original door, corridor and group, with the group
controlled as Lord Chaos and a seed selecting that door. It checks the
group is linked after C00 and the event is not requeued. The previous
guard fails this test. The test does not establish a natural Chaos
encounter or support arbitrary modified door lists.

### F0165 group reclamation for corridor generators

ReDMCSB GROUP.C F0185 checks the active-group cap before requesting
an unused C04 through DUNGEON.C F0166. When the pool is full, F0165
searches maps and squares from its per-type cursor, protecting the
party's nearby squares and skipping non-discardable groups and groups
with possessions. F0188 in no-sound mode drops no fixed possessions,
and F0189 removes the group and its events before the record is reused.

The native corridor-generator bridge supports a group with an empty
Slot, no enabled sensor or projectile on its square, and no earlier
group on that square. On the party map, F0165 skips the protected
11×11 area and reclamation additionally requires the exact native
ActiveGroup owner. F0189 retires that owner and its C29–C41 events.
Unsupported first candidates fail closed. Possession drops and
occupied-cell party-map projectile interactions remain open.

F0165 stops examining a square when it encounters an enabled sensor.
The native scan now continues with the next square rather than treating
a later group on that square as a discard candidate.

A focused original F31E MINI test saturates the C04 pool in memory and
uses an original group and generator. It checks reuse, protection by
DoNotDiscard or a nonempty Slot, and allocation without reclamation
when a free slot exists. It also checks party-map reclamation, missing
ownership, protected proximity, and an enabled C03 preceding a C04.
The previous runtime fails the party-map reuse case.
This tests controlled exhaustion, not a naturally full dungeon pool
or emulator timing.


## CSB F0266 thrown nonweapon impacts on an opening pit

CHAMPION.C F0328 permits a hand object to be thrown. PROJEXPL.C
F0216:283–302 uses RANDOM(4) and F0140 weight for non-C05 objects.
F0217 returns the associated object through F0267 on impact.
The CSB opening-square bridge now authenticates C06 armour, C07
scrolls and non-bomb C08 potions alongside C10 junk before resolving
their impacts. Bombs retain their separate consumption path.
C09 containers and other unsupported owners remain guarded.

The original MINI regression relocates real records to a controlled
opening pit, checks the F0216 attack and RNG sequence, then verifies
the C14 retires and the object lands below. The previous runtime rejects
the first new F0216 case. The full local accumulator also passes.
This does not establish natural encounter timing or support for arbitrary
unowned C14s and nested container weights.


## CSB F0266 thrown flat container impacts

DUNGEON.C F0140:1113–1121 adds the weight of each C09 Slot
object to the container's base weight. A champion can throw the
container through F0328. The F0266 opening-square bridge now binds
the container and each flat child table before resolving F0216.
Nested, cyclic and invalid chains fail closed before random draws.

The original MINI test uses a real nonempty C09 and checks the F0216
attack and RNG, its return below the pit, and preservation of its Slot.
It also rejects nested and cyclic variants of that record without
advancing the RNG. The prior runtime fails the C09 case. The full local
accumulator passes with the fix. Natural encounters and nested
containers remain unverified.


## CSB F0165 off-map group sharing a projectile square

GROUP.C F0189 calls F0267 to remove the group. MOVESENS.C F0267:433
calls F0266 for a group only on the party map. The native F0165
reclamation now allows an off-map C14 on the candidate square, leaving
the projectile and its C49 intact. Party-map projectiles and enabled
sensors remain guarded.

The original MINI pool-exhaustion fixture places a live C14 beside
an eligible original C04. The previous guard prevents reclamation.
The test checks the C14 survives off-map and the party-map case still
fails closed. The full local accumulator passes. The fixture controls
placement and does not establish a naturally occurring encounter.


## CSB F0165 party-map C48 grace

MOVESENS.C F0266:294–298 excludes C14s whose event is C48.
F0189 removes the group through F0267. The native F0165 bridge can
now reclaim a party-map group sharing its square with an authenticated
C48 projectile. It checks the raw C14, live owner and active event;
C49 and unbound C48 remain guarded.

The original MINI exhaustion fixture verifies reclamation with C48
and preservation of its projectile/event. C49 and a mismatched C14
event index still prevent reclamation. The previous guard fails the
C48 case. The full local accumulator passes. This controlled case
does not establish natural exhaustion or impact-capable C49 behavior.


## CSB F0165 party-map C49 in an unoccupied cell

MOVESENS.C F0266:294–298 tests a C49 only when the source
group has a creature in the projectile cell. The native F0165
reclamation bridge now permits an authenticated C49 in an empty
F0176 cell. An occupied cell or missing C14/event ownership remains
guarded, as do enabled sensors.

The original MINI exhaustion fixture controls a single Skeleton's
cell and checks an empty-cell C49 survives reclamation. It also checks
occupied-cell and mismatched-event rejection. The previous guard fails
the empty-cell case. The full local accumulator passes. Impact damage,
lethal outcomes and naturally exhausted pools remain unverified here.


## CSB F0165 nonmaterial immunity to thrown weapons

PROJEXPL.C F0217:532 returns false for a nonmaterial creature
hit by a C05 before F0216 or random draws. F0266 therefore leaves
that projectile intact. The F0165 bridge now permits this authenticated
C05 case during group removal. Other occupied-cell C49 impacts,
including HARM Non-Material, remain guarded.

The original MINI exhaustion fixture controls a Ghost and an occupied
cell. The previous guard prevents reclamation with a C05; the new path
reclaims the group and preserves the projectile and C49 event. The
HARM control remains guarded. The full local accumulator passes.
Natural encounters and damaging impacts during reclamation remain open.


## CSB F0252 destination door closed before dispatch

TIMELINE.C F0252:1537–1545 checks party/group occupancy, then
calls F0267. The door collision check belongs to F0202 when the
move is planned, so a door can close before the queued move fires.
The native F0252 receipt and handler now admit a solitary closed
C00 target. Mixed door lists and other blocked geometry remain guarded.

The original MINI test retains the Chaos retry and adds a direct
queued move from an adjacent corridor to a closed original door.
It checks the C04 follows C00 and no retry or RNG draw is needed.
The previous runtime rejects the direct move. The full local
accumulator passes. This controls the door state and dispatch; natural
door-closing timing and mixed-square interactions remain unverified.

## Queued group arrival at a closed fake wall

F0202 checks C06 openness during planning. F0242 can close a
vacant wall before F0252 dispatch, and F0267 does not repeat F0202.
The native queued path now admits only a verified empty closed real
C06; its projectile census is zero. This does not cover mixed
thing lists, cross-map movement or the timing of a natural closure.
The original MINI controlled regression fails on the previous runtime;
the full local accumulator passes with the fix.

### F0266 empty destination census

DUNGEON.C F0161 returns ENDOFLIST when a square has no Thing list.
The native byte-map accessor instead returns -1 for that case. The
F0266 projectile census now treats an in-bounds square without the
list bit as empty, while retaining rejection of malformed listed
chains. This allows F0252 to complete a queued move after the target
has become an empty corridor.

The original MINI regression controls an adjacent group and an empty
original C01. The old runtime rejects the move; the new runtime links
the group without a retry or RNG draw. The full local accumulator
passes. Natural occupancy changes and cross-map moves remain unverified.
