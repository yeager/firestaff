# Nexus V1 Input Status

Desktop keypad keys 8, 2, 4 and 6 mirror forward, backward, turn-left
and turn-right during play. In hand-pointer mode they move the pointer
in the corresponding directions, including while held with a second
direction. These are host aliases for the retail D-pad controls.

## Retail evidence

The current input observations use the Japanese retail Saturn disc and BIOS in
Ymir 0.4.1 with `--debug`. The evidence and paired screenshots are in
[`parity-evidence/verification/keyboard-mouse-debug-20261024/`](../../parity-evidence/verification/keyboard-mouse-debug-20261024/README.md).

A second controlled run loaded a hash-verified authentic Japanese retail
gameplay savestate in a private Ymir profile. The no-input reload changed only
0.00175% of the captured pixels, while W-forward changed 3.08408% and A-left
changed 5.08610%. The before/after captures and source hashes are recorded in
[`parity-evidence/verification/nexus-savestate-input-20261025/`](../../parity-evidence/verification/nexus-savestate-input-20261025/README.md).
This independently confirms retail ControlPad movement from a stable gameplay
state; it does not establish Firestaff runtime parity or ShuttleMouse actions.

A 2026-10-29 Ymir `--debug` replay loaded a gameplay checkpoint derived from
the authentic Japanese BKR, then scheduled Control Pad Y for one frame. The
captured retail screen shows the native Magic window. This verifies the
manual-documented Y entry action in that state. It does not verify rune input,
spell casting, or Firestaff's desktop route. The screenshot, states, hashes,
log, and bounded SH-2 trace are documented in
[`nexus_magic_window_y_debug_20261029`](../../parity-evidence/verification/nexus_magic_window_y_debug_20261029/README.md).

The isolated Ymir ControlPad profile mapped `W/S/A/D` to Saturn D-pad
up/down/left/right, `J` to A, `O` to Z, and `F` to Start. In a fresh profile
with an empty BUP, F opened the title menu and S selected `CONTINUE`; a Right
shoulder event (keyboard R in that profile) did not change the menu selection.
Pressing J left the selected Continue row unchanged; no save-list transition
was observed in this empty-BUP profile. In the retail dungeon view, W moved forward, A turned left, D turned right, and F displayed
the game's `PAUSE` overlay. O entered the game's hand-cursor mode; W moved the
cursor upward in that mode. The captures show real game output from the retail
media, not generated or synthetic game state.

The ControlPad profile's desktop click did not produce a separately
attributable game action. A separate fresh profile configured Ymir port 1 as
`ShuttleMouse`: after entering mouse-capture mode, a mouse-button event was
followed by the retail title leaving its menu for the intro presentation. The
ShuttleMouse BUP remained blank. This limited title-flow result does not prove
pointer-coordinate targeting, in-dungeon mouse actions, or Firestaff mouse
behavior. Attack, inventory, spell, champion-selection, and other
non-movement button semantics remain unverified by these captures.

A separate authentic same-session Ymir `--debug` trace configured Port 1 as
`ShuttleMouse` and drove keyboard bindings W, D, J, K and L. The raw 259-row
SMPC trace records Y `-30`, X `+30`, and left/middle/right button reports,
with five consecutive polls for each held input and no dropped trace entries.
This confirms Ymir generated the corresponding Saturn peripheral report
fields. It does not confirm that Nexus consumes them as pointer movement or
gameplay actions, or that a physical desktop mouse is delivered through SDL.
See the [raw trace and its source hashes](../../parity-evidence/verification/nexus-shuttle-mouse-keyboard-trace-20261025/README.md).

A later fresh-profile capture retained the actual orange Nexus hand cursor and
measured its movement after `O` (Saturn Z) and D-pad input. `W/S/A/D` moved it
up/down/left/right, and `W+A` moved it diagonally. The approximate per-press
displacements and authentic screenshots are recorded in
[`nexus-v1-hand-pointer-debug-20261025`](../../parity-evidence/verification/nexus-v1-hand-pointer-debug-20261025/README.md).
The capture used Ymir fast-forward, so its host-time movement interval does
not establish a normal-speed repeat rate. It does not establish mouse
coordinates or button-to-action mapping.

A separate controlled gameplay-state sequence mapped `K` to ControlPad B and
`J` to A. The `--debug` high-WRAM dumps show B queueing event 12
(`EV_INVENTORY`). A in that flow queues event 39 (`EV_RING_SELECT`) with
argument 8; the visible retail view changes to an equipment page labelled
`頭に装備` (“equip to head”). Context record 10 changes at `+0x122/+0x124`,
but the capture does not join that record to a champion or prove a persistent
item transfer. The screenshots, complete WRAM dumps, source hashes and event
trace are recorded in
[`nexus-v1-inventory-button-debug-20261025`](../../parity-evidence/verification/nexus-v1-inventory-button-debug-20261025/README.md).
Retail disassembly clarifies the boundary: event 12 validates and updates a
global UI selection list, while event 39 invokes a callback on the current UI
view to change pages. Neither handler writes a champion's equipment slots in
this capture, and the candidate champion slot pairs remain unchanged. Event 44
(`EV_INV_EQUIP`) is a separate retail slot-action route: its handler reads and
writes context slot pairs, stages a displaced pair through the held-item path,
and checks item compatibility. The live click-to-event route and the
context-to-champion mapping have not yet been captured. The button trace
therefore establishes menu navigation only; Firestaff inventory and equip
actions remain disabled until those runtime joins are verified.

## Firestaff title keyboard ingress

Firestaff maps F, Enter, keypad Enter, and Space to the Nexus startup Action while the
Nexus title is active, including both SDL key-event paths. F matches the
observed Ymir desktop binding for Saturn Start; Enter and Space are host
keyboard aliases. At the ready title prompt, Action opens an internal
retail-menu state with New Game selected. Up/Down arrows and W/S navigate the
three choices. The English retail capture verifies Down from New Game to
Continue and Up back to New Game with a pixel-identical final screenshot. The
title-menu state is kept separate from Firestaff's generic save/champion menu,
and the shared Firestaff save mask is not treated as Saturn BKR availability.
This input increment did not itself render the selected retail menu. Later
capture-backed work added source-bound foreground sprites for English
New Game/Continue and Japanese New Game/Continue/Configuration; full-screen
composition and production destinations remain blocked. Mouse targeting also
remains unverified. See
the [vertical navigation capture receipt](../../parity-evidence/verification/nexus_menu_vertical_navigation_20261027/README.md).

## Retail manual control model

The Japanese retail manual's controller table (printed page 4) documents the
input model independently of the Ymir experiments: D-pad directions move or
turn in 3D mode and move the hand pointer in eight directions; L/R change the
leader; Start pauses; A attacks in movement mode and inspects, searches, uses,
or picks up in hand-pointer mode; B opens inventory; Y opens the magic window;
Z toggles the hand pointer; and C stores a held item in the backpack. In
hand-pointer mode, Y also moves the pointer to an item or switch. The manual's
inventory instructions (printed page 19) describe moving items between hand,
champion slots, and backpack with the hand pointer. See the
[Japanese retail manual, control table](https://api.regvault.org/api/v1/game/saturn/d83623212c7fd61623377cc9074bf3ea/manual#page=4)
and [inventory instructions](https://api.regvault.org/api/v1/game/saturn/d83623212c7fd61623377cc9074bf3ea/manual#page=19).

## A-button attack remains unbound

The manual documents A as an attack in movement mode, but the authentic retail
input-to-combat route is still unknown. In a Ymir 0.4.1 `--debug` probe, the
Japanese retail ControlPad profile mapped J to A and loaded the same
hash-verified gameplay savestate for the no-input and A-input runs. The
high-WRAM comparison showed queue count zero in both captures. The read cursor
advanced from 0 to 1 and a stale queue-storage word changed from event 56
(`EV_SAVELOAD`) to event 29 (`EV_DYNAMIC`), but a zero-count queue makes those
records insufficient to identify a live event or attribute it to A. Context
10's candidate item pairs matched the timed no-input control, and the captured
view had no visible enemy; this probe does not establish an attack effect.
Screenshots and source hashes are in
[`nexus-a-button-debug-20261025`](../../parity-evidence/verification/nexus-a-button-debug-20261025/README.md);
raw WRAM is kept outside Git on the external disk.

Static analysis of the authentic `DM.BIN` confirms combat cases at
`0x0197FC` and a case-0 branch to the champion-attack routine at `0x01986A`.
The call setup begins earlier at `0x0197DE`; the disassembly report had
previously mislabeled that address as the switch entry. Direct SH-2 literal
and pointer scans find no input-to-combat reference, and the event-name table
has no `EV_ATTACK` entry. These scans cannot exclude indirect dispatch. Do not
route A to the host combat model until a live-enemy Ymir trace joins controller
input, the retail dispatcher, and the resulting enemy/party state changes.

A Ymir `--debug` run on the authentic Japanese retail disc independently
confirmed L/R leader changes: the configured L input selected the fourth
party member and R returned to the first. The before/after game captures are
in [`nexus-leader-cycle-debug-20261025`](../../parity-evidence/verification/nexus-leader-cycle-debug-20261025/README.md).
Firestaff routes its existing Tab “cycle champion” input through the loaded
Nexus party order, matching the manual's leader-change control. The captures
establish the retail behavior. A later four-state WorkRAM comparison
and SH-2 write trace identify the live leader field at `0x0608009c`.
See `nexus_sh2_startup_decompilation.md` for the selection-stage evidence.
The retail PLRD roster has no live/dead field, so Firestaff does not treat its
zero-initialized runtime `alive` member as proof that a selected champion is
dead. Leader cycling accepts a roster-backed party member with positive
current health, and skips members whose runtime health is zero. This keeps the
authentic start roster selectable without inventing liveness data.

These documented controls define the retail interaction contract. Firestaff
implements the Z mode toggle and logical pointer movement in the captured
viewport. Inventory/magic panels and pointer targets remain unimplemented;
they must use Nexus-owned data and proven hit regions rather than DM1 panels
or guessed coordinates.

## Firestaff keyboard routing

The Nexus host keeps W/S for forward/backward and uses A/D to turn left/right,
matching the authenticated Ymir ControlPad capture. Left/right arrow keys
remain available for strafing through the shared M11 action map; Q/E and
Home/End also turn. DM1 retains its own A/D strafe bindings. The Nexus-specific
A/D mapping is evidence-based: Ymir mapped those keys to the Saturn D-pad, and
the retail D-pad turns in movement mode.

The retail game tick accepts only the six basic movement commands
(forward/backward, turn left/right, and strafe left/right) against the
authenticated DGN grid. In the loaded dungeon, Z toggles a host hand-pointer
mode. W/A/S/D and the arrow keys move its logical position across the
authentic `NEXUS_HIT_FULL_GAME_SCREEN` rectangle parsed from `DM.BIN`;
simultaneous directions allow diagonal movement. Native Nexus presentation
uses the full 320×224 image. The indexed fallback clips the lower edge to
320×200. This lets the visible hand cursor move from the viewport over the
Nexus HUD. The W/A/S/D mapping matches the captured
retail profile's D-pad bindings. Mouse motion positions the hand pointer
directly across the same screen area.
The hand sprite is sourced from the hash-verified retail ITEM.IBS image 65 and
palette 6, joined against Ymir `--debug` VDP1 texture capture. Mouse movement
and the six keyboard movement commands remain available with pointer mode off.
The authentic `DM.BIN` movement-pad rectangle is also wired as a six-cell
desktop movement surface: the upper row maps to turn left, forward, and turn
right; the lower row maps to strafe left, backward, and strafe right. This
host mapping uses the retail rectangle but does not claim to reproduce the
unresolved callback's cell semantics. With the hand pointer active, a left
click or the host action key on the movement pad uses the same mapping.
Other regions remain inert. Firestaff keeps other A/B/C actions inert until
their retail consumers are traced. Retail Y is verified to open the Magic window, but Firestaff's Y
route remains inert until the window renderer and rune-input sequence are
joined to authentic Nexus data. Tab cycles to the next party leader and Shift+Tab cycles to the
previous party leader in Firestaff's desktop controls. The reverse direction
is a host keyboard convenience; it does not claim that the retail L/R events
or an identified guest RAM field have been reproduced. Item use, inventory,
spells, combat, sensors, doors, and level transitions remain fail-closed.

The retail scene regression cycles the leader in both directions after
recruitment. It checks that the viewport detects each change, renders the
updated HUD on the next tick, and preserves pixels outside the HUD.

In a loaded Nexus dungeon, Space toggles Firestaff's host pause when the
hand pointer is off. With the pointer active, the action key selects the
movement pad under it. A paused session can still be resumed with Space.
F maps to Saturn Start during gameplay and toggles pause in either pointer
mode. Holding F does not repeatedly toggle pause. Resuming preserves the
hand-pointer mode and its position.
Ymir evidence
records that retail Start displays the `PAUSE` overlay. A controlled Ymir
replay from that paused checkpoint pressed Start once more and returned to the
byte-identical New Game view, verifying retail resume. Pressing A while paused
did not change the captured image. The isolated internal BUP stayed empty, and
a complete SH-2 write trace over the BUP bus range recorded zero writes during
the New Game interval. These captures do not identify the save command or
prove that Start opens a save menu. Firestaff's host pause freezes the session
tick and host audio until Space is pressed again.

A separate Japanese retail Ymir debug capture entered pause at frame 1600
and resumed at frame 1700. The baseline and resumed screenshots were
byte-identical. The paused image differed only within the rectangle
from (248,192) to (392,226) in the 640x448 screenshot. The extra VDP1 scaled
sprite uses source address `0xf050 * 8` and CLUT address `0x3108 * 8`.
Its 612 packed bytes and 32-byte CLUT match `ITEM.IBS` offsets `0xbc58`
and `0xbc38` exactly. These are floor descriptor 4 and its palette.
Reconstructing the sprite with high-nibble-first texels, transparent index
zero and five-bit channels shifted left three matched all 4,896 screenshot
pixels in that rectangle against the baseline. The native compositor uses
the same source and placement. It preserves existing indexed frame colours
and declines to draw if the palette cannot represent the sprite exactly.
The native RGBA presentation composites the sprite directly after rendering
the dungeon and before the hand cursor. It leaves all other pixels unchanged.
The indexed presentation uses the same source when its viewport is admitted.
The retail-data regression compares both compositors at every pixel and checks
that a full indexed palette rejects the draw without changing the frame.

The source `ITEM.IBS` SHA-256 is
`f72b8a11f648fbbba7bf84e94582eb95127836ca519ae24491ebcfd15de8fcb4`.
The baseline and resumed PNG SHA-256 is
`8ede95f1fd777eda69ebcfc91d0268194e501f145306eb1fc2971ed0113a2274`.
The paused PNG SHA-256 is
`fa15f54928a6b8886c912cc9a9aed18ca5d52687e6750a3243892d130fde8c7d`.
The capture used Ymir `--debug --load-state 3 --capture-frames 1800`,
with `--capture-pad-input 0:a:2` and the Start schedule above.
Retail media and captures are retained outside Git.
See the [authentic Ymir input and BUP trace](../../../../firestaff-evidence/nexus/nexus_new_game_save_probe_20261029/README.md).

With either pointer mode, left-click within the authentic Nexus movement-pad
rectangle parsed from `DM.BIN` to send the corresponding desktop movement
command: the upper row maps to turn left, forward, and turn right; the lower
row maps to strafe left, backward, and strafe right. This host mapping uses a
retail rectangle but does not claim to reproduce Saturn ShuttleMouse or the
retail callback's unresolved cell semantics. Every Firestaff pointer-button
entry point uses that same rectangle and six-cell mapping; clicks elsewhere
do nothing. With pointer mode on, mouse motion moves the logical hand pointer
across the viewport and HUD. The host action key also activates the movement
pad under the pointer. Other clicks remain inert while the callback's
HUD-region action semantics are unresolved.

`scripts/analyze_nexus_mouse_event_crossrefs.py` inventories direct SH-2
`MOV.L @(disp,PC),Rn` references in the hash-verified retail `DM.BIN`. In the
hash-pinned Japanese retail image, none of the 60 event-name strings has a direct
literal-pointer reference. The image does reference the HUD hit-rectangle
subtable beginning at file offset `0x38040`, and `yam\\mouse.c` appears in a
separate source-path reference. The string scan alone cannot resolve indirect
tables or generated pointers. The callback trace below follows one path beyond
those string references, but it still does not bind individual hit regions to
game commands.

The analyzer now also verifies one retail registration and dispatch chain.
SH-2 instructions at `DM.BIN:0x16588` load a callback at runtime address
`0x060264a8`, a companion table at `0x0604850c`, and the hit rectangles at
`0x06048040` (`DM.BIN:0x38040`), then call the setup routine at
`0x06034ad0`. That routine stores the supplied callback pointer in a global
slot; the paired dispatcher checks its active flag and makes an indirect call
through that slot. A second verified path at `DM.BIN:0x164a8` reads fields at
object offsets 100 and 104. When the first field is 6, submode 0 queues numeric
event 13 and submode 2 queues numeric event 44 to `0x06024288`; submode 1 does
not queue either event. The retail event-name pointer table maps ID 13 to
`EV_EXIT_INV` and ID 44 to `EV_INV_EQUIP`. The event-44 dispatch target and
slot-pair access/write path are verified below, while its held-item UI effects
and Firestaff state mapping remain unverified. The
analyzer checks the branch targets, event values, queue target, and name
pointers against the hash-verified Japanese retail `DM.BIN`.

The same retail image contains an eight-entry action-rectangle table at file
offset `0x3850c`. Each 12-byte record stores `(x1, y1, x2, y2, event, slot)`;
the eight authentic records all use event 44 and slot arguments 0 through 7.
The SH-2 hit scanner at file offset `0x24ed6` compares pointer coordinates
against those bounds, reads the event and slot fields, and queues them to
`0x06024288`. This binds the rectangles to `EV_INV_EQUIP` with a slot argument.
The four comparisons include both endpoints. The native
`nexus_v1_saturn_mouse_hit_scan` reproduces the signed comparisons, source
order, 12-byte stride and nonpositive event terminator. The engine binds the
inventory table from hash-verified DM.BIN and exposes
`nexus_v1_hud_inventory_mouse_hit_test` for queries when the caller owns the
active inventory context. The query returns the source event and argument.
It does not dispatch an inventory action. The real-media test checks every
screen coordinate and the boundary overlaps against the eight retail rows.
The verified consumer at file offset `0x21c84` has special branches only for
event IDs 38, 39, 40, 49, 52, 56, and 57. IDs 13 and 44 branch at `0x21cce`
to the generic diagnostic at `0x21d98`, which resolves the event name and
emits `bad event data`. This rules out an inventory mutation in this queue
consumer; it does not rule out a separate consumer elsewhere in the retail
runtime.
The fallback calls `DM.BIN:0x141b4`, which bounds-checks the event ID and
indexes the authentic name-pointer table at runtime address `0x0604adc4`.
It returns a name string; it does not dispatch an event handler. The analyzer
now verifies this helper's instructions and table base in the pinned image.
The callback's event-44 producer, the event-17 producer behind a separate
global-slot gate, and the dispatcher share the same bounded queue: eight
12-byte records at runtime `0x060797b0`, count at `0x06079814`, and read cursor
at `0x06079810`; the dequeue helper is `0x060242d6`. Only the `count` records
starting at that cursor are live (the ring has eight slots); remaining storage
can retain stale event IDs. The later queue loop is not
necessarily the only consumer; event-action semantics must be followed from
each caller's event context.
An even-offset scan of the pinned image finds no raw `CMP/EQ #44,R0` opcode
candidate. The analyzer labels this as an opcode-pattern scan only: it cannot
distinguish data from code or exclude register comparisons, jump tables, or
indirect event dispatch.
An early main event dispatcher at file offset `0x260` uses a relative jump
table. The event-44 case reaches `0x8c0`, loads the slot argument from stack
offset 56, and calls the verified handler at runtime address `0x06036e58`.
That handler passes the context index through a resolver that uses base
`0x0607fba0` and stride `0x13c`. For ordinary slots 0–6, the helper accesses
two 16-bit words at `context + 0x110 + 4*slot`, stages and clears the source
pair, checks item metadata through the 40-byte records at `0x06064610`, and
writes the staged pair to the selected destination on the compatible path. The
old destination pair is staged through the same held-item helper, so the path
supports a source-to-hand and hand-to-slot transaction; whether that appears
as pickup, placement, or swap depends on the active UI state. Slot 7 uses a
separate path. The handler also updates context fields using masks `0x1000`
and `0x0200`. The checker verifies the SH-2 branch and helper-call sites,
table literals, pair reads, source clearing, destination writes and displaced
pair staging against the hash-pinned retail `DM.BIN`.

The first pair word is an item-definition ordinal; `0xffff` is the empty
marker. There is a partial fit with Firestaff's ITEM.IBS declaration indices,
but not a lossless mapping. The context index is not joined to a champion,
Firestaff's champion model has no field for the opaque second 16-bit word, and
the retail PLRD item pairs do not establish the inventory-panel layout. The
hash-pinned Japanese `RLOWFIX.BIN`
(`f2686bf3d6b971c5eaa613b2619b7e1bb7958a8045876296a83509f137be18b0`) contains
20 PLRD rows with ten item pairs each: 64 pairs have an item ordinal, 136 are
empty, and all 200 second words are zero. A read-only comparison of four
authentic Ymir captures found that context records 0–3 duplicate each other
and match PLRD row 2's first seven pairs, but differ at slot 7; empty context 4
matches four PLRD rows. These ambiguous matches do not establish a unique
context-to-champion mapping or the auxiliary word's meaning for live items.
The candidate relation and capture hashes are recorded in
[`nexus-v1-inventory-button-debug-20261025`](../../parity-evidence/verification/nexus-v1-inventory-button-debug-20261025/README.md).
The helper code stages the displaced pair through global UI state, but the
runtime-visible result still needs a controlled Ymir before/after capture.
The analyzer reproduces the DM.BIN instruction checks and PLRD pair summary.
This path is separate from the later `0x21c84` generic diagnostic loop.
The separate mouse-motion poller filters for event 46 before it calls the
hit-region scanner; it does not consume event 44 as a second pointer action.
Event 44 has a hash-verified source-side slot-pair path, but its runtime
held-item effects and Firestaff state mapping are not verified. Production
inventory and equipment clicks remain disabled until those joins are captured.

`nexus_v1_inventory_pair_transaction` models the ordinary-slot branch after
the staged pair has been obtained. It preserves the slot's second word on
clear and reports the native helper calls in execution order. The caller must
provide the metadata byte and slot mask and implement the helpers' resource
accounting and held-item effects. Slot 7 and UI context ownership remain outside
this model. The model is not connected to production clicks.

The focused test includes hypothetical swaps using observed retail values from
the Ymir `stat-bars-20261218` capture. The high- and low-WRAM SHA-256 hashes are
`8028c4bda7b150ee75212c7c11965029df1a89c411f498f7a354dfded748c44f`
and `b163c66f0768718cdfe54e85b87525523a2c30235eab1a4194910ea4ee7c20e3`.
The capture supplies item pairs and compatibility values. It does not record
the hypothetical swaps or establish a champion-to-context mapping.
Run `python3 scripts/verify_nexus_inventory_pair_capture.py <wram-hi.bin>
<wram-lo.bin> <native-library>` to check the native model against those
captured values. The library must export the pair transaction function.

`nexus_v1_inventory_slot_dirty_flags` projects the context flag writes in
the clear and write helpers. Nonempty slots set `0x0200`, and slot indices
0 and 1 also set `0x00100000`.
The empty sentinel leaves the flags unchanged. Resource accounting and
notification calls still require separate handling. Run
`python3 scripts/verify_nexus_slot_dirty_flags.py <DM.BIN> <native-library>`
to check the pinned instructions and native flag projection.

`nexus_v1_inventory_resource_counts_apply` projects the counter updates in
`06036f70` for the clear/write multipliers. It accepts the two metadata bytes
at `0604abc8 + 2*item`, handles categories 0–7 and preserves byte and
32-bit wrapping. Categories requiring external resource operations are
rejected without changing the counters. The caller still owns the notification
and resource operations, and no production inventory mapping is implied.
`scripts/verify_nexus_inventory_resource_counts_sh2.py` compares the native
updates with bounded execution of the retail helper using the pinned WRAM
metadata window. It accepts `<DM.BIN>`, `<wram-hi.bin>` and
`<native-library>`. The 512 comparisons cover both multipliers and all eight
supported categories. The notification call is stubbed, and the window does
not establish the valid item-table length.

`nexus_v1_inventory_slot_project` combines the ordinary-slot transaction with
the supported clear/write counter and flag updates. It leaves held-item and
redraw effects to the caller. Slots 0/1 with item 28 and slot 6 with item 161
require additional counter operations and are rejected when invoked. Unsupported
metadata also leaves the entire output unchanged.

`scripts/verify_nexus_inventory_pair_sh2.py` executes the bounded retail
handler instructions against the same captured pairs and compares the
result and helper order with the native model. It accepts `<DM.BIN>`,
`<wram-hi.bin>`, `<wram-lo.bin>` and `<native-library>`. The helper bodies
are stubbed. The 49 combinations are hypothetical and exclude slot 7,
resource accounting and actual mouse-event delivery.

The hash-pinned Japanese retail `DM.BIN` disassembly now traces this poller in
more detail. Relative mouse deltas update the cursor coordinates; a matched
`0x2e` descriptor row queues event 46, which is consumed before the current
coordinates are checked against the live hitbox records. The hitbox scan runs
only when the runtime hit-test pointer at `0x06035158` is nonzero; only then can
a matching record queue its own event and argument. Thus an event-44 action can
be downstream of the guarded event-46 hit test without event 44 being a second
mouse-poll event. The selected descriptor table depends on runtime state. A separate
259-row Ymir `--debug` SMPC trace records generated relative X/Y and all three
ShuttleMouse button fields, confirming report transport. It does not join a
specific report to calibrated guest cursor coordinates, a populated live
hitbox table, event-46 dispatch, or a visible gameplay action. The physical
`0x0400` trigger and live row selected for a click therefore remain unknown. See the [static trace and preserved
Ghidra logs](../../parity-evidence/verification/nexus-shuttle-mouse-event-path-20261029/README.md).

For a controlled Ymir run, save a baseline and post-action high-WRAM dump from
the same retail savestate with Debug > Dump all memory, then compare them with
`scripts/analyze_nexus_inventory_wram_pair.py`. The tool checks that both
`wram-hi.bin` inputs are exactly 1 MiB, prints the raw eight-record event queue,
and reports item-pair changes for an explicitly selected context range. For
example, use `--context-start 0 --context-count 11` to include the indices
observed in the existing captures. Its output is a byte-level delta only; it
does not identify a context as a champion or establish that a pointer click
caused a change. Keep each Ymir profile's dump directory separate so a stale
snapshot from another run cannot be mistaken for the post-action capture.

## Mouse and remaining input work

Nexus has startup pointer handling, full-game-screen mouse movement, keyboard
movement, and the authentic retail cursor sprite joined from the captured
viewport data and ITEM.IBS source.
The keyboard supports forward/backward movement, turning, strafing, party
leader cycling (Tab), pointer mode, and pointer movement. The mouse supports
the six-cell desktop movement pad and direct pointer positioning across the
game screen. Holding the primary mouse button over the movement pad repeats
the same host movement command at the keyboard movement cadence. Releasing
the button, leaving the pad, losing mouse focus or pausing stops repetition.
Inventory, attack, spell, and item-use
clicks remain inert until their retail callback consumers are established.
The existing logical click-route helpers require pre-resolved targets and do
not establish how viewport pixels map to Nexus actions. The orange retail
cursor and D-pad movement are captured, while desktop mouse movement in
Firestaff is a host control behavior rather than a claim about Saturn
ShuttleMouse.

Next work must identify the retail context-to-champion relationship and the
opaque item-pair auxiliary word, then trace whether the event-39 selection
commits a retail inventory mutation and how the relevant item maps to the
authentic Nexus champion/inventory model. Bind pointer actions only after
those joins are proven. Keep unsupported actions inert. The attempted
ShuttleMouse click and its unmatched WRAM snapshots are preserved in
[`parity-evidence/verification/nexus-keyboard-mouse-retail-input-20261025/`](../../parity-evidence/verification/nexus-keyboard-mouse-retail-input-20261025/README.md);
they do not prove an action.

A later isolated Ymir probe used the authentic slot-1 state with ControlPad on
port 1 and ShuttleMouse on port 2. XTEST core-pointer motion and the ShuttleMouse
port's relative arrow-key bindings produced no visible movement of a clearly
identifiable retail hand pointer in the Xvfb captures. The setup and captures
are recorded in [`nexus-shuttle-mouse-xvfb-20261025`](../../parity-evidence/verification/nexus-shuttle-mouse-xvfb-20261025/README.md).
The XTEST result was explained by a Ymir 0.4.1 frontend gap: SDL global mouse
ID `0` entered relative-capture mode and returned before Ymir mapped its motion
or buttons to the emulated ShuttleMouse. Ymir PR
[#963](https://github.com/ymir-emu/Ymir/pull/963) was built and run under
`--debug` on the authentic Nexus disc. In a supplemental devlog run using the
same hash-verified state and peripheral setup, SDL global mouse ID 0 motion and
button edges passed with `imguiCapture=false` and produced nonzero Shuttle
Mouse frame input. This confirms delivery to Ymir's peripheral layer; it does
not establish a retail action. In the separate paired-dump trial, neither
absolute nor relative host motion visibly moved the retail cursor/selection,
one occupied-icon click left the screen unchanged, and before/after WRAM dumps
show no event 44, live queue change, or item-pair deltas across contexts 0–15.
The full setup and hash-verified captures are recorded in
[`nexus-shuttle-mouse-ymir-pr963-input-routing-20261025`](../../parity-evidence/verification/nexus-shuttle-mouse-ymir-pr963-input-routing-20261025/README.md).
This rules out a missing Ymir peripheral report for the supplemental input
trace, but it does not show that the retail event-44 handler rejected a
correctly targeted click because the cursor never moved visibly. Firestaff's
desktop pointer actions still need to follow proven Nexus state changes before
enabling equipment or other actions.

A separate port-2 trial investigated the earlier Xvfb probe, which showed no
identifiable hand-pointer movement because
Ymir's frontend did not route SDL global mouse ID `0` to the emulated
ShuttleMouse. Ymir PR [#963](https://github.com/ymir-emu/Ymir/pull/963) now
builds successfully and passed an isolated `--debug` runtime probe with the
authentic Japanese retail disc and hash-verified Saturn IPL. Ymir visibly
bound global mouse ID `0` to ShuttleMouse port 2 while a ControlPad was on port
1, confirming the host-to-peripheral connection. The new game-view captures
do not establish reliable retail pointer movement or a mouse action, so Nexus
ShuttleMouse gameplay semantics and Firestaff mouse-action parity remain
unverified. Build limitations and captures are recorded in
[`nexus-shuttle-mouse-ymir-pr963-20261025`](../../parity-evidence/verification/nexus-shuttle-mouse-ymir-pr963-20261025/README.md).
Firestaff's desktop mouse actions still need to follow proven Nexus state
changes before enabling equipment or other pointer actions.

## Retail event queue

The retail SH2 routines at `0x06024288` and `0x060242d6` enqueue and
dequeue three-word records. The eight slots start at `0x060797b0`, with
the read cursor at `0x06079810` and count at `0x06079814`. Enqueue rejects
a full queue, and dequeue can discard a record when the output pointer is
null. Both advance through the ring using modulo eight.

The native game state owns a zero-initialized queue with the same record
ordering and bounded operations. The native API rejects invalid cursors and
counts. Dispatch remains unbound until the retail consumer and its state
transitions have been verified.

An authenticated retail Ymir debug run with a ControlPad recorded events
46, 18, 19 and 32. The replay script checks the queue addresses, record words,
count writes, cursor advances and reset against the captured trace. Run
`python3 scripts/verify_nexus_saturn_event_queue.py <capture-directory>` to
compare the native implementation. The capture is retained outside the
repository on the external evidence disk. It establishes pad input and queue
behavior and leaves mouse action semantics unverified.

The early dispatcher at `DM.BIN:0x286` resolves IDs 2–60 through a signed
16-bit relative table at `0x2b4`, based at `0x29e`. The native
`nexus_v1_saturn_event_route` checks the dispatch instructions and resolves
a case offset from an authenticated image. It does not execute the case.
A second Ymir debug capture recorded the actual table reads for IDs 18, 19
and 32. The reads identify targets `0x890`, `0x868` and `0x822`,
respectively. The source and trace can be checked with
`python3 scripts/verify_nexus_saturn_event_dispatch.py <DM.BIN> <capture-directory>`.
The capture is retained on the external evidence disk. Target behavior and
native state transitions require further verification.

## Pad-controlled cursor movement

The retail mouse callback also supports a pad-controlled cursor path.
At `0x06034f9a` it selects one of 16 two-word direction vectors from the
DM.BIN table at file offset `0x3877c`. The runtime helper at
`0x060873b0` multiplies signed 16.16 values and returns bits 16–47 of the
product. The callback adds each result to the cursor and calls the bounds
routine at `0x06034e74`. The horizontal clamp sets a flag when X crosses
a bound. Vertical clipping leaves that flag clear.

The engine binds the direction table from the same hash-verified DM.BIN used
for HUD geometry. `nexus_v1_hud_cursor_step` applies the retail arithmetic
with caller-supplied direction, scalar and bounds. Input mode selection,
physical mouse routing and action dispatch remain unbound. The API does not
move the cursor automatically.

A Ymir debug capture of right, down and left input records 90 updates. The
verifier checks the runtime vector table and multiply helper, then compares
every native update with the recorded stores. Run
`python3 scripts/verify_nexus_saturn_cursor.py <DM.BIN> <capture-directory>`.
The capture is retained on the external evidence disk.

The M11 hand-pointer keyboard route now uses the bound direction vectors and
the observed normal scalar of two pixels. It retains fractional coordinates
between steps and resets them when desktop pointer input supplies an absolute
position. The initial center uses the retail 160,112 coordinates when they
are inside the host surface. Native presentation maps window input directly
to the 320×224 image. Pointer travel uses the observed gameplay cursor
bounds of 0,0 through 313,219, including the upper HUD. The indexed fallback
remains 320×200. The host uses its existing keyboard repeat schedule.
Desktop mouse motion also shows the source-bound cursor during gameplay when
keyboard pointer mode is off. Moving the mouse leaves keyboard movement mode
unchanged. Startup menus retain their own pointer handling.
Other runtime modes may use different cursor bounds. Pointer actions remain gated.

## Ymir scheduled mouse port verification

The Yeager Ymir fork at commit `7379e37` adds
`--capture-mouse-port 1|2` to select the Saturn port for scheduled
`--capture-mouse-input` reports. Port 1 remains the default. Scheduled
reports are isolated from the frontend's physical input updates during
the synchronous capture interval.

Two debug runs from the same authentic Nexus save state scheduled
`5:40:0:left:3` on each port. Each complete SMPC trace reports X=40
once and the left button for three frames. A third run on port 2
scheduled `5:-15:7:right:2` and recorded the signed movement and right
button. The traces establish delivery to the emulated peripheral.
They do not establish that Nexus consumed the reports as menu actions.

The evidence is retained in `nexus/ymir_mouse_ports_20261218` on the
external evidence disk. Run
`python3 scripts/verify_nexus_ymir_mouse_ports.py <capture-directory>`
to check the reports and trace completeness.

## Retail mouse cursor arithmetic

The class-2 branch of `FUN_06034f1c` checks the packet's first byte for
`0x20`, sign-extends bytes 3 and 4, shifts each by 16, and adds them to
the cursor coordinates. It then calls `FUN_06034e74` to clamp the result.
The native mouse-step helper accepts signed deltas after packet validation
and uses the same bounds handling as the pad path. Its binding checks the
relevant retail instructions.

The Ymir port captures provide two real peripheral-report deltas for an
arithmetic comparison. Run
`python3 scripts/verify_nexus_saturn_cursor_mouse.py <DM.BIN> <capture-directory>`.
The comparison checks the conditional arithmetic using those values. It
does not establish the game packet's byte mapping or prove that Nexus selected
the mouse branch. A paired run from a pad-initialized gameplay state
continued executing the pad branch even with a Shuttle Mouse configured.

## Native viewport party admission

Retail PLRD records supply statistics and roster availability without a runtime
liveness flag. The startup selection can recruit these records while their
`alive` fields remain zero. Native viewport presentation now validates the
party indices and their backing roster records independently of that flag.
It also rejects duplicate members and invalid leader slots. Recruiting the
first party member initializes the leader slot, and removing the last member
clears it. Runtime liveness remains unknown until a source-backed runtime state supplies it.


## Ymir mouse hotplug

Yeager Ymir commit `7d81a4e` adds `--capture-mouse-connect-frame`.
The original peripheral type is restored after the debug capture. A paired
90-frame retail gameplay test produced the scheduled mouse reports, while all
89 observed cursor stores remained on the pad path and matched the baseline.
This checkpoint does not establish game-side mouse consumption.

Run `python3 scripts/verify_nexus_ymir_mouse_hotplug.py <capture-directory>`
against `nexus/ymir_hotplug_20261218` on the external evidence disk.

### Continuous travel diagnostics

The mechanics state records the last continuous travel result as unavailable,
collision, event-blocked or moved. Event-blocked results include the candidate
cell and its projected square type. With `--debug`, a newly blocked destination
is reported once until the result or destination changes. Special-square
events remain unimplemented for the retail movement owner.

The retail LEV01 regression compares all four movement commands at a fractional
heading. It also checks the event guard using authenticated collision geometry
with a test-only projected square type.
## Gameplay camera pitch

In a source-bound Nexus dungeon, hold Shift with W, S, Up, Down, or keypad
8 and 2 to look up or down. Releasing the keys returns the camera to its
resting angle. Pointer mode retains its directional controls.

The desktop camera advances on a 60 Hz video clock. The retail Saturn
controls use Z with up or down. The pitch changes by `0x80` per frame and
stops at `-0x1000` or `0x1000`. The camera origin's vertical adjustment is
eight times the signed pitch change.

`nexus_cold_game_view` compares camera state and displayed pixels against
retail Ymir captures. Set `FIRESTAFF_NEXUS_COLD_GAME_VIEW_CAPTURE_ROOT` to
the directory containing the four `ymir-cold-pitch-*-20261219` profiles,
alongside the cold-game dump and retail directory variables. The test skips
when its capture inputs are unavailable.

## Gameplay dash

Double-press forward within 14 video frames to enable dash. Double-press
backward within the same interval to disable it. Keyboard repeats do not
count as presses. The retail movement scale doubles from `0x400` to
`0x800`. The HUD icon is decoded from authenticated MENU.BPK entry 68
and uploaded to the NBG0 bitmap at the observed Saturn location.

The `nexus_cold_game_dash` test compares native poses and displayed pixels
with pinned Ymir captures at 30 and 60 frames. It uses the same capture
root as `nexus_cold_game_view` and skips when the evidence is absent.

## Double-tap turns and movement saves

Double-press the same turn direction within 14 video frames to finish
turning to the next quadrant. The turn continues after release. The
`nexus_cold_game_fast_turn` test checks the intermediate pose, displayed
pixels and released endpoint against pinned Ymir captures.

Native movement saves at world format version 5 preserve dash and the
remaining quarter-turn angle. Versions 1 through 4 remain readable with
dash and the quarter-turn inactive. Pending input is discarded on resume,
and saves with a queued quarter-turn request are rejected.

## Runtime event dispatch evidence

The event dispatcher verifier accepts an optional `--runtime-wram` high WRAM dump and `--expected-events` sequence. A December 19 retail capture matched the dispatch table and eight-byte prefixes for all 59 targets. Its three observed table reads correspond to events 29, 12 and 13. The dump reflects memory at capture end and does not establish execution or gameplay semantics for all targets.

Run `python3 scripts/verify_nexus_saturn_event_dispatch.py DM.BIN TRACE_DIRECTORY --runtime-wram TRACE_DIRECTORY/wram-hi.bin --expected-events 29,12,13` with the matching Ymir capture. The evidence is stored separately from the source tree.

## Camera release

A paired Ymir capture held Z and Up or Down for 20 frames and then released
both buttons. The camera was one 0x80 step from neutral at capture frame 40
and neutral by frame 50. The `nexus_cold_game_pitch_release` regression
compares camera angles and origin against six hash-pinned high-WRAM snapshots.

Set `FIRESTAFF_NEXUS_PITCH_RELEASE_CAPTURE_ROOT` to the external capture
directory and provide the usual cold-game dump and retail directory variables.
The test also compares four displayed frames pixel for pixel. Up and Down
at frames 40 and 50 match exactly. The renderer retains the previous grid
projection's minimum camera depth as the next frame's bucket origin.
Repeated renders of the same video edge retain the selected origin.

The cold-game launcher test can export a VDP1 scanline for diagnosis. Set
`FIRESTAFF_NEXUS_COLD_LAUNCH_RASTER_ROW` to the row and
`FIRESTAFF_NEXUS_COLD_LAUNCH_RASTER_ROW_OUT` to an output CSV path.
The accompanying `.commands` file records ordered native face corners for
the empty-party cold scene. Use
`scripts/analyze_nexus_cold_raster_row.py ROW.csv Ymir-trace.csv --frame N --x X`
to find ordered corner matches in a captured Ymir frame.

For the former Up frame-40 discrepancy, native owners 36 and 38 match the
ordered corners of Ymir frame-38 commands 40 and 44 respectively. Using
the preceding grid depth resolves the ordering difference.

The scanline export also records bucket, submission pass, camera depths and
the native camera matrix. The following diagnostic compares the face order
with a Ymir command trace and evaluates the bucket calculation using a
captured near depth.

```sh
python3 scripts/analyze_nexus_cold_raster_row.py ROW.csv Ymir-trace.csv \
  --frame 38 --compare-order --ymir-wram WRAM-hi.bin
```

In the archived Up capture, 143 native faces match unique ordered Ymir
corners. The native order has 18 inversions. Using the matching Ymir near
depth of -453259 removes all 18 in the diagnostic. The runtime derives
subsequent origins and shifts from the selected depths of submitted scene
faces, using the same face flags as the bucket calculation. SH-2
`060899c6..060899f0` derives the shift from the preceding bounds and the
captured base value at `0x060970d8`. The initial state comes from the
installed scene. Movement regressions compare the current shift, origin and
next bounds against Ymir.

The fast-right capture reaches shift 11. Keeping the initial shift of 10
changes 327 native pixels in its displayed frame. The adaptive shift matches
the captured frame. Video edges advance depth state even when movement is
blocked and the camera remains stationary.

The SH-2 write trace can be checked independently with
`python3 scripts/verify_nexus_ymir_depth_shift.py CAPTURE_DIRECTORY`.
The pinned capture contains the complete bounded write trace, its bundle
receipt and the high-WRAM snapshot. Five frames verify the shift calculation.

The six movement screenshot regressions also match all 286,720 displayed
pixels each for forward, backward, both turns and both strafes. The viewport
depth step leaves its state unchanged when a selector or vertical step is
invalid, as checked by `nexus_v1_viewport_depth_step`.

The archived inputs are checked by `nexus_cold_raster_order`. Set
`FIRESTAFF_NEXUS_RASTER_ORDER_EVIDENCE` to the raster-order evidence
directory and `FIRESTAFF_NEXUS_PITCH_RELEASE_CAPTURE_ROOT` to the
pitch-release evidence directory. The command trace and WRAM come from
separate captures of the same input sequence. Their matching frame geometry
and depth are checked by the diagnostic.

The hand pointer owns directional input while active. Opening it during a
camera tilt still allows the pitch to return to neutral on video edges.
The optional `tests/test_nexus_v1_runtime_pitch_pointer.sh` regression uses
Xvfb and xdotool to send physical keyboard events to the debug retail scene.
It requires the same capture variables as the runtime camera input test and
checks the pitch at both pointer toggles. It also sends F twice with the
hand pointer active and checks both accepted pause actions.

`tests/test_nexus_v1_runtime_mouse_hold.sh` exercises a physical primary-button
hold on the movement pad and checks that repeats stop after release. With
`--debug`, accepted held actions emit `pointer-hold` receipts at the mapped
source coordinates. The test uses an isolated Xvfb display and the same retail
capture variables as the camera input test.
The unavailable native event-stream notice is emitted once per launch, which
keeps long Nexus debug sessions from repeatedly logging the same limitation.
