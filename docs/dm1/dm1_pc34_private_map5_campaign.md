# Private PC34 campaign experiment through map 5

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
uses original DOS PC34 data from the local v34 ZIP and exits 0. No campaign
state, creature position, health, RNG or timer is installed. No RAR archive is
used. Evidence is retained in `.codex-scratch/local-campaign-v57/campaign.log`
with process status `0` in `.codex-scratch/local-campaign-v57/exit-code.txt`.

At the map5 south approach, ordinary REST while the live Eye remains active
raises shared party mana from14 to42; the controller wakes while the nearest
group is three tiles away. The real AND166 output opens the key passage and
the actual third Iron key is recovered at T30426. The Eye remains alive and
wanders away from the party's immediate path; no kill is claimed. The three
distinct Iron keys are then consumed by their original locks202,172 and264,
and the native passage is traversed at T30498. The real clock and two pads
admit Solid178 at T30545. The original Corn is consumed by the ordinary party
input at T30578. These checkpoints advance beyond the v21 frontier above.

This target ends after the Solid/Corn checkpoint. It does not complete the
remaining DM1 campaign, verify the natural FUSE ending, or establish save,
audio or visual parity. The broader DM1 completion work remains open.
