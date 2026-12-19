# DM2 push/pull: source transaction

This note records the live gameplay contract to port before wiring the PC
push/pull preview to a click. The preview and six highlighted arrows already
exist. The live C080 click currently cancels the preview, so the interaction
is not playable yet.

## Source flow

References are SKProject v5 [`skevents.cpp`](https://github.com/gbsphenx/skproject/blob/master/SKWINSPX/src/v5/skevents.cpp#L452-L563)
and [`skmove.cpp`](https://github.com/gbsphenx/skproject/blob/master/SKWINSPX/src/v5/skmove.cpp#L197-L612).

1. `DM2_CLICK_VWPT` passes the selected arrow zone (0–5) to
   `DM2_PUSH_PULL_RIGID_BODY`.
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
   lift does not relocate the creature or party; the source may also emit its
   per-hero failed-lift noise and consume random values.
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
