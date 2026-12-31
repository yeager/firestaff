# Theron native launch ownership

## Current verification status

Authentic JP captures verify 121 native transitions through facing selection to $C4DC and 123 to the collision gate at $C4E0. CPU, MPR, main RAM and final physical CD RAM match.

Strict original-media replay reaches JP $B8FF frame 3382 and US $C3F8 frame 3143 with zero position changes. The native JP row setup and first clocked transfer and the US clip caller have focused bridge coverage.

Two authentic JP captures verify 115 native transitions through $5104 to $C4A3, including CPU, MPR, main RAM and final physical CD RAM.

Two authentic JP captures verify 108 native transitions through $C48E to $5104, including CPU, MPR, main RAM and final physical CD RAM.

Two authentic JP captures verify 101 native transitions through $C14E to $C48E, including CPU, MPR, main RAM and final physical CD RAM. The main-init PLP preserves the observed status byte.

Two authentic JP captures verify 97 native transitions through $C446 to $C14E, including CPU, MPR, main RAM and final physical CD RAM.

The JP startup gateway and mapper cover the $C640, $C643, $4B1D, $4B29/$4B3F, $4505, $4B11, $B920, $5981 and $B92A paths. The US wait-draw continuation reaches $C200 after the clocked transfer. Composed original-media bridge tests cover the live stack and reject corrupted frames.

Two authentic JP captures verify 93 native transitions through $C446, including CPU, MPR, main RAM and final physical CD RAM. Reference timing and devices remain unverified.

Two authentic JP captures verify 87 native transitions through $C332, including CPU, MPR, main RAM and final physical CD RAM. Reference timing and devices remain unverified.

Two authentic JP captures verify 79 native transitions through $50FD, including CPU, MPR, main RAM and final physical CD RAM. Reference timing and devices remain unverified.

Two authentic JP captures verify 21 native post-transfer transitions against CPU registers, MPRs and all 8192 RAM bytes. Strict cold replay reaches JP $C640 frame 3381 and US $B9CB frame 3143 with zero position changes. Timing and devices remain unverified.


Original-media tests cover the JP product and US draw-return frames.
Strict cold replay reaches JP $C640 frame 3381 and US $B9CB frame 3143
with zero position changes.

The corrected JP builder and product return have original-media coverage.
Two private [pre-TII captures](THERON_PRE_TII_CAPTURE.md) exercise the native
transfer with captured RAM and registers. Strict cold replay reaches JP $C640
frame 3381 and US $B9CB frame 3143 with zero position changes.

Original-media tests cover the JP inline handoff and US draw return.
Strict cold replay reaches JP $453A frame 3381 and US $B9CB frame 3143 with
zero position changes.

The JP VBlank wait continuation has original-media coverage through $C63D.
Strict cold replay reaches JP $C63D frame 3381 and US $B9CB frame 3143 with
zero position changes. The replay verifier rejects source changes during a run.

Original-media tests cover the JP continuation and US nested dispatch frame.
Strict cold replay reaches JP $4629 frame 3381 and US $B9CB frame 3143 with
zero position changes.

Original-media tests cover the JP continuation and third US dispatch frame.
Strict cold replay reaches JP $D237 frame 3381 and US $DB6E frame 3143 with
zero position changes.

Original-media tests cover the JP direct mapper and the third US restore.
Strict cold replay reaches JP $46D2 frame 3381 and US $DB68 frame 3143 with
zero position changes.

Original-media tests cover the third US display tail and inline handoff.
Strict cold replay reaches JP $D221 frame 3381 and US $D1A1 frame 3143 with
zero position changes.

Original-media tests cover the JP bank-$6B handoff and US inline return.
Strict cold replay reaches JP $D221 frame 3381 and US $D1A6 frame 3143 with
zero position changes.

Original-media tests cover the JP far-call entry and the US reverse-copy
fixture using values captured from the original replay. Strict cold replay
reaches JP $D765 frame 3381 and US $D185 frame 3143 with zero position changes.

The authenticated JP dungeon snapshot now follows a complete native tile
row through $C1F4, including 500 VDC writes across eight subsequent tiles.
Strict cold replay reaches JP $53EF frame 3381 and US $D185 frame 3143
with zero position changes.

The private JP dungeon snapshot now exercises the native tile address, VDC
kernel and cursor return through $C525. The kernel performs 23 VDC writes
and the cursor performs 30. Strict cold replay remains partial at JP $53EF
frame 3381 and US $D1EF frame 3143 with zero position changes.

Original-media tests cover the JP startup frame and US display continuation.
Strict cold replay reaches JP $53EF frame 3381 and US $D1EF frame 3143 with
zero position changes.

Original-media tests cover the JP startup continuation and US display return.
Strict cold replay reaches JP $5BE9 frame 3381 and US $5E78 frame 3143 with
zero position changes.

The authenticated JP dungeon capture reaches $C70D in 564 native cycles
with seven verified VDC writes. Strict cold replay reaches JP $53EF and
US $D1E8 with zero position changes.

The private JP dungeon state covers the native tile-plane continuation
through $C6B2. Original-media tests cover the US glyph return. Strict replay
reaches JP $C66A frame 3381 and US $D0EA frame 3143 with zero position changes.

An optional private-state test executes the native $C603 tile helper from
the authenticated JP dungeon capture and checks its 31-cycle return. Strict
cold replay remains partial at JP $C64E and US $A110.

Original-media tests cover the repeated JP tile frame. Strict replay reaches
JP $C64E frame 3381 and US $A110 frame 3143 with zero position changes.

Original-media tests cover the JP $C242 handoff and US nested glyph entry.
Strict replay reaches JP $C522 frame 3380 and US $A110 frame 3143 with
zero position changes.

Original-media tests cover the US selected glyph return and nested handoff.
Strict replay reaches US $D1CE frame 3143 and JP $C522 frame 3380 with
zero position changes. Debug receipts now identify the rejecting source line.

Original-media tests cover the $4911/$4912 return through $4622 to $DB85.
Strict replay reaches JP $C522 frame 3380 and US $59A5 frame 3143 with
zero position changes.

Original-media tests cover JP slot handoffs and the guarded far resume.
Strict replay reaches JP $C522 frame 3380 and US $59A5 frame 3143 with
zero position changes.

Original-media tests cover the next JP copy handoff and US far return.
Strict replay reaches JP $C522 frame 3380 and US $59A5 frame 3143 with
zero position changes.

Original-media tests cover JP $C612/$C64D and the US far glyph frame.
Strict replay reaches JP $C522 frame 3380 and US $59A5 frame 3143 with
zero position changes.

Original-media tests cover JP $C597 setup and US $A110 glyph frames.
Strict replay reaches JP $C64D frame 3380 and US $59A5 frame 3143 with
zero position changes.

Original-media tests cover JP $C1E5 and US $A110. Strict replay reaches
JP $C597 frame 3380 and US $A110 frame 3143 with zero position changes.

Original-media tests cover JP $C247 and US $5E60. Strict replay reaches
JP $C1E5 frame 3380 and US $A110 frame 3143 with zero position changes.

The native debug check rejects a missing configured archive. JP/US debug
launches passed with the restored original media. Strict replay remains at
JP $C247 and US $D0EA with zero position changes.

Original-media tests cover the US $D1AA drawing tail. Strict replay reaches
JP $C247 frame 3380 and US $D0EA frame 3143 with zero position changes.

Original-media tests cover JP $C247 and US $4540. Strict replay reaches
JP $C247 frame 3380 and US $D1AA frame 3143 with zero position changes.
Native debug launch passed with the restored original ZIP files.

Original-media tests cover JP $C247 and US $4540. Strict replay reaches
both addresses at frames 3380 and 3143 respectively, with zero position
changes.

Original-media tests cover JP $C200 and US $D15D with the updated timed
handoff assertion. Strict replay reaches JP $C247 frame 3380 and US
$D15D frame 3143 with zero position changes.

Original-media tests cover JP $C200 and US $D15D with the corrected JP
return test. Strict replay reaches both addresses at frames 3380 and 3143
respectively, with zero position changes.

Original-media tests cover JP $C1DF through the nested transfer and US
second-frame returns. Strict replay reaches JP $C200 frame 3380 and US
$457E frame 3143 with zero position changes.

Original-media tests cover JP $C1DF routing and visibility selection through
$C446. Strict replay reaches JP $C1DF frame 3380 and US $5A76 frame 3143
with zero position changes.

Original-media tests cover the JP $44FB wrapper and nested index handoffs.
Strict replay reaches JP $C1DF frame 3380 and US $5A76 frame 3143 with
zero position changes.

Original-media tests cover JP $B9CD/$4904 and the US second caller.
Strict replay reaches JP $44FB frame 3378 and US $5A76 frame 3143 with
zero position changes.

Original-media tests cover JP $C1DF/$4904 and the second US glyph return.
Strict replay stops at JP $44FB frame 3378 and US $5E7B frame 3143 with
zero position changes.

Original-media tests cover JP $C141 and $B9A1 and the second US
$A319 caller. Strict replay stops at JP $44FB frame 3378 and US $5E7B
frame 3143 with zero position changes.

Original-media tests cover JP $C141 and $B8C3/$B985 handoffs.
Strict replay stops at JP $44FB frame 3378 and US $A319 frame 3143
with zero position changes.

Original-media tests cover JP $48FC/$48A8/$B920 and US glyph
continuations. Strict replay stops at JP $44FB frame 3378 and US $A319
frame 3143 with zero position changes.

Original-media tests cover the JP $48A8 caller handoff and US glyph
return. Strict replay reaches JP $48A8 at frame 3380 and US $A319 at
frame 3143 with zero position changes.

Original-media tests cover the JP $4505 handoff and US glyph return.
Strict replay reaches JP $4505 at frame 3380 and US $A319 at frame 3143
with zero position changes.

Scripted runtime waits use the native gameplay-ready signal. Original-media
tests cover the JP $48B5 handoff and US glyph return. Strict replay reaches
JP $48B5 at frame 3380 and US $A319 at frame 3143 with zero position changes.

The `theronNative` runtime-probe object reports native session ownership,
CPU phase, PC, stack and gameplay readiness. Original-media debug launches
validate this snapshot in both regions. Strict replay remains at JP $45DD
and US $A319 with zero position changes.

Original-media tests cover the selected JP far gateways. Strict replay
reaches JP $45DD at frame 3380 and US $A319 at frame 3143 with zero
position changes. The SDL keyboard route diagnostic reports no loaded
dungeon.

The selected glyph return fixture has original-media coverage with its
saved wrapper context. Strict replay remains at JP $DB80 (frame 3380)
and US $A319 (frame 3143) with zero position changes.

Original-media tests cover the selected JP bank return and dispatch.
Strict replay reaches JP $DB80 at frame 3380 and US $A319 at frame 3143
with zero position changes.

Original-media tests cover the selected JP bank restoration to $DB31 and
the US glyph continuation through $D1E8. Strict replay reaches JP $DB31
at frame 3380 and US $A319 at frame 3143 with zero position changes.

Original-media tests cover the second JP coordinate and US glyph return
through $5E7B. Strict replay reaches JP $4578 at frame 3380 and US $A319
at frame 3143 with zero position changes.

Original-media tests cover the JP selected glyph continuation and US
live glyph return. Strict replay reaches JP $D1CE at frame 3379 and US
$A319 at frame 3143 with zero position changes.

Original-media tests cover the selected JP tile return and live US glyph
gateway. Strict replay reaches JP $D1CE at frame 3379 and US $A319 at
frame 3143 with zero position changes.

Original-media tests cover both live JP selected BSR variants through the
clocked tile transfer and glyph loop. Strict replay reaches JP $5E52 at
frame 3379 and US $A319 at frame 3143 with zero position changes.

Strict native replay reaches JP $D1A2 at frame 3379 and US $A319 at
frame 3142. Both remain partial with zero native position changes.

The live JP far gateway and US glyph-tail return have original-media coverage.

The live JP display dispatch and US glyph-tail frame have original-media
coverage.

The selected JP wrapper and clocked tile path and the US display caller
through its tile loop have original-media coverage.

The live US glyph gateway and selected JP display frame have original-media
coverage. The strict replay still stops at the boundaries above.

The selected display text parser and guarded JP glyph return paths have
original-media coverage. The strict live frames remain at $D0EA and $A110.

The selected JP display and decimal handoff and the US second display
glyph prefix have original-media coverage.

The nested JP glyph normalization and tile path and the nested presentation
dispatcher have original-media coverage. The direct US glyph gateway and
clocked return are also covered.

Selected JP tile and glyph-loop execution and the US second-wrapper return
have original-media coverage. The direct US frame guard preserves the
first-wrapper path.

JP CDDA subchannel symbols and FIFO timing are covered by original-layout
tests. Both regions have ZIP-backed short-pointer regression tests.
Complete native movement and game-driven stage save and reload remain
unverified.

The JP horizontal return and US $5983 outline dispatch have original-media
bridge coverage through the next source-owned calls.

A populated authentic US BRAM directory passes bounded startup enumeration.
Selected-entry copying, regional list return and menu initialization have
source-qualified tests.
Game-driven cold reload remains unverified.

Native input retains title-mode bindings until the source-owned main-loop entry.
The US $4E7A dispatch is covered by original-media bridge tests.

The JP row and horizontal drawing paths have original-media bridge
coverage through $BACF, including the clocked transfers and frame guards.

The JP $D9BC far gateway and $4E3B dispatch have original-media bridge
coverage, including the clocked $B920 transfer. The US $DB15/$DB38/$DB3F
far gateways and restored callers have separate original-media coverage.
Their callee bodies remain under verification.

The low-bank division and regional quotient returns have original-media
bridge coverage. The division is compared instruction by instruction against
source bytes for 120 JP and US cases. Native gamepad axis events retain
short excursions between held-state samples. Mouse focus loss discards
unlatched motion while preserving the in-flight packet. A valid pending
BRAM image survives a subsequent interrupted write and host I/O failure.

The regional product transfers and call handoffs have original-media
bridge coverage. Keyboard turn bindings preserve physical mouse buttons.
BRAM tests retain the writer’s campaign masks independently of restore
eligibility.

The JP coordinate setup and shared product, and the US size and product
call handoffs have original-media bridge coverage. The classification helper
is compared against source instructions for all 256 input bytes. Native
mouse and direction chords retain their held buttons. BRAM temporary files
use unique names after interrupted saves.

The JP post-glyph dispatch and US collision, list and branch paths have
original-media bridge coverage. Duplicate native key makes preserve the
consumed guest input state.

The regional bitmap and inline paths execute their qualified nested
returns and clocked horizontal and vertical video transfers in original-media
tests. The selected pose draw, lookup, projection and regional tile caller paths
have separate timed native tests, including the JP second-tile branch and
clocked transfer. The JP caller reaches the third tile and the US caller reaches the next
tile boundary in the composed tests. Strict cold replay has yet to reach the pose paths.

Private Mednafen JP and US gameplay snapshots and physical BRAM can be
checked with the [offline provenance verifier](THERON_MEDNAFEN_SNAPSHOT.md).
The [JP motion receipt](THERON_JP_MOTION_TRACE.md) checks an observed
position change against the original transfer source. The original
[manual](https://mocagh.org/ftl/theronsquest-manual.pdf) describes
stage-completion saves.

An isolated Mednafen 1.32.1 capture reached a visible dungeon in both
regions. Keyboard input changed the JP dungeon position. Debug replay
receipts retain the bridge mapping, registers, zero-page pointer and
active startup owners.

## Strict replay verification

Build the `test_theron_v1_native_zip_stage` target with CMake and provide the
original System Card and regional ZIP paths through
`FIRESTAFF_THERON_SYSCARD3_RAW`, `FIRESTAFF_THERON_JP_ZIP` and
`FIRESTAFF_THERON_US_ZIP`. Run the following command with a fresh private
output directory.

```bash
python3 scripts/verify_theron_native_replay.py \
  --executable path/to/test_theron_v1_native_zip_stage \
  --output-dir path/to/new-private-replay
```

The verifier checks the executable's source fingerprint before replaying.
The fingerprint covers Theron sources, the shared ZIP reader and the
associated interface headers. A partial replay returns a nonzero status and
retains its diagnostic receipt. JP control and movement cases and the US
replay require the requested input and position observations to pass.
Use `--case` to select an individual case for diagnosis.

## Stage dispatch and current play status

The native stage dispatcher executes the original $4D3F object flag path
for index $12 in both regions. Original-media tests cover both flag
branches and reject invalid source or caller state. The cold input replay
reaches this dispatch. Dungeon scanout and interactive movement still
require end-to-end verification.

The $4653 handler preserves the stream byte through $4B00 and $4F48
before calling the regional callback. Paired original-media tests exercise
the nested returns and reject corrupted source or stack data. Cold JP and
US replays reach the callback.

The US foreground $58CC path copies its source fields and returns to
$590A. The original-media test checks the field values, nested returns
and rejection of damaged source or caller state.

The $4D3F test also compares each native instruction with an independent
HuC6280 reference step, including registers, flags, cycles and memory.
This follows the differential-testing approach described by pcrecomp.

## Regional record work return

The source advances the record pointer and restores the saved work fields
through JP $505D / US $5053. Live tests cover the nested VDC writes and
regional caller return.

## Regional callback return

The held-Run path resumes through the pointer restore and VDC callbacks
to JP $5251 / US $50D2. The source-owned stack and cycle transitions
remain active across the nested calls.

## Regional row composition

The plane loop preserves the source SXY, INX and AND behavior. Paired
original-media tests check the register and flag transitions.

The live source row and VDC helpers return to JP $527D / US $523F.
The native owner checks the record caller chain during composition.

## Regional glyph output return

The held-Run path resumes after the glyph transfer and reaches JP $533E
and US $52FD through the source geometry setup. The JP transfer requires
the optional authenticated bitmap asset described below.

## VDC and VCE wait cycles

Absolute I/O accesses incur the PCE Fast I/O cycle steal. Direct
ST0/ST1/ST2 writes retain their instruction timing. A VCE palette TIA
charges the steal for each byte. Original-media handoff probes cover
both regions and the reset and scene owners.

The matched US trace reaches $5302 within three CPU cycles. Frame-end
SAT and VCE match the reference, while a tile-local scanout difference
remains. Per-line write and draw ordering needs further measurement.

## Regional pointer tests

The held-Run path reaches JP $505A and US $5050 through the source
pointer increment, return flags and zero branch.

## Record comparisons and CD_PLAY return

The held-Run path reaches JP $50DF and US $50B3 after the source
pointer comparisons and increment. The idle $4409 path resumes the
authenticated CD_PLAY caller at $4412 and returns to $40F5.

## Regional record and idle upload return

The held-Run path reaches JP $5097 and US $5085 through the selected
record, indexed handler and source service calls. The idle upload
returns through the $40BA call frame and reaches $4409. Live frontend
tests follow the ordered handoffs in both regions.

## Regional return and idle far transfer

The held-Run path reaches JP $5895 and US $581B after the resumed
callback, row return and nested dispatch. The idle far-table entry $20 reaches $48FC
through the VDC transfer. Original-byte tests cover the transfer and
source corruption. Native pointer hold and short-click tests exercise
the same regional source path as the keyboard tests.

## Resumed callbacks and frame diagnostics

The held-Run path reaches JP $5630 and US $55B6 with the resumed
callback stack. The alternate $57C2 / $586E sprite path is checked
using original bytes and constructed machine state. Its live
reachability remains unverified.

For private diagnostics, set `FIRESTAFF_THERON_NATIVE_FRAME_PPM` to a
new output path and `FIRESTAFF_THERON_NATIVE_FRAME` to the desired native
frame from 1 through 450. The frontend test uses the same held-Run and
periodic Accept input as the stage tests and writes a receipt beside
the PPM. Capture stops with an error at an unsupported boundary.

Compare a capture with `scripts/compare_theron_scanout_frames.py` using
the region, reference prefix, reference frame and native PPM. An optional
reference RGB SHA-256 pins the reference pixels. Frame numbers alone
do not establish matching input or phase. The tool reports the mismatch
count and bounds for independently aligned captures.

## Idle palette handoff

The live VBlank service queues the palette update at $5785 and returns
to $49D2. Tests cover both pending-count branches. The measured VDC
subline IRQ timing difference remains under investigation.

## Callback reentry and sprite generation

The held-Run path reaches the repeated regional callback at JP $5630
and US $55B6. The idle VBlank service executes the live sprite generator
and returns through $5785. A reference trace shows an outstanding
IRQ-delivery difference during row composition. Dungeon play remains
unverified.

## Regional callbacks and VDC waits

The held-Run path reaches JP $563E and US $55C4 after the regional
item callback and nested operations. The idle path reaches $5823 through
the live $44BD dispatch and VDC wait service. Dungeon scanout and
interactive gameplay remain unverified.

## Regional rows and native input

The held-Run path reaches JP $55AD and US $5533 after geometry,
row composition, plane operations, VDC transfers and row service. The idle path reaches
$5732 through $44BD after indexed record processing. The subsequent callback and idle wait are covered below. Native keyboard and gamepad Accept supply
Button I in the dungeon and Run at the title, including with a mouse
port selected.

## Indexed stage and ADPCM transfer

The held-Run path reaches JP $5685 and US $560B after the regional
item return and indexed lookup. The idle path returns from $E033 at
$36BF and reaches $36C3. AD_TRANS uses the live CD command and ADPCM
DMA owners. Error recovery and the next caller remain open.

## Regional address stepping

The source-owned held-Run path now returns from the nested address and
VDC operations to JP $5471 and US $53F7. The live idle path still stops
at $36A8. Original-media tests cover both paths.
The live CD source checks preserve byte validity and reject changed spans.

## Regional field iteration and idle dispatch

The source-owned held-Run path reaches JP $550C and US $5492 after the
regional field scale, transfer and advance. The idle path reaches $36A8
after the indexed stage's live CD transfer. Original-media tests check
both paths and the CD bank-window predicate. Scene scanout and playable
dungeon interaction remain under development.

The native power-on owner binds the reset CPU, mapped memory, physical pad,
video, audio and an authenticated CD drive to a shared clock epoch. The
caller owns the hardware, storage, remaining I/O callbacks and media.
Advance the timed reset owner and drain pending cycles across frame
boundaries. Interrupt acceptance requires the live hardware sample and
the corresponding source handler.

The reset projection executes the System Card pad scan and controller
dispatch test at $E4E0 and the $E5DA VRAM clear. It reaches the
$CBC3 initialization call or a live indirect
controller dispatch target. The separate IRQ1 projection executes the System Card
handler prefix and its zero-status service return through the live pad scan at $E4E0 or the mapped-memory prefix at $E6E6. IRQ
acknowledgement and the remaining handler paths are still open. The source verifier checks the pinned System Card image
offline. Native execution does not load the BIOS. Reset continuation,
bootstrap transfer and a playable native loop remain open.

The separate stage-two handoff accepts an already running $4002 CPU and
preserves the live memory, video, audio, CD clock and pad latch. The $40FA
launch handoff authenticates Track 02 and optional Track 19 and owns their
media and drive. It requires the caller's completed bootstrap state and
resolved original TOC. Advance the drive through the runtime clock.

The timed startup owner covers the two button waits and the post-draw
return and marker check through $47E9, then the marker return and
graphics call through the nested regional graphics routine through the regional call at $4A37 in JP and $49DB in US. The JP path
continues to $F124 and the US path to $4BAE. Focused JP/US tests verify source paths using original
media. These boundaries do not establish complete native gameplay.

## Interval timer

The shared line clock can attach a HuC6280 timer at its current epoch.
The timer advances in master oscillator ticks and exposes a latched IRQ
with explicit acknowledgement. Its divider and reload phase follow
[HuC6280::TimerSync and TimerWrite](https://github.com/libretro/beetle-pce-libretro/blob/master/mednafen/pce/huc6280.cpp).
The power-on owner can attach the timer before execution and routes its
registers and acknowledgement. IRQ arbitration samples live timer, VDC and
CD lines with the controller mask. Handler completion and reset resumption
remain separate operations.

The power-on owner tracks the interrupt mask at the HuC6280 register
mirrors. Status reads combine the live device lines, and timer acknowledgement
clears only the timer latch. IRQ sampling does not read the hardware registers.

IRQ1 can reuse the reset controller poll and execute the mapped-memory
prefix through $E732. The $E8DF–$E8E2 epilogue restores registers and
the interrupted PC with a resumable clock. The intervening IRQ services
and other interrupt branches still need integration.

## Power-on controller

The power machine advances the reset projection, samples the live interrupt
lines, executes the supported IRQ1 path and restores the interrupted CPU.
Call `next_frame` when it reports a frame boundary. Other vectors and
unimplemented service targets remain explicit boundaries with the live
machine state preserved. JP and US tests exercise the reset/IRQ/RTI path
using original media.

### Reset continuation

The native reset executes the VDC word clear and reaches the VBlank service
at $CBE6. The power machine samples live interrupts after reset instructions
using the previous interrupt flag. A dispatched game callback remains an
explicit boundary. The timer prefix supports the acknowledged return path
through $E6CB and leaves indirect dispatch, CLI and the callback to its caller.
The reset continuation alone does not establish a playable game session.

The power machine also executes the timer IRQ's non-nesting return path.
The timer's indirect dispatch, nested interrupt and callback paths remain
boundaries. Regional tests verify acknowledgement and return to the
interrupted instruction.

IRQ2 now executes the live CD-state merge and the clear-service return path.
Active CD service branches remain boundaries. Reset reaches $CCBD after the
VDC setup, where the source reads the mapped System Card table. That table
still needs a BIOS-free implementation before reset can continue.

Cold power tests run the clock and drain audio at frame boundaries without
injecting IRQs. They execute the first game callback at $E515 through the generated palette transfer.
The observed reset colors are sourced from the authenticated VCE capture and
are used only for the proven $C800 to VCE transfer. The runtime needs no ROM.
Set `FIRESTAFF_THERON_RESET_VCE_CAPTURE` to verify the pinned capture offline.
The IRQ return now restores the interrupted CPU and resumes reset. Natural
JP/US cold execution reaches the $CCBD reset boundary. IRQ1 selects
the VDC scroll register before transferring its values. IRQ2 acknowledges
the selected CD service bits and can execute the post-CLI prefix with
per-instruction interrupt sampling. Nested entry and the remaining CD calls
remain caller-owned boundaries.

The power-on owner can publish live VDC/VCE scanout through the incremental
scanout adapter. Begin at frame origin, finish after FRAME and before
advancing the next frame. Aborting discards staging and preserves hardware
progress. JP/US hardware tests verify publication and callback restoration.

The bounded native boot transport can read the first three game sectors from
the authenticated disc into the live mapped CD RAM. It verifies each byte
against the regional bootstrap receipt and leaves CPU state, IRQ arbitration
and clock advancement to the caller. JP/US transport tests pass on trv2. The
transport has not yet been connected to the complete launch sequence.

The power-on stage-two handoff retains the live peripheral I/O owner, timer
and ADPCM DMA across the clock transfer. The power owner must remain at a
stable address until the stage-two runtime is destroyed. Its CPU and clock
are no longer executable after handoff.

The native entry adapter executes the live $EC02 indirect jump and the
authenticated $4000 instruction before transferring the power owner to stage
two. JP/US tests verify the transport, CPU entry, peripheral ownership and
clock continuity. The preceding System Card service and launch orchestration
remain caller-owned.

Register-triggered ADPCM playback runs on the shared master clock. The
logical decoder supplies timestamped samples to the host mixer. Analog
filtering and fading remain unimplemented.

## Current native game boundaries

The timed game owner can execute the authenticated regional raster,
palette, display, sprite and VDC tail paths. The pad and joypad owners
cover the nonraster scan and the zero-gate map helper. The raster IRQ
return restores the live stack, MPRs, registers and interrupted PC, with
clock advancement across frame boundaries. These continuations are
opt-in and require matching original Track 02 data.

Focused JP and US tests exercise the timed IRQ return and game paths.
The frontend boot probe verifies the original media. A playable Theron session has not yet been verified. Unsupported source boundaries remain explicit.

## Direct game entry bridge

The native boot bridge advances from the direct $4002 game ABI through
the authenticated CD and startup services. The power-machine handoff retains
the live memory mapping, device clocks and IRQ state. JP and US tests advance
from cold startup to a native frame, including the unformatted backup RAM
read path. Source-backed loaded-entry and tile routines are also tested with
authentic media.

The separate capture-based bridge entry requires the caller's verified $4002
horizontal phase, IRQ mask, prior pad samples and VBlank counters. Its tests
use values from a specific held-RUN capture. The live power-machine entry
passes its own state at $4002. Complete interactive gameplay remains open.

The reset splash reads System Card data whose effects have not been proven
unobservable before the game clears VRAM. The offline verifier
`scripts/verify_theron_syscard_reset_splash.py` checks the private firmware
source and payload identity. The runtime has no firmware dependency.

The startup backup RAM read path now clocks the interruptible prefix,
masked body and VBlank wait. The write path still needs its full timed
body. JP and US tests exercise the read calls with original media.

## Native session and audio

The native session owns the power machine, live device clocks, scanout and
physical input port. It accepts authenticated Track 02 and Track 19 data and
the resolved disc TOC. A JP CUE or US CloneCD descriptor and IMG can bind
original CD audio. An explicitly selected US CCD binds its own IMG and SUB,
including case variants of the sidecar extensions. The launcher rejects
invalid companions and regional mismatches before looking for sibling media.
The US CloneCD TOC includes the final 150 sectors absent from the older CUE
test layout. The [explicit CloneCD verifier](../scripts/verify_theron_explicit_clonecd.py)
uses original ZIP members in Linux memory files and requires a task scratch
directory through `--scratch`.

The HuC6280 PSG consumes live register writes and mixes its six channels at
the host sample rate. Register events retain their master-clock timestamps
until the corresponding audio is mixed. The PSG implementation adapts the
[ISC-licensed hes-js PSG](https://github.com/digital-sound-antiques/hes-js/blob/9b9d20cd1b445e3376bea7e8c6b8a052e80a2386/src/psg.ts).
The source file retains its license notice. Waveform, DDA, noise and LFO
behavior have unit coverage. Hardware-exact audio and complete interactive
gameplay remain unverified.

The session reports an explicit boundary when it encounters unsupported
source execution. The session tests cover cold startup, live input ownership
and frame advancement with original JP and US media. They do not establish
a playable dungeon or a complete campaign.

The M11 launch path now owns the native session and presents its indexed
scanout, physical input and mixed audio. Historical capture inspection remains
available separately. Native execution can still stop at an unsupported source
boundary, so this binding does not establish full gameplay.

The cold path also executes the source-backed backup format and its timed
delay, including a repeated format of the canonical empty HUBM image.
Loaded-entry callback dispatch has focused original-media tests. The
remaining loaded hardware handoff is still an explicit boundary.

## Desktop input and backup RAM

The M11 native launch uses the standard PC Engine pad. Keyboard and gamepad
controls take priority. In the verified mode-zero cursor region, pointer
motion steers the source cursor through the physical pad and mouse buttons
publish I and II after the cursor reaches the target. Inventory modes
`$0F` and `$10` use the source selection marker's 16x16 rectangle for
host steering. Hidden and overlapping markers are rejected. The optional
physical mouse API remains available.
End-to-end dungeon interaction and other pointer modes remain unverified.

Physical backup RAM is persisted as a 2048-byte raw image under the user
data directory in `saves/theron`, with separate JP and US files. The
`--save` option selects an existing validated Theron BRAM image as the native
backup RAM backing file. The game restores its selected slot through its own
save menu. Subsequent in-game saves update the selected file. Malformed files
and externally changed images are left untouched.
An exclusive lock prevents concurrent native sessions using the same file.
Stable changes are saved after one second and remaining changes are saved
on exit.

The optional `FIRESTAFF_THERON_BRAM_CLI_REFERENCE` test uses a private copy
of an authentic save. Set `FIRESTAFF_THERON_BRAM_CLI_REGION` to `jp` or
`us` and provide the matching media descriptor. The original is read only.

The loaded-entry graphics callback now executes its nested VDC writes and
return frames. JP and US tests verify the live callback path and published
scanout. The graphical smoke test also verifies that native backup RAM survives
a graceful shutdown. Loading a nonempty game-generated backup still requires
additional System Card service support.

The bounded System Card read path accepts validated populated HUBM
directories and copies the requested record through the timed service.
The timed native BM_READ test accepts private original Mednafen BRAM files
through `FIRESTAFF_THERON_BRAM_RESTART_JP` and
`FIRESTAFF_THERON_BRAM_RESTART_US`. It checks the copied first record
against the original bytes and leaves the reference files untouched.
The native session reports its live CPU address when it stops and can
return to the launcher with Escape.

The optional `FIRESTAFF_THERON_BRAM_REFERENCE_JP` test compares the full
2048-byte cold-start backup image against a private, pre-existing Mednafen
JP save. The reference stays outside the repository and is opened read only.

## Private dungeon reference

A JP dungeon reference was reached from a cold Mednafen session using the
original disc and System Card. Run and Button I were held for four seconds
with releases, followed by sixteen one-second Button I presses with releases.
The resulting state was saved on graceful exit and reloaded in a separate
profile. The reloaded screenshot matched the dungeon screenshot.

The private state, BRAM and screenshots remain outside the repository.
The Mednafen state is a development reference and cannot be loaded by the
native runtime. The native session still needs to reach and render the same
scene before gameplay parity can be claimed.

## Loaded CD startup

The present-card reset path executes the source-timed display-table and VDC
setup. The loaded owner initializes the CD work area, installs the live
interrupt vector and restores the bank registers before calling $40B7.
The optional System Card tests compare the projected display rows and vector
source windows against a private, hash-verified firmware image. Runtime
execution requires no firmware image. JP and US boot-bridge tests exercise
the loaded return and bank mapping with original media.
The subsequent $40B7 and $4814 routines initialize the next pointers and
call $383E. The live frontend tests verify that both regions reach this call.

The $383E helper executes the writable block transfer at $3836 and calls
the System Card CD entry at $E009. Its retry and return paths use the live
CPU stack and the timed CD service. The helper also patches its own
transfer operands from $384A and $384F. JP and US unit tests use the original
loaded bytes and verify the resulting memory and CPU state. Live frontend
coverage must additionally verify the interrupt and CD return path before
the loaded startup can be considered complete.

## Game RAM interrupt and controller scan

The live CD wait can dispatch the game RAM interrupt at $3B36. The native
owner preserves the interrupted CPU and bank state, executes the $4943
bank dispatcher and restores the interrupted service after RTI. Nested
graphics calls retain their actual stack frames and require source owners.
The dispatcher and interrupt source are checked against original JP and US
Track 02 bytes.

The controller port tracks SEL rising edges and the SEL+CLR reset. The
first port supplies the host keyboard or mouse input and subsequent ports
remain disconnected. A five-slot scan must preserve the separate port
values. Original JP and US scan captures were used to check the native
scan's CPU and RAM results.

## Loaded startup and graphics interrupt

The $383E return continues through the loaded pointer, joystick dispatch,
stage scans and indirect stage call. JP and US bridge tests check the source
bytes, bank mapping and stack frames along this path. The native interrupt
owner executes the loaded VDC setup, tile gate and block transfers with
source-specific timing and bank ownership. The VDC data ports are mirrored
across the physical video I/O range.

The live frontend test remains the integration check for the complete
sequence. Reaching an individual source routine does not establish dungeon
rendering or interactive gameplay. Unsupported branches stop at their
current CPU address.

## Held Run startup

The native frontend regression holds the physical Run button from the live
handoff and checks the original JP and US dispatch paths through $4214 and
the selected $4916 stage. The stage dispatch table includes entries that
overlap executable code. The tests read the original mapped bytes and retain
the live stack and work RAM.

The separate frontend frame test checks frame publication and audio. A published
frame can still be blank during startup. The held-Run test establishes the
selected startup path, while dungeon rendering and interactive parity remain
under development.

The game RAM interrupt now also owns the $5120 descriptor setup, $519F
dispatch, $5163/$517A record processing and the $555E record builder.
The $533D command decoder and $53A8 command handler retain their live
caller frames. Other computed command handlers require their own source
owners.

The command dispatch owner covers the source handlers at $53CD through
$555D and their $55FF/$5617/$562A helpers. Routing requires the live IRQ
caller frame. The held-Run regression also reaches the $4910 RAM clear,
returns through $40E4 and arrives at the $464F bank trampoline. The
trampoline and subsequent scene execution still require implementation.

## Idle dispatch and bank setup

Without Run, the live dispatcher can select $4291. Its cursor-preserving
wrapper resolves the original $6800 table and calls the nested $40CC
dispatcher. The $4AF7 bank setup uses the authenticated SysCard bank byte
when the live mapping establishes $80. Nested return frames remain on the
CPU stack. JP and US idle regressions reach the nested indexed dispatch,
while the held-Run regressions reach $4875. Neither path establishes a
playable dungeon.

The idle $445F stage writes its live three-byte transfer descriptor and
calls the shared $4F5E service. The JP/US idle test checks the descriptor
and reaches the service's indexed dispatch. The alternate $42BE wrapper
preserves the source cursor around its nested scan.

## Loaded idle transfer

The idle stage can select $36CC through the indexed $313F service.
The $37D8/$3806 helper builds its transfer parameters from live memory,
and $36F5 calls the $383E System Card wrapper. JP and US tests cover the
source bytes and the nested return frames. The $FE System Card mode follows
a separate path from the ordinary mode-one read.

See [the source notes](source-lock/theron-disassembly/theron-loaded-idle-transfer-20261217.md)
for the call chain. Dungeon rendering and interaction still require
end-to-end verification.

The JP and US live idle tests now verify the $FE CD return through $36FB
to $3142 and the clearing of $5A. The observed successful status path is
source-owned. The CD error branch remains unsupported.

The held-Run path now owns the $49D3/$4BD2 flag reader and the associated
nested stage calls. Focused source tests cover their live stack layouts.
The next observed held-Run dispatch selects $32E7. The live idle test
also follows the initial return through $4F65 to the next descriptor call.

The native desktop keyboard exposes physical Run on R and Select on Tab.
Hold R for several seconds during startup. Z supplies Button I and X
supplies Button II. The native pointer uses the source cursor route.

The held-Run regression now executes the $32E7 dispatch, the shared
$37D8 transfer with its alternate bank mapping, and the $3300/$32DD
address calculation through the return to $32F8. Subsequent execution
remains under development.

When a direction is held, the left and right mouse buttons supply Button I
and Button II alongside the movement. This allows the native pad's turn
chord and actions during movement. Without a held direction, pointer
steering retains its normal mouse behavior. When the source has no steerable cursor,
mouse buttons supply physical I and II at the current source selection.

The held-Run path also completes the $32F8 CD call and returns to
$32FB in both regions. The native CLI debug test checks session activation
and a nonzero first-frame master clock using complete media directories.
This test does not establish dungeon rendering.

The held-Run tests also execute the $4EF4 lookup and the $3879 record
append, reaching $48AC on both regions. The record append uses the live
self-modifying scratch operands and caller stack.

The live held-Run path executes the $48AC stage stream and $48DE VCE
countdown through $4433 on JP and US. Further startup dispatch and dungeon
scanout remain to be connected.

The held-Run path executes $4433 and the nested $4446 record reader through
the $4440 far-call boundary. The far-call target remains to be connected.

A frontend-level test verifies original JP/US CD-DA tracks 13 and 17 through
the native mixer after the cold handoff. It issues controlled drive commands
and does not establish when the game requests those tracks.

The $4440 far call now enters bank $82 and reaches the $401C initializer call
on both regions. The initializer continuation remains open.

The $45A6 initializer now executes its live $A7-byte transfer and returns
to $401F on JP and US.

The authenticated main-gate helper covers $4050 through the $A097 call,
including regional service targets and mapper state. Its focused test supplies
controlled service returns. The live timed handoff remains to be verified.

The $401F setup now executes through the $4696 call boundary on both regions.

The timed game owner can now opt into the main gate. It preserves live
clock and IRQ state and yields external calls with their real stack frames.
The caller must execute each service and confirm its return before resuming.

The $4696 shift/add routine now returns to $406D with live flags and stack
state on JP and US.

The bounded System Card CD-DA transaction helper covers track-mode play,
conditional pause and fade. It does not own CPU timing or subchannel reads.
The live CPU service handoff remains to be connected.

The native boot bridge now enables the guarded game-owned $4050 handoff.
The observed startup still stops in bank $82 before reaching that handoff.

The $406D banked record setup now reaches the $45CA call on both regions.

The loaded native bridge now executes the guarded $E02D/$F379 fade service
with instruction timing. Normal play and pause now have live command paths. Error recovery is still bounded.

The $411F main initialization helper executes the first far call and exposes
actual palette and nested-service boundaries. The focused test supplies
controlled returns. Timed service integration remains open.

The main initialization helper now executes the regional palette loop and
mapper through the next far-call boundary.

The $45CA continuation now reaches $4C16 on both regions with live nested
record and I/O state.

The timed game owner now runs the supported $411F initialization and
palette instructions. Unimplemented far callees remain explicit boundaries.

The native loaded bridge executes the track-mode CD_PLAY prefix through
the first select handshake. Command completion remains an explicit boundary.

The $4C16 setup and $48FC palette upload now return through $4259 on JP and US.

CD_PLAY now executes the first D8 command and returns to $EE43 with live
clocking. The second command and final completion remain unsupported.

The main initializer also executes the regional palette upload and mapped RAM
writer through the next $D57F far-call boundary.

CD_PLAY continues through the D9 command and status handshake to $EEC1.
The final BIOS return and error branches remain open.

The timed main initializer now executes $D57F and $50FB through the first
$5034/$5039 call. Its nested service remains an explicit boundary.

The $4259 command now executes the regional bank-$81 helper and lookup
through $3A2E on JP and US.

The normal CD_PLAY path now returns to its live caller after D8/D9 and
status handling. Error recovery and C0 addressing remain explicit boundaries.

The $3A2E record scan and field copy now reach $4497 on JP and US.

The held-Run native startup now reaches bank-$82 $4250 after the live $4497,
$45B1, $4552, $4932, $45E9 and $43D6 routines. The timed scene initializer resumes the nested
trampoline using its saved stack frame. The four initially zero scratch bytes
are supported by paired full entry RAM captures. These bounded paths do not yet
establish a complete playable session.

For US CloneCD media, the frontend reads the adjacent `.sub` file when
available. The drive verifies the complete image and retains CRC-valid time Q
records from sectors actually read. It serves the $DD request from that state.
The loaded bridge routes CD_PAUSE through data-in, status, and the normal $DA
pause command when playback is active.
Japanese subchannel data remains unavailable in the examined original media.
The optional test accepts `FIRESTAFF_THERON_US_SUB_RAW` or
`FIRESTAFF_THERON_US_SUB_ZIP` and verifies the original image identity.

The timed initializer also executes the $CD73 body and its $453A trampoline
with guarded return frames. Focused JP/US tests verify its writes; the scene
fixture takes the other branch. The $5D91/$5DA9 targets remain boundaries.

The held-Run path continues through $4250 and the $43A1 helper to $4267 on
both regions. The helper uses live indirect reads and returns via the stack.

The held-Run path executes the $42A6 copy loop through $4278 on both regions.
The loop preserves X and returns through its live stack frame.

CD_PAUSE retries the live request on the source's carry-clear recovery path.
The $E213 request-sense branch remains an explicit boundary.

The held-Run path executes the $42BF countdown through $427B. The rollover
branch is supported with a guarded $43D6 call, but the paired startup run does
not take that branch.

The $E213 request-sense path now saves the live command and prepares $03 through
$E900. The drive provides the reference's 18-byte sense response and clears
the recorded error on issue. The timed BIOS exchange remains an explicit boundary.

The native launcher reads the original US CloneCD and Japanese Rev 1 multi-bin
ZIP archives into bounded memory. The Japanese CUE, data tracks and used
CD-DA tracks are authenticated before use. Original Japanese Rev 1 loose
CUE/BIN files are also supported. The historical paired CUE with WAVE
companions decoded from lossy OGG files remains a compatibility fallback.
These WAVE files do not preserve the original PCM samples. The original
Japanese archive contains no subchannel image. Its native drive protocol uses
the pinned CUE TOC.

The held-Run path executes both $43A1 calls and the $42BF countdown through $4621 on JP and US.

The held-Run path reaches the live $466B VDC transfer after the $4621 pointer setup.

For the pinned original Japanese CUE, the native drive derives READ SUBCHANNEL
Q protocol fields from the authenticated TOC, following Mednafen's
CDAccess_Image::MakeSubPQ model. This is a drive response, not a physical
Japanese subchannel dump. Original US SUB records take precedence for US.

The Japanese archive's central directory is checked for all expected original
tracks and the CUE before the selected payloads are read. The live held-Run
path executes the $466B VDC setup, $463B row loop and $4CFE/$4D55 object calls
through the next $4CBF entry on both regions. The conditional self-modifying TIA
path is modeled.
Original ZIPs with their canonical names
are discovered directly under the data directory or its `theron` subdirectory.
An explicit `--theron-native us|jp` selects a region.

The $4CBF VDC control writes now return to $4860 on the held-Run path in both regions.

The held-Run startup completes the $4860 display routine and reaches $5CE4 in both regions.
The native CDDA device supports all original audio tracks. Additional JP ZIP tracks
are authenticated and mapped before playback, with bounded memory retained until close.
Loose media and US IMG spans are authenticated before use.
The $5CE4 sprite initializer executes its mapped work-area copy and returns to $5280.
The $5280 sprite-list caller and pointer writer reach $5246 in both regions.
The $5246 sprite record builder reaches $5214 on JP and US.
The $5214 sprite pointer update reaches $5D1C on JP and US.
The $5D1C countdown and sprite initialization now reach the $5DDB call on both Run paths.
The $5DDB sprite counter loop returns to $5D4F on both Run paths.
The $5D4F sprite tick loop reaches the live $5D93 subcall on both Run paths.
The $5D93 sprite expansion and $5DF5 VCE transfer now return to $5D68 on both Run paths.

The native CD_PAUSE recovery routes REQUEST SENSE through the live drive
handshake and status owners. Other callers retain explicit boundaries.
Incremental scanout publishes the VCE backdrop for lines with both VDC
layers disabled and retains the unknown-VRAM guard for enabled layers.
The $4984 caller executes the self-modifying $4BB0 scroll update and reaches
the banked $4629 handoff. The sprite tick also accepts the popped loop-count
stack state at $5D82.
The IRQ graphics dispatcher executes the $49FA/$4A01 flag checks and preserves
both JSR frames. The $4A09 and $4A84 callees remain explicit handoffs.
The repeated idle transfer accepts the selected CD RAM source bank. The IRQ
scene callee at $4A09 executes its live VDC writes and pointer helper.
The held-Run bank selector and $4DBB slot command reach the source far-call
handoff at $6E3E. The selected CD RAM bank remains live across transfers.
The $4A84 IRQ scene callee also executes its source VDC setup and pointer
helper, with the original nested return frames.
The $6E3E VBlank/pad loop accepts the US $7549 and JP $754B wait paths and
returns to $528E. A source-backed regression verifies the sprite CLA, VCE
address selection and all sixteen transferred palette words.
The IRQ VDC tail reads the live VCE palette into the source work area through
$58C5 and returns to $49BD with the original stack frame.
The $528E adjusted record executes through its indexed dispatch. Incremental
scanout admits unknown VRAM outside the visible fetch set and suppresses a
frame when an enabled layer requires an unknown word.

The native held-Run and Button I path executes the $6E80 pad wrapper and
its $3AB7 bank trampoline through the $52F2 handoff on JP and US media.
Full dungeon play remains under development.
The $52F2 descriptor search and $5316 field clear now reach the bank-$80
$468F handoff on both regions.
The $468F VBlank wait now reaches the banked $532B handoff. Scanout also
samples VCE colorburst control on each line.
A pointer press that begins in a steerable cursor mode cannot become a
physical click if the source cursor disappears. Release the button to begin
a new press.
The $532B flag handlers and regional bank-clear wrapper now return to the
$42D3 stage parameter reader, which reaches $42F2 on JP and US.

The $42F2 stage-parameter call now executes the live $4BD2/$4EF4 service
and the $3879 indexed path with their original caller frames. The paired
held-Run and Button I tests reach $42F8 on JP and US after the regional
work-area clear and VCE palette upload. Further scene execution
and playable dungeon verification remain open.

The PSG uses the PCE Fast balance scale and attenuation table. Noise clocks
continue independently of channel output selection, and LFO modulation uses
the source depth and divider rules. Focused tests cover the full combination
of channel and stereo balance values, noise continuity and LFO timing.

With `--debug`, a native stop reports the live phase, CPU registers and MPRs
when available. The snapshot reads architectural state without advancing
the bus or device clocks.

The boot-return instruction table is ordered by PC and searched in logarithmic
time. All 220 source records are retained. The live bus checks still run when
an instruction is executed.

The stage palette returns through $42F8 to the $41D8 comparison loop. The
single-byte and two-byte comparisons use the live source table and stack.
Original JP and US held-Run tests reach $42FB.

Native `--debug` also reports the frame count, master clock and elapsed wall
time every 120 frames. Wall time includes pauses and host delays.

The live held-Run path continues through the $42FB comparison return, the
bank selection and the regional helper at JP $5729 or US $56AF. Paired
original-media tests reach JP $5800 and US $5786 through the nested pointer. The idle path also exercises
the repeated CD read with its $6C–$6F bank mapping and verifies the enclosing
caller frames, then reaches the next $E009 call via $4EF4 and $3879. Full dungeon play remains unverified.

Short host clicks are retained until the game reads the button nibble, including
presses and releases between source pad samples. Keyboard takeover, focus loss
and invalidated cursor targets cancel a pending steered click.

The held-Run path now executes the nested pointer and field copies through
the JP $5555 or US $54DB call. The pad-loop signature check compares live
CD RAM while retaining its validity checks. Original-media tests exercise
both regions through the nested call.

The regional service prefix and loop continue to JP $5419 and US $539F.
Idle CD reads retain the selected aligned four-bank window. The live idle
tests traverse multiple windows and reach $49AB, which remains a boundary.
Fault-injection tests change only live RAM and verify rejection of corrupted
pad signatures in both regions.

## Regional record output

The held-Run path saves the source work registers and prepares the
regional record through JP $52D9 or US $5280. The native path reaches
the JP System Card entry $E060 or the distinct US entry $5DD5. The
next service remains a boundary while its source branches are implemented.

## Regional glyph service and JP font data

The held-Run and long idle-resume paths reach JP $F1BA and US $52C8.
The JP source converts Shift-JIS coordinates to a compact font ordinal
and transfers 32 bitmap bytes when the font asset is available.
The US source reads glyph data through the live CD RAM mapping.

The native frontend accepts an optional bitmap-only JP font asset named
`theron-jp-font.bin` beside the selected media or in the data directory's
`theron` folder. Import it once from a user-owned, authenticated headered
System Card 3 image into a directory outside the repository.

```sh
python3 scripts/import_theron_jp_font.py /path/to/syscard3.pce /path/to/theron-jp-font.bin
python3 scripts/import_theron_jp_font.py --small /path/to/syscard3.pce /path/to/theron-jp-font-small.bin
```

The importer refuses to overwrite an existing file or write into the
repository. The runtime verifies the bitmap data and never loads or executes
the System Card image. Without the font asset the JP path stops before
reading the first glyph byte. The optional `theron-jp-font-small.bin`
contains the separately authenticated 12-by-12 source bytes and requires
the main bitmap asset alongside it. Both files are verified at launch.

## Native list verification

The offline checker compares the bounded scan, field-copy, service-call,
item-prefix, item-loop, item-return, stream and graphics-record owners with independent HuC6280 instruction
semantics using authenticated Track 02 bytes.
The checker also covers both list-toggle caller paths and their return frames.
The regional selection and flag-test owners retain their source caller frames.
The selected-record path reads its source fields and restores the list pointer
before returning its result to the outer caller.
The resumed list loop follows the source dispatch, word access, handler,
indexed update and nested advance return. The offline checker covers their
caller frames and instruction effects.
The callback, delay, VDC writes and source stream have paired instruction
checks. A suppressed scan retains the last complete image and blocks pointer
steering and clicks until a current frame and button release are observed.
It requires Python 3 and a C compiler on Linux or macOS.

```sh
python3 tools/theron/verify_huc6280_list.py --edition jp --track /path/to/TQJP02.bin
python3 tools/theron/verify_huc6280_list.py --edition us --track /path/to/TQUS02.bin
```

The checker uses constructed CPU and stack vectors with a flat test bus.
It verifies instruction results, cycle counts and rejection of altered source
or stack frames. It does not establish gameplay or hardware timing parity.
Media remains in memory. The temporary compiled checker is removed on exit.
Use `--build-root` to select an existing task-specific temporary directory.

The optional native frontend world diagnostic accepts
`FIRESTAFF_THERON_WORLD_PROBE=control` or `iiup` and
`FIRESTAFF_THERON_WORLD_PROBE_FRAME` as an absolute native frame count.
It requires the original JP media and System Card font source. The diagnostic
reports bank-qualified boundaries and coordinate changes. A shared routine or
an isolated coordinate change does not establish dungeon movement parity.

The backup-memory read and delete paths preserve the source caller frame
when the device signature is absent. The native frontend checks the live
regional handoff, and the offline checker covers the bounded dispatcher
instructions. Device behavior beyond the implemented boundary remains
under development.

For a native input diagnostic, set `FIRESTAFF_THERON_WORLD_PROBE=script`,
`FIRESTAFF_THERON_WORLD_PROBE_FRAME` and
`FIRESTAFF_THERON_WORLD_PROBE_SCRIPT`. The script is a comma-separated
sequence such as `run@400:297,i@728:20,ii@941:20,up@942:20`.
Each event specifies a button, an absolute native frame and a duration.
Use `none` for an empty script. Script mode accepts either regional disc;
the fixed bank-boundary checks remain JP-specific. Optional
`FIRESTAFF_THERON_WORLD_DIAGNOSTICS=1` records frame-end state near
the selected frame. Pad samples are logged separately. Native frame counts
and emulator frame counts have different origins and cannot be equated
without a measured alignment. These diagnostics do not establish movement
parity.
On a native boundary or error, the same diagnostic also records the CPU
registers, selected memory banks and stack bytes.

The backup panel follows the source's repeated pad polls and countdown.
Its native owner preserves the regional return frames. The paired live
handoff reaches JP $7C80 / US $7C7E.

The registered `theron_v1_native_panel_stage_jp` and
`theron_v1_native_panel_stage_us` tests use the private System Card font
source and original disc data to check the live panel entry and caller
stack. The zero-state initializer preserves the separate read and delete
frames. The live initializer reaches the populated-directory delete
boundary. The selected-list scan has an additional source caller with its
saved pointer and command check.

The registered `theron_v1_native_panel_write_jp` and
`theron_v1_native_panel_write_us` tests follow the live read, deletion,
slot transfer and write. They compare the written record with the live
source payload and verify its checksum. The populated delete tests also
cover the first, middle, last and missing names. The current write
projection supports an empty directory or an exact-length overwrite.

The stage-stream continuation follows the mixed-bank System Card and VDC
wait callers. The saved stream pointer may vary. The stage-root walker
checks the source return frames beyond it. The live dispatcher entry $0E
selects $35F6. Reaching that target does not establish dungeon gameplay.

The `theron_v1_native_stage_record_jp` and
`theron_v1_native_stage_record_us` tests follow the live stage record through
AD_READ and its return to $3142. The source projection currently supports
the observed VDC destination. The optional System Card ROM test verifies
its pinned instruction spans when the private firmware is available.
The timed ADPCM bus reads physical RAM with the reference power-on state.
Logical media reads retain their separate validity checks.
# Stage descriptor continuation

The native source owner follows the $49D1 and $4A14 paths through the
$4C17 initializer, the $4F48 pointer lookup and the conditional $4EF4
restoration. The $4F5E call dispatches through the live RAM table to $34E1.
The bounded instruction verifier is `tools/theron/verify_huc6280_stage.py`.
The stage dispatcher boundary remains open for gameplay and dungeon scanout.

The $34E1 initializer now follows the $3A2C record scan and its return.
The original empty list takes the $34EA carry branch. The separately tested
$3518 path reaches $352D after the $3315 helper. The stage instruction
verifier checks these paths with controlled CPU frames and original code bytes.

The separately entered $3518 path follows the $3530 bank save and the
$3547 cursor initialization. The $3545 and $3558 calls use the live bank
values for the $3565 and $3C59 remaps. The live initializer tests reach
$34EA. A separate ordered Run/I replay reaches $355B through $3518 on
both editions. The instruction tests also cover the empty-list return.

The live record replay continues from $355B through the transfer helper to
$E036. The test stops at the System Card entry and checks the live bank
shadow and nested return addresses. The observed $20FF value is zero.

The zero-mode AD_READ path writes to mapped RAM and advances the destination
and byte count. The stage replay follows the resulting header and bit-reader
calls through $3C96. The instruction checks use original code bytes with
bounded test-only CPU and stack states. The replay stops before dungeon entry.

The back-reference path restores the stage mapping, selects the destination
banks and advances both pointers during the copy. The ordered live replay
reaches $3D02 on both editions. Differential checks cover overlap, bank
changes and the saved caller frames.

The [pcrecomp differential tester](https://github.com/yeager/pcrecomp/blob/main/tools/lift/difftest16.py)
provides a reference for comparing lifted code against original instructions.
Its lifters target x86. Theron's Quest uses HuC6280, so the stage verifier
compares the native owners with the project’s HuC6280 instruction model and
original bytes.

The ordered live replay continues through $3D02 and the $3561 cursor
publish call to $3564. The $367F helper writes the cursor to both transfer
register pairs and restores its caller frame. The replay still stops before
dungeon entry.

The resumed dispatcher follows the $3564 return through the $329B bank
lookup and the $4C2A conditional restoration. The $4F31 and $3879 calls
return through their checked frames before the $4A19 branch reaches $49B4.
The live replay stops there on both editions. The next $4C00 call and dungeon
scanout remain to be verified in the live path.

The JP idle and input probes use the original System Card font bytes.
The long idle probe now checks the bank-qualified $511B handoff for both
editions after the glyph path. These probes use BIOS bytes only as test
reference data.

The ordered Run/I replay follows the alternate $4C0E record path through
$34FA, $3511 and the $448C reader. It continues through $45EB, the regional
$75C8/$75C6 scan and the $6DA4 transfer to $6DBA on both editions. The $73
transfer increments both source and destination. The instruction verifier
checks the reader, builder, scan and transfer against original code bytes.
The two valid stage caller frames are checked as pairs. External callee
returns are supplied as explicit test boundaries. Dungeon entry and
interactive play remain unverified.

The pad wrapper and bank trampoline check the source caller and wrapper as
a pair. The verifier covers the seven BSR callers and two slot callers.

The ordered Run/I replay reaches $4328 after the $6DBA input and $6DF5
dispatch paths and the CDDA fade call. The $4319 wrapper saves the live
$1C/$1D pointer above the caller frame. The native owners restore that
pointer and validate the actual return frames independently.

The bridge recognizes the $E018 CD_PAUSE tail call when the required
subchannel is bound. The instruction verifier checks the source call and
restoration with varied pointer values. The paired live replay stops at
$4328. Dungeon entry and interactive play remain unverified.

The source-owned panel path now includes the renderer prefix, coordinate
scaling, palette writes and the backup directory. Direct and poll-called
directory frames retain the saved stream pointer as data. The nonempty path
checks the System Card read, delete and write handoffs.

The paired instruction tests compare original bytes with a flat test bus.
The VDC test uses controlled port values and the backup tests model service
returns. These checks do not establish device timing or interactive gameplay
parity. The legacy ordered replay ends at $4328. The paired native probe
with full original disc transport reaches $4253 through the nonempty panel
write. Its $E051 request updates one byte at offset $0198. The loaded-entry
dispatcher checks the paired regional poll and directory frames separately.

The optional ZIP pair and stage tests bind the original regional archive
transport in memory. The ordered ZIP stage replay reaches $48AE after
the $4253 return and the $615B retry-vector installation. The live VBlank
IRQ increments $3B33 and releases the $48A9/$48AC wait. The loose-media
replay still ends at $4328. These tests do not establish dungeon play.

The timed joypad owner can hand the real regional direction JSR to a bounded
native source-translated owner. It executes the direction routine through RTS
and leaves the caller at $4720 JP or $4726 US. The paired original-track tests
exercise controlled CPU and stack states, including the timed JSR and its
21 master ticks. They do not establish that the live frontend reaches dungeon
movement. The next caller and complete interactive play remain open.

The standard-pad frontend preserves ordered keyboard and pointer edges for
turn chords and clears pending input on focus loss. This remains separate from
the optional physical PC Engine mouse mode.

The optional post-$4A1B ZIP test follows the live ID $50 stream through
$4F5E, $313F and the $3607 nonzero branch. It reaches $3583 after $3625
saves and remaps the banks, with the nested return frames checked. Dungeon
entry and interactive play remain unverified.

The stage bank mapper continues to $354E with its live JSR frame. The
optional ZIP regression checks the bank shadows and return words. The native
direction owner also continues the post-RTS caller and $CC4D pending-input
routine and the $CC80 queue paths. These direction checks use controlled CPU
and stack inputs and do not establish live dungeon reachability.

The stage bank verifier also compares 622 instruction steps per region using
original track bytes and constructed CPU, stack and bank states. The ordered
ZIP test independently checks the live source path.

The $CC80 pending-queue comparison and $CCEE return are source owned.
The unequal-queue paths continue through $CC8C or $CC9E.

The stage mapper resumes after $354E and reaches $355B with the source bank
restoration and caller frame intact.

`tools/theron/verify_huc6280_direction_caller.py` compares the caller and
$CC4D/$CC80 and render instructions against original Track 02 bytes. Its CPU and stack states
are controlled vectors and its device clock is stubbed for cycle accounting.

The mapped stage path continues through the $385F system-card transfer to
$355E. Original JP/US ZIP tests check the live return frame and bank shadows.
The subsequent stage body remains open.

The stage verifier also checks the mapped $3655 caller and distinct bank
shadows against original Track 02 bytes. Its controlled service return is
separate from the ordered ZIP test of the live transfer.

The stage path reaches $3BAD after $3B86/$3B90. Original JP/US ZIP tests
check the nested caller and bank shadows. The native direction owner handles
the $CC8C and $CC9E paths through queue updates and return, including the
regional $5A74/$5A76 divide helper.

The direction divide helper at regional $5A74/$5A76 now returns to the
rendering caller. The original-track verifier checks the source instructions,
CPU, memory, mapped banks and master ticks under controlled inputs.
The mapped stage decoder continues to $3BF5 in the ordered ZIP test.

On a native stop, --debug prints the live CPU and bank registers. When the
stack is mapped to known main RAM, it also prints the next 16 stack bytes.

The mapped stage caller continues through $3656 and $3C6E to $366F.
The registered `theron_v1_native_zip_mapped_stream_jp` and `_us` tests
exercise the live ordered path and its distinct stack and bank shadows.

The direction caller's regional RTS hands the restored stack to the native
IRQ epilogue. Tests check the frame and bank guards, RTS timing, and RTI.

The live mapped caller continues through $36FC and $3716 to $3719.
The JP/US ZIP probes check the saved cursor, destination and wait flag.
The instruction verifier compares the source instructions using controlled
register and stack inputs.

The VBlank poll at $3719 proceeds through the VDC transfer and returns at
$3672. The transfer supports memory-backed sources and rejects hardware-backed
sources before writing. Its instruction verifier checks VDC wait cycles and
the $6000-byte transfer length. The mapped caller then continues to $3142.

The native game and System Card IRQ paths publish the restored interrupt mask
at RTI. The stage verifier checks canonical and mapped decoder frames.

During the $372E TIA, device clocks advance between source reads and VDC
writes. A frame can finish while the instruction remains active. IRQ
arbitration resumes after the register restore. The native timing test checks
bus timestamps for short transfers and the original $6000-byte length.

Mapped CPU VWR commits complete pending VRAM DMA before writing. An unavailable
DMA source fails the physical bus write. The original US replay confirms a
DMA/VWR overlap at frame 2972.

The ordered JP and US ZIP checks continue from $3142 to $4101 and verify the
live stack and bank mapping at the return handoffs.

The ordered replay continues through $46B8 and the regional palette call to
$46C7. The source verifier also checks the alternate bank-trampoline branch.

VRR samples the address increment on the high-byte read. Initial MARR values
outside mapped VRAM remain unsupported because their reference behavior is
undefined. The `theron_v1_native_world_replay_jp` and `_us` tests check actual
physical-pad reads for scheduled input. They do not establish dungeon movement.

The `theron_v1_native_world_choice_jp` and `_us` checks follow the selected-list
output to its nested record call using the scripted physical-pad path.

The next toggle owner accepts the verified world-choice caller frame and
continues to the item-service JSR. Controlled source comparisons cover both
toggle values. Live execution of the nested service remains open.

Sprite overflow uses the active scanline's 16-pixel SAT units at the current
scanline timing boundary. Sprite collision and subline timing remain open.

## Direction command instruction boundaries

The timed game owner can execute the bounded $D395, $D3CB, $CD87, $CD8D
and $C1FC instructions when the live mapping and source bytes agree.
The JSR instructions leave the real return words on the stack, and TII
copies the two source bytes using the live bus. The original-media tests
use controlled entry states. The $D3B0 callee, far trampoline and subsequent
instructions still need to be connected before claiming native movement.

Set `FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_SERVICE=1` alongside the existing
choice-output check to verify the ordered live path through the self-modified
branch and the first item-service load at JP $53EB / US $5371. The check
uses the original input replay and validates the nested return words.

## Regional direct-pad wait

The mapped native startup now follows $7554 in JP and $7552 in US through
the wait, the $E063 joy service and the branch at $755C/$755A. The live
ZIP probe checks the ordered caller frames and the resulting zero flag.
The wait remains active until the source reads a nonzero $222D.

## Command transfer helper

The timed owner tracks the $CD87 invocation through the regional $453A/$4540
helper and its self-modified TDD operands. The bounded transfer accepts
1–32 bytes and requires the live $68 and $6D mappings. The $C203 continuation
covers the source branches through $C23F or the $5332/$5337 callee. Tests use
original bytes with constructed entry state. The remaining callees and
native cold-start reachability still require verification.

## World-choice service return

Set `FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_RESUME=1` alongside the choice
service check to follow the live item return and stream caller through the
JP $54B3 / US $5439 graphics call. The replay checks 18 ordered milestones
and the physical pad reads. Add
`FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_GRAPHICS=1` to check 22 milestones
through the graphics pointer lookup. Add
`FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_FIELDS=1` to check 28 milestones
through the returned graphics call and the field-copy call. Add
`FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_SERVICE_TAIL=1` to check 32 milestones
through the next item-service entry. Add
`FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_ITEM=1` to check 37 milestones
through the nested item service. Add
`FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_RETURN=1` to check 43 milestones
through the return and saved-pointer restoration. Add
`FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_DELAY=1` to check 50 milestones
through the nested delay helper. Native movement remains unverified.

The mapped-input probe can press Button I after the first zero poll using
`FIRESTAFF_THERON_VERIFY_MAPPED_INPUT=1` with the mapped-stream probe.
It checks the resulting $222D edge, branch and return to $432B.

The bounded command tail also covers the source-qualified $CD8F–$CDAB
branches and $C23F/$5332/$5337 calls. Its original-media tests exercise
constructed entry states. The called routines still require integration
with the cold-start path.

## Main-loop cold prefix

The main gate authenticates and executes the JP $4210 / US $4213 transfer,
the $5D7B/$5D7D refresh, and its $45DD/$45E3 initializer call. The timed
owner preserves the inline $C141 descriptor and resumes at the source return.
The bounded tests do not establish cold reachability to dungeon movement.

The optional `FIRESTAFF_THERON_WORLD_TRACE_COLD_MAIN=1` probe samples
main-gate PCs during the world replay. An earlier JP/US replay reached
37 item milestones without observing those bank-$68 main-gate PCs.
Sampling can miss collapsed operations, so this does not prove cold-path
unreachability.

The main initializer owns the nested $C141 helper, its TII transfers and
the bounded $C761 visibility prefix. The sentinel branch scans the source
slot table and executes the $C7D4 arithmetic prefix. The non-sentinel
path reaches the regional $5136/$513B sample-preparation call and routes
its builder to the tile helper. Original-media tests exercise constructed
entry frames. The $C7F4/$C852 dispatch and post-builder paths now reach
the indexed reader and bounded far-call boundaries.

The main presentation gate covers the live $4077 call to $4DBD/$4DBC.
The zero-flag branch returns to $407A. The gate owns the optional
$45DD/$45E3 initializer calls at $407A and $4084 and the intervening
flag test through $4089. The outline prefix at $BA4A/$BACD copies its source block and calls
$5981/$5983. The helper restores the source pointer and tail-jumps to
$BA56/$BAD9. The reader loads the four-byte record and calls $B8C3/$B946.
The $FF terminator exits to $BAB4/$BB37, which copies the source block
and jumps to $59A3/$59A5. The $B8C3/$B946 surface helper computes the
stride and returns to $BA74/$BAF7. These branch tests use constructed
registers and original code. The $59A3/$59A5 helper restores the saved
pointer and jumps through the computed address. The dynamic destination
remains an explicit boundary.

The world-choice replay can additionally set
`FIRESTAFF_THERON_WORLD_VERIFY_CHOICE_TOGGLE=1` to check 51 ordered
milestones through the nested list-toggle entry at $5D0E/$5C8C. The
source-qualified caller frame is preserved. Dungeon movement remains unverified.

The visibility continuation executes the $C7A6 direction scan and nested
wrapper calls through $C7BF/$C804. The far targets and later branches
remain unverified in a live cold start.

The next outline record now runs through the horizontal and vertical drawing
call boundaries. The visibility path also covers $C877/$C8CC and the indexed
reader handoffs. Constructed source tests cover both list outcomes. Live
drawing and dungeon movement remain unverified.

The outline record executes the horizontal and vertical loops, surface address
helpers and source block transfers through the drawing-call boundaries.
The block transfers use live bus data. Timed execution budgets include the
29-cycle transfers and 8-cycle branches.

For US cold-path tests, provide the authenticated CloneCD descriptor, image
and subchannel through `FIRESTAFF_THERON_US_CCD`,
`FIRESTAFF_THERON_US_IMG` and `FIRESTAFF_THERON_US_SUB_RAW`.
Without these inputs, the record and idle paths can stop at $EA31.

When the authenticated JP raw Track 02 is selected alongside its original
CUE package, the native loader can use the independently authenticated ISO
projection to locate the CUE. The CD resolver checks the normalized data
sectors against the selected raw track before accepting the pairing.

The selector-11 nested service retains the source caller and saved item
pointer while executing the transfer helpers. Its focused original-media
test covers the mapped service path. Live dungeon movement remains
unverified.

An explicit `--save` may select a structurally valid empty Theron backup
RAM directory. The game determines whether a campaign can be continued.
Malformed directories are rejected and the supplied file is left unchanged.

Native BRAM persistence uses the last closed backup-latch transaction.
An in-progress write remains in guest memory until the latch closes, including
across the power-on to stage-two handoff. Closing the application during a
later open transaction retains the previous committed image.

An explicit `--save` path may also be new. The guest initializes its
physical backup RAM and the host creates the file after a committed write.

A short mouse click combined with a held gamepad direction retains both
physical pad nibbles until the guest reads them. The native geometry helpers
also preserve the selector-11 caller frames in both regions.

Mapped item dispatch identifies the original regional selector by its
instruction bytes. The byte at $831F can change during play and cannot
identify the region in this mapping. An unrecognized or ambiguous selector
stops mapped dispatch. The PSG follows the reference control-bit behavior
for DDA and noise, including DDA with channel-enable clear.
The selector-11 source test exercises the regional geometry and row return
through $56CE on JP code. The native live replay remains the authority for
later boundaries.

The selector-11 foreground row service retains its source caller through
the scale helper and row return. The original-media test reaches $55AD on
the JP path. Live dungeon movement remains unverified.

The original-media selector-11 test follows the RAM callback through
$551A. Live dungeon movement remains unverified.

The selector-11 test follows the nested VDC tail and row advance through
$5649 and rejects a corrupted callback. The live replay still stops before
dungeon play.

Native presentation projects the active raster into the PCE Fast display
rectangle and samples the border color per scanline. Pointer coordinates
are mapped back into the active raster and border input is rejected.
A changing dot clock suppresses the current frame until a stable scanout is available.
Private frame exports continue to use the unprojected active raster.

The indexed host currently accepts up to 256 distinct colors per frame.
The checked authentic reference captures contained at most 33 colors.
A larger palette is rejected rather than quantized.

With `--debug`, the native standard-pad frontend logs changes to the
button and direction nibbles actually sampled by the guest. The log includes
the master clock, held bits and active-low port value. Physical mouse mode
uses the serial port instead.

The selector-11 continuation also executes the first indexed pointer scan
after the foreground callback at $58EC (US) or $5966 (JP). The
original-media test follows the scan through its pointer increments and
return. The next callback and dungeon movement remain unverified in a live
cold start.

The following foreground call at $5969 (JP) or $58EF (US) evaluates the
regional marker and advances the same source pointer. Focused tests
exercise nonempty markers and the nested increment routine.
The next pair of calls preserves the selector caller while updating the
indexed pair and entering the source pointer setup routine.
The source pointer setup and its relative subroutine return are now
executed through $5025 (JP) or $501E (US). The mapped stage bytes are
checked in their live bank.
The subsequent display setup at $51CE (JP) or $5198 (US) executes its
two bounded helpers and preserves the source call frames and cycle counts
before handing control to $51B3 or $517D. The original-media test also
exercises this path through the native loaded-entry dispatcher.
The selector's record test also accepts the foreground caller at $5025
(JP) or $501E (US). The next stage copies four live display bytes and
clears $4FD1 before entering $5D0E (JP) or $5C8C (US). Tests verify the
original code windows, stack frames and cycle counts for both regions.
The display countdown and toggle now execute through $5D0E (JP) or
$5C8C (US), including both countdown branches. A chained original-media
test follows setup, copy and countdown with the same live stack. The
foreground record-cross routine also accepts the selector's call frame.
The foreground record chain checks the nested $3A79 and $4670 frames.
The display toggle executes the source graphics prefix until the nested
scale call or graphics return. The JP/US tests verify both toggle entries,
the mapped code and the saved call frames.

Pausing the native view or opening the graphics popup freezes the host
deadline clock. Resuming preserves the remaining frame time without
running accumulated frames in a burst. The native audio stream pauses
and resumes with the frame clock.

## Independent track projection check

The optional pcrecomp check uses its `tools/assets/bin2iso.js` converter
against the original Track 02 BINs. The known JP and US projections retain
224 and 225 leading pregap sectors respectively. The verifier checks the
original BIN hashes and the canonical ISO hashes after those sectors.
It creates temporary files and removes them after verification.

The JP and US projections were rechecked on 2026-12-20 with the converter
from [yeager/pcrecomp](https://github.com/yeager/pcrecomp) at
`6d55c2b293c657fb37ef3bd559e7e206ee1915b6`. The converter SHA-256 was
`57ea0f4d47b3f469af85f9bad2057c360175d8611d2235edc28b99e78f0f44b3`.
Both original track and projected ISO hashes matched. The PC lifters target
x86 and do not provide a HuC6280 native runtime.

```sh
python3 scripts/verify_theron_pcrecomp_projection.py \
  --pcrecomp /path/to/pcrecomp \
  --jp /path/to/TQJP02.bin --us /path/to/TQUS02.bin
```

Node.js and a [pcrecomp checkout](https://github.com/yeager/pcrecomp) are
required for this optional check. The native runtime has no pcrecomp dependency.
The December 19 JP and US projections passed using the upstream converter
with Git blob `ea56a0f12da539b68dd22e5f490ce8573b05de1d`. Both projected
Track 02 ISO hashes matched the known regional hashes.
The converter was checked at commit `6d55c2b293c657fb37ef3bd559e7e206ee1915b6`.

## Foreground service and movement checks

The original-media `theron_v1_native_record_cd` and
`theron_v1_native_irq_scroll` tests exercise the foreground coordinate,
VDC and CD-service return frames in both regions. When
`FIRESTAFF_THERON_SYSCARD3_RAW` is supplied, the CD-service test also checks
the System Card instruction bytes and rejects a corrupted vector.

The optional `FIRESTAFF_THERON_WORLD_VERIFY_MOTION` check accepts `control`
or `move` with the scripted cold JP replay and
`FIRESTAFF_THERON_WORLD_VERIFY_REPLAY=1`. It checks the original II-only
and II+UP observations at frame 4399 onward, including the source-owned
coordinate and pose writes. The script must match the cold12 sequence.
The native path must reach frame 4500 for this check to pass. Dungeon
movement remains unverified until both runs pass.

To run the paired JP control and movement checks and the US replay in
sequence, use `scripts/verify_theron_native_replay.py`. Set
`FIRESTAFF_THERON_JP_ZIP`, `FIRESTAFF_THERON_US_ZIP` and
`FIRESTAFF_THERON_SYSCARD3_RAW` to the original files first. The runner
keeps separate private logs and a private `summary.json` with the last
probe and replay receipts. It returns failure if any replay fails or times out.

```sh
python3 scripts/verify_theron_native_replay.py \
  --executable build/test_theron_v1_native_zip_stage \
  --output-dir /path/to/private/new-replay-logs
```

Use `--region jp` or `--region us` to run a single region. Each run
requires a fresh log directory. Use `--case jp-control`, `--case jp-move`
or `--case us-replay` to select individual cases. The option may be repeated
for different cases.

For a direct native launch receipt, use `--debug --game theron
--theron-native jp --boot-probe` with the original media in the data directory.
The boot receipt confirms the native session starts and does not establish
interactive dungeon play.

On the December 19 original-media run, direct JP and US launches returned
the native-session receipt. The strict replay still stopped before the
movement interval. The JP control reached $5919 at frame 2884, and the US
replay reached $589F at frame 2644. The source executor now preserves the
selector-11 caller through resumed indexed services. These boundaries are
from the tested revision and can advance as source support changes.

With the original JP ZIP and System Card paths already configured, the
following runs the movement check. Replace `move` with `control` and remove
the `up` event for the stationary comparison.

```sh
cold12='run@240:240,i@660:240,i@1020:240,i@1500:60,i@1620:60,i@1740:60,i@1860:60,i@1980:60,i@2100:60,i@2220:60,i@2340:60,i@2460:60,i@2580:60,i@2700:60,i@2820:60,i@2940:60,i@3060:60,i@3180:60,i@3300:60'
FIRESTAFF_THERON_WORLD_PROBE=script FIRESTAFF_THERON_WORLD_PROBE_FRAME=4399 \
FIRESTAFF_THERON_WORLD_PROBE_SCRIPT="$cold12,ii@4399:61,up@4400:60" \
FIRESTAFF_THERON_WORLD_VERIFY_REPLAY=1 FIRESTAFF_THERON_WORLD_VERIFY_MOTION=move \
ctest --test-dir build -R '^theron_v1_native_zip_stage_jp$' --output-on-failure
```

The foreground row regressions cover the regional record-parent frames,
including the US $52C8 geometry entry and the nested VDC callback and return.
The focused geometry test uses original US Track 02 bytes with a constructed
stack matching the observed live frame. The IRQ scroll test also checks the
original instruction cycle counts in the foreground call sequence. These
checks do not establish end-to-end dungeon play.

The `theron_v1_native_retry_first` test checks the exhausted-record
pointer comparison in both regions using original Track 02 instructions.
The foreground IRQ test follows the nested selected-record calls through
$5130 in JP and $50FB in US with constructed caller frames. The strict
movement replay still needs to reach the dungeon movement interval.

The `theron_v1_native_selected_index` and `theron_v1_native_selected_delay`
tests cover the selected-record index update, nested delay and saved caller
frames with original JP and US Track 02 code. The IRQ scroll test also covers
the retry fallthrough into the next pointer test and record advance. The delay
test executes the full authenticated delay loop and checks its instruction
and cycle counts. It also checks bounded loop-tail vectors. The
`theron_v1_native_live_selected` test covers the alternate selected-record
caller with a saved stream pointer and rejects corrupted caller frames.
These checks do not establish that a cold start reaches the matching branch.

With `FIRESTAFF_THERON_WORLD_DIAGNOSTICS=1`, a stopped world probe reports up
to 32 stack bytes and a 24-byte code window from mapped RAM. The diagnostic
reads no device ports. The frontend debug stack API accepts up to
`THERON_NATIVE_DEBUG_STACK_MAX` bytes and leaves the output unchanged on
failure.

The same diagnostic option enables a 64-entry history of attempted loaded
source instructions. Entries include the CPU registers, memory mapping and
IRQ ownership. The history is returned oldest first and includes the failed
attempt when the loaded executor rejects an instruction. Other owners are
not recorded. Tracing is disabled by default and does not read the guest bus. The
`--debug` native frontend also enables this history and prints it on a stop.
Turning debugging off clears the history.

The pointer fallback test covers clicks outside the supported cursor region,
held-button re-entry, short clicks, focus changes and button chords.
The selected display and toggle tests also cover the alternate regional
caller frames. The selected-delay regression follows the original JP and US
descriptor, drawing call, coordinate restoration and next row. It checks
that a damaged outer caller frame is rejected. The world-choice regression
covers the saved X/Y bytes above the original choice caller. Full in-game
mouse behavior remains subject to live gameplay verification.

The native presenter preserves the exact 8-bit RGB components produced by
VCE scanout when installing the indexed palette. The
`theron_m11_first_frame_palette` test checks the presented values against
the original capture.

The native SDL stream follows the host master volume and mute setting.
PSG, ADPCM and CD-DA are mixed before output, so separate host music and
effects volume controls are not yet applied to this stream.

Existing native BRAM files must have a valid HUBM directory before startup.
Canonical empty directories are accepted with an explicit save path. Record
checksums are checked against the System Card write preflight. Invalid files
are preserved for inspection. These checks do not establish the semantics
of individual save payloads.

The native CD-DA owner accepts an audio stop position beyond the starting
track only when every traversed track is already bound to verified audio.
The original JP and US ZIP tests compare PCM from the second track in a
multi-track range and reject missing audio and data-track crossings.

## Stage-three inline CD descriptor

The native loaded owner executes the RAM mapper at $399C and the shared
inline descriptor trampoline at $39E0 for eight callers. The trampoline preserves the
zero-page pointer, builds the CD_READ arguments from the mapped source and
returns through $3A07. The CD service checks the mapped call sites and live
return frame before accepting this path. Its return resumes the loaded owner.

The descriptor owner checks the original mapped source window with a
checksum. The checksum is a source identity guard and does not provide
replacement game data. The eight callers are checked against their bank
windows and inline descriptors.

Title clicks are delivered through the standard pad before the game bridge
starts, including when the physical mouse is selected. The optional PCE
mouse protocol latches and shifts its packet on SEL-high reads, following
the pinned PCE Fast behavior. Native dungeon entry, live movement and save
reload remain subject to cold-start verification.

Pointer projection selects the nearest representable normalized coordinate
for the active raster. The focused test covers clipped and wide rasters.
Coordinates beyond the normalized grid's resolution can still differ by a
pixel or more.

The stage-three owner also covers the $392D palette initialization and
the VDC clear loop through $3958. Each VDC port write and loop branch
retains its source timing. The focused original-track test checks the
complete write sequence and cycle count for both editions. The strict
cold-start replay remains the authority for reaching this code.

Native BRAM persistence applies the same named-record validation used when
opening a session. A checksum-valid record with an invalid Theron payload
cannot replace an existing save. The optional original-save test mutates
a private copy and verifies that the reference and good destination remain
unchanged.

The next System Card calls at $3958 and $395B clear the video interrupt
flags and execute the VBlank wait. The wait retains CLI and the live
$2241 counter comparison at instruction boundaries. Focused tests cover
the nested VDC setup, the polling branch and the immediate-return path.

The stage-three geometry call at $3964 executes the System Card VDC mode
routine and reaches the $396F geometry request. The source checks include
the caller and System Card bytes, with separate stack guards for shared
BIOS vectors.

The geometry and video setup returns to $4000 with the work window
mapped to bank $68 in the observed cold-start trace. The first descriptor
contains regional stores to $42B4/$42B5 for JP and $42B7/$42B8 for US.
The native owner covers the following VDC and palette setup, System Card
waits and interrupt setup. The regional seed routine at $464A/$4650 reads
the live timer twice and returns to $4038. The scene prefix at $4190
initializes regional work bytes and reaches the BAT gateway at $41A7.
The native boot bridge executes the far wrapper, BAT upload, live VBlank
waits, work-area initialization and the subsequent table-clear routine.
The clear routine executes its source block transfers and restores the
saved bank. The scene-table call retains the live mapper changes. The
$4167 gateway uses the timed scene owner with the startup descriptor.
Live JP/US runs return to $416E with MPR3=$69 and MPR4=$6A, then
reach $4185 after the outline. The latest strict replays pass the
$C27C actor far call and return through the trampoline to $418A/$418F.
They pass the nested bank-$6C calls at $D3D7/$D4E4 and reverse
trampolines at $4578/$457E, then pass $CBE4/$CBF7 and reach the next
far call at $CBE6/$CBF9 before dungeon entry.
The $416E continuation,
$4172 mapper, $4175 outline, $418A initializer, startup refresh, and
regional far trampolines have focused original-track tests. The actor
prefix, nested bank-$6C routines and US slot search also have bounded
tests with constructed caller state. The alternate $4045 path has
focused tests through the first hardware call.

Live cold-start dungeon entry remains unverified.

The BRAM lifecycle test uses an authenticated original JP save and a
private destination. It exercises the mapped guest write interface and
the production persistence routine with a controlled clock, including
debounce, interrupted writes, closing and reopening. The test drives the
writes directly and does not establish that the game reaches its save UI.

Projected incremental scanout samples pixels at the horizontal draw phase
derived from the live VDC timing registers and VCE dot clock. Focused
tests cover all three dot clocks and palette writes before the sample.
Projected scanout samples VBlank status after the horizontal lead-in and
commits IRQ1 two high-speed CPU cycles later. The clock still approximates
sprite collision, overflow and non-VBlank SAT completion at line boundaries.
CPU device access remains instruction-granular, and wrapping-line samples
are immediate. These limitations can affect timing-sensitive scanout.

Native keyboard movement honors the shared DM1 movement bindings, including
the two configured slots. The physical Run and Select keys remain available.
The keypad aliases continue to work when they are unbound.
A second mouse button can join a held world gesture at the same target.
Moving the pointer while dragging retains the original target until release.
Projected scanout also latches the background Y counter at draw time.
A BYR write during horizontal lead-in can affect the next sampled row.
Standalone line scans retain their immediate latch behavior.

The startup scene owners execute bounds updates, the $D55F initializer,
digit accumulation, index calculation and regional output loops at
instruction boundaries. Original JP/US track tests cover source and
stack guards. Strict cold replays execute the JP $DABB and US $DBF6
output paths and reach $4622/$4628 after the nested $DDB3 call. The
second scene call has an additional return word, which its source owner
checks separately. Dungeon entry, keyboard
and mouse movement, and game-driven save/reload remain unverified end to end.

The startup owners now cover the $D75E far wrapper, the regional $D2B7/$D2CA
comparison and direction prefix, and the $C200 clip descriptor handoff in
focused original-track tests. The strict JP/US cold replays reach bank $6A:$D663/$D676 after the
$CF57 far call. The $CF3A frame includes the reverse trampoline. Focused
tests cover the far wrapper and its bounded target prefix. Native dungeon
entry, interactive movement and game-driven save/reload still require
end-to-end verification.

The $CF57 cold-start frame enters $D663/$D676 with SP=$EA. The nested
$5D50/$5D52 and $5B97/$5B99 owners validate the retained return words
and saved bank bytes. The $D73B/$D75E owners accept the $CF31 and
$CF57 frames at the same stack depth. The sprite row path continues
through $C525 and checks the bank restored at $C1F4. The latest strict
JP/US replays reach $D3FF in bank $6C. Dungeon interaction and game-driven
save/reload remain unverified.

The $5034/$5039 reference call returns to $CC32/$CC45 with the
$69 saved bank on the caller stack. The native bridge checks that
frame while executing the reference continuation and sprite far
calls. The original JP/US strict replays reach $CC95/$CCA8. The
focused suite passes 63 startup tests and 16 input, BRAM and bridge
tests. Interactive dungeon entry and game-driven save/reload remain
unverified.

The reference item and sprite tile paths now execute through the native
bridge. The $CC95/$CCA8 low-type call validates its caller frame,
runs the $5179/$517E helper and returns through the reference loop.
The focused original-track suite passes 64 startup tests and 17 input,
BRAM and bridge tests. Strict JP/US replays reach $CC55/$CC68.
Interactive dungeon entry and game-driven save/reload remain unverified.

The $CC55/$CC68 projection now executes through the mapper and regional
table selection. Original JP/US cold replays reach $CCB7/$CCCA with
bank $6B mapped in slot 3. The focused suite passes 65 startup tests
and 18 input, BRAM and bridge tests. Native dungeon entry and game-driven
save/reload remain unverified.

The regional slot selection loop and occupancy recheck now run through
the gateway JSR at $453A/$4540. The strict original replays reach
that gateway. The focused suite passes 66 startup tests and 19 other
tests. Direct native boot probes pass in both regions. Dungeon entry,
live interaction and game-driven save/reload remain unverified.

The selected scene now executes the inline-bank gateway, its reverse
transfer, the slot index and the regional slot stores. Strict original
JP/US replays reach $D81B/$D82E. The focused suite passes 69 startup
tests and 19 other tests. Native dungeon entry and game-driven
save/reload remain unverified.

The selected $D663/$D676 routine now executes its arithmetic and reaches
the nested $5D9D/$5D9F call with its source caller frame. The focused suite
passes 70 startup tests and 19 other tests. Strict original JP/US replays
reach the nested call. Dungeon entry and game-driven save/reload remain
unverified.

The selected scene now executes its $D839/$D84C far call, the
$D663/$D676 nested object call and the $54AB/$54AD direction lookup.
The source-bound bridge checks the selected caller frames and routes
the $5BE4/$5BE6 return path. The focused suite passes 73 startup
tests and 19 other tests. Strict original JP/US replays reach
$51C5/$51CA. The BRAM lifecycle test uses the authentic JP menu-only
reference and progressed US reference with controlled guest writes.
Dungeon entry, live movement and game-driven save/reload remain
unverified.

The selected direction reader and MPR4 mapper now have separate
frame-qualified bridge routes. The $CF91 classification and fallback
prefix and the selected draw prefix also have focused source tests.
The suite passes 73 startup tests and 19 other tests. Strict original
JP/US replays reach $5DA2/$5DA4 after the far return. Dungeon entry,
live movement and game-driven save/reload remain unverified.

## Selected scene type and reference gateway

The selected scene executes the regional $5C1F/$5C21 type branch and
its source-bound comparisons and return paths. The selected $D2ED inline
command runs through $453A/$4540 with its own caller frame. The $CF91
reference call uses a separate far gateway frame. Its saved bank is $6A
at $21F0, with the outer $69 at $21FB. The reverse helper returns to
$4622/$4628 before the bank is restored and execution resumes at
$D83E/$D851. The original JP and US track tests exercise these boundaries
and reject altered frames.

The focused suite passes 73 startup tests and 19 input, BRAM and bridge
tests. The strict replay crosses $45DD/$45E3 and the $44E7/$44ED mapper,
reaching $514B/$5150 in the selected reference builder.
Native dungeon entry and game-driven save and reload remain unverified.

## Regional backup writes

The original JP file-manager overlay requests a $0193-byte write, while
an existing DMS-SG.001 record can retain the $01A9-byte record layout.
The System Card fast path accepts this exact zero-offset write into an
existing named record and preserves its six trailing bytes. A differential
test compares the result with the original System Card instructions using
an authentic JP backup image in memory. Other names and short lengths
remain rejected. Admission of newly created $01A3 records and the live
file-manager caller remain open pending validation of their consumers.

The selected $D858/$D86B far call also has a separately tested $CDE0/$CDEE
entry and return frame. The reference builder's subsequent projection
steps have focused original-track tests. The selected product helper and
second mapper still require their own caller-frame adapters.

The selected reference projection now executes the product and second mapper.
Strict original JP/US replays reach $52C5/$52CA after the alternate
lookup branch. The next helper retains the selected outer frame and
requires a separate return adapter.

The alternate lookup now executes through its reader and calls the
reference builder recursively. Strict JP/US replays stop at $5142/$5147
with the nested frame at SP $E3. The next builder instance needs its
selected recursive frame adapter. The $D85D/$D870 post-far range path
and $58E4/$58E6 helper have focused original-track tests.

A [natural JP reference capture](source-lock/theron-natural-jp-movement-2026-12-19.md)
reaches the dungeon and shows movement using Button II with directional
inputs. Its backup RAM contains no progressed save. Native dungeon entry
and a game-produced save and reload remain unverified.

The selected $D8D2/$D8E5 scene tail now executes its source-bound branch,
optional setter call and counter increment. Strict original JP/US replays
return through the gateway and reach $CC9A/$CCAD. Native dungeon entry
remains unverified. A separate [original recruitment capture](source-lock/theron-natural-jp-start-recruit-2026-12-19.md)
records the normal controller inputs and the limits of the reference evidence.

The source-bound $CC9A/$CCAD branch now reaches the inline gateway at
$CD3F/$CD52 in strict original JP/US replays. The gateway callee and its
selected return frame remain the next live boundary.

The selected $CD3F/$CD52 gateway and neighbor path now reach the index
routine and return to $CDA1/$CDB4 in strict original JP/US replays.
The next caller remains open. The [natural motion input receipt](source-lock/theron-natural-motion-input-20261219.md)
records one changed position transfer with same-frame host and controller
port observations. The exact guest branch and native gameplay remain
unverified.

The selected neighbor index and slot loop now reach the source-bound
$5D8B/$5D8D call in strict original JP/US replays. The merged Debug build
passes the focused source, input, backup and tooling tests. The selected
child gateway and its return remain open.

The selected $5D8B/$5D8D wrapper now authenticates the inline
$6E:$CA9A descriptor and preserves its selected caller frame through
the gateway. Strict original JP/US replays reach $CA9A. The selected
target body remains the next live boundary.

The selected $6E:$CA9A target now executes its source-bound prefix in
strict original JP/US replays, reaching $CAA2 after the gateway return.
The later branches and their callees remain open.


## 2026-12-19 — continue the selected tile builder

The selected slot path now executes the source-bound comparisons, pointer
reader and tile builder with the direct or nested caller frame. Strict
original JP and US replays reach $CACA after the builder returns. The
subsequent slot continuation remains unverified. The bridge tests cover
both frames and reject crossed frames.

The regional map test also verifies the original column pointer lists
for all seven dungeons in each region. The pointers confirm the stored
dimensions are counts and the source columns use the recorded height.


## 2026-12-19 — verify short JP backup writes through reopen

The native backup lifecycle test now exercises the JP $0193-byte write
into an authentic $0199-byte reference record. The test changes a byte
in a private copy, verifies the six-byte suffix survives, persists the
committed snapshot and reopens it. This covers the BIOS write boundary
and persistence. A game-driven save and reload remain unverified.


## 2026-12-19 — continue both selected slot returns

The direct $CACA path now copies the source pointer and calls the regional
$4FC2/$4FC7 ground lookup. Strict original JP and US replays reach those
call targets. The separate $CC3C branch has source-bound mapper, pointer and
nested builder handling with focused tests. Its live reachability remains
unverified.


## 2026-12-19 — verify blank creation and remapped Button I

The System Card regression now checks the JP file manager's blank
creation and both read lengths. The longer read leaves the six-byte tail
untouched. See the [regional source note](source-lock/theron-regional-blank-create.md).

Native dungeon input now follows the shared Attack key binding for
Button I, including held and event input. Native Z and Return aliases
remain available. The title retains its physical Space behavior.


## 2026-12-19 — honor explicit JP CUE ownership

Native launch accepts an authenticated explicit JP CUE and keeps its
companions bound to that descriptor. A regional mismatch or invalid
selected CUE is rejected before sibling archive discovery. The native
debug regression checks both rejection cases and the JP launch.

The [regional blank-create verifier](../scripts/verify_theron_regional_blank_create.py)
checks the original JP and US file-manager overlays and operands.


## 2026-12-19 — bind selected ground lookup and square calls

The selected $CACA path now borrows the timed ground lookup and returns
through the authenticated $CAD9 gateway frame. The alternate $CC3C
path preserves its mapper and nested builder frames. The $CADA square
call reuses the scene-reference owner and restores the selected slot
frame. Strict original JP and US replays reach $CAE1. The next mapper
call and later gameplay remain separate verification boundaries.


## 2026-12-19 — continue the selected mapper and type paths

The selected $CAE1 call now uses the timed mapper and restores the
slot frame at $CAE6. The alternate full-slot type check and its two
branches have original-byte tests for all input values. The full
$5034/$5039 projector remains a separate handoff. Strict original
JP and US replays reach $CAE6.


## 2026-12-19 — continue selected slot comparisons

The $CAE6 path now executes the source-bound sentinel and ground
comparisons and the second timed mapper call. Strict original JP and US
replays reach $CBAA. The matching square-call branch has focused
original-byte coverage and remains a separate continuation.

## Selected slot continuation

The selected slot path clocks the regional tile lookup, comparison loop,
projector and scene-state transfer with source-qualified caller frames.
Strict original JP and US replays reach $CBCB and $CBDE in bank $6A
respectively. These boundaries precede verified interactive dungeon play
and a game-driven save and reload.

The selected scene return now hands ownership back to the slot dispatcher.
The native bridge routes the type and pointer calls through their bounded
source owners. Original JP and US strict replays reach the next far call
at $CE02/$CE15. File-manager regressions cover cursor movement, clamping,
nested sound dispatch and return using original Track 02 bytes. A
game-driven save and reload remain unverified.

The selected $CE02/$CE15 far wrapper now returns to $CE07/$CE1A with
its authenticated caller frame. Strict original JP and US replays reach
$CF02. The child continuation and interactive dungeon play remain open.
The file-manager regression covers the successful lookup through the
joy return and $40E1 dispatch to $45EB.

## Selected startup frames and host input

The $CF02 regression covers both the original caller frame and the deeper
selected-slot frame for JP and US. It checks matching and mismatching branches
and rejects corrupted stack bytes. The startup tile regression follows the
original $6040 stream through the $422D call and $4230 return. These focused
checks use authenticated Track 02 bytes with controlled caller state. Strict
cold replays still stop at $CF02, before interactive dungeon entry.

Native Attack bindings can use former movement aliases after those movement
bindings are removed. The movement resolver leaves the rebound key for Button I
in both held and edge input paths. The SDL relative-mouse helper owns only the
mode it enables and releases it on pause, focus loss, overlays and close.
The default native pointer route remains available.

## Optional physical mouse

Use `--theron-native jp --theron-native-mouse` or
`--theron-native us --theron-native-mouse` with the selected original media.
The option attaches the native PCE mouse after the firmware handoff. Without
it, the standard pad and absolute host pointer remain the default. Relative
SDL mode is owned only while the native mouse has focus. A missing native
edition is rejected with exit code 2.

## Selected child admission and scanout timing

The selected $CF02 callee is admitted through the startup bridge only with
the expected bank and complete caller frame. Strict original JP and US
replays reach $CE07 and $CE1A. Their next far calls remain open. No live
dungeon movement or game-driven save and reload has been verified.

Incremental scanout reads horizontal timing at the first active draw.
Blanking changes can resize the staging raster within its capacity and
non-overlap contract. Active-line changes remain unsupported.

The original JP and US ZIP native stage tests pass through the recorded
input path to $48AE. The strict cold replay remains at the later far-call
boundary described above. These checks cover separate startup paths.

The selected $CE07/$CE1A far call now enters $6B:$C7C6/$C7D4 with
its authenticated nested frame. Focused JP and US tests cover the inline
helper, local branch and corrupted frame rejection. The next far call and
interactive dungeon handoff still require strict replay verification.

The selected $6B:$C7C6/$C7D4 continuation now follows the local
comparison branches to their next call boundaries. Focused original JP/US
tests cover the direct return and all three call boundaries.

## Resident save transport

The loaded-game backup service admits the authenticated $DE69/$DEF8
read and write callers for the three $86-byte DMS-SG.001 slot bodies.
The write preserves slot padding and the remaining records. Focused tests
exercise original System Card page bytes and reject corrupted frames and
descriptors. The live $DE21 serializer and game-driven save and reload
remain unverified.

The game owner now resumes after a qualified resident backup service. The
loaded owner retains its separate return route. The fixed cold replay receipt
requires the expected input mask and exact stopping frame.

The selected $CE07/$CE1A call is routed through the play owner even when
the separate reference flag is clear. The far-call clock includes its JSR.
A source-backed bridge regression checks the live selected frame.

The authenticated US resident serializer now executes $DE21 through
$DEF8 one instruction at a time, retaining the live stack and bus. Tests
cover the six ordinal values, three slots and both read outcomes using
original page and RAM captures. The BIOS calls are isolated in this test.
The $DEFB continuation and live gameplay invocation remain open.

The selected $C7E5/$C7F3 zero-selector call now retains MPR6 and
enters $68:$4927/$492D with the reverse trampoline on the stack.
Original JP/US far-entry tests cover the selected frame and restoration.

The JP resident serializer uses its own authenticated Track 02 code and
regional addresses. Both editions pass the bounded serializer test, with
US captured RAM supplying controlled input values. This does not establish
a live JP save or reload.

## Selected bitmap handoff

The $4927/$492D child and selected $C7F5/$C803 mapper execute with
individual clocks and the live nested stack. The $B920/$B9A3 bitmap
prefix and its inline helper likewise use instruction timing. Original JP
and US tests cover the nested frame and bitmap handoff. The bitmap body
after $B92A/$B9AD remains open.

The resident BRAM transport accepts the original JP and US game-body call
frames using their region-specific setup fingerprints, slot ordinals and
name pointers. The original JP Track 02 page and US page are exercised with
controlled RAM in the game-body tests. This coverage does not establish a
naturally reached save call during interactive play.

The selected startup bitmap path now executes its source-qualified rectangle
setup, nested address calculation and block copies through the pixel-writer
call. The zero-dimension branches have separate original-media regression
coverage. Pixel output is covered below.

Resident save dispatch checks the original JP or US program fingerprint before
claiming overlapping addresses used by other loaded routines. The loaded
startup text regression covers this overlap.

The resident serializer's CD_READ handoff now checks the original JSR frame,
mapped program and live sector descriptor. The timed CD owner can return to
the regional serializer after the transfer. Focused tests cover admission and
corrupted state. The timed CD coordinator is also tested against original JP and US media.
Controlled serializer entry reads four sectors and verifies the complete
8 KiB destination before the regional return. A public boot bridge test
also checks the loaded-to-CD handoff and return with controlled serializer
entry. A complete game-driven save and reload still requires interactive
verification.

## Selected bitmap pixel output

The selected rectangle path reaches the regional pixel writer at JP $B9A1
or US $BA24. The source-qualified writer retains the caller stack and
executes the edge masks, VDC setup and pixel operations against live memory.
The TII and TAI transfers drain on the loaded device clock across frame
boundaries. Interrupt arbitration resumes after each transfer completes.

The mask routine has separate ownership and verifies its original code and
lookup tables. Focused regional tests exercise the selected branches and
transfer timing. The caller continuation and a naturally reached playable
dungeon still require verification.

## Selected bitmap clipping and return

The selected bitmap resumes its regional clipping loop after pixel output.
The zero-dimension path uses a clocked RAM block transfer and the inline
return helper restores its caller frame. Focused original-media tests cover
both regions and the clipping branches. The caller continuation remains
under development.

## Resident serializer sector validation

The CD handoff checks the sector against the saved source value and the
regional selector. Original-program tests cover the direct and indexed
paths, including the high bit of the source value and descriptor corruption.
Interactive save and reload remain unverified.

## Native boundary diagnostics

With `--debug`, a native execution boundary reports the CPU registers,
all eight memory page registers and the next eight stack bytes when the
main RAM mapping is available. Unknown bytes are printed as question marks.
The diagnostic reads only main RAM and leaves device registers untouched.

## Selected direct scene call

The $4933/$4939 caller enters the regional $BA4A/$BACD routine. Its
RAM-to-RAM TII drains on the shared clock, followed by the inline helper
at $5981/$5983. The helper supplies the selected outline entry and retains
the original far-call stack. The scene-main source adapter checks that
stack before executing the outline.

The outline's final RAM transfer runs on the shared device clock for 143 CPU
cycles. Interrupt arbitration resumes after the transfer completes, including
when the transfer crosses a host frame.

The selected C7 sprite caller uses a separate stack-qualified route through
its inline helper and descriptor. Its alternating transfer runs on the shared
clock. The scene command's tile query also retains its own return frame while
using the existing tile gate and lookup owners.

The selected row setup retains its outer frame while modifying the two
instruction operands. The command continuation after the tile query preserves
its return frame and selects the next source branch.

The pcrecomp BIN-to-ISO converter was also checked against the original JP
and US Track 02 images. Both projected payloads matched their registered
regional hashes after the respective pregaps.

The row and selected C7 bitmap callers use distinct stack frames for the
same mapped initializer. Their shared transfer and inline helper are dispatched
before the older bitmap caller when the frame matches. The selected C7
post-sprite branch and command reference wrapper retain their original return
frames through their next calls.

The selected ground call preserves its enclosing C7 frame through the
$46D2/$46D8 handoff. The command's indexed type reader and classification
are covered through $C27A and $C446. Interactive dungeon entry and save
and reload still require a successful native replay.

The attribute reader and mode check continue through $C27D and
$C44C/$C48B with regional source and return-frame validation.

The selected ground callee returns to $C72B/$C739. The row callback's
reverse trampoline uses its own selected-frame guard before continuing
through the timed row owner.

## Dungeon format reference

[Dungeon Master Encyclopaedia](http://dmweb.free.fr/games/therons-quest/)
describes the seven dungeons and the between-dungeon save rules.
[Greatstone's format documentation](http://greatstone.free.fr/dm/) describes
related Dungeon Master resource formats and provides a useful comparison for
shared structures. Theron-specific behavior is checked against the original
regional media and executable source windows.

The [Theron's Quest Dungeon Format study](https://dmbuilder.sphenxmusics.fr/files/Theron%27s%20Quest%20Format.pdf)
by Sphenx lists US dungeon offsets and the regional text differences. Its
published US Track 19 MD5 matches the locally verified original image
(`51b40a17b92a30339957ba564aa0015c`). The native loader keeps separate JP
offsets and validates the original regional data. The study's unresolved
decoration fields remain subject to source verification.

The selected ground band reaches $48A8/$48AE with the original inline
descriptor and caller frame. The bridge retains ownership of the inline
helper across its instruction steps and rejects altered source bytes.

The ground rectangle maps its bitmap bank through $44FB/$4501 and reaches
$B920/$B9A3. Its caller frame remains distinct from the sprite bitmap frame.
The command's bounded copy operations use the shared transfer clock.

The JP file manager's source-proven blank creation record can persist and
reopen as a zero-filled BRAM placeholder. It has no selected save slot and
cannot establish a playable save. Populated short records still require
source-backed validation.

The selected ground bitmap retains four additional stack bytes through its
body, clipping and inline return. A separate original-media test checks the
$4997/$499D caller and the return to $C746/$C754.

The command's palette mapper and collision comparison retain their nested
return frames through $C4DC/$C6FC. The far-entry branches still require
their own source-qualified continuation.

The selected ground return executes the first-band continuation at
$C746/$C754, including the second-band mapper and the $5DE1/$5DE3 setup.
The $5D97/$5D99 call retains its selected outer frame for the next far-entry
continuation.

The selected ground far entry now maps $6E:DDB3 and restores $6B through
the original wrapper. The command's two far entries map $6F:DAC3/$D07F
and preserve their distinct caller frames. Their callee owners remain to
be connected to the native bridge.

An optional [static dungeon scanout test](source-lock/theron-jp-dungeon-static-scanout.md)
compares the native renderer with pinned private JP state and screenshot
references. All 64,000 sampled pixels match. This test does not execute
gameplay or establish movement.

The second ground bitmap band now returns through $C750/$C75E with its
separately validated frame. The selected $6E:DDB3 child executes its
table-directed work and returns through $5D9C/$5D9E to $C764/$C772.

The [observed JP motion receipt](theron-observed-motion-jp.md) records
coordinate changes from an isolated original-game run. Its private trace
validator checks source and artifact identities. A native movement receipt
remains required.

The selected ground continuation clocks the $C764/$C772 TII into the
live inline descriptor and enters $5E3A/$5E60 with its caller frame.
The command far targets validate their nested inline helper and bounded
continuation through $DAC9 or $D08C. The following operations remain separate.

## Selected ground glyph prefix

The native bridge executes the JP $5E3A and US $5E60 wrapper and its
inline mapper, then clocks the first glyph's 24-byte TII. The following
four instructions reach JP $A421 or US $A2A4. The shared glyph loop remains
a separate continuation. Original-media bridge tests check the source bytes,
caller frame, register preservation and transfer timing.

The command target has bounded source tests through its two RAM transfers
and tile-builder JSR. Native live movement and a stage-completion save and
reload remain unverified.

## Selected glyph loop and command builder

The selected ground glyph address loop now executes through the regional
wrapper return at JP $5E52 and US $5E78. The bridge clocks the source
instructions and nested RAM addition helper. Tests cover zero and multiple
row additions and reject altered source and caller frames.

Both selected command paths execute the tile builder and return to their
respective callers at $DADA or $D08F. The first path continues through its
MPR3 mapper to $DAE5. The second reaches the $CF8F drawing call in bank
$6F. The remaining drawing paths and live gameplay are still open.

The first selected command now executes its source table scan, clocks the
two-byte return transfer and restores the far caller. JP/US bridge tests
cover an empty table and a matching row.

## Ground return and command drawing

The ground wrapper clocks its reverse transfer, executes the actual RTS
at $C7DD/$C7EB and restores the inline context to $C811/$C81F. The selected
caller then loads its source table entry and calls $C81E/$C82C.

The second command executes the negative-table loop and the coordinate
calculation at $CFB1. Its drawing path validates the far gateway to
$6E:$CE24 and the return to $D01D. The bridge clocks the tile builder's
caller and the following two-byte transfer. The timed scene resumes
after the first command and the Japanese second command. The US
$C474 target and further drawing work remain open. Native movement and
a game-driven save and reload remain unverified.

## Command drawing and selected ground continuation

The ground caller executes the inline gateway at JP $C81E / US $C82C
and returns to $C822 / $C830. The strict cold replays currently stop
there with zero observed position changes.

The command drawing path executes the $CE24 prefix, clocks the $CE51
transfer and runs the interior tile builder through $CE68. The marker
loop executes through the exhausted return or its graphics and service
handoffs. An independent instruction oracle compares its registers,
cycles and memory on controlled original-media cases. The US $D0B0
command also has a bounded
address and empty-record path through the reverse gateway to $C479.
Its positive and drawing branches remain open.

The original-media tests exercise these bounded paths and reject damaged
caller frames. The native debug launch test covers both regions. These
checks do not establish live movement or a game-driven save and reload.

The $CC87 inline helper now returns to $CC8B and branches to $CC94
or $5026/$502B. The following calls remain separate owners. Differential
tests cover the pointer carry and both comparison branches.

The selected ground caller continues from $C822/$C830 through the local
setup and self-modifying coordinate writes to $5E3A/$5E60. This call has
a distinct stack frame. Original-media differential tests cover the
caller through that handoff. Its wrapper and live gameplay remain open.

## US third-command attribute and drawing path

The US third command executes its positive attribute path, coordinate
mapper and selector. The drawing path retains the third command's distinct
stack frame and resumes its decrement and branch after the nested return.
Timed transfers and external calls remain separately bounded. Controlled
original-media tests compare the positive path against independently fetched
instructions, including cycles, registers, mapped banks and memory.
The strict replay still stops at the selected ground wrapper before live
movement or game-driven save and reload.

## Selected ground return and scan

The wrapper calls a second glyph helper at $A48C/$A319 before restoring
its registers and clocking the reverse TII. Both wrapper owners retain
the distinct first and second stack frames. The mapper executes TXA
before the jump and uses the resulting pointer. The first targets are
$C772/$C780 and $C84C/$C85A, respectively.

The selected-slot loop executes its band tests at $C772/$C780 before
the far RTS at $C7DD/$C7EB. The second loop advances its descriptor at
$C84C/$C85A and returns to the caller for the next iteration or restores
the outer frame. The bounded owners have original-media opcode tests.
The first drawing call at $4958/$495E executes the mask and descriptor
setup with the selected-slot frame. Its bitmap transfer uses the shared
device clock. The extra glyph handles the regional register prefix,
nested address calculation and far gateway. Its two-byte RAM copy is
interrupt-atomic. The bounded far target reaches $B920 on JP and $DA89
on US. Their subsequent caller frames remain separate handoffs. These
checks do not establish live movement or a native save.

The US third-command $D129 call reaches its pointer reader and tile
builder with the $D12B return frame. The $D176 collision entry executes
its inline helper and timed RAM TII through $D132. The collision body
executes through $D198 and leaves the next called owner or return to its
caller. Original-media tests cover the source and controlled branches.

The US nested glyph executes the address calculation at $A132 through
the JSR to $44F7. Original-media opcode tests cover registers, flags,
cycles and memory. The $44F7 callee and the JP $A144 path remain open.

The US $44F7 mapper now restores its caller and resumes at $A156.
The US $DA89 memory TIA executes on the shared device clock through
$DA90. The JP glyph caller uses its own qualified $B920 bitmap frame
and reaches $B92A. Original-media tests cover the distinct frames and
clocked transfers. Live movement remains unverified.

The US post-TIA caller executes $DA90 through the BSR to $DAAC,
retaining the VDC helper return frame. The helper remains a separate
handoff. Original-media tests check the instruction results and timing.

The US glyph row loop executes $A156 through $A171 and reaches $A172.
Original-media tests compare instruction state, memory and timing.

The JP glyph bitmap caller executes the rectangle body through $B946
or its $B985 empty exit. The original selected bitmap body uses the
distinct glyph stack frame. Original-media tests cover both exits.

The JP nested glyph dispatch executes $A144 through $A18F and leaves
the compact $A2B6 or BIOS $A190 handoff. The US $DAAC VDC setup and
clocked $DAB7 TAI reach the $DABF TII boundary. Original-media tests
cover the dispatch branches and VDC transfer.

The US glyph row loop reaches the first tile BSR at $A178, leaving
its return frame at $A1D3. The source-bound test compares the entry
instructions with the original bytes and stack effects.

The JP glyph bitmap tail executes its clocked copies and rectangle
addressing through $B9A1 or the empty $DA40 exit. The US VDC helper
executes its twenty RAM copies, VDC transfer and return to $DAA3.
Original-media tests cover the distinct caller frames and clocks.

The game-origin save CD read can replace the program at $4000 with a
different startup entry. Original JP and US Track 02 sectors show a fixed
entry at user LBA $3C3 and six slot entries at $3C7+4*n. The fixed entry
clears zero page through a clocked TII and writes $2700=8. Slot entries
write $2700=9 and their slot number to $2701. Both call CD_FADE, set
$FF=1, and call the System Card PSG dispatcher. The dispatcher checks the
source and the distinct return frame, then restores MPR6=$6D.

The native bridge arms this path only after the game-origin save CD read
returns. Original-media tests cover the seven entry variants, corrupted
source and caller frames, and a controlled CD read through fade and PSG
return. The next instructions at $4019 or $4015 remain a boundary.
These tests do not establish that interactive play reaches the save UI
or that a saved game can be reloaded.

The selected ground return can also arrive from the loaded owner after the
wrapper restores MPR5. The bridge resumes the existing timed return only
when the regional source bytes, stack frame and VDC pointer match.
Original-track tests cover both arrivals and reject altered frames.

The post-PSG initialization executes the regional fixed or slot entry
through the VDC setup and clocked VCE clearing loop. The original JP and
US tracks share these instructions. Tests cover all seven entries, their
writes and instruction clocks, and reject altered source bytes. The next
System Card call at $4040/$4044 remains a boundary.

The loaded RTS drains its clock before the selected ground return is
admitted. A bridge test covers the handoff and a rejected stack frame.

The next post-save System Card call now executes its source-qualified
VDC setup return and branch. The original JP and US tracks and System Card
ROM verify the fixed and slot paths through the next regional call at
$404B/$4047. Interactive save and reload remain unverified.

The regional post-save call now executes the slot-specific initialization
prefix and hands its nested frame to BM_READ. The original JP and US tracks
and System Card ROM cover the seed instructions and service call. The
continuation after the service remains a boundary.

The opt-in physical PCE mouse maps right and left to the source wire bits
0 and 1. SDL held and edge events use the same mapping. Standard-pad
pointer behavior remains unchanged. The source startup consumer reads the
device as a pad, so these tests do not establish mouse-aware dungeon input.

The post-save BM_READ call includes the regional wrapper's additional
return frame. The native owner validates that frame and executes the
successful return through the wrapper, VDC mapping setup and the next
TII boundary. A nonzero result reaches the separate BM_WRITE boundary.

After a successful BM_READ return the post-save path executes the source
VDC mapping and schedules the clocked TII from $4000 to $6000. The slot
and recovery lengths differ. Tests cover both lengths against original
tracks and the System Card. The following instruction remains a boundary.

The active ground continuation takes priority over the selected bitmap
tail when both recognize the shared return helper. A bridge regression
covers this overlap. Full native movement remains unverified.

The post-save TII is followed by the source mapper chain. The native
owner checks the copied bytes before switching execution to the destination
bank. The $FFF5 bank value is derived from the verified System Card and
is provided by the native service when no ROM is bound. Tests cover both
ROM-bound and native operation. The next BSR remains a boundary.

## Composed startup and input checks

Original JP and US media tests now cover the loaded video initializer,
RAM helper, geometry setup and VBlank return through $8021. The selected
second ground renderer continues through the glyph transfer, nested
dispatch and inline return. These checks use bounded source and stack
validation. The enclosing gateway remains under development.

ADPCM tests cover rate changes during playback, final-byte decoding,
command readback and decoder reset on a new play command. With a native
mouse selected, the SDL Start/Back defaults also supply Run/Select.

The strict cold replay still stops in the ground return path with no
position changes in either region. Native dungeon movement and a
game-driven save and reload remain unverified.

The JP $01A3 BRAM record can persist its first two complete $86-byte
slot bodies. Controlled source writer tests cover all six campaign
mask values in JP and US. The third JP body expands the record to
$01A6. Tests compare the resulting directory with the System Card
routine, including a following record. A live in-game save and reload
remains unverified.

## Disassembling an original stage-two bank

The optional cc65 `da65` tool can disassemble a bounded HuC6280 window
from an authenticated raw or 2048-byte ISO Track 02. Supply an existing private
scratch directory for the temporary window.

```sh
python3 scripts/disassemble_theron_track02.py /path/to/TQJP02.bin \
  --bank 0x6a --address 0xce0c --length 2 --scratch-dir /private/scratch
```

The bank offset follows the stage-two source layout. The listing is
linear, so inline descriptors and data need separate interpretation.
Runtime-modified RAM is outside this source view. Keep listings private
because they contain original game bytes.

## Interpreting movement and BRAM receipts

The optional `--require-bram-change-after-move` flag on
`scripts/verify_theron_motion_receipt.py` requires a changed BRAM return
whose begin event follows a changed TII destination. Startup initialization
can change BRAM before movement, so `--require-bram-change` alone cannot
establish a later save. Temporal ordering alone cannot establish that
a save completed or that a subsequent load restored the game.

A private JP PCE Fast receipt supplied 72 same-frame TII pairs to the
native command probe. The probe passed and 68 pairs changed coordinates.
The recorded BRAM changes preceded those movements. This check covers
the command owner and input adapter. It does not establish a native
interactive playthrough or a game-driven save.

## Selected caller and save handoff

The selected glyph returns to the regional slot caller with its live
stack frame. The native path executes the coordinate decoders, mapper,
tile transformer and selected-slot operand stores. The nonempty and empty
branches retain their distinct call frames. Original-media tests exercise
both branches through their next bounded handoffs.

The main-loop call at $4084 can enter the resident save prologue with
its own authenticated return frame. A bridge test checks transfer to
the game-owned serializer and rejects a corrupted frame. This test begins
at the controlled handoff. Interactive save and reload still require a
complete game-driven run.

Direct JP and US `--debug` runs now pass the indexed $4842 prefix and
reach the bank-$80 $4BE7 call. The $4BE7 bytes in that mapping differ
from the similarly addressed bank-$82 routine. The native continuation
requires its own source and caller-frame validation.

The bank-$80 $4BE7 routine now executes the RAM writer at $37A0 and
returns to $484B. The writer comes from the earlier stage-two CD read
of sector $3E3. Both original regional direct debug launches reach
$49FB. A read-only JP live probe confirmed the writer bytes.

The selected slot's two-byte TII advances the video clock before its
regional far call. The empty-slot helper resumes its caller through
the next regional call or return. Native dungeon movement and
game-driven persistent save and reload remain unverified.

The direct $49FB stream reader now continues through the $4C3F service,
the nested $3A2E scan and the $4101 dispatch. Original JP/US composed
tests exercise the physical pad read and its return through $E063.

The selected-slot mapper preserves the caller's saved banks through
the regional surface call. Its composed tests exercise the collision
arithmetic and return to $5E0F/$5E1B. The caller then reaches
$A48C/$A2FE with the saved banks on the stack. Interactive dungeon movement
and game-driven persistent save and reload remain unverified.

The selected surface callee reaches JP $A4A8 or its list exits and
returns to US $5E1E. The direct path executes the original $3221
pointer setter and returns to $4C49. These bounded handoffs are covered
by original-media tests.

The $3221 pointer setter returns into the $4C49 four-entry record
loop. Original-media tests check the source data, carry handling and
the next $4C62 handoff.

The direct $4C62 mapper and $4C71 prefix now preserve the bank
stack through the call to $33A1. The selected surface list executes
through the regional next calls and returns in composed JP/US tests.

The $33A1 prefix selects the source bank through $33BF. Original-media
tests cover all four threshold branches and preserve the saved mapper
frame. The selected list prefixes reach their regional next handoffs.

The dynamic $33BF path reaches the $343F transfer with its source bank
selected. The selected glyph setup covers the regional timed transfers
and bank restoration. The selected empty-slot dispatch and direct
glyph helper have source-qualified continuation tests.

The selected nested glyph list reaches $45DD/$45E3 with its saved
source frame intact. The far gateway remains a separate handoff.

The JP glyph body now accepts the source-qualified post-helper frame
after its temporary stack bytes are overwritten. Strict replay reaches
JP $BA05 and US $5BA5. Movement remains unverified.

The $343F transfer now uses the live operands and a resumable clock.
The bounded loop restores the dynamic source bank. JP pixel routing
and the US empty-slot helper accept their source-qualified frames.

The $4CA3 mapper and $3B86/$3B90 prefix preserve the live bank stack
through the $3BAD handoff. Composed tests use both original tracks.

The JP timed scene command now reaches the $6E:$D156 far handoff. The
regional startup bridges also cover the US $4918 mapper restore and the JP
$B8FF/$B948 row continuation. Full native dungeon movement remains
unverified.

The JP $D156 helper now returns to the live $D15A instruction. The US
startup continuation covers the $DB98 branch and selected JSR handoff.
The following JP transfer and complete native movement remain open.

The JP timed far helper and transfer reach the scan prefix at $D17E.
The US startup branch and subcall retain the dynamic mapper frame. The JP
startup pixel and mask bridges cover the nested and direct $B9CD paths
through $B95B. Strict cold replay and interactive movement still require
verification beyond these handoffs.

The selected JP collision scan now reaches the $4578 helper return.
Native cold startup and interactive movement still require further work.

The JP collision helper has a source-qualified restore and timed transfer
through $4622. The regional startup bridges continue the US $DBB6/$DBC6
far route to $D1F2 and the JP $B95B bitmap tail. Interactive native
movement and persistent save and reload remain to be verified.

The selected JP timed far helper continues through $C554. The US
startup path now executes the $D1F2 inline helper through $D1F6.

The JP collision helper also covers the second far call to $C559.
The US startup path reaches the $D1F6 far-call handoff. Cold native movement and persistent saves remain unverified.

The selected JP slot now follows the $C28A call through the $50F1
predicate and $4FB2 comparison to $50F4 against authentic captured state.
Native dungeon movement and persistent save and reload remain unverified.

The selected JP slot now follows $50FB through its nested mapper and
lookup calls to $50FD against the authentic trace. The US wait continuation
retains its caller through the shared clip finish; strict replay reaches
$C515. Interactive movement and persistent save and reload remain open.

The JP slot now enters $5034 with the authentic return frame. The US wait
path follows the tile entry to $C612 or $C64D. Native movement and persistent
save and reload remain unverified.

The JP slot follows the nested $4FC2 call to $453A. The US wait path
now owns the tile planes, address calculation and VDC kernel through $C71A. Native
movement and persistent save and reload remain unverified.

The selected JP slot now follows the nested predicates to $4FD0 against
authentic captured CPU and RAM state. The US wait continuation routes
source-qualified mapper calls through the VDC kernel to the tile cursor.
Native movement and persistent save and reload remain unverified.

The JP square lookup now follows the nested predicate through $4FF4 against
authentic CPU and RAM captures. The US wait tile sequence retains its
outer frame while the mapper changes MPR5. Native movement and persistent
save and reload remain unverified.

The JP square scan now reaches $5021 against captured CPU and RAM state.
The startup return at $4B1C and the US row callback retain their source
frames. Native movement and persistent save and reload remain unverified.

The JP startup path now owns the $4B8B mapper setup through the $BA4A call.
The US wait return restores the saved MPR5 bank after the row callback.
Native movement and persistent save and reload remain unverified.

The JP bitmap continuation reacquires its owner from the authenticated
$4B1C BSR frame. The US $5B62 path validates its distinct low-bank caller
frame. Native movement and persistent save and reload still require a
complete strict replay and interactive verification.

The JP low-bank bitmap now retains the $4B2C caller through the $BA4A
transfer and rectangle owner. The US $5BE6 lookup retains its $C67F
caller through the shared type routines. Native movement and persistent
save and reload still require end-to-end verification.

## Checking literal startup source guards

Use the original raw Mode 1 Track 02 files to compare literal regional startup
guards against the pinned source bytes.

```sh
python3 scripts/verify_theron_native_source_guards.py \
  --jp /path/to/TQJP02.bin --us /path/to/TQUS02.bin
```

Either region can be checked independently. The check verifies the complete
track SHA-256 before reading the mapped source windows. It covers literal
`gr_code` and `lus_c12c_bytes` guards in the regional scene headers. Hash-based
guards, mutable code, stack ownership and runtime behavior still require the
native replay tests.

## Campaign media

The native campaign uses the authenticated original Track 02 image or supported
US CloneCD set. The original Japanese Rev 1 ZIP also supplies its CD audio.
A loose Track 02 alone cannot provide music. No System Card, BIOS image or
emulator is needed for any edition. No game data is included with Firestaff.

The original Japanese edition borrows its letters from the console's System
Card. Firestaff has the public domain Shinonome 16-dot font built in instead
(`scripts/generate_theron_jp_font.py`), so single letters look a little
different from the original.

Japanese object names retain their original Shift-JIS bytes. The hand-name
and object-description fields use the built-in font for Japanese text.
Their placement still needs comparison with the original display. The diagnostic
machine and its strict replay tests remain available independently of the campaign.

Japanese champion mirrors are converted from the original source records.
Wall inscriptions, scrolls and messages use original text records and
the built-in font. Their colors and placement still require comparison with the
original display.

## Campaign map selection regression

The real-media shell test checks all seven map destinations in both regions.
It seeds the completion flags and selects each destination through the original
menu input. It does not replace a full playthrough of each dungeon or test
the dungeon end sensor.

## Modern display output

Theron Modern offers UHD 3840 × 2160, DCI 4096 × 2160 and 32:9
at 3840 × 1080. Output is limited to 4096 pixels in width and 2160 in
height. Oversized saved selections normalize
to a supported resolution. Actual output depends on window and renderer
capabilities.
Pointer mapping uses the same presentation rectangle as the displayed frame.

The native US and Japanese campaigns retain the selected presentation across
scene and dungeon transitions. Modern scales the decoded source pixels with Scale2x
and linear output filtering. The original viewport keeps its proportions,
so ultrawide output can have side bars. This does not expand the field of view.
SDL software rendering has been checked at 4K and 32:9 using authenticated
Theron raster data. Physical GPU output still needs verification.
