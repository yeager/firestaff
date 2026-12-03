# Theron native `USE_ITEM` routing boundary — 2026-12-02

## Finding

For an in-dungeon Theron state, the M11 input dispatcher intercepts commands
before the generic command switch and forwards them to
`theron_v1_boot_runtime_handle_m12_input_with_inventory_slot()` in
`src/theron/theron_v1_boot.c`. `M12_MENU_INPUT_USE_ITEM` maps to
`THERON_CMD_USE` against the facing cell. The current mechanic in
`src/theron/theron_v1_mechanics.c` checks for a source-verified door and calls
`theron_v1_door_open()`; absent such a door, it returns failure. The door
state-changing actuator remains source-gated, so this is not evidence that a
retail door opens or that held items are consumed.

The normal Theron dispatcher does not call `M11_GameView_UseItem()`. That
shared public function still contains live DM1 potion transactions and a
legacy non-DM1 waterskin/food fallback. A direct call with a Theron state could
therefore apply behavior that has not been established for Theron. No such
effect is reached through the standard in-dungeon Theron input route described
above.

`M11_GameView_UseItem()` now rejects Theron states before inspecting inventory
or changing state. The dedicated
`test_theron_v1_m11_shared_item_use_isolation` regression calls this public
entry point with a Theron state and verifies it returns without mutating that
state; the focused regression passed three consecutive TRV2 loops. The broader
launcher-boundary test did not pass in that media-free TRV2 checkout: it
reported 13 failures in title-hold and input-control checks and skipped
media-dependent checks. Rerun that integration target where authentic Theron
media is staged. This closes the direct cross-game call path; it does not add
or verify a Theron item-use effect.

## Evidence boundary

Authentic JP Track 02 input tests establish pickup, selection, and drop of a
source-identified wooden shield. They do not establish an item-use effect. The
T900 item consumer, the state transition caused by using a real item, and
retail door actuation remain unbound. Do not copy DM1 potion, food, or water
semantics into Theron. Keep unsupported Theron item effects fail-closed until
an authentic source item, action, original-runtime consumer, and resulting
state are joined.

This finding comes from a code-path inspection of the current native
dispatcher, boot runtime, mechanics, and shared item-use function. It is not a
new original-game capture and does not change the Theron parity score.

## References

- `src/engine/m11_game_view.c`: Theron input interception and
  `M11_GameView_UseItem()`.
- `src/theron/theron_v1_boot.c`: M12-to-Theron runtime input mapping.
- `src/theron/theron_v1_mechanics.c`: `THERON_CMD_USE` door-only behavior.
- [Authentic JP SDL item transaction](theron-native-jp-sdl-item-transaction-20261202.md).
- [T900 evidence boundary](theron_t900_proof_2026-08-08.md).
