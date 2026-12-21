# Nexus magic evidence and implementation status

**Updated:** 2026-12-21

This is a short entry point to the current Nexus magic evidence. Older text
that described a DM1 rune grid, spell list, cost formula, flask recipes,
champion mana pools, or effects as Nexus behavior has been withdrawn. Shared
Firestaff UI declarations and diagnostic C code do not prove retail semantics.

## Verified retail facts

- The Japanese retail `DM.BIN` has 32 big-endian halfwords at offset `0x38368`
  matching bytes in `src/nexus/nexus_v1_magic.c`. The match establishes bytes,
  not the complete table meaning or any cast effect.
- Follow-up static analysis places `FUN_0603a472` on a four-index ITEM.IBS
  action-eligibility path. Its helper reads champion-row `+0x18` as one input
  to an eligibility threshold, while related selectors update a distinct
  `+0x35..+0x38` state block. Available caller and capture evidence does not
  connect that path to the Magic composer at `+0x3d/+0x3e` or to casting. Do
  not interpret its four indices as the composer's four rune entries.
- The BKR receipt exposes byte `+0x09` as `champion_byte_09_runtime_35`.
  `champion_rune_sequence_cursor` remains as a deprecated source-compatibility
  alias only; its domain meaning is unresolved.
- The Japanese retail manual documents Control Pad Y opening the Magic window;
  an authentic Ymir `--debug` capture verifies that entry action from the
  retained gameplay checkpoint.
- Authentic paired-input captures and decompilation confirm the retail
  composer stores its cursor at champion row `+0x3d` and its four action slots
  at `+0x3e..+0x41`, using `0xDA + 6*cursor + action`. All six cursor-0
  numeric choices and costs (1–6 mana) have been captured; their rune names
  and the Nexus menu's underlying coordinate-to-index table remain unidentified.
  Paired input captures establish the observed direction-to-index mapping. A
  four-action sequence fills the composer buffer. Later captures verify the
  submit event, record lookup and several bounded cast branches.

See [`nexus_spells.md`](nexus_spells.md) for evidence hashes, capture details,
and the bounded interpretation.

## Runtime status

Firestaff production links `nexus_v1_magic_runtime_noop.c`. Spell lookup,
mana-cost, cast, and damage APIs fail closed. The desktop route does not yet
open or render the retail Magic window. The source-bound
`nexus_v1_magic_composer_append` helper implements the confirmed slot writes
after a successful mana update. It retains cursor 3 after the fourth entry.
The companion `nexus_v1_magic_composer_apply` implements the cost and resource
updates from SH-2 functions 0602d144 and 0602d1ec using the supplied retail
DM.BIN. It reads the signed cost and mode-dependent weight tables, applies the
row-condition adjustment, and updates mana and the resource flags when the
bypass is clear. The caller supplies the relevant row and global state.
The source-derived `nexus_v1_magic_composer_undo` models command 7, including
the fourth-slot cursor convention, refund, and row flags. Its UI position
update remains caller-owned. Paired Ymir captures confirm the single-entry, two-entry and
full-buffer undo results and the refund writes. The helpers have no production
UI route or cast dispatch. Retail record lookup, skill checks, target search
and selected effects are covered by the captures below. Full effect execution
and save-file changes remain unverified.

Set `FIRESTAFF_NEXUS_MAGIC_COMPOSER_EVIDENCE` to the directory containing the
hash-pinned Ymir action archives. Set `FIRESTAFF_NEXUS_MAGIC_COMPOSER_DM` to
the hash-verified Japanese retail DM.BIN and run
`nexus_magic_composer_capture` with CTest. The test compares all six first
actions, mana deductions, and the four-entry buffer against Ymir. The captured
frame-end resource flags have already been cleared, so the flag update is
checked against the retail instruction literal. The test also checks that
source-derived undo reverses the captured full sequence.
Set `FIRESTAFF_NEXUS_MAGIC_UNDO_EVIDENCE` to the undo capture directory
and run `nexus_magic_undo_capture` to compare the three observed refunds
and slot clears against Ymir.

The logical direction helper maps the eight observed directions to menu
indices 0 through 7. A 64-run Ymir matrix checks each ordered pair of
directions. The helper does not implement repeat timing or mouse hit testing.
Set `FIRESTAFF_NEXUS_MAGIC_DIRECTION_EVIDENCE` to the direction capture
directory and run `nexus_magic_direction_capture`.

Left clears an occupied composer without refunding mana. The separate
`nexus_v1_magic_composer_clear` helper covers that observed case. The
empty-composer route restores the supplied saved sequence and charges the
aggregate cost. Set
`FIRESTAFF_NEXUS_MAGIC_CLEAR_EVIDENCE` to the clear capture directory and
run `nexus_magic_clear_capture` with the retail DM.BIN variable above.

The source-bound `nexus_v1_magic_composer_select` dispatches the six
entries, occupied-buffer clear and undo from the observed ring indices.
Empty-buffer Left restores the supplied sequence. The clear operation
preserves the prior entries at row +0x12c for that route. The helper does not publish the menu or dispatch a spell.

Set `FIRESTAFF_NEXUS_MAGIC_RESTORE_EVIDENCE` to the restore capture
directory and run `nexus_magic_restore_capture`. Seven Ymir runs confirm
the saved bytes and aggregate debit. The resource flag uses the 16-bit
literal at 0602d304, and the callback adds its separate 0x00400000 flag.
The insufficient-mana boundary is source-derived and remains without a
confirmed Ymir execution of that branch.

Keep the diagnostic source-study file out of gameplay. Do not substitute DM1
tables or synthetic item/spell data for missing retail joins.

## Selected source surfaces

The six Japanese retail selections are bound to MENU.BPK PRS3 entries
107–112 by paired Ymir VDP1 command 88 and VRAM captures. The
`nexus_v1_magic_surface_decode` helper validates the retail package identity
and decodes the corresponding 16×14 indexed source into caller-owned memory.
It leaves the output unchanged on failure. The captured sprite has a
VDP1 color-bank selection and VDP2 CRAM. The decode helper supplies no
palette, placement or ordering.

Set `FIRESTAFF_NEXUS_MAGIC_MENU_BPK` to the Japanese retail MENU.BPK and
`FIRESTAFF_NEXUS_MAGIC_SURFACE_EVIDENCE` to the directory containing the
six capture archives, then run `nexus_magic_surface_capture`. The test
checks archive identities, composer values, command source addresses and
decoded bytes against the corresponding VDP1 VRAM ranges. The evidence
receipt is `nexus-menu-action-surface-bindings-20261029.md` on the evidence
disk. English and French surface bindings remain unverified.


The companion `nexus_v1_magic_surface_rasterize` verifies the decoded
source against the command's VRAM span and rasterizes the observed zoom-point-5
scaled sprite into native VDP1 words. The caller supplies the command and
verified clipping state. The same six captures check every written word
against Ymir's framebuffer. The test also rejects a modified VRAM span
without changing the destination. This path does not publish the live menu
or compose VDP2 colors.

The companion palette join compares the nontransparent indices used by each
selected surface with the source PALT words and same-state VDP2 CRAM. It
requires the captured type-6, zero-offset register profile. Unused entries
remain zero. The six-capture test checks the joined words and rejects a
modified CRAM entry. VDP2 priority and color calculation remain separate.

The host pointer helper `nexus_v1_magic_ring_hit` uses the eight observed
sprite centers in 320×224 display coordinates. It chooses the unique nearest
center within eight pixels and rejects ties. The radius is a host input policy.
The helper does not open the window or dispatch a selection.

## Ring composition

While a spell slot is selected, the eight visible ring sprites bind to
MENU.BPK entries 107–112, 125 and 99 in clockwise order. The latter two
are the observed unselected control artwork. Selecting a control can change
the menu page and its artwork. The ring raster helper accepts each actual
VDP1 command and verifies its VRAM source against the corresponding entry.
The capture test replays commands 79–85 and 88 in order for six selections
and compares all resulting owned VDP1 words with the captured framebuffer.
The caller still owns live command publication and VDP2 composition.
The ring palette helper also checks PALT against CRAM for the two unselected
control surfaces. The capture test verifies all eight joins and rejects
altered CRAM words for each slot.

The source-bound `nexus_v1_magic_ring_compose` builds the observed ring
from the retail sprites and captured command geometry for selections 0–5.
It preserves the caller's existing VDP1 words outside the ring. Output and
scratch must be distinct. The test compares the result with replay of the
actual captured commands. The caller still owns the active page, ordering
relative to other draws, VDP2 composition and presentation.

The capture test also composites the source ring over the captured VDP1
framebuffer and compares the resulting VDP2 scene with the captured
framebuffer's composition. This checks integration with the existing VDP2
compositor for the six captured states. Other scene pixels still come from
the capture. The ring path uses caller-owned scratch for its intermediate
draws.

## Gameplay entry

A paired Japanese retail Ymir capture from a gameplay checkpoint records
an active-low Y press (pad bit 0x20). The control has no queue writes.
The Y run queues (21, 0, 0) at frame 5, and the dispatcher reads the
corresponding table entry at frame 6. The authenticated DM.BIN names
event 21 `EV_GO_SPELL` and resolves it to file offset 0x75e.

`nexus_v1_saturn_magic_open` queues that event on a Y press edge. The
caller must establish the gameplay context. This helper does not yet
execute the retail handler or publish the Magic window.

Set `FIRESTAFF_NEXUS_MAGIC_ENTRY_EVIDENCE` to the capture directory and
`FIRESTAFF_NEXUS_MAGIC_COMPOSER_DM` to the Japanese retail DM.BIN.
The `nexus_magic_entry_capture` test authenticates both inputs and
checks the pad, queue, dispatch and C helper against the captured values.
The private evidence receipt is `nexus-magic-entry-20261220` on the
evidence disk.

The dispatcher case at DM.BIN offset 0x75e tests the enable word at
0x06080090 and the active long at 0x06079ae8. Ghidra analysis of
`FUN_060100fa` identifies calls to 0x0602a106 for entry and
0x0602a1cc for exit. The caller updates bit 7 of the context flags after
the handler returns. The paired RAM captures show enable 2 and active
changing from 0 to 1 after the Y press. The dispatch helper resolves the
requested action. The handlers and context flag updates remain separate.

A second capture presses Y twice. Writes to 0x06079ae8 originate in
0x0602a106 and 0x0602a1cc, changing the active value to 1 and then 0.
The test checks both handler writes and their frame numbers.

The window-state helper projects the five observed global fields for
mode, flags, saved mode, object address and active state. A wider Ymir
write trace checks the final value of each field for entry and exit.
The caller supplies the entry object and auxiliary exit flag. Other
handler calls, object mutations and context flag updates remain separate.

`nexus_v1_saturn_magic_window_apply_ram` reads the enable word and window
globals directly from a verified 1 MiB high-WRAM image. It commits the five
observed global writes only after the event is accepted. The caller supplies
the entry handler's object address and owns the separate context flag update.
The capture test compares both transitions with the SH-2 trace and checks
that every other byte in the image remains unchanged. This bridge does not
open the desktop window or execute the entry handler.

`nexus_v1_saturn_magic_dispatch_ram` additionally applies the dispatcher’s
bit-7 update at the verified R8 context address plus three. The retail
instructions set the bit after entry and clear it after exit. On entry,
the helper also installs callback `0x0602a0f4` at object offset `0x60`
and clears bit 4 of the object's first long. The capture test checks the
corresponding retail instructions and obtains R8 from the Ymir register
trace. Allocation, callback execution and exit-side object handling remain
caller-owned.

The installed callback at `0602a0f4` calls `06024288` with event 21,
arguments 1 and 0, then returns 1. `nexus_v1_saturn_magic_window_callback`
projects this queue request and reports queue admission separately from the
callback return. The test checks the retail instruction bytes and exercises
both available and full queues. A live callback invocation has yet to be
captured in Ymir.

The entry-capture test also resolves the SH-2 allocation call at
0602a12a. Its arguments include R4=0604b780, R5=0, R6=0602a242 and R7=3.
The return value is used as the window object. Allocation state remains
caller-owned, and the argument meanings remain unresolved.

## Host ring input

`nexus_v1_magic_composer_input` resolves a direction edge or pointer click
and delegates to the same source-bound composer selection. The pointer
uses the host hit policy described above. Unrecognized input leaves the
composer and selection unchanged. The caller owns active-window admission,
physical key mapping and presentation. The capture test compares both
input paths with direct selection for all eight slots.

## Submission

The Japanese manual identifies C as the spell execution input. A paired
Ymir capture with one composed entry records event 32, arguments 0 and 0,
from the composer callback. C with an empty composer does not queue that
event. Both runs reset the cursor and set the row's 0x00400000 flag.
`nexus_v1_magic_composer_submit` projects these input and queue effects.
The retail dispatch table routes this event to offset 0x822, which calls
0x0602c5a4. Spell acceptance, targeting and effects remain under study.

Set `FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE` to the private
`nexus-magic-cast-20261220` evidence directory and run
`nexus_magic_submit_capture` to check the captured writes and input.

## Retail spell lookup

The Japanese RHIFIX.BIN contains 25 records at 0xe7c with a 28-byte
stride. The first 12 bytes of each record match the loaded Ymir table at
0x060c7934. The remaining name bytes undergo a runtime conversion.

The lookup at 0x0602c3b6 packs the four composer bytes, replaces the high
byte with 0x80 and searches the table. The first byte represents the power
selection. The second byte must be present. The captured sequence DA E0 E9 80
produces the key 80 E0 E9 80 and matches record zero.

`nexus_v1_magic_spell_record` validates the Japanese source file and
returns the matching record header. The event dispatcher routes
EV_DO_SPELL through 0x06010822 to 0x0602c5a4. The lookup helper does not
apply effects, choose targets or advance game time.

Set `FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE` to the private
`nexus-magic-cast-20261220` directory and run
`nexus_magic_record_capture` to compare all records and the captured
lookup registers.

## Retail spell skill check

The handler at 0x0602c5a4 obtains the selected champion's skill for the
record's skill byte at +0x05. It compares that result with the selected
power (one through six) plus the record's requirement at +0x04. When
skill is below the requirement, the handler draws one random value per
missing level, stopping at the first failure. Each value's low seven bits
must be at most the champion's
byte at +0x64 plus 15, capped at 115. A failed draw takes the cleanup
path. A separate global gate and the effect handler follow this check.

`nexus_v1_magic_spell_skill_check` accepts the skill, aptitude and ordered
random values from its caller. It reports how many values it consumed and
leaves the global gate and effect execution to the caller.

The private `skill-gate` capture contains the Ymir skill result of 1, the
champion aptitude of 57 and the random value 126. The threshold is 72,
so the original rejects the cast. The `nexus_magic_skill_capture` test
compares the captured registers and RAM with the helper and checks the
threshold boundaries. It uses the same evidence environment as the
record lookup test. The additional `skill-boundary` capture shows a
failed roll when the requirement exceeds skill by exactly one. The
instruction loop at 0x0602c6b8 establishes this boundary.

The skill lookup called by the cast handler resolves to 0x06039f76.
For unflagged spell skill indices, it combines the row's 16-bit practice
value and signed 32-bit XP at +0x70 + index * 8. Subskills 4 through 19
also include their parent entry before division by two. The result starts
at level one and increases for each halving while XP is at least 500.
The routine applies specific equipment bonuses and returns one when the
global byte at 0x060800c1 is set.

`nexus_v1_magic_skill_level_from_row` implements this lookup for the
spell record's index. The `nexus_magic_skill_level_capture` test checks
the recorded skill result against the captured champion row and checks
all 25 record indices against the source-derived calculation. Only the
first index has a matching runtime skill-result trace in this capture.

`nexus_v1_magic_spell_prepare` combines record lookup, the row-derived
skill check and the global gate in the order used by the cast handler.
It publishes a record only when all checks pass. The caller supplies
the global gate and RNG values and remains responsible for effects and
cleanup. The private `skill-success` trace records skill level 3 for
record 5, which reaches the effect-5 write. The
`nexus_magic_prepare_capture` test covers this success and the captured
failure, plus the missing-roll and blocked cases.

## Retail effect 5 global value

The class-3 effect-5 branch at 0x0602c8d8 reads a signed byte from the
DM.BIN table at offset 0x36afc, indexed by power plus two. It adds that
byte to the global 16-bit value at 0x060800a4. The helper
`nexus_v1_magic_spell_effect5_add` calculates this write from the resolved
record and the supplied retail data. Other effect state remains separate.

The private `timer-effect` Ymir capture reaches record 5 after the skill
check. With power one, the table value is 24 and the captured write at
0x0602c8fe stores 24. The `nexus_magic_effect5_capture` test checks the
registers, write and source file, along with the table's other power
entries and 16-bit wraparound.

## Retail target search

The target search at 0x0602c4ca checks four-byte entries for a leading
word of 10. When the global mode at 0x0607985c is set, it first scans
512 entries at 0x060800f4 in ascending order. Otherwise, or when that
scan finds nothing, it checks the champion entries at +0x114 and +0x110
in that order. Global results use a negative index.

`nexus_v1_magic_target_find` returns the selected index and offset.
The private `target-selection` capture reaches record 21 and shows both
local reads with no matching target. The `nexus_magic_target_capture`
test verifies this case. A successful target and the global-mode path
still need runtime captures.

## Retail rejection feedback

The handler at 0x0602c438 clears the four composer slots and cursor,
then writes 120 at 0x06079af0. Its reason selects the word at
0x06079af2. The skill failure writes 1 and the missing-target path writes
2. The unknown-sequence path writes 0, as confirmed by the Ymir capture.

`nexus_v1_magic_spell_reject` projects these writes. Sound and other
callbacks remain separate. The private `rejection` captures and
`nexus_magic_feedback_capture` verify all three rejection paths.

## Retail spell skill callback value

Before the skill check, 0602c60a draws a random value. The handler
combines its low three bits with the selected power and record requirement
and stores the low word at 0602c634. The result is later passed to the
skill callback at the successful end of the handler.

`nexus_v1_magic_spell_skill_value` computes this word from the first draw.
The caller owns RNG ordering and the callback. The private
`spell-skill-value` traces and `nexus_magic_skill_value_capture` compare
the intermediate register and stored word for two retail records.

`nexus_v1_magic_spell_prepare_rng` combines the initial draw with the
subsequent skill rolls. Its consumed count includes the initial draw even
when a skill check fails. Successful preparation publishes the record and
callback value. A failed check also publishes them, with the score shifted
right by the missing skill levels as at 0602c65a. The captured failed
callback receives 16. The caller still owns the RNG and effect
execution. The preparation capture test checks the observed initial draw
and failure roll as well as incomplete and blocked preparations.

## Retail class-2 effect amount

For class 2, the handler at 0602c826 doubles the resolved skill when
the effect byte is 3. It computes (skill * 2 + 4) * (power + 2), then
bounds the result to 21 through 255 before calling the effect routine.
The helper `nexus_v1_magic_spell_effect2_amount` returns this amount.
The effect routine and its state changes remain separate.

The private `spell-class2` Ymir traces identify record 12, skill 3 and
the returned amount 48. The `nexus_magic_effect2_capture` test checks
the captured result and the clamp boundaries.

## Retail spell event preparation

`nexus_v1_magic_cast_event_prepare` accepts a dequeued spell event and
the selected champion's retail state. It combines the RNG-aware preparation
with the observed unknown and blocked rejection writes. A ready result
supplies the record and skill value for the caller's effect handler. On a
skill failure, the caller runs the skill callback before applying rejection
with `nexus_v1_magic_spell_reject`. The caller owns effect execution and
successful cleanup. Other events and incomplete random input leave the
composer unchanged.

The preparation capture test exercises ready, blocked, failed, unknown,
incomplete and unrelated-event paths using the captured champion rows.

## Initial retail skill award writes

The skill callback at 0603a094 first adds the scaled skill value to the
selected XP entry and, for a subskill, its parent XP entry. When practice is
below 32000, it adds the bounded value of the scaled award divided by eight.
The byte at 06064570 controls the scale by adding one to the unsigned byte.

`nexus_v1_magic_skill_award_base` applies these initial writes to the
supplied champion row. Level-up processing, other row changes and callbacks
remain separate. The private `spell-award-base` trace and
`nexus_magic_award_base_capture` compare the selected practice and XP
and the parent XP against a retail cast. A second capture checks the
award value and initial writes for a failed skill check.

## Ring scene composition

`nexus_v1_magic_ring_compose_scene` overlays the source-bound ring on a
supplied VDP1 scene and composes it with the supplied gameplay VDP2 state.
The caller owns the two scratch surfaces and verifies that the state and
draw order belong to the same frame. The capture test compares this path
with composition of the corresponding Ymir framebuffer.

The gameplay session can opt into the ring with
`nexus_v1_gameplay_session_set_magic_ring`. It owns the retail MENU.BPK
bytes, verifies all eight palette bindings, and requires the caller to
verify the ring's position after the scene command list. A selection of
minus one closes the ring. Gameplay scanlines are supported when the
compositor verifies that fixed sprite and palette registers match the
frame state. Independent HUD scanline overrides remain unavailable.
Desktop input dispatch and casting remain unbound.

The ring compositor preserves existing pixels whose VDP1 command
ordinals follow the ring draw at that pixel. The caller must establish
that the scene and ring ordinals refer to the same command list.
The six-surface regression also checks earlier and later pixel ownership.

## Champion row input bridge

`nexus_v1_magic_composer_row_select` and
`nexus_v1_magic_composer_row_input` apply ring selections directly to a
Saturn-order champion row. The bridge reads and writes the composer,
saved sequence, mana and attributes at their retail offsets. Direction
edges and pointer coordinates resolve through the same selection logic.

`nexus_v1_gameplay_session_magic_input` stages this operation against an
explicitly verified active champion row and the engine's authenticated
DM.BIN. It updates the visible selection and commits the row together.
The caller supplies the mode and resource state. The six spell surfaces are
supported. Control selections require additional page artwork binding.
The desktop dispatcher still needs an owned champion-row binding.

The session also exposes `nexus_v1_gameplay_session_magic_owned_input`
when it owns a verified high-WRAM image. It resolves the leader from
0608009c and the row at 0607fba0 with stride 0x13c, checks the party
count at 06080090, and reads the mode word at 060800f2. The caller
supplies the resource bypass state. A subsequent capture refresh replaces
the owned image. The desktop input dispatcher is still unbound.

`nexus_v1_gameplay_session_magic_owned_submit` applies the C press edge
to the same owned row and the caller's event queue. A successful press
requests a viewport redraw. The caller still owns event dispatch.
The scene regression compares its row and queue writes with the direct
row helper.

The active-row probe checks the leader projection against the MAGIC
window capture. The gameplay scene regression compares owned input with
the direct row operation using the captured row and a staged scene image.
The `nexus_magic_active_row_capture` test also checks all four leader
positions against hash-pinned retail WRAM captures. Set
`FIRESTAFF_NEXUS_LEADER_RAM_DIR` to their directory to run it.

`nexus_v1_magic_composer_row_submit` applies a C press edge to the row
and the event queue. A full queue leaves the row unchanged. The event
consumer and desktop input routing remain separate.

The private capture test compares direct, directional and pointer
selections against six retail input traces and checks the submitted row
and queued event. The caller must provide an authentic row and verified
mode and resource state.

The row event bridge also prepares a spell using the composer and skill
state from the same row. Unknown and blocked casts apply the rejection
writes immediately. A skill failure leaves the row intact until the caller
runs the skill callback and invokes `nexus_v1_magic_cast_row_reject`.
The capture test compares both preparation paths and verifies the deferred
rejection writes.

The award handler compares the parent skill level before and after the
initial writes. `nexus_v1_magic_skill_award_levels` reports that comparison
using the packed lookup's practice inclusion and equipment-bonus suppression.
The captured awards verify the unchanged-level case and the initial row
writes. A level increase still requires the remaining retail handler and
its callbacks.

### Captured parent level increase

A dedicated Ymir `--debug` run used an isolated copy of the gameplay
checkpoint with the parent skill 2 XP changed from 0 to 499. This
instrumented state was prepared solely to trigger the original level-up
path. The failed cast awarded 16 before the retail multiplier, producing
32 XP and a parent level change from 1 to 2. The trace also records the
subsequent level-up writes. The priest and wizard branches are covered below.

The private `spell-levelup` bundle includes the initial row, complete
bounded SH-2 write trace, input trace and final high work RAM. The trace
SHA-256 is `434496c54bd03c7ffd519a064a7d9c970aaa2b53a002a214eb781144229d3fe0`.
Set `FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE` to the parent evidence directory
and run `nexus_magic_levelup_capture` to verify the initial writes and
level comparison against the captured execution.

### Priest level-up writes

`nexus_v1_magic_priest_level_up` applies the parent-2 row writes after a
reported level increase. It advances the shared retail random state and
uses the low bit of the source word at 0604b98c. The caller owns the
external notification at 0603a320 and the rest of the spell lifecycle.

The instrumented level-up capture also records all eight random-state
writes used by this branch. `nexus_magic_levelup_capture` compares the
resulting state and the priest's stat and attribute writes with the trace.
### Wizard level-up writes

`nexus_v1_magic_wizard_level_up` applies the parent-3 row writes and
advances the shared random state. A separate Ymir `--debug` run used an
isolated checkpoint with parent skill 3 XP changed from 2000 to 3999
solely to trigger the original level-up path. The successful cast increased
the parent level from 4 to 5. The captured branch uses the second random
bit plus one for the dexterity write, while the priest uses the first bit.

Set `FIRESTAFF_NEXUS_MAGIC_SUBMIT_EVIDENCE` to the parent evidence directory
and run `nexus_magic_wizard_levelup_capture`. The test verifies the private
capture hashes, row writes and all nine random-state writes. Fighter and
ninja branches and live gameplay integration remain open.

### Combined spell skill award

`nexus_v1_magic_spell_award` applies the initial skill writes and the
supported priest or wizard level-up writes to the same champion row.
It preserves the random state when no level is gained. Unsupported
level-up branches leave the row and random state unchanged. The caller
still owns the external notification. Both instrumented capture tests
compare the combined result with the recorded skill and stat writes.

### Successful cast cleanup

`nexus_v1_magic_cast_row_finish` applies the five-byte fill at row +0x3e
and resets the cursor at +0x3d. The successful handler performs this
after the effect and before its skill callback. Sound and other callbacks
remain caller-owned. Both level-up captures record the five fill writes,
and the wizard trace also records the cursor reset.

### Bounded timer cast transition

`nexus_v1_magic_cast_row_apply_timer` combines the class-3 effect-5 timer
write, successful composer cleanup and supported skill award writes. The
caller must first complete cast preparation and supply the verified source
data and random state at the skill callback. Sound and notifications remain
caller-owned. Unsupported transitions leave the supplied state unchanged.

`nexus_magic_timer_transition_capture` checks the combined operation using
the timer-effect and wizard level-up captures. These are separate retail
runs. The helper is not yet connected to the desktop gameplay dispatcher.

### Skill lookup integer arithmetic

The SH-2 additions in `06039f76` wrap at 32 bits before the signed
division used for subskills. The host lookup follows that order for both
the selected skill and its parent. The existing retail capture tests
cover ordinary values. An instrumented overflow capture is still needed
to verify the boundary directly on Saturn.

The 25 retail spell headers reference only priest and wizard parent skills.
The real-data skill lookup test checks this set. Fighter and ninja level-up
handlers remain relevant to non-spell skill awards.

### MAGIC heading in VDP2

A Japanese retail Ymir capture taken with `--debug` records the transition
from the gameplay view to the Magic window after a single Y press. The
heading in the NBG0 bitmap at (256, 125), 56 by 24 pixels, matches all
1,344 indices in MENU.BPK entry 64. All 22 nonzero indices used by the
heading also match the captured CRAM words. The only VRAM changes between
the paired frames are inside this rectangle.

`nexus_v1_magic_label_upload` checks the retail archive identity, bitmap
register profile and used palette entries before writing the heading to
owned HUD VRAM. It refuses to overwrite different nonzero pixels. The
gameplay HUD uses this operation while the Magic ring is open. Other
profiles and conflicting content remain unsupported.

Set `FIRESTAFF_NEXUS_MAGIC_WINDOW_VDP` to the private evidence directory
containing MENU.BPK and `magic-vdp-frame5/`, then run
`nexus_magic_label_capture`. The test checks pinned input hashes and
compares the entire resulting VDP2 VRAM image with the captured frame.
The raw retail data is kept outside Git. This verifies the heading upload
for the recorded profile. Full window and input parity remain open.
