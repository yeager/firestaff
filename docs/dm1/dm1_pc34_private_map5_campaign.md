# PC34 campaign evidence through map 7

Reviewed 2026-12-06. These results belong to a frozen, unpublished native
runtime and real-input controller experiment. They do not prove that the
current public runtime completes this route or the full campaign. The public
integrated replay previously lost IAIDO after the Ra key at tick 22157; later
public-controller progress is documented in the [Time/food evidence](dm1_pc34_public_time_and_worm_food.md).

## Method and checkpoints

Original English DOS PC34 data remains local. The build host receives own
code only. No party/creature position, health, statistics, AI, random state or
timer is installed by these controller experiments. All progression uses real
M11 commands or pointer input; collision, poison and source phases remain live.

The retained native engine objects and archives are unchanged across the
following experiments. Only the relevant private controller header changes.

| Experiment | Actual result | Release / strict ASan/UBSan |
|---|---|---|
| v9, bounded wait | 128 real idle phases leave Slime41 blocking the return neck at map4 `(9,17,N)`, tick29642, party HP47/85/49. | Both exit1; identical 5,075-line logs. |
| v10, Katana SLASH | The real menu reduces Slime41 from238 to36 HP; CHANI dies at tick29754. | Both exit1; identical 5,081-line logs. |
| v11, Katana and paid Fireball | Actual Lo Ful Ir rune input retains mana costs, practice/failure outcomes and first-free native C14 ownership. Slime41 dies at tick29806, party HP41/77/49. | Both reach the same later frontier; identical 5,413-line logs. |

For v11, actual death assertions check the Slime's raw/typed C04, possessions,
physical ownership, active AI and pending map4 creature events. Door60 opens
through its real button/animation. Real stairs reach map5 `(6,20,E)` at
T29995. Each original Bow49, BlueGem129, Mirror134 and GoldCoin127 still has
exactly one carried owner.

The actual Riddle Room then accepts the four original items in its four
alcoves. Source countdowns616/135 reach their latched zero states; emitted
events retain their original target and due tick. Real rendered pickup
returns each item without increasing either countdown. This passes at
T30097. The original Iron2911/icon176 and buttonless Door68 passage pass at
T30106, map5 `(14,20,E)`.

## Northern-grave continuation

The v11 route above stops at Skeleton44, T30120. Experiment v12 changes the
private grave controller to advance one fresh edge per decision; waiting in
Door73 then loses IAIDO at T30138. Both cohorts exit1 with identical
5,414-line logs and no sanitizer diagnostics.

Experiment v13 additionally uses real backward movement to vacate Door73
when blocked, so the existing actual button/animation mechanism can act on a
genuine door-square occupant. It does not place the Skeletons or guarantee
damage. The actual northern route passes at T30220: original GoldCoin282D
is consumed by lock164, the native once-only sensor changes its type, the
coin's raw/typed/physical owner is retired with its payload preserved, and
one correctly timed C07 opens fakewall20,16. Real pickup and inventory input
recover original Iron282F/icon176 while the earlier Iron2911 stays unique.

## Remaining frontier and limits

The complete v13 replay still exits1 at T30356, map5 `(20,23,N)`, party
HP24/40/49. The southern AND166 has reached its matching state and its real
C07 has opened the key passage, but live Eye43 at `(19,23)` blocks the
return from the button alcove. The southern grave's third Iron key does not
pass. Both cohorts produce identical 5,615-line logs. Further grave keys,
complete campaign, FUSE/ending, save and presentation parity remain unverified.

Neither cohort reports sanitizer diagnostics, and each replay's hashed media,
executable and controller inputs remain unchanged. The private receipts are
retained in `.codex-scratch/campaign-map4-return-v9`, `-v10` and `-v11`, plus
`.codex-scratch/campaign-map5-grave-v12` and `-v13`:
`FINAL-RECEIPTS.json`, per-cohort `RESULT.json`, input/dependency/protected
manifests and full campaign logs. These are local evidence paths, not bundled
game media. A failed experiment is retained as a failed route, not counted as
a passing campaign. Other original editions require their own verification.

## Later floor-row regression

The v13 frontier above is retained as historical evidence. Later experiments
use actual carried food and closed-door resting, with source hunger, poison,
AI and timers active. At tick31533, the v19 diagnostic identifies709 leaked
empty flagged rows in the fixed1979-row table. The reviewed public F0164
receipt fix is then applied as the sole helper-region delta to a copy of the
private engine; the earlier frozen engine is preserved.

In v21 the real paid Fireball at map5 `(15,22,E)` creates its native C14 and
correct event/floor owner, passing the regression at tick31539. Both cohorts
produce identical5661-line logs without diagnostics. Overall exit remains1
at tick31555, map5 `(19,20,W)`, HP53/93/49, with a live Eye blocking the
southern-grave approach. This does not prove the southern key, complete
campaign or ending. See [the separate source fix and evidence](dm1_pc34_floor_row_compaction.md).

## Current working-branch natural campaign (2026-12-08)

The current working-branch target `test_m11_dm1_pc34_campaign_first_key_real`
uses original DOS PC34 data read locally from
`/home/yeager/.firestaff/data/dm1/Dungeon-Master_DOS_EN_Version-34.zip` and
exits 0. It installs no campaign state, creature position, health, RNG or
timer. All progression uses ordinary M11 commands and pointer input with
creature AI, poison and timers active. No RAR archive is in scope or used.
The earlier key-only evidence is retained in
`.codex-scratch/map7-solid-key-main-v2/campaign.log` with process status `0`
in `.codex-scratch/map7-solid-key-main-v2/exit-code.txt`. The expanded
map7-to-map8 replay and map8 frontier census on current `origin/main` are in
`.codex-scratch/map8-frontier.log` with status `0` in
`.codex-scratch/map8-frontier.exit`.

The route retains the map5 checkpoints above, reaches map6 at `(25,25,d0)` on
T30752 with five live native groups, and replans across the loaded map using
nine ordinary movement/turn inputs. It then takes the original down stair at
`(27,26)` and arrives on map7 at `(12,20,d1)` on T30770. The destination has
17 live native groups. The handoff check confirms all three champions remain
alive and that F0284 rotates each champion's cell and facing as the source
requires. Ordinary input reaches and picks up the original Solid178 item
`0x684d` at `(20,2)` on tick `30822`; the test checks its single inventory
owner and all three living champions. It then uses the live formation and
ordinary Katana action menu to kill all three creatures in original group18 at
`(2,10)` and `(2,11)`. Ten MELEE actions produce eight damaging hits and two
recorded misses; each receipt must identify map7, group18 and IAIDO. No
creature health or party pose is installed by the test. The party survives
with HP `4/40/42`.

After the group dies, normal movement reaches the west side of wall `(1,11)`.
The original Solid key `0x284d` is retrieved through the inventory UI and used
on the rendered keyhole. The replay verifies source sensor225 (C004, Once,
Solid178, target `(2,12)`), exact key retirement, one delayed SET and the
animated door opening by tick `31181`; all three champions remain alive. The
group-free route survey discovers the original ordinary down stair at
map7 `(4,20)` and the actual movement replay reaches source map8 `(12,26,d2)`
at T31218. The destination contains 10 live groups. Every champion survives
the 18 ordinary movement inputs from the newly opened Solid-key door. HP at
the door was `4/40/42`; the handoff receipt does not separately record arrival
HP. The full replay from the Hall of Champions exits 0. The evidence log
includes the ten attack receipts, exact key/sensor ownership checks, animated
door, stair transition and source map8 census.

The map8 frontier census finds four downward stair tiles at `(10,5)`, `(14,17)`,
`(16,27)` and `(19,29)`, but no ordinary group-free route from arrival to map9.
Natural movement crosses the original imaginary fake wall `(8,30)` into
`(8,31)`; at T31268 the party has HP `18/40/42` after recovery. The wall permits
forward and backward passage. The closed button door `(18,31)` still blocks the
route; no door or sensor click has been verified.

At the safe entry, a natural Lo Vi raises CHANI from HP4 to 18, using IAIDO's
mana and WUUF's original empty flask, which is returned afterward. Two more
real doses raise IAIDO from HP40 to 70 and spend his remaining mana. The party
then follows Ruster group57's live position and uses the ordinary Katana UI.
Five source attack receipts produce three misses and hits for 5 and 4 damage:
Ruster HP194→185. During those five attempts party HP changes from `18/70/42`
to `19/46/16`. This establishes that repeated Katana melee is a poor route;
Ruster remains alive and the party survives, but the next step must investigate
a bypass, lure, or stronger genuine attack before attempting the door again.

A separate replay takes the west corridor instead of entering the Ruster choke.
From `(8,31)` ordinary movement reaches `(7,23)` and the native D1C button for
door97 at `(8,23)` is clicked at screen coordinate `(167,81)`. The door opens
by tick `31295`; ordinary movement then crosses it to `(10,23)` by tick `31301`
with HP `18/40/42`. The original floor object `0x9c0d` is a scroll whose text
is `LIGHTNING BOLT\n\nOH KATH RA.` The player picks it up with the ordinary
command, reads it through the inventory eye, and stores the same scroll in the
party inventory. At this checkpoint CHANI/IAIDO/WUUF have Air skill `4/1/1`
and mana `10/8/22`. Lo-power OH KATH RA needs Air 5 and 17 mana. One natural
Lo Des Ven attempt by WUUF is accepted by the source underpractice roll at
Water 1/Wisdom 47 and pays 11 mana. F0327 now mirrors C14 kinetic energy as the
runtime poison payload. F0412's Lo/Water1 formula yields KE21 and F0327 raises
it to 24. The replay measures KE24→19→14 at stepEnergy5 before Ruster's live
square `(13,30)`. F0216 calculates impact attack 1; C05 Defense100 scales that
to zero HP damage, explaining the unchanged `194`. The campaign test asserts
the measured KE14, impact attack 1 and unchanged group health. From the firing
pose `(11,30)`, a live-group-aware route search cannot reach Door133's west
button approach `(17,31)`, while the same terrain route is reachable when
groups are ignored; Ruster group57 is the current corridor blocker. Door133 at
`(18,31)` and the remaining route beyond this pocket are still untested.

In a bounded natural pursuit, WUUF uses ordinary War Cry at tick31365 and the
party follows Ruster through each vacated square using normal movement. Ruster
reaches `(17,31)` after renewed War Cry actions, occupying Door133's west
button square. A rendered click at the button coordinate from `(16,31)` does
not open the door. The party survives at HP `21/40/42`. A source-data
teleporter probe finds only two map8 teleporters: `(2,30)` returns to itself
with a direction change, while `(23,21)` returns to map7 `(15,18)`. Neither
supplies a forward bypass.

At the adjacent pose `(16,31)` facing east, CHANI has Fire5 and mana13. Her
ordinary Lo Ful Ir cast passes F0412, creates a live Fireball C14 and pays all
13 mana. After projectile processing, Ruster HP changes `194→192`. The damage
is real but too low for a sustainable kill with the remaining mana.

The original map8 weapon census found no verified class-10 bow ammunition.
Its recognized floor weapons do not meet the bow-ammo class gate; the item at
`(3,1)` has subtype47 outside the current weapon table and is not reachable in
the group-free arrival survey. The carried Bow therefore has no verified
ammunition at this frontier. The campaign trace does not fully audit items
collected on maps0–7, so earlier acquired ammunition remains unknown. See
`.codex-scratch/map8-item-routes.log` for the map8 census.

DMWeb's Level 9 walkthrough and the Drrak map both put the fireball-plate
corridor after the gem/pit route. The campaign test uses normal inventory,
throw and movement inputs with six authentic carried items. It leaves one item
on each PC34 plate `(18–20,3–4)`, observes six separate fireball launches,
crosses to `(21,3)` while all six items remain in place, then reaches `(7,0)`.
The route from that small chamber to the next documented button/key sequence is
not mapped yet: the NW Skeleton-Key sensor, Vexirk drop, Corbamite door, RA Key
and Skeleton-Key stairs remain unplayed from this campaign state. Maps 9–14
and the natural FUSE ending remain open. Save, audio, visual and other-edition
parity also remain open.
