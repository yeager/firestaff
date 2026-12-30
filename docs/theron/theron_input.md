# Theron's Quest — Keyboard and Mouse Controls

The current native M11 launch uses a standard PC Engine pad. Keyboard and
gamepad input take priority. In the verified mode-zero cursor region, moving
the pointer steers the source cursor through the pad. Left and right buttons
publish I and II after the cursor reaches the target. Inventory steering uses
the source selection marker in supported modes. End-to-end gameplay parity
remains unverified. Older receipts below describe earlier runtime routes.

The native physical-port adapter supports the standard pad and an opt-in PCE
mouse. The SDL sampler forwards absolute pointer position and buttons through
the bounded standard-pad adapter. The physical mouse interface remains
available separately. The port state survives the stage-two handoff.

The native runtime executes translated source in Firestaff. Emulators are
reference tools only. The desktop launch enters the native startup flow
without displaying the Firestaff Run menu. Hold R for several seconds to
supply Run to the source. The current native start sequence has been tested
on original JP and US media through the banked startup handoffs. Full
dungeon play remains under development.

The [native replay guide](native_replay.md) describes the source fingerprint
check and the original-media cold-start tests.

Earlier host-managed SDL runs are recorded in the [US run
receipt](../source-lock/theron-native-sdl-input-real-media-20261101.md),
[JP item transaction evidence](../source-lock/theron-native-jp-sdl-item-transaction-20261202.md)
and [capture-readiness summary](THERON_CAPTURE_READINESS.md). Those receipts
cover the earlier runtime and do not establish parity for the current native
frontend.

## Reference PCE pad bindings

This table is an example binding set for a configured Mednafen reference
profile. It is not Firestaff's native keyboard layout; native in-dungeon
controls are listed below. Mednafen keeps standard PCE and PCE Fast input
profiles separate. In the local macOS profile audited on 2026-12-04, PCE Fast
port 1 selected `gamepad`, but its gamepad D-pad and button bindings were
blank. The isolated TRV2 profile used in the December 4 JP save attempt was
different: port 1 selected `gamepad` and keyboard bindings were present for
the D-pad, I/II, RUN and SELECT. This confirms configuration only; it does not
prove that a particular key reached the guest or changed game state. Inspect
the active profile on each capture host before replaying inputs. Mouse
bindings are configured separately; visible pointer movement alone does not
establish Button I or menu activation.

| Theron action | Keyboard (primary) | Keyboard (alt) |
|---------------|-------------------|----------------|
| D-pad Up      | Up Arrow          | W              |
| D-pad Down    | Down Arrow        | S              |
| D-pad Left    | Q                 | Home, keypad 4 |
| D-pad Right   | E                 | End, keypad 6  |
| Button I      | Z                 | Return, Space  |
| Button II     | X                 | Escape         |
| Run           | Return            |                |
| Select        | —                 |                |

The PC Engine retail manual documents the D-pad moving an on-screen cursor,
Button I acting on items and controls, and Button II cancelling. It describes
controller cursor movement but does not describe mouse input; see the
[TurboGrafx-16 instruction manual, pp. 4–6](https://www.tg-16.com/contributors/bernie/Dungeon_Master/Dungeon_Master.pdf).
A cold authentic Japanese Rev. 1 reference run then switched Mednafen port 1
to its PCE mouse device. A pair of dungeon screenshots differs only around the
original hand cursor after host-mouse movement, so visual cursor motion is now
confirmed. The PCE Fast module's mouse port is documented by
[Mednafen](https://mednafen.github.io/documentation/pce_fast.html). This
reference result does not identify absolute cursor coordinates, establish
click-to-command behavior, or prove native Firestaff parity.

Firestaff's current native frontend forwards held physical pad bits. Hold R
to supply Run, Z for Button I, X for Button II and Tab for Select. The
absolute pointer steers the source cursor in the verified mode-zero region.
A click waits for the cursor to reach the target. A press that starts while
steering is cancelled until release if the cursor leaves that mode. A press
that begins in a nonsteerable mode supplies physical I or II directly.
Keyboard and gamepad directions take priority over pointer steering.
In world mode, once a pointer button reaches the source, it remains held
until the physical button is released. Moving the pointer during that hold
does not generate a second source button press.
Mouse motion and window leave events are handled in their SDL event order.
Leaving the presented image cancels a held target until the button is released.
The native view has no active twelve-button host panel. Full world interaction
and gameplay parity remain under development.

## Native desktop controls

| Physical input | Keyboard |
|---|---|
| Run | R, held during startup |
| Select | Tab |
| Button I | Z, Return, keypad Enter, Space |
| Button II | X |
| Up / down | W / S, Up / Down, keypad 5 or 8 / 2 |
| Left / right | A / D, Left / Right, keypad 1 / 3 |
| Button II + left / right | Q / E, Home / End, keypad 4 / 6 |

The left and right mouse buttons supply I and II. When a direction is held,
mouse buttons combine with that direction. A direction chord can be repeated
while the button remains held. Overlapping keyboard directions are retained
until the corresponding physical pad reads consume them. A stale world frame
cancels queued pointer clicks. Stationary mouse steering can resume when the
frame becomes current, while a blocked click requires release and a new press.
Keyboard steering retains priority. Native source actions depend on the
selected cursor target and current game mode. The legacy G/P/I/U shortcuts
have no verified direct physical-pad equivalents.

## Earlier startup and dungeon routes

The following receipts and bindings describe the earlier host-managed
runtime. Its timed title acceptance, semantic shortcuts and mouse panel
do not establish behavior in the current native frontend.

## Historical runtime notes

- During loaded gameplay, arrows and A/D issue the source-backed side-step
  commands `$06/$04`; Q/E, Home/End and keypad 4/6 turn. Keypad 5 and keypad
  8 move forward, with held keypad 8 sampled continuously instead of relying
  on SDL key-repeat events. Startup menu arrows retain their navigation
  behavior. This matches Firestaff's ordinary DM1
  dungeon keyboard layout while preserving Theron's native command tokens.
- SDL keyboard input routes the same supported loaded-dungeon commands as the
  native mouse panel: Tab cycles champion, G picks up, I selects the next
  source-backed item, P drops it, U sends the USE command for the facing
  object, and Space/Return or the PC Engine Button I binding Z waits. These
  keys enter the Theron input facade directly; they do not rely on the
  boot-probe-only key mapper.
- The native mouse panel provides all six Theron movement actions and the
  implemented champion, item, USE-command and wait inputs. The retail manual's
  Button II chord is mapped as right-mouse plus Left/Right Arrow, A/D, or
  keypad 1/3. The authentic US native SDL regression waits 16 loop frames
  after `key:down` for Theron's 200 ms gameplay cadence, then verifies that
  Button II plus keypad 1/3 turns in place at `(1, 1)`. The full real-media
  regression passed three consecutive runs on TRV2 against hash-verified US
  Track 02. A standalone right click does not advance a dungeon tick.
  In a loaded dungeon it is consumed only as the modifier, while Escape remains
  the desktop Back command. Existing arrow-chord and mouse-panel routes use
  authentic US runtime evidence. A native SDL mouse sequence through the visible
  host panel also turns twice and advances across a source-backed tile, using
  authenticated USA Track 02. Existing US and Japanese
  Rev. 1 Track 02 runtime tests also exercise the panel's turn and movement
  commands against each region's loaded dungeon state. The Japanese test
  asserts both click receipts and the resulting party pose. These checks cover
  Firestaff's host panel, not direct control of the original PCE cursor or
  world-space click behavior. The normal SDL-loop regression also uses the
  panel to pick up the authentic level-0 SANDALS, reselect that
  source-backed item and drop it;
  three consecutive TRV2 Debug runs verify the mapped pointer receipts and
  resulting party state against USA Track 02.
  The SDL-loop regression also clicks TURN L, STEP R then STEP L over a
  source-backed open passage, NEXT and WAIT; the return pose and mapped action
  receipts are checked against authentic USA Track 02.
- The host-panel bounds are Firestaff UI and do not reuse DM1's
  C007..C116 pointer tables. The original movement-panel captures identify
  six internal PCE cursor samples, not desktop hitboxes or host coordinates:
  turn-left `$7B/$8F`, forward `$8A/$8F`, turn-right `$98/$8F`, step-left
  `$7B/$A5`, backward `$8A/$A5`, and step-right `$98/$A5`. The samples
  informed the movement-control order only. Native state-driven Theron
  graphics and complete visual parity remain open; the overlay does not
  replace that renderer work.
  The turn and forward point captures are recorded in
  [`theron-original-turn-command-capture-2026-08-21.md`](../source-lock/theron-original-turn-command-capture-2026-08-21.md)
  and
  [`theron-original-forward-command-capture-2026-08-21.md`](../source-lock/theron-original-forward-command-capture-2026-08-21.md).
  Do not substitute DM1 hit regions or guessed coordinates.
- Inventory modes `$0F` and `$10` read the live mapped selection table
  and sprite shadow. A click within the source selection marker's 16x16
  rectangle steers the selection before delivering the button. Overlapping
  or hidden markers are rejected. This host affordance uses the source
  marker geometry and does not establish original mouse hitboxes. Physical
  input takes precedence, and a pending click is blocked if the mode changes.
  The original-media tests cover JP and US table decoding and latch guards.
  Full SDL inventory interaction and artwork-sized hotspots remain unverified.
- World mode retains ownership when the source hides the cursor or moves
  it outside the steerable region. Pointer clicks are blocked in that state
  until release. The original JP and US direction tables are checked across
  all eight directions and four movement phases. Full SDL world interaction
  remains unverified.
- DM1-like mouse parity remains open: Theron's native dungeon view does not
  yet draw its original cursor, and general world-space clicks remain
  unverified. The `$D515/$D588` interval candidate must be joined
  through the live pointer descriptor, hover result and Button-I command
  consumer before source-derived hit testing can be enabled. The viewport
  must also update from native game state for clicks to provide visible,
  end-to-end gameplay. See the current evidence and remaining capture gate in
  [`TODO-theron.md`](../../TODO-theron.md). One authentic JP state-only trace
  reaches `$D515` but takes `$D52C` around `$D588`; it records no mouse
  coordinates and has no cold media-to-RAM provenance. See the
  [branch-boundary report](../source-lock/theron-disassembly/theron-jp-d515-alternate-branch-boundary-20261101.md).
- The native physical Run and Select bindings are R and Tab. Hold R during
  startup. Earlier host-managed routes used different bindings.
- Gamepad input follows the SDL3 gamepad mapping (D-pad, A/B buttons) where
  the selected input mode permits gamepad events.
- Pickup uses the authenticated Track 02 object occurrence and property row
  on source-backed levels. A successful pickup selects the exact source-backed
  inventory slot; P can return only that slot to the party's validated square.
  Changing champion clears the selection. I selects the next source-backed
  slot for the active champion, so a carried occurrence can be selected again
  after resume; compact item IDs without provenance are skipped. DROP without
  a selected source slot remains unavailable. U dispatches USE to the facing
  door. Authentic Track 02 doors remain fail-closed until the original T900
  button/actuator consumer is bound; fixture door transitions do not establish
  retail effects.
- F12 = screenshot (engine-global).
- Theron currently has no usable Firestaff save command in the dungeon:
  `Ctrl+S` and `F5` report `THERON SAVE HANDOFF NOT READY`, and `F9` cannot
  restore a Theron runtime. This is intentional until the authenticated
  between-dungeon T080 save writer/restore handoff is connected. The older
  Firestaff `.tqsv` container remains fixture/tooling data and is neither
  advertised nor accepted by the production Continue route.

## Historical external reference-capture notes

The following notes describe an external research setup only. It is not used
to run Theron in Firestaff.

The recommended macOS profile assigns PCE Button I to `Z` and Button II to `X`.
This avoids keyboard-layout-dependent punctuation. Comma and period are valid
only when the active `mednafen.cfg` explicitly assigns their SDL scancodes to
`gamepad.i` and `gamepad.ii`; they are not universal aliases. The Firestaff
capture helper resolves the host key from that profile instead of assuming a
character key.

Mednafen's emulated keyboard input must also be grabbed before these keys can
reach the PCE pad. Most Mac keyboards have no `Menu` key, so the Theron macOS
profile binds `command.toggle_grab` to SDL scancode `10`: press
`Ctrl+Shift+G` once after the game window is focused. With grabbing enabled,
comma is SDL scancode `54` and period is `55`; they work as Button I/II only
when the profile assigns those scancodes to the corresponding PCE buttons.
If punctuation still does not arrive, use the layout-stable fallback: `Z` is
Button I and `X` is Button II. The capture helper type-checks before posting
Quartz events, so a broken helper cannot silently make either binding look
unresponsive.

The PCE wire-state masks used by the replay helper follow Mednafen's device
vector order (`I`, `II`, `SELECT`, `RUN`, `UP`, `RIGHT`, `DOWN`, `LEFT`), not
the numeric `ConfigOrder` values shown in Mednafen's source.
# Firestaff runtime panel

Theron's Quest supports the shared **F10** graphics and cheats panel during
runtime. PRES, FILT and FX update the host presentation immediately. CH
contains only the verified shared cheat switch and slower/normal/faster live
scheduler. Navigate with arrows and Enter or mouse clicks; press Esc to close.
