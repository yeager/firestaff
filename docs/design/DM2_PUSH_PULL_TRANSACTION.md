# DM2 push/pull: source transaction

This note records the live gameplay contract and the current Firestaff
implementation. The preview and six highlighted arrows exist, and the PC
C080 click is now wired to a runtime transaction. Treat the feature as
partially implemented until the authentic-media scenarios below pass.

## Source flow

References are SKProject v5 [`skevents.cpp::DM2_PUSH_PULL_RIGID_BODY`](https://github.com/gbsphenx/skproject/blob/master/SKWINSPX/src/v5/skevents.cpp#L3038-L3317)
and [`skmove.cpp::DM2_move_12b4_099e`](https://github.com/gbsphenx/skproject/blob/master/SKWINSPX/src/v5/skmove.cpp#L3677-L3877).

1. `DM2_CLICK_VWPT` passes the selected arrow zone (0–5) to
   `DM2_PUSH_PULL_RIGID_BODY`.
   `skguivwp.cpp::DM2_CHANCE_TABLE_OPERATION` (7177–7320) sets that zone
   in `v1d324a` while highlighting the viewport pointer sector;
   `skevents.cpp::DM2_CLICK_VWPT` (1454–1461) consumes the stored zone.
   The subsequent arrow-button click does not recalculate it from the
   button's screen coordinates.
2. The helper resolves the proposed creature destination with
   `DM2_IS_CREATURE_MOVABLE_THERE`. If it is invalid, the click ends without
   moving the party or creature.
3. It calls `DM2_move_12b4_099e` for the click-time party lift check. A
   creature weight above `0xfd` immediately fails. Otherwise, living heroes
   are checked in party order: source adjusted strength gets the event-hero
   `+ strength / 8` and, for creature weight at most `0x2d`, the
   `+ strength / 4` bonus; stamina adjustment is then applied. If that value
   is below creature weight, the source draws
   `RAND16((weight - adjusted_strength) / 2 + 1)` and a zero succeeds.
   After the check, each living hero whose stamina exceeds `max_stamina / 16`
   pays 5 stamina on failure, or `max(5, weight / 4)` on success. A failed
   lift does not relocate the creature or party. The source then visits living
   heroes in party order: the active event hero skips `RANDDIR`, other heroes
   consume it, and a zero result queues the delayed `0x16 / hero-index / 0x82`
   noise at the party position.
4. On a successful lift it records the creature, source map and position,
   destination, push direction, original party pose, turn mode, and movement
   command in the `ddat.v1e05xx` / `v1d4000` pending context, then calls
   `DM2_PERFORM_MOVE` with command 3, 4, 5, or 6.
5. `DM2_PERFORM_MOVE` admits that context only if map, party position, and
   facing still match the saved values and the same creature is still at the
   saved front cell. Command 3 moves the creature before the recursive party
   move. Commands 4–6 move it only after the party move succeeds. The party
   turn mode is applied after that successful move. The pending creature
   handle is cleared on exit.

## Arrow mapping

The values are relative to the party's facing. The arrow zone resolves to
these source command parameters and turn modes:

| Arrow | Push direction offset | `PERFORM_MOVE` command | Squad turn mode |
|---:|---:|---:|---:|
| 0 | 0 | 3 | 0 |
| 1 | +1 | 3 | 2 |
| 2 | +2 | 4 | 1 |
| 3 | +2 | 5 | 0 |
| 4 | +2 | 6 | 2 |
| 5 | -1 | 3 | 1 |

The destination check is only preview/admission geometry. Party lift strength
is deliberately checked when clicking, not when highlighting arrows.

## Firestaff implementation requirements

- Revalidate the armed creature, party pose, destination tile, and record
  identity at click time; reject stale preview state without changing the
  dungeon.
- Port the source lift check with its active event hero, adjusted strength,
  stamina adjustment, and session RNG order. Do not substitute creature weight
  for party movement or just call the existing record relocation helper.
- Preserve the source's lift sequence and costs: party-order checks, the
  event-hero and light-creature strength bonuses, the bounded random draw on
  insufficient strength, and per-living-hero stamina adjustment after the
  lift result.
- Retain the source pending-context semantics across the party move, including
  command 3's pre-move creature relocation and commands 4–6's post-move
  relocation. Apply the source squad turn mode only after an accepted move.
- Preserve source consequences on ordinary gameplay rejection: failed lift
  and rejected party movement may still consume the source RNG and stamina.
  In particular, command 3 relocates the creature before the party move,
  while commands 4–6 relocate it only after an accepted party move. Do not
  add a gameplay rollback that erases those source effects. Use rollback only
  for a technical partial-write failure that would corrupt Firestaff's party
  or DB4 record ownership, and clear the pending context on every exit.
- Emit the normal redraw/noise and refresh HUD/runtime mirrors only after the
  committed transaction.
- Verify all six arrow zones, both successful and failed lifts, blocked
  destinations, stale party pose, party movement rejection, stamina/RNG
  effects, and record-chain integrity on authentic DM2 media.

Relevant existing Firestaff pieces: `dm2_runtime_push_pull_arrow_movable`,
`dm2_v1_runtime_arm_push_pull_target`,
`dm2_v1_runtime_update_push_pull_pointer`, and
`m11_process_dm2_v1_c080_click` in `src/dm2/dm2_v1_runtime.c` and
`src/engine/m11_game_view.c`.

## Current implementation and verification

`dm2_v1_runtime_commit_push_pull` now revalidates the armed creature, party
pose, level and destination. It applies the click-time party lift and stamina
result, then applies the failed-lift RANDDIR and delayed-noise loop from
`skevents.cpp::DM2_PUSH_PULL_RIGID_BODY`. Sound queue insertion and its
type-`0x15` timer are rolled back together if audio admission fails. It uses a
scoped pending-creature condition so the ordinary encounter
handler does not attack the creature, executes command 3's record move before
party movement, and commands 4–6's record move only after accepted movement
and squad turning. Record-pool and dungeon bytes are restored only if the
record move itself fails partway through its cut/append operation. C080 then
syncs the runtime state and redraws.

The authentic DOS push/pull runtime tests resume SKSAVE0 and keep its dungeon
and DB4 records, then place the test party in a controlled adjacent pose
because the saved party has no simple walk route to the selected body. Arrow 1
verifies the rendered DB4 hitbox, selected direction, retail HUD arrow click,
successful body relocation, party movement, and stamina reduction. Arrows 0,
2, 3, 4 and 5 are rejected as non-movable in this saved map pose; each test
checks that the DB4 source/destination, party position, and stamina remain
unchanged. Test-only party stats and pose are in memory; the archive and user
save remain read-only. The HUD click is intercepted before the ordinary PC
mouse route, and it commits the direction previewed in the dungeon.

Verified command: build `test_dm2_v1_dos_m11_new_game_real_media`, then run
`ctest --test-dir <build-dir> --output-on-failure -R
'^dm2_v1_dos_m11_push_pull'`. The local archive is provided by the tests'
`FIRESTAFF_DM2_DOS_ARCHIVE` setting. These tests cover all six preview zones,
but only arrow 1 has a movable destination in this fixture. A deterministic
failed lift, stale creature, rejected party movement, failure noise/RNG
order, and partial DB4 chain rollback remain open.

## Walk-delay handoff: one authentic delayed move

SKProject v5 `skmove.cpp::DM2_PERFORM_MOVE` (lines 250–340 in commit
`834f117e`) can defer a push/pull move when the party walk delay exceeds one.
It stores the movement command and party pose in `ddat.v1e0256` and related
fields, then resumes the pending creature transaction only after checking the
saved map, position, facing, and creature identity. Firestaff now stores that
context separately from the pointer preview, consumes the first delay/RNG
pass at click time, and reenters the movement transaction from its tick loop
when the countdown reaches one. Its immediate path reuses the first delay
calculation. In the authentic DOS SKSAVE0 fixture, arrow 1 moves the party
and DB4 body after eight runtime ticks, so the delayed handoff is exercised.
All six arrow tests pass with the local original DOS archive. A separate
authentic test changes the party pose during the pending interval and verifies
that the body stays at its source after 16 ticks. The tests do not assert the
exact source countdown. Further live tests must verify
stale-creature cancellation, RNG, turning, and record
ownership on authentic media. The data-free
`dm2_v1_push_pull_pending` test verifies the countdown and stale admission
logic, without exercising the dungeon, hero or DB4 owners.

The DOS path in `SKWINDOS/dm2byf.cpp::SKW_PERFORM_MOVE` stores the command in
`v1e0256`, the countdown in `v1e025c`, and the saved pose in `v1e026a`,
`v1e0268`, and `v1e0278`. `SKWINSPX/src/v5/startend.cpp` calls
`DM2_PERFORM_MOVE(v1e0256)` when that countdown is one, then decrements it.
The reentry bypasses the normal input admission gate. Firestaff keeps its
pending creature context independently of the preview because
`dm2_v1_runtime_cancel_push_pull` clears the scoped execution flag.
