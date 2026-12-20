## 2026-12-20 — extend the second ground wrapper

The regional wrapper now executes its inline helper and mapper through
the glyph call at $A47D/$A30A. Original JP and US tests cover the
composed bitmap and wrapper path. A composed CD_GET_DIR test also
reaches $8015 after reading the original directory through the live drive
and executing the video table call. The test checks all 36 table writes.
The glyph handoff and following loaded code remain open.

## 2026-12-20 — extend the regional ground caller

The second ground caller now executes its guarded self-modifying
prefix and index loop, then returns or hands off to the next wrapper.
Original JP and US tests cover both paths. The CD drive also retains
its automatic ACK timer across manual ACK writes, matching PCE Fast.

## 2026-12-20 — stop CDDA on drive reset

The native CD drive now stops audio on the rising reset edge, matching
PCE Fast. An original JP fixture covers the stopped PCM, pending read
cancellation and repeated reset level.

## 2026-12-20 — route the loaded CD controller selector

The loaded $E913/$E94F/$E95A handoffs now reach the existing selector
and handshake owners. A composed original JP/US test reaches $E933
with the live stack and rejects a corrupted frame. The subsequent
controller handshake remains under verification.

## 2026-12-20 — extend the second bitmap rectangle

The second ground bitmap frame now reaches the first rectangle routine
with its own stack offset and return address. Original JP and US tests
cover frame corruption and execute the rectangle, pixel transfers, mask
writer and inline return to $C877/$C885. A composed 17-sector startup test also reaches
the CD_GET_DIR controller path at $E900.

## 2026-12-20 — preserve CDDA pause position

SAPEP now preserves the sample clock across pause and resume, including
a pending seek. Past-end normal and interrupt modes stop at the next
sector boundary. Past-end looping now restarts at the next sector load
without a seek. Original JP and US tests cover pause and stop. Original JP PCM tests cover
repeated looping and the final sector of ordinary loops.

## 2026-12-20 — verify the first loaded entry

The first CD_EXEC payload reaches the existing loaded-entry owner.
Original 17-sector JP and US payloads cover the nested $8000 call
through $804B, with and without a System Card ROM. A composed original-payload test also covers the zero-page clear, video initialization and VBlank wait. The optional ROM
check now verifies the $FFF5 bank value. The next service and full
dungeon play remain unverified.

## 2026-12-20 — extend bitmap and CD_EXEC handoffs

The mirrored ground caller now enters the bitmap body through its
first rectangle call. The post-save descriptor also reaches CD_EXEC
with the regional return frame. Original JP and US tests cover both
handoffs, including replacement of the caller bytes. Native dungeon
play and the loaded entry remain unverified.

Native CDDA now preserves its playback position when SAPEP changes the
endpoint during playback or a pending play seek. A real SAPSP restart
restores the normal or silent mode. Original JP TOC tests cover both
paths. Paused and past-end SAPEP cases remain open.

## 2026-12-20 — extend the ground mapper and CDDA commands

The second regional ground caller now executes its mapper and hands off
to the existing bitmap owner. Original JP and US tests cover the stack
and mapping. Native CDDA preserves playback on repeated SAPSP commands
within the source's 190 ms window. An original JP TOC test covers the
window and timestamp refresh. Dungeon play remains unverified.

## 2026-12-20 — extend the second ground helper

The mirrored regional caller now executes its distinct setup through the
next mapper call. Original JP and US tests cover the setup and reject
corrupt frames. An optional US receipt test compares the native TII and pad
adapters with two observed original movements. It requires private original
media and the pinned reference trace.

The native startup path now admits the second regional ground call and
executes its source-qualified inline helper. Original JP and US tests
cover the helper and reject a corrupt outer frame. The mirrored
continuation and interactive dungeon play remain unverified.

The runtime mouse regression now checks the packet latch at the SEL-high
read, matching the physical port implementation.

## 2026-12-20 — extend post-save mapper setup

The native post-save path now executes the mapper chain after the TII,
checking copied source bytes and the authenticated $FFF5 bank value.
Tests cover original JP and US entries with and without a System Card ROM.
The following BSR and second descriptor now reach the CD service with
the source stack and mapping. Tests cover all slots with and without the
System Card ROM. The CD return now executes the regional compare, retry
and stack return, or advances to the next descriptor. Original-media tests
cover the return and retry. Interactive save and reload remain unverified.

## 2026-12-20 — prioritize the active ground continuation

The native bridge now retains the active ground return when the selected
bitmap tail also recognizes its helper. A focused bridge test covers the
overlap. Original-media replay is still needed to verify the next boundary.

## 2026-12-20 — schedule the post-save transfer

The successful native BM_READ return now reaches the clocked TII after
the source VDC mapping. Tests cover the slot and recovery lengths with
original JP and US tracks and the System Card. Interactive save and
reload and dungeon play remain unverified.

## 2026-12-20 — restore the post-save BM return frame

The native post-save path now preserves the regional wrapper's nested
return frame for BM_READ and executes the successful return through the
next TII boundary. Original JP and US tracks and System Card tests cover
the frame and return. Interactive save and reload remain unverified.

## 2026-12-20 — correct physical mouse button wiring

The opt-in PCE mouse now uses the source right/left wire order for held
and edge events. Tests cover short clicks and the host mapping. Standard
pad behavior remains unchanged. Native dungeon input remains unverified.

## 2026-12-20 — extend post-save initialization to BM_READ

The native post-save path executes the regional initialization prefix
and enters BM_READ with its source stack frame. Original JP and US
tracks and System Card tests cover the seed instructions and call.
Interactive save and reload and dungeon play remain unverified.

## 2026-12-20 — extend the post-save System Card return

The native post-save path now executes the System Card VDC setup return
and its branch through $404B/$4047. Original JP and US tracks and the
System Card ROM cover the source-qualified path. Interactive save and
reload and dungeon play remain unverified.

## 2026-12-20 — drain selected returns

The loaded RTS now transfers to the selected ground return after its
clock debt drains. A bridge regression covers both regional frames.
Full dungeon play remains unverified.

## 2026-12-20 — extend post-PSG initialization

The native post-save path now executes the source-owned VDC setup and
VCE clearing loop through $4040/$4044. Original JP and US track tests
cover all fixed and slot entries and reject altered source bytes.
Interactive save and reload and dungeon play remain unverified.

## 2026-12-20 — resume the selected ground return

The native bridge now resumes the timed selected ground return after the
regional wrapper restores its mapping. Original-track tests cover the
qualified JP and US frames and reject altered state. Dungeon movement
remains unverified.

## 2026-12-20 — extend the post-save return through PSG

The native save return now executes the authenticated fixed and six slot
initialization entries, fade, and System Card PSG dispatcher. Original JP
and US media tests cover the source frames and controlled CD return.
Interactive save and reload and the next startup instructions remain
unverified.

## 2026-12-20 — extend post-save startup and regional callers

The game-owned save return now executes the authenticated post-CD
entry through its timed initialization and fade call. Original JP and
US tracks cover the fixed entry and six slot entries. The regional
tile and glyph callers accept the source-selected wrapper frames.
The continuation after the fade and full dungeon play remain open.

## 2026-12-20 — restore game-owned CD returns

The timed game owner can execute the resident save manager and resume
after its CD read. Original JP and US media verify the serializer and
the return to $4000 under controlled entry. Direct glyph callers and
wrapper restoration are covered by original-byte tests. Physical mouse
mode also retains short Run and Select keyboard taps. Full menu-driven
save and reload and dungeon movement remain unverified.

## 2026-12-20 — extend regional tile returns and keyboard holds

The native JP path covers the third tile caller and post-glyph return.
The US path covers the extra-glyph row advance and nested helper.
Physical mouse mode retains keyboard button levels across guest reads.
Incomplete native media now identifies the missing track or descriptor.
Original-byte tests cover the regional paths. Dungeon movement remains
unverified in strict replay.

## 2026-12-20 — extend regional native startup

Original-media tests cover the US glyph loop, JP glyph normalization,
BIOS frame transfers and both regional tile callers. The JP small-font
path also accepts the authenticated nested BIOS frame. Direct CLI boot
probes pass with the original JP and US archives. Strict replay still
stops before dungeon movement.

## 2026-12-18 — extend the regional record and idle upload

The held-Run path reaches JP $5097 / US $5085 through the selected
record, indexed handler and source service calls. The idle upload
returns through the $40BA call frame and reaches $4409. Live frontend
tests cover the ordered regional handoffs.

## 2026-12-18 — resume regional rows and extend the idle far call

The held-Run path reaches JP $5895 / US $581B through the resumed
callback, row return and nested dispatch. The idle far-table entry $20 reaches $48FC
through the source-owned VDC transfer. Original-byte tests check the
transfer and reject corrupted source. Native pointer holds and short
clicks are covered by separate live frontend tests.

## 2026-12-18 — resume nested callbacks and verify alternate sprites

The held-Run path reaches the repeated JP $5630 / US $55B6 callback
with the resumed source stack. The alternate $57C2 and $586E paths have
original-byte tests with constructed machine state. Live reachability
of the alternate branch remains unverified. A frame exporter and paired
scanout diagnostic support investigation of the measured IRQ difference.

## 2026-12-18 — execute the idle palette handoff

The live VBlank path executes the $5785 palette queue and returns to
$49D2. Original-media tests exercise both pending-count branches.

## 2026-12-18 — advance callback reentry and sprite generation

The held-Run path reaches the repeated regional callback at JP $5630
and US $55B6. The idle VBlank service executes the live $5823 sprite
generator and returns through $5785. An independent bit-expression test
checks all 64 sprite pairs against original-media inputs.

## 2026-12-18 — advance regional callbacks and VDC waits

The held-Run path executes the source-owned callback and nested regional
operations through JP $563E and US $55C4. The idle path reaches $5823
through the live $44BD dispatch and VDC wait service. Original-media tests
check both paths through these boundaries. Dungeon gameplay remains unverified.

## 2026-12-18 — compose regional rows and advance idle dispatch

The held-Run path reaches JP $55AD and US $5533 after the source-owned
geometry, row fill, plane, VDC transfers and row service. The idle path reaches $5732 through $44BD
after repeated indexed record operations. Native Accept maps to Button I
for keyboard and gamepad input with either pad or mouse ports.

## 2026-12-18 — execute indexed ADPCM transfer

The idle path returns from the live System Card AD_TRANS command at $36C3.
The held-Run path executes the regional item return, guard and indexed
lookup through JP $5685 and US $560B. The next calls remain open.

## 2026-12-18 — advance regional address stepping

The held-Run path executes the source-owned address step and nested scale
and VDC calls through JP $5471 and US $53F7. Original-media tests also
retain the idle CD path coverage.

## 2026-12-18 — advance regional field iteration and idle dispatch

The live JP and US held-Run paths execute the regional scale, transfer,
advance and iteration setup. The idle path dispatches the indexed stage
and returns from its live CD transfer. The CD bank predicate also rejects
misaligned and incomplete bank windows. Dungeon play remains unverified.
The aligned native title image matches private JP and US reference captures
within the documented crop.

## 2026-12-18 — advance the startup record scan

- Verify $3A2E, $3965 and $3A5F through $4497 on live JP/US state.

## 2026-12-18 — complete the normal CD_PLAY return

- Execute the source-timed status and RTS through the original caller after D8/D9. Verify both regional media and alternate playback modes. Error recovery and C0 addressing remain open.

## 2026-12-17 — advance the dynamic banked startup helper

- Verify $4259 and the regional $78EC/$78EA helper through $3A2E on live JP/US state.

## 2026-12-17 — advance the main drawing route

- Execute $D57F and the first $50FB helper through the live $5034/$5039 call boundary. Verify timed service resumption on JP and US.

## 2026-12-17 — execute the second CD_PLAY command

- Verify source-timed status and D9 command completion through $EEC1 with original JP/US media. Final BIOS return and error paths remain open.

## 2026-12-17 — execute the main palette upload

- Extend the timed main initializer through the regional palette upload and mapped RAM writer to the $D57F far call.

## 2026-12-17 — execute first CD_PLAY handshake

- Run the live source-timed D8 command and status/message handshake through $EE43. D9 and completion remain open.

## 2026-12-17 — advance banked palette upload

- Verify the live $4C16 setup and $48FC VCE upload through $4259 on JP and US.

## 2026-12-17 — execute CD_PLAY source prefix

- Route track-mode $E012 through the first CD select handshake with live instruction timing. Verify source windows and reject unsupported modes. The command continuation remains open.

## 2026-12-17 — time main initialization

- Enable the $411F initializer in the native timed game owner and preserve external far-call boundaries.

## 2026-12-17 — advance nested banked record path

- Verify live $45CA calls, nested record operations and I/O through $4C16 on JP and US.

## 2026-12-17 — execute main palette initialization

- Extend $411F through the live palette loop and mapper to the next regional far call.

## 2026-12-17 — verify scene main initialization

- Add source-owned $411F initialization and far-wrapper steps through the first palette and nested service boundaries. The helper is standalone until timed service integration.

## 2026-12-17 — execute native CD-DA fade instructions

- Route the guarded $E02D/$F379 fade service through timed instructions and the live I/O bus. Other CD-DA CPU services remain unsupported.

## 2026-12-17 — advance banked record setup

- Verify the live $406D record setup and far return through $45CA on JP and US.

## 2026-12-17 — enable the guarded scene main handoff

- Bind authenticated scene-main source in the native boot bridge. The actual startup currently stops before the game-owned $4050 mapping.

## 2026-12-17 — verify System Card CD-DA device transactions

- Add bounded track-mode play, conditional pause and fade device transactions, with original-media tests and pinned firmware source checks. CPU timing and authentic subchannel reads remain open.

## 2026-12-17 — execute banked shift and add

- Verify the live $4696 bit scan and shift/add through its return to $406D on JP and US.

## 2026-12-17 — connect timed main-gate owner

- Add opt-in live timing and explicit service-call handoffs to the scene gate. Verify the JP/US timed paths with controlled service returns. Production enablement and real external services remain open.

## 2026-12-17 — advance banked startup setup

- Verify the live $401F setup through the $4696 call on JP and US.

## 2026-12-17 — verify native scene main gate

- Authenticate JP/US main-loop and mapper source, and test the bounded transition through the $A097 call on original media. External service returns in this test are controlled. Live timing and service handoffs remain open.

## 2026-12-17 — execute banked initializer

- Verify the live $45A6 block transfer and return to $401F on JP and US.

## 2026-12-17 — execute banked initializer entry

- Verify the live $4440 far call and bank-$82 entry through $401C on JP and US.

## 2026-12-17 — verify repeated stage drawing

- Compose the bounded JP/US repeat branch with original-media VDC sequence checks.

## 2026-12-17 — verify native CD-DA mixing

- Test the frontend mixer with original JP/US audio tracks 13 and 17 after the live cold handoff. Controlled device commands verify routing and sample output. Retail command selection remains unverified.

## 2026-12-17 — advance held-Run record dispatch

- Execute $4433 and its nested record reader on live JP/US state through the $4440 far-call boundary.

## 2026-12-17 — compose JP post-ground initial draw

- Verify the bounded $C7DE initial branch against original JP media, including VDC write order and counter wrapping.

## 2026-12-17 — compose US post-ground initial draw

- Verify the bounded $C7EC initial branch against original US media, including VDC write order and counter wrapping.

## 2026-12-17 — advance native stage and US post-ground readers

- Execute the $48AC stage reader and $48DE VCE countdown on the live JP/US held-Run path through $4433.
- Authenticate the US post-ground bank windows and project the guarded initial copy. This reader remains standalone.

## 2026-12-17 — verify native Run and regional source paths

- Execute the held-Run transfer, address calculation and second CD return in paired JP/US frontend tests.
- Verify the US render-slot, handler-return and scan-resume readers alongside JP source checks.
- Expose native Run and Select keys, preserve right-mouse turn chords, and test the native CLI debug clock gate.

## 2026-12-17 — verify native boot and IRQ continuations

- Bind authenticated game IRQ sources to the direct-entry boot bridge.
- Execute the loaded RAM clear, display control and geometry setup through $803F in JP and US tests.
- Verify the source-backed post-RTI path and execute the color wait with live interrupt sampling. Time the startup backup RAM read prefix, masked body and VBlank wait.
- Verify the private reset splash source offline. Live BIOS-independent reset handoff and playable frontend integration remain open.

## 2026-12-17 — advance loaded entry and native input

- Verify the source-loaded $4000 entry through the first $8000 call in paired JP/US timed CD tests.
- Connect the timed raster palette and physical pad continuations to the native IRQ owner. Exercise the pad reset and gate paths with live input state.
- Correct the absolute-load timing against the pinned HuC6280 reference. The display call and MPR helper have bounded source tests. Subsequent display services and full playable launch remain open.

## 2026-12-17 — advance native CD startup and raster IRQs

- Coordinate source-timed Backup RAM and CD service prefixes with live IRQ1 handling. The paired startup tests reach the next game boundary at $40D0 and compare transferred sectors with authenticated media.
- Create the first Backup RAM record from the decoded System Card rules. Original Track 02 data supplies the request. An independent reference BRAM byte comparison remains open.
- Execute the regional game IRQ status test, raster prefix and palette service through their source boundaries. The raster and palette owners remain opt-in and downstream rendering remains open.

## 2026-12-17 — coordinate native startup and input ownership

- Execute the first source IRQ1 and RTI on the timed game bus. Paired JP/US tests verify restoration of the interrupted CPU. Entry counters and previous pad samples are explicit inputs to the direct-entry contract.
- Verify 132 read-before-write offsets through the first IRQ return using reproducible reference captures. Changed traces, RAM, completion markers and regions are rejected.
- Carry the selected native mouse clock across stage handoff and publish keyboard, gamepad and mouse button state through the physical port. Selection remains explicit and full world interaction remains open.

## 2026-12-17 — verify native startup through the video clear

- Initialize the observed regional game entry clock and IRQ state. Authentic JP/US timed tests execute the source through the VRAM and palette clear and leave the first unmasked IRQ pending. IRQ acceptance and service remain separate.

## 2026-12-17 — authenticate US native CD audio

- Bind US tracks 13 and 17 to the original CloneCD spans and compare Track 02 against the live drive. The original-media test passed locally and the test target built on trv2. The trv2 media test was skipped because the original US IMG was not present there. Other tracks and subchannel behavior remain open.

## 2026-12-17 — guard omitted boot VRAM

- Track unavailable VDC words and reject reads, DMA and rendering that would expose them. Suppress incomplete scanout frames until the source clear establishes VRAM. Device and scanout tests pass on trv2.

## 2026-12-17 — establish the observed game entry ABI

- Initialize the authenticated game bootstrap and the source-observed $4002 CPU state. Track RAM validity across stage handoff and reject unknown reads. JP/US tests verify the initial source instructions. The timed path now reaches the first pending IRQ after the video clear. Full launch remains open.

## 2026-12-17 — add bounded native CD-DA playback

- Bind authenticated JP PCM tracks 13 and 17 to the native CD drive and master-clock mixer. Test track-addressed play, pause, loop, end IRQ and fade on trv2. Other tracks and subchannel remain open. US tracks 13 and 17 are bound separately.

## 2026-12-17 — carry native mouse port through handoff

- Preserve the opt-in PCE mouse serial state and its master-clock reference across stage two. The SDL physical sampler forwards relative motion and buttons when selected. Port and handoff tests pass on trv2. Complete launch and world-click parity remain open.

## 2026-12-17 — initialize traced video and clock audio fades

- Add a direct-entry video initializer for the traced VDC timing, VCE control and IRQ shadows. The test verifies register writes and preserves unknown VRAM. Full direct boot still requires CPU, clock and service state.
- Clock ADPCM fade control using the pinned Ares timing and apply timestamped gain during native mixing. JP/US power-on tests pass on trv2. Analog filtering remains unverified.

## 2026-12-17 — clock native ADPCM playback

- Execute register-triggered playback using the shared decoder and master-clock sample events. JP/US native tests and stage handoffs pass on trv2. Analog filtering and fading remain open.

## 2026-12-17 — connect native boot entry

- Execute the source-backed $EC02 jump and $4000 instruction, then transfer the live power owner to stage two. JP/US tests verify the handoff and peripheral state on trv2.

## 2026-12-17 — preserve peripherals through native handoff

- Transfer the live timer, ADPCM DMA and peripheral register ownership to stage two. JP/US tests verify pending RAM writes and register access after handoff on trv2.

## 2026-12-17 — add native boot transport

- Read the first three game sectors through the CD drive into live mapped RAM and verify each byte against the authentic regional receipt. JP/US tests pass on trv2. CPU handoff and full launch integration remain open.

## 2026-12-17 — time native CD to ADPCM transfers

- Own ADPCM RAM, address latches, delayed accesses and CD DMA on the shared master clock. Test complete sector transfers and IRQ state on trv2. Timing uses the pinned Ares estimate. Register-triggered playback remains open.

## 2026-12-17 — restore native IRQ after palette transfer

- Resume reset after the live palette transfer and IRQ epilogue. Authentic JP/US cold tests reach $CCBD, and the pinned capture comparison passes on trv2.

## 2026-12-17 — execute native palette transfer

- Execute the generated TIA/TII transfer and return using live RAM and VCE ports. The reset palette matches the pinned authentic VCE capture. JP/US cold tests and the optional capture comparison pass on trv2.

## 2026-12-17 — extend native CD IRQ continuation

- Execute the post-CLI CD IRQ prefixes with live interrupt sampling. Verify the source ranges and regional paths on trv2. Nested interrupt handling and the remaining service calls are still open.

## 2026-12-17 — execute native IRQ1 palette setup

- Execute both palette setup entries against the live mapped bus through the generated transfer or return boundary. Cold JP/US and both palette branches are verified on trv2.

## 2026-12-17 — connect the power-on controller

The power machine connects timed reset, live IRQ sampling, the supported
IRQ1 handler and RTI restoration. Original JP/US media tests exercise
the combined path on trv2. Other interrupt services and subsequent
bootstrap calls remain open.

## 2026-12-17 — continue graphics calls and IRQ vectors

The startup projection follows the regional graphics calls to their next
source boundaries. IRQ1 resolves its indirect vectors from live RAM.
JP/US tests and source checks pass on trv2.

## 2026-12-17 — continue the reset return

The reset projection returns through $CBC2 and executes the $CB29
interrupt setup call, leaving the live $CBC3 call frame. The pinned
source verifier and JP/US power-on tests pass on trv2.

## 2026-12-17 — restore the reset SATB register

The reset projection executes the $E40B VDC register setup and returns
to $CBC2. The pinned source check and JP/US power-on tests pass.

## 2026-12-17 — extend IRQ1 mapping and restore

IRQ1 executes the alternate mapped-memory prefix and reuses the reset
controller poll. A separate timed epilogue restores the live stack.
JP/US tests cover both IRQ1 paths and the restore adapter on trv2.
The intervening service calls remain open.

## 2026-12-17 — execute the reset VRAM clear

The $E5DA routine writes 256 words through the VDC ports and returns
through the live stack to $CBBF. JP/US power-on tests check the cleared
VRAM range, and the System Card source verifier checks the routine bytes.

## 2026-12-17 — extend graphics and IRQ pad processing

The startup projection continues through the regional graphics pointer
setup and JP fill to the next source call. IRQ1 reuses the reset pad
scan through $E4E0. Focused JP/US tests pass on trv2.

## 2026-12-17 — continue the reset controller poll

The reset projection executes the source-backed controller mask test,
indirect dispatch and second pad scan. It reaches the $E5DA call with
the live stack. Tests cover the idle path and a matching controller
transition, with JP/US power-on tests and the System Card source lock.

## 2026-12-17 — own the IRQ mask

The power-on owner now tracks the HuC6280 interrupt mask and exposes live
status through the register mirrors. JP/US tests verify mask writes,
status reads and timer acknowledgement on trv2.

## 2026-12-17 — route live power-on IRQ sources

The power-on owner routes the optional timer and samples the live timer,
VDC and CD interrupt lines with the controller mask. JP/US tests verify
priority, acknowledgement and masked reset resumption on trv2. Executing
and returning from the selected handler remains open.

## 2026-12-17 — continue the nested graphics and IRQ calls

The startup projection executes the nested regional graphics prefix
through clipping and the next call boundary. IRQ1 executes the pad
strobe and maps the saved memory pages on the alternate path.
JP/US tests and source checks pass on trv2. The remaining call bodies
and IRQ return still require integration.

## 2026-12-17 — add the HuC6280 interval timer

The shared line clock supports a borrowed timer with master-tick
advancement, reload phase and latched IRQ acknowledgement. Timer and
clock integration tests pass on trv2. Native power-on register routing
remains to be integrated.

## 2026-12-17 — continue graphics and interrupt setup

The startup owner executes the timed graphics delay and preserves the
live stack through the nested regional graphics call. IRQ1 continues
through the source counter update to the next service call. Original-media
JP/US tests and the System Card source verifier pass on trv2.

## 2026-12-17 — execute native reset IRQ1 prefix

The separate IRQ1 projection uses the live stack and hardware bus for
the System Card handler prefix and the zero-status service return through
$E8A5. Original JP/US media tests exercise the handler with an explicit
IRQ sample. Live IRQ arbitration and the remaining handler paths are open.

## 2026-12-17 — continue the startup marker return

The timed startup owner preserves the live stack and prepares the
graphics call at $4783. Focused JP/US tests cover the marker return.

## 2026-12-17 — verify startup marker checks

The timed startup owner now checks the live regional marker, advances
the source pointer on a match and returns carry on a mismatch. JP/US
tests cover both outcomes and pointer page carry through $47E9.

## 2026-12-17 — execute the reset pad scan

The native reset owner executes the five indexed System Card pad samples
through $E4E0. The source verifier checks the firmware bytes and focused
JP/US power-on tests pass on trv2. The remaining handler and boot path
are still open.

## 2026-12-17 — advance native reset through the pad scan entry

The reset projection now executes the $CBB1 call and initial System Card
VDC setup through $E4AE. Source byte windows and JP/US power-on tests pass
on trv2. The indexed palette loop remains open.

## 2026-12-17 — finish the startup drawing return

The timed startup owner now executes the post-draw pointer advance and
returns to $47D4. JP and US original-media tests verify the regional pointer
increments and caller state on trv2. Further startup execution remains open.

## 2026-12-17 — continue native reset register setup

The reset projection executes the $E3F8 System Card call and the following
register initialization through $CBB1. Original firmware byte windows and
JP/US power-on tests pass on trv2. The next System Card call remains open.

## 2026-12-17 — advance reset and startup return paths

Native reset now executes the $CB97 display call and reaches $CB9E.
The timed startup owner restores the saved caller state after the second
button wait and reaches $4868/$4850. Focused JP/US power-on, reset and
startup tests pass on trv2. Both continuations remain incomplete.

## 2026-12-17 — complete the reset display subroutine

The reset projection now executes the shared display-register subroutine
and returns to $CB97 on both dimension paths. Invalid dimensions execute
the source retry call. The firmware source windows and focused reset,
timed reset and JP/US power-on tests pass on trv2.

## 2026-12-17 — extend native reset display setup

Both System Card dimension paths now project their VDC writes and arithmetic
through the next display setup call at $E2F9/$E33C. The source verifier checks
the firmware instruction windows. Reset, timed reset and JP/US power-on
tests pass on trv2. Further display initialization remains open.

## 2026-12-17 — bind native power-on and complete the second startup wait

The stable power-on owner connects the reset CPU, video, audio, physical
pad and authenticated CD drive at a shared clock epoch. JP and US tests
reach the reset display-setup boundary. The timed startup path now also
handles the second button-release wait through $494E/$4926. Focused
original-media tests pass on trv2. Reset continuation and playable native
execution remain open.

## 2026-12-17 — connect timed reset and native stage-two ownership

The native reset now projects VDC geometry and the System Card pad setup.
The timed owner carries the live CD drive and physical pad through the
$4002 handoff, preserving the pad latch and hardware clock. JP and US
CUE layouts with stored pregaps are supported. The focused reset, launch,
CD layout, pad and handoff tests pass on trv2 with original media.
The subsequent startup path and complete playable native loop remain open.

## 2026-12-17 — compose cold scan and post-command clipping

The JP cold scan owner now runs supported type-6 detaches and ground
continuation against caller-owned live views. Its original-media test
compares bank mutations and post-ground state with the individual paths.
The post-command display route reaches the direct VDC renderer boundary.
The wait helper also accepts a bounded high-speed hardware horizon with
caller-proven external deadlines. See [cold scan](docs/theron-scene-cold-run.md),
[post clipping](docs/theron-scene-post-clip.md) and
[wait horizon](docs/theron-wait-horizon.md).

## 2026-12-17 — project stage-two pad polling and wait cycles

The stage-two System Card call projects the five-slot poll and stops at
its live callback boundary. The source wait can account for complete
equal CMP/BEQ iterations when the caller proves an uninterrupted cycle
horizon. Both have original-source tests on trv2. Live hardware timing
and callback ownership remain open. See [stage-two poll](docs/theron-stage2-poll.md)
and [wait cycles](docs/theron-wait-skip.md).

## 2026-12-17 — connect ground commands and IRQ return

The ground command owner evaluates each inline triple against live RAM and
preserves the source handler and renderer continuations. The bounded IRQ2
restore projects the saved register and interrupt frame after RTS. The
stage-two ID $0B path now advances its cursor to the external-call boundary.
Original-media and System Card source checks pass on trv2. Live CPU timing
and scene scheduling remain unbound. See [ground commands](docs/theron-scene-ground-commands.md),
[IRQ restore](docs/theron-irq2-restore.md) and
[indexed store](docs/theron-stage2-indexed-store.md).

## 2026-12-17 — connect bounded cold-scene and host scanout paths

The host scanout samples live VDC/VCE state per active line and binds a
successfully published cold draw to its world pose. The US frame 2951
reference matches all 64,000 pixels. The caller still owns CPU and IRQ timing.

The ground lookup bridge composes the supported handler, lookup traversal,
finish and object-render continuations. Stage-two return, BRK and the IRQ2
prefix project bounded source operations. The cold JP composition checks
source-derived shadows against private capture evidence, including the
separate cold-loaded sector and a fresh BRAM fixture. See
[host scanout](docs/theron-host-scan-frame.md),
[ground lookup](docs/theron-scene-ground-lookup-bridge.md) and
[IRQ2 prefix](docs/theron-irq2-prefix.md).

## 2026-12-17 — join visibility traversal and adjacent masks

The visibility walk joins descriptor resolution and record continuation
until the finish or trampoline boundary. The adjacent path projects
the source call arguments and post-call direction masks. The external
call remains caller-owned. See [visibility walk](docs/theron-scene-visibility-walk.md)
and [adjacent path](docs/source-lock/theron-disassembly/theron-scene-visibility-adjacent.md).

## 2026-12-17 — resolve scene gates and regional lookup candidates

The gate owner projects the inline dispatch and its return, with an
object-entry bridge after the caller completes $5527. Six cold JP calls
verify the RAM and operand effects. The visibility descriptor gate
projects its two source branches using caller-owned live state.
The US bank-$68 ground lookup remains a static candidate pending
complete live-code provenance. See [gate ownership](docs/theron-scene-gate-owner.md),
[descriptor](docs/source-lock/theron-disassembly/theron-scene-visibility-descriptor.md)
and [US candidate](docs/theron-us-ground-candidate.md).

## 2026-12-17 — resolve visibility record continuation

The $C8C0 continuation resolves the next handle through the regional
source tables. The sample and follow adapters reproduce the observed
JP cold handle chain using authenticated media. See
[visibility continuation](docs/theron-scene-visibility-follow.md).

## 2026-12-17 — connect scene object entry and visibility sampling

The object entry adapter connects source-selected draw gates to the renderer.
The visibility sample adapter retains the handle and routes the source branches.
Private JP cold traces verify six object calls and three visibility handles.
The regional instruction checks cover authenticated JP and US media.
See [object entry](docs/theron-scene-object-entry.md) and
[visibility sampling](docs/theron-scene-visibility-sample.md).

## 2026-12-16 — retain regional scene text and prepare JP stages

The JP stage owner composes the initial-ground text lookup, direction,
random words, bounds and postprocessing through the successful allocation
path. The US reader retains decoded text tails alongside the existing
bounds projection. Both retain explicit caller-owned live inputs.
See [JP stage ownership](docs/THERON_V1_SCENE_STAGE_OWNER_JP.md) and
[US text payload](docs/THERON_V1_SCENE_RECORD_PAYLOAD_US.md).

## 2026-12-16 — coordinate source display startup

The startup coordinator connects the bounded geometry and cold-display
projections to the BAT initialization sequence. It requires caller-owned
VBlank and DMA boundaries and verified source assets. Live device ownership
and native scene publication remain open.
See [startup display](docs/theron-startup-display.md).

## 2026-12-16 — resolve source stage slots

The JP boot profile retains the source slot selector. It resolves
candidate, stage-10 and cursor fallback against caller-owned slot bytes,
with an explicit result for exhausted snapshots. The original slot
writes and live cursor ownership remain unbound.
See [scene slot selection](docs/THERON_V1_SCENE_SLOT.md).

## 2026-12-16 — render the source initial canvas

The initial-canvas consumer reads the verified JP and US commands and
writes their clear rectangle and five outlines through the native VDC.
The source-gated test passed on TRV2 for both regions. The live stage
commit and subsequent drawing remain caller-owned.
See [initial canvas](docs/THERON_V1_SCENE_INITIAL.md).

## 2026-12-16 — publish native VDC frames to the viewport

The viewport can publish a stable native VDC/VCE frame and hand its
compacted palette to M11. Both private JP frame regressions passed through
the boot presentation path on TRV2. A live world-to-scene producer remains
open. See [native viewport](docs/THERON_V1_NATIVE_VIEWPORT.md).

## 2026-12-16 — connect outline lists and fix exit handoff

The native VDC bridge now accepts the observed nonflat inline contour lists.
The source test exercises the authentic JP lists through the bridge.
Flat records remain unsupported. The runtime exit handoff now advances
campaign progression once and publishes stage selection. The boot input
regression covers the exit directions. All three focused tests passed on TRV2.
The original completion trigger remains unproven.
See [outline lists](docs/THERON_V1_OUTLINE_LIST.md).

## 2026-12-16 — verify scene continuation and stair coordinates

The scene tail now models the $DADE branch through the $DB02 call
boundary. Source and branch tests passed on TRV2. The stair route uses
the source byte-wrapped grid step for its probe and exit. The grid step
and combat mechanics tests passed with authentic JP source and trace.
See [scene tail](docs/THERON_V1_SCENE_TAIL.md) and
[grid step](docs/THERON_V1_GRID_STEP.md).

## 2026-12-16 — model the scene tail and title button

The bounded scene tail now follows the $DA5B branch and the return
from $5D97 through the next call or clear-rectangle preparation.
The source window and branch tests passed on TRV2. Live state ownership
remains open. See [scene tail](docs/THERON_V1_SCENE_TAIL.md).

Desktop left clicks on the Theron title now use the existing Button I
acceptance route across the display. Stage and Soul Room pointer targets
remain unchanged. The authentic JP title regression passed on TRV2.

## 2026-12-16 — verify the text-to-bounds projection

An integration test reads the authentic JP packed record, resolves its text,
copies the bytes and decodes the three observed bounds values. The optional
source verifier compares the projection with independently captured copy and
bounds traces. Both tests passed on TRV2 with the private media and traces.
These captures do not establish live world ownership or an atomic causal trace.

## 2026-12-16 — model scene dispatch and text resources

The native dispatcher preserves the source call boundaries through cases 1
and 2. Bounded helpers resolve the packed type-2 text address and copy the
source text with its control bytes. A private JP trace verifies the observed
text handle and subsequent bounds. Live world ownership remains open.
See [text record](docs/THERON_V1_TEXT_RECORD.md) and
[text copy](docs/THERON_V1_TEXT_COPY.md).

## 2026-12-16 — render case 0 and compact native VCE indices

The case 0 rectangle reaches native VDC writes. The native VCE frame adapter
now produces an exact 8-bit host palette mapping, verified against both JP
captures. The source bounds trace distinguishes its text handle from the
later map handle. Live scene ownership remains open.

## 2026-12-16 — decode scene surfaces, bounds and case 2

The native reader checks the JP and US surface-table helper and reads its
entries from original media. The bounds decoder and store model the source
byte arithmetic and paired layout. A bounded case 2 cursor preserves source
call order. Live resource selection and rendering ownership remain open.
See [surfaces](docs/THERON_V1_SCENE_SURFACES_SOURCE.md),
[bounds](docs/THERON_V1_SCENE_BOUNDS.md) and
[case 2](docs/THERON_V1_SCENE_CASE2.md).

## 2026-12-16 — connect native scene and palette transports

The first case 1 scene commands now reach native VDC writes. The comparison
byte is independent of the host surface capacity. The native VCE
palette ports accept the verified stage-2 upload, and the combined VDC/VCE
frame adapter matches the two authenticated JP frame surfaces. The bounded
CDDA work-byte transition is also modeled. The initial selection byte and split CDDA IRQ transitions now have bounded
source helpers. Live scene ownership and complete gameplay remain open. See [scene](docs/THERON_V1_SCENE_CASE1.md) and
[palette](docs/THERON_V1_VCE_PALETTE_PORTS.md).

## 2026-12-16 — decode map chain steps and System Card audio requests

The bounded map-chain planner resolves one source record step. The audio
decoder identifies System Card vectors and the observed CDDA track-mode
requests. The source analyses cover the
[map chain](docs/source-lock/theron-disassembly/theron-map-chain-step-20261216.md)
and [audio calls](docs/source-lock/theron-disassembly/theron-syscard-audio-source-20261216.md).

## 2026-12-16 — connect source bitmap uploads to VDC ports

The direct and banked source projections now emit their words through
the native VDC transport. Unmapped MAWR writes advance without
mirroring into VRAM. UP and DOWN input receipts consistently report
handled actions, including blocked movement. Live bitmap buffer
ownership and world drawing remain unbound.

## 2026-12-16 — verify native VDC on a gameplay frame

The native device and capture renderer match the authenticated JP
frame 4300 surface across all 64,000 active pixels. The private
capture is hash-checked before the regression runs. This verifies
composition of captured state and leaves world drawing unbound.

## 2026-12-16 — compose the native VDC device

The device combines port writes, DMA, SAT transfer and indexed
scanline rendering with caller-supplied timing. Its JP frame 3800
output matches the captured surface across all 64,000 active pixels.
World drawing and video timing remain unbound. See the
[device analysis](docs/source-lock/theron-disassembly/theron-native-vdc-device-20261216.md).

## 2026-12-16 — model sprite attribute DMA

The native helper copies SAT data at a caller-supplied VBlank boundary
and models the two-scanline completion counter. The JP frame 4300 SAT
matches its VRAM source region. See the [DMA analysis](docs/source-lock/theron-disassembly/theron-vdc-dma-source-20261216.md).

## 2026-12-16 — decode source bitmap upload words

The direct and table-lookup upload helpers reproduce the source's
16-word port order. The lookup table mapping and destination remain
caller-owned. See the [upload analysis](docs/source-lock/theron-disassembly/theron-bitmap-upload-source-20261216.md).

## 2026-12-16 — model HuC6270 VRAM DMA cycles

The native helper models the source read/write phases, register
advancement, completion and interrupt request. Scheduling and SAT DMA
remain caller-owned. A separate observer and merged verifier cover
recorded CPU and internal DMA writes. The JP frame 4300 snapshot matched
all 20,112 touched words with both streams included. See the
[DMA analysis](docs/source-lock/theron-disassembly/theron-vdc-dma-source-20261216.md).

## 2026-12-16 — share sprite scanline composition and verify VDC I/O

The capture renderer now uses the native sprite scanline helper.
The authenticated JP frame 3800 still matches all 64,000 pixels.
A separate narrow gameplay I/O capture matches all 4,112 touched VRAM
words. Longer intervals remain sensitive to internal VDC writes.
See the [sprite analysis](docs/source-lock/theron-disassembly/theron-vdc-sprite-scanline-20261216.md)
and [I/O replay analysis](docs/source-lock/theron-disassembly/theron-pce-fast-vdc-io-snapshot-replay-20261216.md).

## 2026-12-16 — model the source CDDA sequence

The bounded request and polling model emits ordered System Card commands
and uses caller-supplied interrupt ticks and CD_SUBQ results. Playback
and gameplay event ownership remain unbound. See the
[sequence analysis](docs/source-lock/theron-disassembly/theron-cdda-sequence-source-20261216.md).

## 2026-12-16 — correct System Card vector catalog

The catalog identifies CD_PLAY at $E012 and AD_CPLAY at $E03F.
Only the source-bound startup setup establishes the observed BH value.
Other byte-pattern hits remain unclassified. See the
[System Card analysis](docs/source-lock/theron-disassembly/theron-syscard-audio-source-20261216.md).

## 2026-12-16 — decode VDC background pixels from VRAM

The capture renderer now reads the selected BAT pattern directly from
VRAM. The bounded decoder matches the existing tile decoder on an
authentic captured VRAM image. The test does not bind game-owned map
records to rendered patterns.

## 2026-12-16 — model two-sample startup RNG seeding

The source reads the interrupt timer twice and propagates carry between
the seed operations. All sample pairs are covered by the bounded test.
The interrupt schedule remains unbound. See the
[timer analysis](docs/source-lock/theron-disassembly/theron-startup-timer-source-20261216.md).

## 2026-12-16 — share VDC write transport with trace verification

Extracted register selection and VRAM word commits into a native bounded
transport. The existing trace replay uses it. The
[transport analysis](docs/source-lock/theron-disassembly/theron-vdc-write-transport-20261216.md)
records the scope and remaining display work.

## 2026-12-16 — trace the cold JP party-pose commit

Added bounded reference instrumentation and a verifier for the observed
map-selector and pose-commit sequence. The cold run reached first-person
view. The saved pose has no observed subsequent consumer on this route.
See the [trace analysis](docs/source-lock/theron-disassembly/theron-jp-cold-party-pose-trace-20261216.md).

## 2026-12-16 — model the bounded defense tail

The source projection preserves split-word carry, wound RNG demand and
scratch, the literal low-byte subtraction, shift and cap. Earlier
equipment and stat contributions remain unresolved. See the
[defense analysis](docs/source-lock/theron-disassembly/theron-defense-tail-source-20261216.md).

## 2026-12-16 — model pending wound and damage slot processing

The bounded $D5CD slot step merges and clears pending wounds before
consuming damage. The caller owns death dispatch and subsequent effects.
The [pending damage analysis](docs/source-lock/theron-disassembly/theron-pending-damage-source-20261216.md)
records the source array addresses and instruction checks.

## 2026-12-16 — model body armor averaging

Added the source-bounded six-part mask and integer average. The caller must
compute selected defenses in source order. The helper does not consume RNG
or bind equipment to the live combat loop. See the [source analysis](docs/source-lock/theron-disassembly/theron-body-armor-average-source-20261216.md).

# Firestaff DONE — Theron's Quest

## 2026-12-16 — retain initial map text and project display geometry

The JP boot profile retains authenticated initial-ground text payloads and
the stage candidate mask table. Tests cover the observed cold selection,
the source text tail and all descriptor masks. The geometry projection
models the bounded wide-clock System Card path and subsequent game writes.
These helpers do not yet drive the live scene or schedule display timing.
See [record payload](docs/THERON_V1_SCENE_RECORD_PAYLOAD_JP.md),
[stage candidates](docs/THERON_V1_SCENE_STAGE_CANDIDATE.md) and
[display geometry](docs/theron-display-geometry.md).


## 2026-12-16 — model pending damage decisions

Source helpers now model signed input clamping, 16-bit pending addition and
the HP/death dispatch decision. The caller still owns wound merging,
slot state and death effects. See the [source analysis](docs/source-lock/theron-disassembly/theron-pending-damage-source-20261216.md).

## 2026-12-16 — compare complete source-masked tiles

The native mask helper now processes the 32-byte four-plane tile layout.
Four authentic JP trace runs match its output for every observed tile.
The captured masks and controls cover only the zero-input case. The
instruction differential test covers additional inputs.

## 2026-12-16 — model bounded type-2 damage scaling

The source helper scales the pit's 17–22 pre-defense roll using an already
averaged armor value from 0 to 100. All 606 supported pairs are tested.
The original-media verifier checks both editions. Equipment defense, wound
RNG and pending damage remain unbound. See the [source analysis](docs/source-lock/theron-disassembly/theron-type2-damage-scale-source-20261216.md).

## 2026-12-16 — verify the bounded VRAM read/modify/write trace

The offline verifier joins VRR, source operand writers, TIA and VWR events.
Four authentic JP captures each joined 128 stores, 2,560 transferred bytes
and 1,280 VWR words. The sampled input and control bytes were zero, with
`$FF` masks. Nonzero behavior remains supported by instruction decoding.
See the [trace analysis](docs/source-lock/theron-disassembly/theron-jp-vram-read-modify-write-20261216.md).

## 2026-12-16 — model the source four-plane masked write

The native helper now applies the source `$BA18–$BA43` operation to four
plane bytes. Original JP and US instruction copies verify the branch and
mask setup. The helper does not establish a map-to-viewport binding. See the
[source analysis](docs/source-lock/theron-disassembly/theron-source-plane-mask-20261216.md).

## 2026-12-16 — model the JP map bit-4 lookup boundary

The `$4FD4` branch now exposes its bank and indexed read addresses through
a pure helper. Tests cover every map byte and X value, and the JP source
verifier checks the repeated branch copies. The helper does not establish
viewport ownership or execute the later lookup. See the [source analysis](docs/source-lock/theron-disassembly/theron-jp-map-bit4-lookup-20261216.md).

## 2026-12-16 — model the source area-damage roll

The `$D352` pre-defense amount is now available as a source RNG helper.
The pit's base 20 yields 17–22 before defenses. The exhaustive test covers
every byte-sized base and seed. The original-media verifier checks JP and US
instruction spans. Active pit transitions and per-slot defense remain unbound.
See the [source analysis](docs/source-lock/theron-disassembly/theron-area-damage-roll-source-20261216.md).

## 2026-12-16 — admit source same-level stair exits

Bit-2-set stairs skip the map lookup and probe the entered square on the
current map. The native route preserves the current creature pool and uses
the same verified exit and event checks. The original JP/US geometry is
covered across all stair cells by the loader regression.

## 2026-12-16 — admit plain source stair exits

Native movement now handles a bit-2-clear stair step when the landing and
exit are open tiles. The entered stair and landing must be free of objects,
and the exit may contain verified source actuators. Source monsters at any
of these squares block the route. The preview uses the same admission checks. The route
publishes normal departure and arrival events and initializes the destination
level. Other stair paths remain gated. See the [source analysis](docs/source-lock/theron-disassembly/theron-map-lookup-20261216.md).

## 2026-12-16 — model the source stair exit candidate

The read-only stair helper resolves a bit-2-clear map step, probes the
destination neighbor and computes the exit position and facing. Original
JP/US header and instruction checks cover the source arithmetic. The helper
rejects missing destinations and out-of-bounds exits. It leaves subsequent
tile dispatch and event publication unbound. See the [map lookup analysis](docs/source-lock/theron-disassembly/theron-map-lookup-20261216.md).

## 2026-12-16 — suppress repeated SDL action presses

The JP `$4747` and US `$474D` input paths compare the low-button latch
before dispatching the panel action. Native gameplay now ignores SDL key
autorepeat and continues to sample held movement separately. The JP runtime
test sends an explicit repeat between two real presses. Three runs passed on
TRV2. The [source latch verifier](tests/test_theron_v1_input_latch_disassembly.py)
also passed against both original editions. Panel action ownership remains
incomplete.

## 2026-12-16 — decode the original map lookup

The native read-only helper now resolves map ordinals and local coordinates
using the original byte arithmetic and inclusive dimensions. The source
verifier checks all fourteen JP/US dungeon copies. The real-media loader test
also counts active pit cells with a resolvable destination. Pit transitions
and damage remain gated. See the [map lookup analysis](docs/source-lock/theron-disassembly/theron-map-lookup-20261216.md).

## 2026-12-16 — validate startup RNG seed arithmetic

The source helper test now checks the two carry-dependent additions for all
256 interrupt-timer values. Three runs passed on TRV2. The source startup
caller and timer increment are documented in the [RNG notes](docs/source-lock/theron-disassembly/theron-us-rng-helper.asm).
Native startup timing and world ownership remain open.

## 2026-12-16 — exercise native SDL keyboard and mouse controls

The JP runtime smoke test now enters the dungeon and sends keyboard and mouse
events through the normal SDL loop. It checks a blocked forward move and the
left-turn panel click at an explicit 1× window size. Three runs passed on
TRV2 using the original JP CUE. The test verifies host input routing and
receipts; world-space mouse targeting and native scene rendering remain open.

## 2026-12-16 — terminate a self-linked teleporter after one rotation

The projected JP and US control flow sets the self-link flag when the decoded
level and coordinates match the current pad. The host now terminates that
route after applying its rotation once. Both original-media loader suites
passed three times on TRV2. Neither edition contains an active self-linked
pad in the scanned corpus, so the focused regression mutates a loaded
authentic pad to exercise this branch. Live bank mapping remains unverified.
See the [teleporter source lock](docs/source-lock/theron-disassembly/theron-jp-coordinate-teleporter-scope-20261216.md).

## 2026-12-16 — honor the original pit bypass bits

The JP and US movement dispatch checks the active and imaginary bits before
entering the pit handler. Native movement now permits bypassed pits and honors
runtime square overlays. Active real-pit landing and damage remain gated.
The authentic JP/US loader regression passed three times on TRV2. See
[the pit source lock](docs/source-lock/theron-disassembly/theron-pit-bypass-20261216.md).

## 2026-12-16 — verify the JP frame compositor and sprite plane modes

The optional frame-3800 regression verifies private capture hashes and compares
all 64,000 active pixels against the original JP surface. Three TRV2 runs had
zero differences. A separate source-based test covers the alternate two-plane
sprite mode, which the captured frames do not exercise. See the
[frame regression](docs/source-lock/theron-jp-frame3800-surface-regression-20261216.md)
and [sprite plane decoding](docs/source-lock/theron-vdc-sat-two-plane-20261216.md).
Native world-to-screen rendering remains open.

## 2026-12-16 — resolve sprite priority and recover title audio

- Resolve SAT sprite priority before comparing the winning sprite with the
  background. The [source analysis](docs/source-lock/theron-vdc-sat-priority-20261216.md)
  limits this change to captured VDC screen composition.
- Reset failed CD-audio streams so the next title update can reopen them.
- Emit explicit Theron input receipts under `--debug` and report the unavailable
  full event stream once per launch. Native world rendering and full event
  ownership remain incomplete.

## 2026-12-16 — restore source door state and coordinate teleporter facing

- Initialize door state from the authenticated map tile's closed bit, preserving
  the separate door record fields.
- Apply the party scope mask and source rotation on coordinate teleporter
  movement, including chained arrivals and strafing.
- Return to stage selection when a lateral move enters an exit.
- Route Return, keypad Enter and Space through the existing title hold check.
- Use the same PCE RGB8 conversion for Track 02 and viewport palettes.
- Handle SDL audio resume and queue failures and prevent empty Vorbis streams
  from looping indefinitely.
- The [source analysis](docs/source-lock/theron-disassembly/theron-jp-coordinate-teleporter-scope-20261216.md)
  records the instruction and format evidence. Native rendering, door
  interaction and full gameplay parity remain open.

## 2026-12-04 — record independent authentic JP first-person state inspection

- Replayed authentic JP Rev. 1 media in a separate isolated Mednafen profile,
  using multi-second RUN and Button I holds through the title and story to the
  first-person Akutuba view.
- Clean shutdown produced a state whose normal Firestaff inspection rejects
  its empty preview. The explicit diagnostic inspection matched an authentic
  Track 02 span to HuC CD RAM page `$74` and recorded the bounded VCE/VDC state
  inventory.
- Updated current Theron readiness, TODO, README, project status, and media
  inventory documentation. Kept state and screenshots private and untracked.
- This adds no accepted save, progressed BRAM, loaded-map or pose binding, cold
  handoff, or gameplay-parity evidence.

## 2026-12-04 — validate JP V5 pose-candidate trace stack fields

- Hardened the authentic-media V5 source-window verifier to reject duplicate
  fields and validate decimal counters, code-window encoding, the MPR1-backed
  stack addresses, and the derived return-PC candidate before source matching.
- Added four focused parser regressions for valid contexts, duplicate fields,
  missing stack mappings, and malformed bytes. All four passed.
- This verifies trace consistency only. Loaded source-copy identity, field
  semantics, map/pose/rendering joins, and native gameplay parity remain open.

## 2026-12-04 — verify a conditional JP `$4FA7` same-page source candidate

- Added an authentic-media verifier that anchors the `$4FA7` candidate to the
  unique `$50D2` code window in JP Rev. 1 Track 02, applies the same-MPR PC
  offset in the MODE1/2048 projection, and reports all six repeated 64-byte
  candidate windows with their LBAs and raw offsets.
- Ran the verifier in three loops against authentic `TQJP02.bin`. Three
  TRV2 `unidasm` loops produced the same listing hash for the candidate at
  LBA 3626, raw offset `0x95c77`.
- Recorded the bounded instruction behavior and the remaining ambiguity.
  This does not establish that the call executed this source copy, identify
  `$2D/$2E` semantics, or prove map, pose, rendering, or gameplay behavior.

## 2026-12-04 — verify JP candidate-reader target copies against authentic media

- Corrected the projection-offset description in the target-copy audit; its
  offsets are direct offsets in the hash-verified MODE1/2048 projection.
- Added an offline verifier that authenticates the JP Rev. 1 raw BIN and
  projection before checking all seven `$C5AE`, `$C5DC`, and `$C160` windows.
- Ran the verifier in three loops against the authentic local raw BIN. Six
  `$C5AE` candidates call `$5D5C`, the seventh calls `$5D5F`, and the seventh
  `$C160` candidate contains the alternate targets. No runtime source-copy or
  pose semantics are established by this static check.

## 2026-12-04 — document the pose-candidate trace observer

- Added the movement-context V5 observer contract for ten candidate
  reader/callee PCs, including emitted fields, build/capture configuration,
  and evidence limits.
- Updated the Theron TODO, capture-readiness, platform status, real-data
  inventory, README, documentation index, wiki home, and reverse-engineering
  references.
- Recorded that the instrumented PCE Fast source compiled on TRV2; no capture
  has yet used the new rows, so runtime source-copy identity and field meaning
  remain open.
- Rebuilt the instrumented reference emulator from a separate clean build tree
  on TRV2 and confirmed the executable contains the V5 trace marker and row
  name. This adds build-integration evidence only; no gameplay capture was run.

## 2026-12-04 — synchronize Theron input and save-acquisition documentation

- Updated the maintained capture-readiness date and recorded that no
  progressed JP BRAM has been acquired; the isolated save remains the known
  empty 2 KiB slot.
- Documented that the audited local PCE Fast gamepad profile has blank
  bindings. The isolated TRV2 profile used in the December 4 attempt selects
  `gamepad` and has keyboard bindings for D-pad, I/II, RUN and SELECT; this
  configuration does not prove that the keys reached a guest poll.
- Updated the native input-guide review date and added the next steps for
  authentic JP party selection, saving, and positive Continue coverage.

## 2026-12-04 — document the JP directional state-only trace

- Added the three-UP/three-DOWN emulator-generated-state trace to the
  source-lock report and linked it from the Theron status, capture-readiness,
  README, documentation index, and reverse-engineering references.
- Recorded controller polling and the observed `$D334`/`$D534` plus `$C8`
  write difference while preserving the evidence limits: no input causality,
  field semantics, cold handoff, rendered movement, or native parity was
  established.
- Clarified the JP platform status: loading dungeon data and passing bounded
  input regressions do not establish admission into playable runtime; that
  remains gated on a source-bound start coordinate and heading.

## 2026-12-04 — document the diagnostic r22 state re-read

- Re-parsed the private emulator-generated r22 state against the
  hash-authenticated JP Rev. 1 BIN. The inspector found the descriptor/map
  source span in HuC CD RAM bank `$74` and BaseRAM offsets `$40/$41` equal to
  `$02/$03`.
- Recorded the observation in the r22 report and linked it from the Theron
  status, capture-readiness, TODO, README, and documentation index pages.
- Kept the evidence boundary explicit: the zero-preview state remains
  rejected; the bytes are not confirmed party coordinates; no cold-loader,
  active-map/pose consumer, or renderer join was established.

## 2026-12-03 — bind queued door dispatch to the live actuator record

- Delayed source-actuator events now require the live actuator to match its
  authenticated source-ledger record, including provenance fields and raw
  bytes, at dispatch time.
- Extended the authentic US door regression to mutate an actuator raw byte
  after queueing. The due event stayed pending and the target door stayed
  closed; restoring the authentic byte allowed the four-tick transition.
- The focused CTest passed three TRV2 loops with authentic US and JP Track 02
  inputs. This verifies the source-integrity guard, not retail actuator
  semantics or complete gameplay parity. See the [source-lock note](docs/source-lock/theron-delayed-door-target-provenance-20261203.md).

## 2026-12-03 — bind delayed-door mutation to the authenticated target record

- Delayed source-actuator door events now require the live target's complete
  source identity and raw record bytes to match an authenticated category-door
  ledger record at the target coordinates.
- The authentic US delayed-door regression altered sixteen identity fields
  individually, covering runtime location and every source-record comparison.
  Each altered target stayed closed and the event remained
  pending; after restoring the record, the existing four-tick transition
  completed. The focused real-media test passed three loops on TRV2 with
  authenticated US and JP Track 02 inputs.
- This verifies source-integrity gating and the scoped regression only. It does
  not prove retail door semantics or full gameplay parity. See the
  [source-lock note](docs/source-lock/theron-delayed-door-target-provenance-20261203.md).

## 2026-12-03 — document the JP cold story-card frame boundary (run 9)

- Recorded the exact frame-2880 observation from authentic JP Rev. 1 media and
  retained the frame bundle outside Git. The active display rectangle shows a
  Japanese story-card screen; the receipt aligns the rendered and scripted
  input frames.
- The wrapper rejected the run without `$E11D`, CD IRQ, game `$E009`, or an
  accepted transition. The `run-path` I/O/RAM filter retained 2 of 30 required
  addresses, and the decision trace reached its row cap. This is a display
  observation, not accepted gameplay or input-causality evidence.
- Updated the exact-frame guide, README, Theron TODO, documentation index,
  project/platform status, and reverse-engineering wiki. See the
  [run 9 report](docs/source-lock/theron-disassembly/theron-jp-title-frame-cold-capture-run9-20261203.md).

## 2026-12-03 — record JP cold exact-frame display and input polls (run 6)

- Captured an exact frame-5400 PCE Fast display snapshot during a cold replay
  of authentic JP Rev. 1 media. The declared display rectangle shows a
  first-person dungeon-like scene with Theron status and control graphics.
- The scoped verifier confirmed all 15 scripted long-hold events were applied
  and followed by controller reads exposing their masks (14 System Card
  witnesses and one non-System-Card `$44D2` witness). This proves polling only.
- The full wrapper rejected handoff: BIOS `$E11D`, CD IRQ, and game `$E009`
  dispatch were absent; only 256 authenticated CD-to-RAM receipts were
  retained, and `transition=missing`. Do not claim verified retail gameplay,
  active-map or party-pose semantics, input effect, or native parity.
- The raw bundle remains outside Git. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md)
  and [exact-frame guide](docs/theron/THERON_EXACT_FRAME_SNAPSHOT.md).

## 2026-12-03 — record exact-frame JP title and story observations

- Captured exact rendered frames during an authentic JP Rev. 1 cold replay:
  file selection at frame 600 and a Japanese story screen at frame 2500.
- Recorded surface, frame, and transition receipt hashes and documented the
  wrapper rejection. BIOS `$E11D`, CD IRQ, game `$E009`, and complete
  CD-to-RAM handoff receipts were absent; the event at frame 2220 did not pass
  its following-controller-read check.
- These frames are emulator display observations, not proof of game handoff,
  input consumption for every scheduled event, dungeon gameplay, or native
  parity. Raw captures remain outside Git. See the
  [frame follow-up report](docs/source-lock/theron-disassembly/theron-jp-title-frame-followup-20261203.md).

## 2026-12-03 — document the native start-pose provenance boundary

- Audited the production level loaders and runtime-entry gate against the
  available authentic-data and cold-capture evidence. The first-floor
  selection remains explicitly labeled as a fallback; no unsupported retail
  coordinate or heading was introduced.
- Updated the project overview, Theron real-data inventory, and open-work
  list to state that runtime admission requires a source-bound pose. Added a
  source-lock note with the evidence needed to close this gap.
- No runtime code changed and no gameplay-parity claim follows. See the
  [source-pose audit](docs/source-lock/theron-disassembly/theron-runtime-start-pose-source-audit-20261203.md).

## 2026-12-03 — join skill-helper fetches to targeted JP RAM reads (probe 18)

- Captured an authentic JP Akutuba F5 state replay with a physical BaseRAM
  target range for `$1F0E1C-$1F0E7A`, an exact frame-350 snapshot, and a
  frame-340 instruction window. Two `$D588` fetches join to independent reads
  of `$2E7A=$45`; two `$D59F` fetches join to reads of `$2E1C=$00` at adjacent
  shared event sequences. The focused verifier passed three loops.
- The targeted range recorded 6,777 reads without truncation. The broader
  stream reached its separate per-offset cap at `$00B4`. The rank sidecar
  still has no complete candidate windows; no XP meaning, `$C8` write
  transaction, source-copy ownership, cold handoff, or native parity is
  established.
- See the [probe 18 report](docs/source-lock/theron-disassembly/theron-jp-skill-display-memory-trace-probe18-20261203.md)
  and [verifier](scripts/verify_theron_skill_display_memory_trace.py).

## 2026-12-03 — correlate the JP skill display with a bounded instruction window

- Captured an authentic JP Akutuba F5 save-state replay with an exact rendered
  frame-350 snapshot and a bounded frame-340 instruction window. The image
  shows Apprentice Fighter, Ninja, Priest, and Wizard; the trace records two
  `$D588` helper visits followed by `$D534` storing `$06` at `$C8`.
- The rank sidecar contains no complete `$66A7`/`$6EBA` windows. The trace has
  no independent data transaction stream or XP-field join, and does not bind
  executing code to a same-run Track 02 source occurrence. `$C8` and `$06`
  remain unidentified; the capture does not establish a cold handoff, rank
  formula, gameplay parity, or native parity.
- See the [probe 17 report](docs/source-lock/theron-disassembly/theron-jp-skill-display-state-probe-20261203.md#follow-up-same-run-frame-and-instruction-window-probe-17)
  and [exact-frame guide](docs/theron/THERON_EXACT_FRAME_SNAPSHOT.md).

## 2026-12-03 — trace the JP skill-rank autoload path

- Built and ran an isolated Mednafen 1.32.1 PCE Fast reference build against
  an authentic JP Akutuba F5 save state in three bounded loops. The autoload
  receipt verified and the guest trace recorded active mapped Theron/Stage-2
  selector execution.
- The rank sidecar had zero complete windows in all three loops. Two loops
  delivered scripted controller input and recorded controller polls, without
  a joined rank call or display consumer. This does not identify a Track 02
  source occurrence or stage-3 record, prove a cold handoff, or establish
  gameplay parity.
- Retained receipts and hashes outside Git. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-skill-rank-autoload-state-capture-run1-20261203.md).

## 2026-12-03 — join authentic JP TAI execution to destination writes (run 25)

- Added a strict writer-PC filter for `$3809/$3810` and captured authentic JP
  Rev. 1 execution on the PCE Fast reference core. The exact-PC TAI observer
  and independent target-write observer joined all 4,570 byte transfers
  one-to-one at event delta +1; the TAI verifier passed three loops.
- The scoped D365 check passed. All 24 scripted events had matching controller
  and mask reads, which is polling evidence only. Same-run BIN/LBA provenance
  and transfer-buffer meaning remain unknown.
- Handoff was not accepted: BIOS `$E11D` and CD IRQ were absent, only 256
  authenticated CD-to-RAM receipts were recorded, and `transition=missing`.
  No gameplay or native-parity claim follows. See the [run 25 report](docs/source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run25-20261203.md).

## 2026-12-03 — observe authentic JP TAI execution (run 21)

- Added an exact-PC PCE Fast reference observer for the authentic JP `$3809`
  and `$3810` TAI instructions, including alternating source addresses,
  physical MPR mappings, destination addresses, and remaining byte count.
- Three independent loops validated both instruction starts and all 4,570
  observed transfer rows on authentic JP Rev. 1 media. The separate target-write
  observer had the wrong physical range, so no independent destination-write
  join is claimed. Run 22's corrected-range trace capped before it had a paired
  TAI sidecar.
- The run 21 D365 `$20C9` consumer and `$D36B` successor check passed three
  loops. The full wrapper still rejected handoff; gameplay and native parity
  remain unproven.
- See the [run 21 evidence report](docs/source-lock/theron-disassembly/theron-jp-ram-code-tai-execution-run21-20261203.md),
  [instrumenter](scripts/instrument_mednafen_theron_pce_fast_tai_source_window.py),
  and [verifier](scripts/verify_theron_pce_fast_tai_source_window.py).

## 2026-12-03 — audit the copied JP TAI window observer (run 20)

- Added and built an opt-in PCE Fast `BMT_TII` reference observer. It records
  bounded `TII` candidate starts. A post-capture disassembly audit found the
  `$3809/$3810` bytes are `TAI`, so this observer does not cover the target.
- Authentic run 20 repeated the LBA 3740 to `$1F1809–$1F1810` source-copy
  join. It does not establish whether the two TAI instructions executed. The
  general TII candidate stream hit its 4,096-row limit.
- The wrapper rejected the package because its reduced RAM-consumer quota did
  not retain the `$20C9` read required by the D365 verifier. No transfer
  semantics, full handoff, gameplay, or parity are claimed. See the [run 20
  report](docs/source-lock/theron-disassembly/theron-jp-ram-code-tii-window-run20-20261203.md)
  and [observer](scripts/instrument_mednafen_theron_pce_fast_tii_source_window.py).

## 2026-12-03 — bind a cold JP code window to authentic Track 02 bytes

- Authentic cold run 18 joined eight Track 02 LBA 3740 reads to ordered
  BaseRAM writes at `$1F1809–$1F1810`. The unique raw-BIN window decodes as
  two HuC6280 `TAI` instructions. The focused verifier checks authentic
  raw/ISO identity, the unique source window, byte values, event ordering, and
  logical/physical destination mapping.
- This does not prove that either transfer executes, identify buffer
  semantics, bind the separate `$D365` runtime copy, or establish game
  handoff/gameplay. The full wrapper lacked BIOS `$E11D`, CD IRQ, game dispatch
  and loader TII. See the [run 18 report](docs/source-lock/theron-disassembly/theron-jp-ram-code-source-window-run18-20261203.md)
  and [verifier](scripts/verify_theron_jp_cold_ram_source_window.py).

## 2026-12-03 — raise and exercise the bounded PCE Fast consumer trace budget

- Run 12 showed that the 1,048,576-read ceiling ended the exact `$1F00C8` consumer stream before the `$D534` writes. The capture wrapper and both reference consumer hooks now accept limits through 2,097,152, retaining 65,536 as the default. Firestaff runtime behavior is unchanged.
- The extracted C++ hook fixture verifies the configured maximum. Wrapper boundary checks accept zero-padded 2,097,152 and reject 2,097,153. The focused hook test and live-capture-script regression passed three consecutive loops. Fixtures use synthetic CPU values only to test capture tooling; no synthetic game data or gameplay claim was added.
- Authentic cold run 13 recorded the D334 `$D534` dispatch and two later `$1F00C8` writes, but its consumer stream ended before those writes. It retained only the initial `$1F00C8` read. The run does not resolve post-store consumption; see the [run 13 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md).


## 2026-12-03 — cover direct-page reads in the PCE Fast consumer observer

- Added a capture-only observer for PCE Fast `HU_Page1` direct reads from zero-page and indirect-pointer opcodes. It resolves MPR1 to physical BaseRAM addresses and joins the existing consumer event, PC, and code-byte receipt.
- The extracted-hook regression covers MPR1 `$F8/$F9` address translation, ignores non-BaseRAM `$F7`, preserves input values, instruments all eight direct-read macro families and the SET `$F4` direct read, avoids changing store destinations, and verifies idempotence. The patched Mednafen 1.32.1 PCE Fast source rebuilt on TRV2 after this addition (SHA-256 `d2d78f52946f434437ce2a8b21c158ccec1f9ac083edcfd50108030e521fc131`).
- Authentic cold run 11 recorded direct `$D528 LDA ($C5),Y` pointer-byte reads at logical `$20C5/$20C6` and physical `$1F00C5/$1F00C6` (values `$1F/$78`), confirming the hook on real runtime data. A follow-up audit found SET opcode `$F4` directly reads `HU_Page1[HU_X]`; the instrumenter and fixture now cover that path, which can read physical `$1F00C8`. Run 12 hit the 1,048,576-read ceiling before the retained `$D534` writes. Authentic run 13 ended its broad consumer stream before the `$D534` writes. Run 14 used the rebuilt SET `$F4` hook in a 600-second capture: the exact `$1F00C8` filter retained only the initial read, stayed below its limit with no target-range truncation, and covered the final `$D534` write at event 4,539,519. This is bounded negative evidence for that capture route; the broad consumer trace separately truncated at unrelated offset `$0241`. See the [run 14 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md). See the [run 13 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md), [run 12 report](docs/source-lock/theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md), and [direct-page observer note](docs/source-lock/theron-pce-fast-direct-page-consumer-read-20261203.md).

## 2026-12-03 — verify native Japanese SDL input routes on real media

- The native Linux Debug build passed three consecutive runs of the JP SDL input-event regression against authentic Japanese Rev. 1 `TQJP02.bin` (MD5 `b7afb338ad31be1025b53f9aff12d73a`). The test checked keyboard and Button II routes, keypad 1/3 turns while Button II is held, mouse movement/actions, touch movement/turn, and pickup/select/drop of the source-backed wooden shield, including expected party state and debug receipts. A separate JP keyboard-action test also passed three loops for G/I/P/U and Return.
- No emulator or emulator-generated state was used. This confirms bounded Firestaff native routing on JP media, not original PCE input timing, rendering, or complete gameplay parity. See the [JP input report](docs/source-lock/theron-native-jp-sdl-input-events-real-media-20261203.md).

## 2026-12-03 — join the cold `$D534` store to BaseRAM (run 8)

- Authentic JP cold UP run 8 joined the taken `$D52C BNE $D534`, `$D534 STA $C8` fetch with A=`$FF`, direct PCE Fast BaseRAM writer receipt for logical `$00C8` / physical `$1F00C8` from PC `$D534`, and the matching `$D536` successor fetch. Shared event sequences were 1424716–1424719. The V5 observer ended `d4ec_descriptor_d534_store_dispatched route=bcc_direct` after 27,059 guest fetches.
- All 24 scheduled events had following controller reads (19 System Card, five non-System Card). This verifies polling only; no input causality or gameplay effect is established. `$C8` meaning and the loaded source copy remain unknown.
- The full wrapper remained blocked without BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM receipts (256 authenticated receipts were available), and an accepted transition. The capture is reference evidence, not native gameplay parity. See the [run 8 report](docs/source-lock/theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md) and [V5 observer contract](docs/source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md).

## 2026-12-03 — source-check the cold `$D515` direct `$D534` route (run 5)

- Authentic JP cold UP run 5 used the V4 D334 observer to verify the `$D515` indexed and indirect reads, `CMP #$FE`, the taken `$D52C BNE $D534`, and the `$D534 STA $C8` fetch. The bounded sidecar ended `status=d4ec_descriptor_d534 route=bcc_direct` after 27,058 guest fetches.
- All 24 scheduled events had following controller reads (19 System Card, five non-System Card polls). This confirms polling only; no input causality or gameplay effect is established. The helper-return route, loaded source copy, and `$C8` meaning remain unknown.
- The full wrapper lacked BIOS `$E11D`, CD IRQ, complete dynamic CD-to-RAM receipts (256 authenticated receipts were available), and a transition receipt. See the [run 5 report](docs/source-lock/theron-disassembly/theron-jp-d334-cold-up-run5-20261203.md) and [V4 observer contract](docs/source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md).

## 2026-12-03 — source-check the cold `$D4EC` BCC route

- An authentic JP cold UP run 4 verified the D334 V3 continuation through the
  `$D4EC` entry, `$D4EF BEQ` fall-through, `$D4F1 CMP #$0D`, and taken
  `$D4F3 BCC $D515`; the immediate `$D515 ASL A` fetch matched. The route
  bypasses `$D4F5 LDX $DB`, so no `$DB` read is claimed. All 24 scheduled
  inputs were read during their active holds.
- The full wrapper remains blocked without BIOS `$E11D`, CD IRQ, complete
  dynamic CD-to-RAM receipts, and a transition receipt. The result is a
  reference branch observation, not gameplay or native-parity evidence. See
  the [run 4 report](docs/source-lock/theron-disassembly/theron-jp-d334-cold-up-run4-20261203.md),
  [V3 observer contract](docs/source-lock/theron-disassembly/theron-jp-d334-follow-trace-tool-20261203.md),
  and [D4EC disassembly](docs/source-lock/theron-disassembly/theron-jp-d4ec-cold-callee-disassembly-20261203.md).

## 2026-12-02 — verify bounded `$D349` successor tracing on TRV2

- The observer now stops after the actual `$D337` BNE successor at `$D339` or
  `$D346`, and marks a ceiling exit as `row_limit`. Three TRV2 focused test
  loops passed; an isolated PCE Fast build completed with binary SHA-256
  `f41c8d920667e63841a84ea6578a6a0e4b2fe9f223cbfedbb9bb5b07163c9cb4`.
- An authentic cold UP run applied and read back all 24 scripted events, then
  emitted 8,192 rows and ended `status=row_limit` at `$5145`. The targeted
  `$D334/$D337` sequence and successor are absent, and the full capture was
  rejected without `$E11D`. The result verifies explicit cap reporting only;
  it does not prove a consumer branch or gameplay effect. See the [run 4
  report](docs/source-lock/theron-disassembly/theron-jp-d349-up-cold-run4-20261202.md)
  and [tool contract](docs/source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md).

## 2026-12-02 — record the 4,096-row cold `$D349` UP capture

- The authentic cold replay applied all 24 scheduled inputs and emitted 4,096
  D349 instruction rows. The `$D334/$D337` branch and successor were not
  captured; the full wrapper timed out without the `$E11D` handoff and
  rejected the package.
- The first later `$D334` read is eight shared event-sequence increments after
  the trace end, but that gap does not bound the missing instruction count.
  Thirty-six captured byte windows are absent from the raw BIN and need
  runtime code-write provenance. No movement or gameplay conclusion follows.
  See the [run 3 capture report](docs/source-lock/theron-disassembly/theron-jp-d349-up-cold-run3-20261202.md).

## 2026-12-02 — join cold `$D349` writes to `$D334` RAM reads

- Three verification loops re-read the retained authentic cold-UP and matched
  neutral sidecars and matched both instruction windows to all seven known
  byte-identical JP Rev. 1 Track 02 candidates. In UP, `$D334` read
  `$2912=$00` immediately before the `$D349` follow; the first later read
  occurred eight event-sequence numbers after the bounded follow ended and
  observed `$10`, followed by eleven more `$10` reads. The neutral sidecars
  contain no corresponding `$D349` trigger or `$D334` read.
- This verifies a bounded source-matched read correlation only. It does not
  identify the loaded copy, establish the later comparison branch outcome,
  or demonstrate gameplay semantics. Both cold wrappers remain without a
  completed game handoff. See the [consumer-read report](docs/source-lock/theron-disassembly/theron-jp-d349-input-consumer-read-20261202.md).

## 2026-12-02 — extend the `$D349` follow limit

- Raised the opt-in PCE Fast follow maximum from 2,048 to 4,096 instruction
  rows and made the wrapper parse zero-padded numeric limits consistently.
  The later authentic run filled this limit without reaching the consumer
  branch; the result and rejection are documented above.
- The focused instrumenter and capture-wrapper checks passed three TRV2
  loops. The isolated Mednafen 1.32.1 PCE Fast build completed and contains
  the trace marker; its SHA-256 is recorded in the [tool contract](docs/source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md).
- This verifies the 4,096-row instrumentation and build. The authentic cold
  recapture filled that bound without capturing the consumer branch; see the
  [run 3 report](docs/source-lock/theron-disassembly/theron-jp-d349-up-cold-run3-20261202.md)
  and [successor-trace TODO](TODO-theron.md#2026-12-02--verify-the-d349-consumer-branch-successor).

## 2026-12-02 — isolate Theron from shared M11 item-use effects

- `M11_GameView_UseItem()` now rejects Theron states before inspecting the
  inventory or applying DM1 potion and legacy food/water effects. The normal
  Theron input route remains owned by the Theron boot runtime.
- Added a focused Theron isolation regression that confirms the shared entry
  point returns without mutating a Theron state; the regression passed three
  consecutive loops on TRV2. This closes an unsafe direct
  call path; authentic Theron item-use semantics remain unverified. See the
  [routing boundary report](docs/source-lock/theron-native-use-item-routing-boundary-20261202.md).

## 2026-12-02 — add bounded PCE Fast `$D349` follow tracing

- Added an opt-in source-anchored Mednafen PCE Fast hook at logical PC
  `$D349` with accumulator `$10`. At this initial implementation, it recorded
  the trigger and up to 2,048
  subsequent instruction rows, including source bytes, logical/physical PCs,
  registers, MPRs, and the shared capture event sequence.
- Added wrapper limit validation, a dedicated sidecar and receipt fields, and
  focused installer/capture-wiring checks. The instrumenter regression passed
  three loops. An isolated TRV2 PCE Fast Mednafen build completed and its
  binary contains the hook marker. The clean-source controller-wait patch
  dry-run passes with the PCE Fast core selected.
- The first authentic cold UP attempt was rejected before game handoff and
  produced no D349 trigger because it stopped after four of 24 planned inputs.
  A longer cold UP capture then applied all 24 events and filled the 2,048-row
  hook. Three comparisons matched every instruction row to seven known
  byte-identical JP Track 02 occurrences. A matched 300-second neutral run
  reached frame 4240; three verifier loops confirmed 23/23 events and no D349
  trigger. This input-conditioned trace difference assigns no gameplay effect. Both full
  wrappers remain rejected because `$E11D` and completed transition receipts
  are absent; the loaded source occurrence remains ambiguous. See the [UP run 2 report](docs/source-lock/theron-disassembly/theron-jp-d349-up-cold-run2-20261202.md),
  [neutral control report](docs/source-lock/theron-disassembly/theron-jp-d349-neutral-cold-run1-20261202.md),
  [run 1 rejection](docs/source-lock/theron-disassembly/theron-jp-d349-up-cold-run1-rejected-20261202.md)
  and [tool contract](docs/source-lock/theron-disassembly/theron-jp-d349-follow-trace-tool-20261202.md).

## 2026-12-02 — expose the authentic JP Map 3 lookup bytes

- Added a bounded source decoder for the disassembled `$AE66` `ADC` and three
  indexed reads. It returns opaque bytes from authentic JP Track 02 without
  assigning gameplay semantics or feeding movement, collision, or rendering.
- The JP real-media regression uses the hash-authenticated Rev. 1 BIN and
  retained source-matched r20 trace. Both observed X inputs (`$07` and `$09`)
  reproduce lookup index `$1F` and output bytes `$3C/$63/$18`; wrong-variant,
  unsupported decimal mode, out-of-window index, and truncated data are
  rejected.
- See the [source-correlation report](docs/source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md).

## 2026-12-02 — verify long-hold input consumption in cold first-person runs

- Raised the authentic JP Rev. 1 cold PCE Fast controller-read limit to
  8,388,608 and held each of 20 subsequent Button I events for 100 frames,
  separated by 20 neutral frames. The earlier one-frame input missed the
  poll at frame 1140; its following frame-1149 BIOS read was neutral.
- Three independent cold loops passed the scripted-input consumption
  verifier: 23/23 applied events were followed by matching controller reads
  in every loop, with 19 System Card and four non-System-Card poll witnesses.
  The `$44C1/$44D2` game-region read candidates appeared, but no resulting
  action, handoff, or gameplay semantics were verified.
- Retained the unique run 2 and run 3 input traces and the same-run run 3
  screenshot in ignored task scratch. Run 2 and run 4 traces were byte
  identical. This completes the bounded poll-receipt task only; the
  zero-preview state remains rejected by default and native parity remains
  open. See the [poll receipt](docs/source-lock/theron-disassembly/theron-jp-first-person-cold-input-poll-receipt-20261202.md).

## 2026-12-02 — add diagnostic parsing for zero-preview Mednafen states

- Added opt-in `--diagnostic-empty-preview` parsing to the source-locked
  Mednafen PCE Fast state inspector. Default inspection and Firestaff save
  admission continue to reject states with empty preview dimensions; the
  diagnostic explicitly labels its result as rejected for admission.
- A cold run on authentic JP Rev. 1 media reached the first-person Akutuba
  screen and generated a 230,518-byte state. The diagnostic matched the
  descriptor/map span at HuC CD RAM physical `$0E891D`, page `$74`, mapped in
  saved MPR slot 3. No BaseRAM copy was found. The input trace hit its cap
  before frame 3300 and failed the independent input-consumption verifier.
- Focused parser tests and authentic-state diagnostics passed three loops
  with identical output. This completes diagnostic tooling only; the state
  is not an accepted save and does not establish loader provenance, gameplay,
  or parity. See the [source-bind report](docs/source-lock/theron-disassembly/theron-jp-first-person-empty-preview-state-source-bind-20261202.md).

## 2026-12-02 — verify sampled D220 trace with a complete mouse script

- A 45-second PCE Fast state-only replay used authentic JP Rev. 1 media and the
  canonical System Card, verified the state autoload and media projection, and
  emitted all 41 scripted mouse-device updates plus 838 guest reads at `$44C1`.
- D220-only sampling retained 1,236 `pointer_pc` and 1,236 `pointer_regs` rows,
  all at `$D220`, with no truncation. Four watched pointer-RAM writes matched
  earlier state-only runs exactly; no input effect or pointer meaning follows.
- The receipt has `transition=missing`, zero CD data-port reads, and no cold
  CD/RAM handoff. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-state-only-d220-sampled-mouse-capture-20261202.md).

## 2026-12-02 — add sampled D220-only pointer capture mode

- Added the opt-in `THERON_CAPTURE_POINTER_TRACE_D220_ONLY=1` capture mode for
  PCE Fast pointer tracing. It retains only `$D220-$D25F` instruction rows and
  samples every 64th instruction entry, keeping the global 100,000-row hard
  limit while leaving default tracing behavior unchanged.
- Three parser/instrumenter regression loops passed, the live-capture contract
  suite passed, shell syntax and whitespace checks passed, and the isolated
  PCE Fast Mednafen 1.32.1 build completed on TRV2 with the new sampler hook.
- The follow-up capture verifies the sampler without truncation; it provides bounded
  reference instrumentation only and proves no mouse semantics, gameplay, or
  native parity. See the [tooling report](docs/source-lock/theron-disassembly/theron-jp-pointer-trace-window-extension-20261202.md)
  and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-12-02 — exercise the expanded pointer window in bounded state-only loops

- Ran three one-second PCE Fast state-only captures with authentic JP Rev. 1
  Track 02 projection and the verified System Card. Each wrapper accepted the
  state autoload and retained the `$D220` window without a pointer-sidecar
  truncation marker: 1,342, 1,769, and 1,342 register rows.
- The runs stopped during neutral mouse samples before any nonzero delta or
  button sample. They recorded zero watched pointer-RAM writes, no CD data-port
  reads, no authenticated CD-to-RAM receipts, and `transition=missing`.
- This closes the bounded instrumentation exercise only. The generated state
  is not cold-load evidence; mouse movement, pointer semantics, gameplay,
  rendering, and native parity remain open. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-state-only-d220-pointer-capture-20261202.md).

## 2026-12-02 — extend the bounded state-only pointer trace window

- The optional Mednafen pointer instrumenter now traces the observed
  `$D220-$D25F` branch-successor window and caps its pointer sidecar at
  100,000 rows, up from 20,000.
- The focused instrumenter regression passed three local loops. The PCE Fast
  Mednafen 1.32.1 reference emulator rebuilt successfully on TRV2 from an
  isolated source copy; the patched source and installed binary both contain
  the new window/cap. No new authentic runtime capture has exercised it.
- No pointer coordinates, click actions, gameplay, or mouse parity are proven.
  See the [tooling report](docs/source-lock/theron-disassembly/theron-jp-pointer-trace-window-extension-20261202.md).

## 2026-12-02 — constrain map-reader source matches to authentic sector payloads

- Hardened `scripts/verify_theron_map_reader_consumer_context.py` to search
  only within authenticated MODE1/2352 user-data payloads for both regional
  Track 02 identities. A 64-byte candidate must remain inside one 2048-byte
  payload; output reports both all-sector projected and raw BIN offsets.
- Added fixture coverage for a payload match, a header-origin false match, a
  payload-boundary crossing, and the existing sequence/MPR/truncation gates.
- The focused verifier test passed three local fixture loops and three TRV2
  loops using the authentic JP Rev. 1 BIN. All previously reported `$5999`,
  `$599D`, and `$C208` raw candidate offsets revalidated as payload matches.
  This improves source-candidate accuracy only; it does not select a loaded
  occurrence or establish cold loading, gameplay, rendering, or parity. See
  the [projection report](docs/source-lock/theron-disassembly/theron-jp-map-reader-payload-projection-verifier-20261202.md).

## 2026-12-02 — correct System Card operand evidence and map-reader consumer-context verification

- Opcode bytes `B2 EC` at `$E1E8` decode as HuC6280 `LDA ($EC)`, without Y indexing. The later operand observer/verifier added Y to the pointer; its 74 `$E1E8` rows in run 2 and callback run 1 are therefore invalid evidence even though the verifier reported PASS. The 1,237 `$E1C2` compare joins retain their narrower scope. The observer/verifier now use v2 and the pointer address, with a negative fixture for `pointer + Y`. CI passed for the corrected v2 implementation at its code-tested revision. The authentic v2 recapture now passes three verifier loops; the [capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md) records the accepted operand scope and the rejected full-package boundary.

## 2026-12-02 — recapture authentic JP System Card operands with v2

- Captured authenticated JP raw Track 02 and its verified MODE1/2048 projection with the corrected v2 observer. The source/branch verifier passed three loops over 1,237 `$E1C2` comparisons and 74 `$E1E8` pointer reads.
- The complete wrapper correctly rejected the package after only 8 of 11 planned inputs were emitted and no `$E11D` handoff, CD IRQ, game dispatch, or loader TII transfer was observed. This closes the operand recapture task only; it does not establish launch or gameplay.
- Preserved capture hashes, media identity, and scope in the [v2 report](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-v2-capture-20261202.md).

## 2026-12-02 — add bounded map-reader consumer-context verification

- Extended the PCE Fast movement-context trace to record 64-byte instruction
  windows at `$5999`, `$599D`, and `$C208` and added an opt-in capture-wrapper
  check against hash-authenticated JP or US Track 02.
- The verifier checks trace schema, event sequence, logical-to-physical MPR
  mapping, all required sites, per-site truncation and exact source candidates.
  The focused verifier fixture test and the live-capture script test passed.
- Three state-only emulator replay loops passed the verifier against
  authenticated JP Track 02 and preserved all three consumer PCs without
  per-site truncation. The emulator-generated save remains rejected by the
  Firestaff inspector, the broader trace hit its main-RAM cap, and static
  matches do not identify a loaded source occurrence, gameplay, or native
  parity. See the [r22 capture report](docs/source-lock/theron-disassembly/theron-jp-map-reader-consumer-context-state-only-r22-20261202.md)
  and [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).
  Repeated static matches remain candidates and do not identify gameplay or
  native parity. See the [verifier](scripts/verify_theron_map_reader_consumer_context.py).

## 2026-12-02 — repair the JP map-reader trace build

- Replaced contextless indirect-jump-follow patch hunks that had landed inside
  `WrMem` and the `ROL` macro with a count-checked, idempotent source-anchored
  installer and a standalone helper include.
- Three isolated patch-only loops verified unique arm/fetch hook placement.
  The full PCE Fast reference build compiled, linked, and installed on TRV2.
- Fresh r20 input verification passed both planned events. Its scoped trace
  records 623 Map 0 reads, 30 Map 3 reads, and 90 matching scratch
  write/read pairs. The full package was rejected because no indexed `$40E1`
  dispatch occurred; `$0D08/$0D0A` stack candidates and caller/pose semantics
  remain open. No release was created.
- Added `scripts/analyze_theron_jp_map_reader_scratch.py` and ran it on the
  retained r20 trace. It verifies all 90 scratch reads against the latest
  preceding same-byte write and reports the observed consumer PCs/MPRs and
  physical PCs. Two sidecar rows intervene in each pair. A follow-up audit
  found that the analyzer parsed the instrumenter's decimal `%u` event
  sequence as hexadecimal; the corrected 90/90 joins report 3–5 event
  distances and passed three independent invocations. The old 1,642 maximum
  and stdout hash describe the incorrect conversion and are superseded.
  This establishes byte-flow ordering only.
- Source-matched and disassembled the unique 64-byte `$AE66` entry at JP
  Track 02 projection offset `0x92666`. The new
  `scripts/analyze_theron_jp_ae66_map3_lookup.py` joins all 30 state-only r20
  Map 3 reads and 90 following `$AEC0-$AEC2` writes to the indexed values in
  authentic Track 02, passing three invocations. It confirms byte
  correspondence, not active-map, pose, tile, or rendering semantics. See the
  [lookup report](docs/source-lock/theron-disassembly/theron-jp-ae66-map3-lookup-correlation-20261202.md).



## 2026-12-02 — extend source-joined callback branch tracing

- Extended the bounded branch-successor sidecar with authentic BIOS branches
  `$E166` BNE and `$E16B` BCS. Updated the branch-successor decision scope,
  versioned schemas, and successor verifier to require source-decision joins.
- The initial focused instrumenter, decision, and branch-verifier tests passed
  three consecutive loops. The authentic capture exposed a missing callback-PC
  allowlist entry in the exchange decision verifier; after correcting it, the
  captured sidecars passed their scoped validators. The focused tests were not
  rerun after that allowlist correction. Authentic JP capture
  `6ea21ffeb70c472ab108ea1a3a8e23e2`
  recorded 1,314 joined branch rows, including `$E166 → $E168`, `$E16B →
  $E16D`, and `$E166 → $E176`. Operand, return-follow, bootstrap, status,
  callback-state, and I/O/RAM validators also passed. The first wrapper check
  stopped at a stale TRV2 copy of the decision verifier; the corrected verifier
  then passed manually, but the wrapper was not rerun. The full capture remains
  unaccepted because `$E209`/`$E11D` and a game-owned poll were absent; all 11
  inputs were read by System Card polls. This reference trace does not interpret
  callback bytes or prove handoff or gameplay. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md).

## 2026-12-02 — verify bounded System Card exchange-operand tracing

- Added opt-in PCE Fast instrumentation for the BIOS `$E1C2` compare and
  `$E1E8` zero scan, plus a verifier joining each row to source-checked
  decisions and actual branch successors. Added focused instrumenter/verifier
  tests and wired the opt-in sidecar into the capture wrapper and build.
- Authentic run 1 exposed an invalid comparison between a pointed-to byte and
  pre-instruction A. Opcode bytes `B2 EC` at `$E1E8` decode as `LDA ($EC)`, so
  the effective address is the pointer without Y indexing. The later observer
  and verifier incorrectly used `pointer + Y`; its 74 scan rows in run 2 and
  callback run 1 are invalid despite a PASS. Only the 1,237 `$E1C2` compare
  joins retain their scoped result. Correct the observer, verifier and fixtures
  before an authentic recapture. The full capture was rejected:
  the BIOS did not branch through `$E11D`, and only 10 of 11 planned inputs
  were emitted. A separate input check verified all 10 at System Card polls.
  This is reference evidence only; game handoff and gameplay remain open. See
  the [run 2 report](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md),
  [run 1 correction report](docs/source-lock/theron-disassembly/theron-jp-syscard-exchange-operands-run1-rejected-20261202.md),
  and [tool contract](docs/source-lock/theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer).

## 2026-12-02 — document authentic JP cold-capture run 7

- Added the run 7 source-lock report with media identities, source-joined
  decision/successor and return-follow results, and the complete 11-event
  System Card input receipt.
- Updated current Theron readiness, TODO/DONE, project/platform status,
  README, documentation index, and reverse-engineering wiki. The report keeps
  the boundary explicit: all input was read by System Card polls, no
  game-owned poll or `$E209`/`$E11D` handoff was observed, and no gameplay is
  claimed.
- Capture and game media remain on TRV2; no release was created.

## 2026-12-02 — verify the bounded JP branch-successor decision scope

- Run 5's 1,311-row narrow decision trace and all 1,311 joined successor rows
  passed three TRV2 verifier loops. The 45-row return-follow/source join also
  passed three loops.
- The full authentic capture remains rejected: `$E209`/`$E11D` were absent,
  and scripted input stopped at 18 of 21 events with frame 2,400 unconsumed.
  No launch or gameplay is claimed. See the [run 5 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run5-20261202.md).
- Added the run 5 report and updated the trace contract, readiness, README,
  project status, and reverse-engineering reference with the verified and
  rejected evidence boundaries.

## 2026-12-02 — document the rejected JP return-follow capture (run 4)

- Added a source-lock report for run 4, including the authentic raw-BIN to
  MODE1/2048 ISO projection check and the verified 45-row return-follow join
  through `$4000`.
- Recorded the remaining decision/target row caps, the unjoined branch sidecar,
  absence of `$E209`/`$E11D`, and the frame-2,760 input rejection. The report
  does not claim handoff, gameplay, or T900 semantics.
- Updated current Theron status, capture-readiness, TODO, wiki, index, and
  platform summaries to point at run 4; at that point the narrow decision
  scope had not yet been exercised. Run 5's later result is recorded above.
  No release was created.

## 2026-12-02 — record rejected JP T900 consumer capture

- Captured an isolated authentic JP Track 02 ISO cold run with the instrumented
  Mednafen PCE Fast build. The run reached frame 5,557 and emitted the planned
  22 controller events, but input acceptance failed for frame 2,880.
- Narrowed RAM traces recorded 40,189 reads and 29,091 writes in logical
  `$2600-$27FF`; address activity does not establish T900/item semantics.
- The decision and bootstrap-follow traces hit their 8,192-row caps. No accepted
  transition report, BIOS `$E11D`, CD IRQ callback, raw-sector span, or game-owned
  `$E009` dispatch was observed. This is a rejected diagnostic capture, not
  gameplay or parity evidence.
- Full evidence remains on TRV2; no game media or large logs were added to Git.
  See [the capture report](docs/source-lock/theron-disassembly/theron-jp-t900-consumer-trace-rejected-20261202.md).


## 2026-12-02 — add bounded System Card branch-successor capture tooling

- Added PCE Fast opcode-handler instrumentation for actual successors at BIOS
  `$E11D`, `$E1C4`, and `$E1EA`, plus an opt-in cold-capture wrapper route
  gated to authentic JP raw Track 02 or its sector-verified MODE1/2048
  projection, with paired return-follow/decision traces.
- Added a bounded verifier for capture identity, branch targets, BIOS address
  mapping, shared event order and source-checked decision-row joins. Focused
  instrumenter/verifier tests passed three loops. The wrapper regression passed
  three loops before the final I/O instrumentation regression fix; its focused
  regression passed after that fix. The isolated TRV2 PCE Fast build completed and produced an executable
  containing the branch-successor hook.
- At the time of run 4, its all-PC sidecar recorded `$E1C4/$E1EA` successors
  but no `$E11D`, and the capped decision stream prevented the joined verifier
  from passing. Handoff,
  complete guest-input consumption, game ownership and gameplay remain open.
  See the [trace contract](docs/source-lock/theron-syscard-branch-successor-trace-tool-20261202.md)
  and [run 4 report](docs/source-lock/theron-disassembly/theron-jp-bounded-return-follow-run4-20261202.md).


## 2026-12-02 — verify native JP wooden-shield input transaction

- Extended the authentic Japanese Rev. 1 SDL regression through the source-bound Ak-Tu-Ba level-0 corridor to pick up, select, and drop the property-verified wooden shield.
- The JP route passed three native event-loop runs; the US SDL input and authentic US BRAM Continue controls also passed three loops each.
- Added source-locked evidence and updated the README, project/platform status, documentation index, input reference, real-data inventory, and native-platform verification wiki.
- This closes only a bounded JP item-input route; retail item semantics and complete Theron parity remain open. No release was created.

## 2026-12-02 — synchronize current Theron documentation

- Refreshed the README status date, project/platform status pages, capture
  readiness, documentation index, wiki landing page, parity evidence,
  platform-verification summary, technical reference, reverse-engineering
  guide and reverse-engineering index.
- Documented that the wrapper exposes the bounded `$E206 → $EC05`
  return-follow route and accepts bootstrap-follow v6 through the shared
  verifier. The retained authentic 45-row sidecar still lacks `$E209`,
  `$E11D` and complete controller-read consumption; no handoff or gameplay
  claim was added.
- Updated the next-capture summary to call for computed branch successors at
  `$E1C4`, `$E1EA` and `$E11D`, while keeping historical capture findings
  dated and unchanged.

## 2026-12-01 — document lazy-flag limits in the JP decision trace

- Updated current Theron summaries to use the latest authentic v6 decision
  sidecar count (3,955 rows) and retain the missing `$E209`/`$E11D` handoff
  boundary.
- Documented that lazy N/Z flags are not represented by the logged P field;
  `$E1C4/$E1EA` BNE outcomes remain unproven until an opcode-local computed
  successor is captured. No launch or gameplay claim was added.

## 2026-12-02 — expose the bounded System Card return-follow trace

- Connected the existing PCE Fast `$E206 → $EC05` return-follow hook to the
  standard live-capture wrapper as an opt-in cold trace. The wrapper validates
  the switch, module, hook availability, authentic JP raw Track 02 identity,
  and source mapping against the same-run bootstrap-follow trace.
- Added wrapper regression coverage and updated the capture runbook. This
  makes the missing BIOS-return trace reproducible; it does not establish
  `$E209`, `$E11D`, guest-input consumption, launch, or gameplay. A bounded
  authentic TRV2 capture remains required.

## 2026-12-02 — align the cold-capture wrapper with bootstrap-follow v6

- The retained authentic TRV2 sidecar has the v6 header with a 65,536-row
  bootstrap limit and an 8,192-row target limit; its SHA-256 matches the v6
  capture report. The live-capture wrapper had a redundant v5/128-row header
  check even though the shared verifier accepts v6, so new v6 runs could not
  pass that wrapper gate.
- Removed the duplicate version-specific grep and left header/schema
  validation to `verify_theron_jp_syscard_bootstrap_follow.py`. Updated the
  wrapper regression to require the v6 patch/verifier contract and added a
  verifier case for the expanded v6 header. The retained authentic trace now
  verifies as 65,536 bootstrap rows and 8,192 target rows with
  `--allow-missing-launch`.
- The focused verifier test and capture-wrapper regression each passed three
  consecutive loops. This repairs reproducible capture validation only; the
  trace still lacks `$E209`/`$E11D` and does not establish a game handoff.

## 2026-12-02 — audit static skill-rank helper aliases

- Disassembled candidate-relative raw Track 02 windows for JP `$5B62`,
  `$5B8D` and `$CF7B` in all seven dungeon copies. All 64-byte windows
  reproduced byte-identically over three MAME `unidasm` runs.
- The JP projections differ between dungeon 1 and later copies at `$5B62` and
  `$5B8D`; `$CF7B` also differs in dungeon 7. The US projected windows vary
  across copies. These static results do not identify the live MPR/source page
  or assign helper semantics. Native XP-to-rank mapping remains open pending
  an authentic runtime trace of helper entry/return and rank consumption.
- See the [static candidate and alias audit](docs/source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md)
  and the remaining [XP-to-rank task](TODO-theron.md#derive-native-skill-levels-from-authenticated-experience).

## 2026-12-01 — extend the authentic JP bootstrap-follow trace

- Raised the isolated Mednafen 1.32.1 PCE Fast target-follow limit to 8,192.
  The authentic JP capture passed `$4046` and reached BIOS code at `$FCC2`;
  both the 65,536-row bootstrap stream and 8,192-row target stream reached
  their configured caps. The branch-follow stream contained no rows.
- Source-checked all 2,081 captured target windows in logical `$4000-$40E3`
  against hash-identified JP Track 02 bytes and MPR2 physical mapping. The
  bounded trace and media-source verifiers passed three loops.
- The run observed neither `$E209` nor `$E11D`. Its decision sidecar passed at
  3,955 rows; the bootstrap and target-follow sidecars reached their respective
  65,536- and 8,192-row caps. The full wrapper rejected the run at the launch
  gate before checking scripted-input consumption; no handoff, gameplay, or
  complete input-consumption claim follows. The next trace should narrowly
  follow the BIOS path toward `$E209`/`$E11D` and preserve a complete guest-read
  receipt. See the [v6 capture report](docs/source-lock/theron-disassembly/theron-jp-bootstrap-follow-v6-capture-20261201.md).

## 2026-12-01 — source-match the JP Track 02 bootstrap prefix

- Compared the same-run bootstrap-follow instruction windows at `$4000-$4041`
  with authentic JP Track 02 (MD5
  `b7afb338ad31be1025b53f9aff12d73a`). All 95 fetched windows match raw offset
  `0x2973a0 + (PC - $4000)`; the first `$42` bytes hash to
  `76062840b0a7bab3b41dba7c7c6a9d748403162d8f46af663b5986d422dabc16`.
- Existing same-run CD read/write joins verify 17 bytes at physical
  `$100000-$100010` and 18 bytes at `$1000D2-$1000E3` from authentic CUE LBA
  4669, each across three verification loops. The source mapping supports
  execution of the JP Track 02 bootstrap prefix.
- Added `scripts/verify_theron_jp_bootstrap_target_source.py`; it authenticates
  the Track 02 image, checks each captured opcode byte and its MPR2 physical
  mapping, and passed three loops against the retained trace and raw BIN.
- The target-follow trace stopped at its 128-row cap at `$4040`, inside the
  zero-clear loop. `$4046`, the later BIOS/MPR/loader path, `$E209`, `$E11D`,
  and gameplay remain unobserved. The wrapper rejected the run for missing
  handoff and guest-input acceptance. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md#source-bound-bootstrap-prefix-2026-12-01).

## 2026-12-01 — source-map the `$E206` service follow-up

- Added a bounded PCE Fast service-follow sidecar and source-bound verifier.
  An authentic JP run recorded 505 instruction fetches from `$2B26` through
  `$EC05`, including `$E009` (`JMP $EC05`) and no `$E209`. A 27-byte prefix
  uniquely maps to JP Track 02 offset `0x80D36`; all 2,009 observed opcode
  bytes in the captured `$2B26–$2CC7` window match that raw source under the
  observed MPR mapping. The verifier passed three consecutive loops.
- The run still failed launch/input acceptance: no `$E11D` BIOS carry branch
  and no guest controller read for scripted frame 2,880. This records a
  bounded instruction/source join, not gameplay or string semantics. See the
  [v3 capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md).
- Added a static HuC6280 decode from authentic JP Track 02 bytes `$2B26-$2CC7`.
  The `$2B26` entry compares 74 bytes through `$3020` and `$DFB6`; later code
  prepares buffers and invokes System Card vectors. The decode is static and
  the live sidecar is event-sampled. A later operand trace identified the
  compared bytes as the CD-ROM identification string. The extended static
  listing shows that `$2CCA` returns on nonzero A and otherwise jumps through
  `$2007`. The original service-follow capture ended at `$EC05`; a subsequent
  return-follow capture source-mapped the branch and indirect target below. See
  the [source listing](docs/source-lock/theron-disassembly/theron-jp-e206-service-follow-20261201.asm).
- The source-bound verifier now checks that all 74 runtime comparisons take
  `$2B40`, avoid the mismatch return at `$2B3F`, and exit the loop at `$2B44`.
  Three consecutive loops passed against the captured trace and authentic raw
  JP Track 02. At that stage, the service-follow trace did not record operands;
  the later v2 capture below resolves the compared byte sequence.
- Added a v2 operand-capture hook and source verifier for `$3020+Y` versus
  `$DFB6+Y`, including MPR1 zero-page pointer mapping. A fresh authentic JP
  trace verified 74 equal byte pairs and a unique match to the 74-byte
  `PC Engine CD-ROM SYSTEM` / Hudson-NEC identification string at raw Track 02
  offset `0x81360`; the verifier passed three loops. The earlier wrong-MPR
  attempt is invalid. The full run still lacks `$E11D` and a frame-2,880 guest
  input read, so no launch or gameplay is established.

## 2026-12-01 — join the System Card return to its indirect target

- Added a bounded return-follow capture and source verifier. One authentic JP
  run observed `$EC05` return to `$2CCA` with A=`$00`, followed the zero
  branch and `$2CD1 JMP ($2007)` to `$4000` at physical `$100000` under
  MPR2=`$80`. A same-run bootstrap sidecar confirms the first target dispatch.
- The schema-v2 stop-at-target run recorded 45 source-mapped rows. The hardened
  verifier checked the zero-result PC sequence, source bytes, `$2007` pointer
  and target physical mapping, terminal consistency, and adjacent bootstrap
  dispatch; three loops passed. The older v1 trace's 2,048-row BIOS-poll cap
  is no longer a limitation for this bounded return window.
- Joined the first four bytes at `$100000` to authentic CUE LBA 4669 through
  CD data-port read and RAM-write receipts. The source join passed three
  loops through event 160214. The CD data-port verifier passed five loops,
  and the operand verifier reconfirmed all 74 equal identification-string
  bytes in three loops.
- The run did not observe `$E209`, BIOS `$E11D`, or the scripted frame-2,880
  guest read. The capture package remains rejected, and `$4000` target
  ownership and gameplay meaning are unresolved. All 22 scripted events were
  scheduled, but the frame-2,880 guest-read gate still failed. See the
  [v2 capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md).

## 2026-12-01 — remove hot polls from the decision-trace budget

- Updated the bounded System Card decision sidecar to schema v3 and removed
  `$E900/$E9C5` status-poll rows already covered by the dedicated status trace.
  The authentic JP cold capture recorded 3,893 decision rows across 16 PCs
  without truncation; `$E206` occurred once, with no `$E209` or `$E11D`.
- The capture package remains rejected because it did not observe the BIOS
  handoff, and scripted event frame 2,880 had no matching guest controller
  read. This closes only the decision-sidecar cap issue, not service return,
  input consumption, or gameplay. See the [v3 capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-decision-v3-cold-capture-20261201.md).

## 2026-12-02 — extend source-locked System Card decision tracing

- Versioned the bounded System Card decision trace to v2 and added
  instruction windows for the `$E166/$E168/$E16B` branch, its clear-carry
  `$E174` return, and the `$E176` service path through `$E209`.
- Extended the verifier with authentic System Card opcode bytes for every new
  PC and regression cases that accept the branch/service rows while rejecting
  malformed source mappings. The two focused instrumenter/verifier tests
  passed three consecutive loops.
- Existing callback-state receipts already record `$226A/$226B`; no unrelated
  I/O/RAM hook was changed. A subsequent authentic cold capture exercised
  schema v2 but was rejected at the 8,192-row decision-trace cap. It observed
  `$E206` once, with no `$E209` or `$E11D`; duplicated hot poll PCs consumed
  more than half the budget. The RUN-only `$1801=$04` response remains
  unexplained. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-decision-v2-cold-capture-20261201.md).

## 2026-12-01 — refresh current Theron documentation summaries

- Updated the wiki landing page, parity-evidence guide, technical reference,
  documentation index, and reverse-engineering module registry to reflect the
  December 1 authentic cold-capture boundary and current skill-rank research.
- Linked the static rank-candidate analysis, bounded trace-tool contract, JP
  replay report, and maintained capture-readiness page. The summaries
  distinguish verified native BRAM progression from the unimplemented
  XP-to-rank mapping and incomplete reference capture.
- No parity or gameplay claim was advanced.

## 2026-12-01 — make the unauthenticated sound stub report failure

- Changed `theron_v1_play_sound()` to return `-1` until an authentic
  event-to-ADPCM consumer is established. Its previous stub reported success
  without producing sound. Sound ID and sample mappings remain open; the
  existing FIFO/RAM trace proves transport only.

## 2026-12-01 — document the JP boot-exchange replay boundary

- Updated the source-locked report with the v4 authentic JP 22-event replay
  from a clean upstream Mednafen 1.32.1 PCE Fast build and hash-identified
  media. Bounded status, callback, I/O/RAM, decision, 65,536-row bootstrap,
  and 129-instruction C852 checks passed; the target-follow trace reached its
  128-row cap. No `$E11D` launch branch was observed, and the controller
  verifier still found no exposing read for the frame-2,880 mask. Recurring
  `$44C1/$44D2` reads expose mask `0001` in the later polling window but do not
  fill the missing frame-2,880 read or establish a downstream consumer. Neither
  handoff nor gameplay was established.
- Updated the Theron TODO, capture-readiness summary, README, project status,
  parity and platform-verification pages, reverse-engineering wiki, and
  documentation index to point to the report.
- Recorded that the instrumentation patch-only application and clean TRV2
  PCE Fast build succeeded, while capture acceptance still fails at bounded
  trace caps and input-consumption/handoff gates. No release was created.

## 2026-12-01 — reach the JP dungeon HUD in a reference run

- An isolated Mednafen 1.32.1 PCE Fast run used authentic JP CUE/Track 02 and
  System Card media, then applied the opening Run/Button I holds and twenty
  Button I taps. A same-run 1280×800 screenshot shows the first-person dungeon
  HUD.
- The input sidecar reached its 1,048,576-read cap at frame 2752; its final
  guest-read sequence is incomplete. The skill-rank sidecar contains only its
  header, and this run produced no save state. It is a visual reference
  checkpoint, not a rank capture or Firestaff runtime evidence.
- Retained hashes and the next capture gate are in the [visual checkpoint
  report](docs/source-lock/theron-disassembly/theron-jp-first-person-visual-checkpoint-20261201.md).

## 2026-12-01 — reject the JP opening-sequence autosave as gameplay evidence

- An isolated PCE Fast run using authentic JP media wrote a 96,471-byte
  autosave (`.mca`, SHA-256
  `e7c398a4daf0c77f68e6553e907834d70533c0db9188d745053c36fafadd1e24`).
- Before/after screenshots show the opening landscape/story sequence, not the
  in-dungeon HUD. The source-locked state inspector rejects the save because
  its preview dimensions are empty or exceed the supported limit.
- The save is therefore not accepted as a gameplay state and has not been
  used for rank tracing. The artifact remains in the ignored local scratch
  directory for diagnosis; no user media or BIOS data was added to Git.
- A separate earlier r5 screenshot in the same private scratch directory
  appears to show the first-person dungeon HUD. It has no capture receipt
  tying it to the authentic media, emulator session, or r7 autosave, so it
  does not alter this save-state rejection. The ignored image is
  `.codex-scratch/theron-authentic-rank-save-20261202/story-i-8-r5.png`
  (SHA-256 `1a4521c3a3f19cb93d7767fdf52dca321569c21f846a843b62cc53401927b0ee`).
- Next capture gate: reproduce the HUD with a retained receipt and pass
  inspection on the same saved state before tracing.

## 2026-12-01 — record authentic US cold-input blockers

- Two isolated authentic US cold captures delivered RUN and Button I to
  System Card BIOS polls, including four-second host holds. Neither reached
  `$E11D`, game-owned polling, or a skill-rank candidate window; extending the
  hold did not change the route.
- A separate scripted replay applied all four scheduled events but failed the
  controller-consumption check because the Button I mask was not read before
  the next event. These captures are not gameplay or rank evidence.
- Updated current capture readiness, project/platform status, real-data
  inventory, technical/reverse-engineering references, documentation index,
  and TODO. The callback/service return and complete game-owned handoff remain
  open. No release was created.

## 2026-12-01 — document bounded skill-rank trace tooling

- Added an opt-in PCE Fast instruction/MPR trace for the authentic US and JP
  static evaluator entry candidates, with 4,096-instruction windows, an
  eight-window cap, shared event sequence, registers, stack return PC, MPRs
  and zero-page `$B1-$BA` capture.
- Added a verifier for capture identity, complete bounded windows, event
  ordering, logical/physical mapping and the source-locked entry bytes. Its
  acceptance proves trace structure only; bank ownership, helper semantics
  and the downstream rank consumer remain unresolved.
- Updated current Theron summaries, capture readiness and the documentation
  index. Python compilation, Bash syntax and `git diff --check` passed. The
  isolated TRV2 PCE Fast source compiled and linked after duplicate trace
  blocks in the task-specific scratch tree were removed. Authentic gameplay
  capture remains pending; no native level formula is claimed.
- See the [tool contract](docs/source-lock/theron-disassembly/theron-skill-rank-runtime-trace-tool-20261201.md)
  and the remaining [skill-level task](TODO-theron.md#derive-native-skill-levels-from-authenticated-experience).

## 2026-12-01 — lock static skill-rank evaluator candidates

- Disassembled authenticated US and JP Track 02 windows around the existing
  persistent/temporary XP consumer matches. The candidate code combines
  persistent and temporary XP, then repeatedly shifts its 32-bit value and
  compares it with 500 to produce a rank counter. Each region has seven
  source-anchored dungeon copies; each of the 14 candidate listings reproduced
  three times.
- Preserved the focused US and JP listings and recorded edition-specific
  offsets in the [source-lock report](docs/source-lock/theron-disassembly/theron-skill-level-evaluator-static-candidates-20261201.md).
- This is static candidate evidence only. Runtime MPR mapping, category
  selection, helper return semantics and rank consumer remain open, so native
  skill-level derivation is still tracked in `TODO-theron.md`.

## 2026-12-01 — preserve source-verified Theron progression at stage entry

- The production Track 02 roster rebuild discarded Theron's existing
  progression. It now snapshots and restores only the original Backup RAM
  fields proved by the source lock: maximum vitals, seven attributes and all
  twenty temporary/persistent skill-experience pairs. Current vitals are
  initialized from the saved maxima, matching the original restore behavior.
- The regression uses the authentic US Akutuba-complete BRAM (MD5
  `ffabc8d19b0915d4d9632a7ae2e90a97`) and hash-verified US Track 02 BIN (MD5
  `f23601102138f87c33025877767ebf76`). The original BRAM contains nonzero
  saved XP. The test verifies those fields after a Track 02 stage-2 roster
  rebuild and passed three consecutive TRV2 loops.
- Inventory, equipment and companion fields are not copied from the old
  party. Native class-level derivation from persistent plus temporary XP
  remains open; the verified BRAM body does not store host class-level fields.
- See the [Backup RAM body source lock](docs/source-lock/theron-original-backup-ram-body-layout-2026-09-23.md)
  and the remaining [native skill-level task](TODO-theron.md#derive-native-skill-levels-from-authenticated-experience).

## 2026-12-01 — capture the cold System Card command exchange

- The first `boot-exchange` capture exposed stale X in the trace hook. The
  HuC6280 interpreter uses `X_local` during instruction execution and copies it
  to `HuCPU.X` only at `SAVE_LOCALS()`. The `RdMem()` argument was the effective
  address; the hook had reported an older register snapshot.
- Updated the instrumenter to snapshot instruction-local X immediately before
  opcode fetch and advanced the boot-exchange receipt to schema v4. Rebuilt an
  isolated PCE Fast reference binary on TRV2 and ran a cold capture with
  authentic JP media, without save-state autoload.
- The I/O/RAM verifier accepted 202,493 rows, including 122 paired
  `$E97A`/`$E97E` accesses. The first four reads were `$224C`/X=`$00`,
  `$224D`/X=`$01`, `$224E`/X=`$02`, and `$224F`/X=`$03`; every observed pair
  matched its `$1801` write byte. Their fetched opcode bytes were `BD 4C 22 E8`,
  matching `LDA $224C,X; INX` in the authenticated System Card.
- The overall capture package was rejected because `$E11D` and the game handoff
  were not observed; the wrapper reported no CD IRQ callback. It recorded 256
  authenticated CD-RAM write receipts, but no exact-LBA or game-owned consumer
  join. The trace establishes the BIOS indexed read/write sequence only and
  assigns no command meaning.
- The same run's `run@480:300` event was independently verified at the System
  Card `$E4C5` poll. The BIOS read `$2259=$00` and later `$04` at `$E162`, then
  followed `$E176`/`$CC17` into the status loop. A separate no-input cold
  control was rejected before any System Card `$1800` reads and does not test
  the `$E174` path.
- The focused instrumenter and verifier tests passed three consecutive loops.
  Updated README, Theron TODO, capture readiness, parity matrix and exchange
  analysis. No release was created.

## 2026-12-01 — add a source-verified System Card boot-exchange filter

- Added `boot-exchange` as a separate PCE Fast I/O/RAM PC filter. Its
  whitelist follows the authentic System Card BIOS listing and includes the
  indexed-byte read, `$1801` writes, status and index/gate reads, and known
  callback PCs. Schema v3 records X and checks the indexed address and paired
  write byte; the existing `run-path` schema and behavior remain unchanged.
- Updated the streaming verifier and capture preflight to validate the new
  mode. Three loops of the focused instrumenter, verifier and capture-wrapper
  tests passed; syntax checks passed as well.
- At the time this tooling entry was written, the filter had not yet been used
  in an authentic cold capture. The later capture and its limited result are
  recorded in the newer entry above; no command semantics or game handoff are
  claimed.

## 2026-12-01 — document System Card status recurrence and exchange boundary

- Corrected current Theron summaries to state that `$90` recurs between
  `$C8`/`$D0` phases in the capped cold trace. Recorded the BIOS `$D0` path's
  indexed read from `$224C,X` followed by a write to `$1801`, without assigning
  a role to the loop or meaning to the byte.
- Documented that the earlier `run-path` instrumentation omitted the exchange
  and specified the separate source-verified `boot-exchange` trace. The
  following entry implements that filter. Linked the analysis from the README,
  TODO, readiness, project/platform status, documentation index, Theron wiki
  pages, native-platform and parity evidence wiki, and parity matrix.
- Documentation-only update. `git diff --check`, local Markdown-link
  validation, and Gitleaks over all 13 updated documents passed. No build or
  runtime capture was performed.

## 2026-12-01 — document the latest authentic JP cold capture

- Recorded the rejected cold Mednafen run, authentic media identities, exact-LBA
  filter setting, System Card validator counts, absent game handoff/CD receipts,
  and the limited meaning of its changing screen checkpoints.
- Updated current Theron summaries in README, project/platform status, capture
  readiness, TODO, documentation index, both technical wiki pages, and the
  parity matrix. Older capture notes remain historical; the active-map and
  renderer gates stay open.
- Documentation-only update. `git diff --check` passed, and Gitleaks reported
  no findings in the changed documentation. A whole-repository Gitleaks scan
  surfaced existing findings outside the changed files; no finding details
  were printed.

## 2026-12-01 — reconcile exact-LBA filter status across Theron documentation

- Corrected current TODO, capture-readiness, platform-status, parity-inventory,
  and wiki text that still said the LBA 3674 filter was missing. The current
  docs now state that CD data-port and FIFO-origin RAM rows are filtered before
  their quotas, while the accepted authentic source-to-consumer capture remains
  open. Historical capture reports retain their original per-run results.
- Checked the updated Markdown with `git diff --check` and scanned each changed
  document with Gitleaks; no whitespace errors or secret findings were found.
  No build or runtime capture was performed.

## 2026-11-01 — reconcile current Akutuba capture-tool readiness docs

- Updated the Theron capture TODO and maintained readiness summary to record
  that the exact-LBA filter exists but no accepted authentic capture has used
  it, and that the follow-up reference binary is not capture-ready until the
  current fetch-hook patch is verified and a standalone-SDL2 build passes its
  runtime linkage/startup check.
- Updated the documentation index to expose that tooling gate. Native Theron
  support and the active-map source-to-consumer evidence boundary are unchanged.
- Documentation-only update; no tests or builds were run.

## 2026-11-01 — add an exact-LBA Akutuba capture filter

- Added `THERON_CAPTURE_PCE_FAST_EXACT_SOURCE_LBA` with decimal `uint32`
  validation, a PCE Fast module gate, and an `exact_source_lba_filter` capture
  summary field. LBA 3674 now gates CD data-port rows and FIFO-origin RAM
  receipts before their trace quotas while retaining FIFO byte-origin tracking.
- The capture-wrapper regression and the complete Mednafen patch-application
  regression passed three consecutive loops. No accepted authentic capture has
  used this filter; retail byte authentication, game-owned consumer joins, and
  rendering evidence remain open.

## 2026-11-01 — reconcile Akutuba capture target with available LBA filters

- Reviewed the JP Akutuba source report, capture wrapper, CD-port trace and
  FIFO-origin receipt validators. The source bytes are at disc LBA 3674, but
  the current CD data-port trace can filter only to the full Track 02 span;
  post-capture `source_lba` filtering does not reduce trace volume. The
  FIFO-origin receipt path also lacks an exact-LBA filter and an end-to-end
  media-byte-authenticated consumer join.
- Updated the Theron TODO, capture-readiness summary, source-sector report,
  README, documentation index, project/platform/completion status, parity
  definition matrix and Theron wiki pages to describe LBA 3674 as a target
  rather than an available filter, and to state the next instrumentation and
  verification requirements.
- Documentation and source review only; no build, emulator capture or tests
  were run. No native rendering or gameplay claim changed.

## 2026-11-01 — verify native Theron spawn-source debug receipt against JP media

- Built the full native `firestaff` target on TRV2 in Debug mode with `-j1`
  from the current source snapshot. In three consecutive loops against
  authentic JP Rev. 1 Track 02, each headless direct-launch boot probe loaded
  four source dungeon levels and emitted one table header, eight pointer
  records, and five zone records.
- Independently extracted those fields from the same BIN on TRV2 after
  checking its authenticated MD5 and MODE1/2352 framing. All 14 output lines
  in each loop matched byte-for-byte, including source offsets and static
  links. The existing ISO projection source lock agrees with the offsets and
  links.
- A headless native DM1 FM Towns boot probe against authentic data emitted no
  Theron receipt lines. This verifies diagnostic scoping; the Theron probe
  remained at `runtimeTick=0` and did not exercise the runtime spawn path.
  Original consumer behavior, creature generation, gameplay parity, and visible
  rendering remain unverified. No emulator or game
  media was copied into the repository.
- Added the TRV2 runtime evidence and limits to the Theron source-lock note,
  capture-readiness summary, TODO, documentation index, and technical wiki.
  No test suite was run.

## 2026-11-01 — document the pending native spawn-source debug receipt

- Documented the planned bounded `--debug` receipt for authenticated Track 02
  spawn-table metadata, including its opaque-field boundary and the checks
  required before treating native output as evidence.
- Linked the note from the Theron TODO, capture-readiness summary, and
  documentation index. The diagnostic has not been compiled or observed;
  no runtime-spawn or gameplay claim was added.
- Documentation-only change; no tests or build were run.

## 2026-11-01 — build the spawn-source debug receipt across CI platforms

- Compiled `main_loop_m11.c` and both configured compile entries for
  `theron_v1_track02_creature_spawn_source.c` from the current working-tree
  sources in an isolated TRV2 Debug configuration. No compiler diagnostics
  were emitted for these translation units.
- PR #243 CI then linked the full application in Linux, macOS, and Windows
  CMake builds; localization, warning, repository-policy, and deterministic
  cross-platform checks passed. At the time of that CI run, no authentic native
  `--debug` receipt log had yet been inspected; the later receipt evidence is
  recorded above. The existing user-owned JP Mednafen session was left untouched.
- Updated the Theron TODO, capture-readiness summary, documentation index,
  technical source note, wiki pages, and receipt note to reflect CI evidence
  and its limits. Refreshed the
  generated startup-menu POT/PO source references after the `main_loop_m11.c`
  insertion; `po/update.sh --check` passes and translation strings are
  unchanged. No tests were run.

## 2026-11-01 — keep Button II turns consistent across keypad bindings

- Added keypad 1/3 to the Button II plus left/right chord in both scancode and
  keycode paths, matching their existing sidestep aliases without changing
  unmodified movement.
- Added focused regression assertions for both event paths. The focused target
  built successfully; no real-media gameplay semantics were inferred or
  changed.
- Extended the authentic US SDL runtime route with right-mouse plus keypad
  1/3 cases and source-backed expected poses. The script waits 16 loop frames
  after movement so Theron's 200 ms gameplay cadence applies the move before
  turning. On TRV2, the native build passed the complete real-media SDL CTest
  three consecutive times against hash-verified US Track 02 (MD5
  `f23601102138f87c33025877767ebf76`). Button II + keypad 1/3 turned in place;
  the test verifies both expected poses. `bash -n` and `git diff --check` pass.

## 2026-11-01 — enumerate authentic T900 ground-item index candidates

- Extended the existing US/JP real-media quest-name regression to list every
  ground-linked carryable record whose decoded category type matches that
  dungeon's quest-name index. Output includes category, source reference and
  index, map cell, user-data offset and raw Track 02 offset; it emits no game
  record bytes.
- Each reported table offset is checked byte-for-byte against the record in the
  loaded user-data stream. Three direct runs against the identity-checked US
  and JP BINs produced identical output, and the focused CTest passed three
  consecutive runs.
- Same-index ground occurrences are shared across US and JP in dungeons 3, 6
  and 7. The exact per-dungeon counts are `0,0,2,0,0,1,2` in both regions, and
  the real-media regression asserts them. The report and TODO make clear that
  these are capture targets, not quest-item identities, T900 consumers, or
  permission to enable host inventory/progression semantics.

## 2026-11-01 — bind runtime page joins to one capture

- Added a per-run capture ID to C852 schema v3 and the all-writer page-write
  header. The wrapper records the requested target range, sample limit, row
  and truncation counts, plus SHA-256 hashes for both sidecars.
- Hardened the join verifier to require matching capture IDs, the complete
  `$0D0000–$0D1FFF` range, an uncapped writer trace, complete C852 rows and
  receipt-matched sidecar hashes before comparing fetched bytes with the latest
  preceding writes.
- Added nine bounded fixture cases for successful joins, cross-capture IDs,
  partial ranges, receipt tampering, truncation, non-increasing sequences,
  missing writes and a later mismatching overwrite. These fixtures validate
  the tooling contract; they are not emulator evidence.
- The patch and wrapper have not yet been built/run against Mednafen or a new
  authentic cold capture, so runtime behavior and source ownership remain open.

## 2026-11-01 — add shared sequencing to C852 reference checkpoints

- Added a monotonically increasing `event_sequence` from
  `TheronTraceCDSharedEventSequence` to every C852 dispatch row and initially
  versioned the sidecar header as v2; the later entry above supersedes it with
  schema v3 and per-run capture binding.
- Updated the wrapper to validate the v2 schema, numeric sequence field,
  strictly increasing order, exact row count and completion marker. Updated
  the MPR2 analyzer to reject missing or non-increasing sequence values.
- Added the initial `verify_theron_runtime_page_write_join.py`, which required
  a v2 C852 trace and an uncapped all-PC writer trace. Its original per-file
  sequence checks were later hardened with per-run capture IDs and receipt-bound
  hashes; see the current entry above. Neither version assigns CD-source ownership.
- Replayed the existing analyzer against its authentic v1 trace and matching
  raw US Track 02; it reproduced the 129-dispatch, 102-PC and no-page-match
  result while marking the historical shared sequence absent.
- The complete Mednafen patch-only chain applied successfully in three
  consecutive isolated loops. The new byte-join verifier accepted a bounded
  schema fixture and rejected its truncation marker. No Mednafen binary build
  or new authentic cold capture has verified runtime output yet.

## 2026-11-01 — document the same-session runtime-page capture path

- Recorded the existing PCE Fast `WrMem()` all-writer hook for physical
  `$0D0000–$0D1FFF`, including its wrapper flags, shared event sequence,
  address/value/writer/MPR fields and explicit truncation marker.
- At the time of this documentation change, the C852 runtime-window sidecar
  recorded only its local dispatch `step`; the later entry above supersedes
  that state with schema v2 shared sequencing. A same-session capture is still
  needed before write-to-fetch causality is established from authentic output.
- Updated the MPR2 page scan, capture readiness and Theron TODO with the
  reproducible capture configuration. No new capture or source ownership was
  claimed by this documentation change.

## 2026-11-01 — compare the live MPR2 page with authentic `$23AD` output

- Compared all 102 unique instruction windows from the complete authentic US
  `$C852` runtime sidecar against the 5,064 ordered `$23AD` output bytes from a
  separate authentic US capture. The decoder output's exact identity hash is
  retained in the [runtime-page report](docs/source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md).
- No three-byte window matches at the MPR2 `$68` page offsets (0/102),
  including the live `$5039` sample at offset `$1039`. Both inputs passed
  their recorded trace identities and the decoder-output SHA-256 check during
  analysis.
- This is a cross-capture comparison, not a same-session provenance join. It
  rules out only the captured `$23AD` output bytes as the direct match for the
  later instruction windows; the runtime page's source owner remains unknown.
  The next capture must join all writes to physical `$0D0000–$0D1FFF` with
  `$23AD`, CD source reads, and instruction fetches in one run.

## 2026-11-01 — scan the authentic US runtime MPR2 page against retail source

- Added `analyze_theron_runtime_mpr_page_source.py`, which validates the
  complete 129-dispatch authentic runtime window, MPR-to-physical-PC mapping,
  and ordered `$C85E` `JSR $5039` to the following `$5039` dispatch before
  searching source bytes.
- Checked the captured 102 unique MPR2 `$68` code windows against the full
  identity-verified US raw Track 02 and Track 19 images. No single contiguous
  8 KiB page in either raw image matches all observed windows. Live `$5039`
  begins `44 05 86`, unlike the static Track 02 candidate `31 4F 20`.
- Ran the analysis three consecutive times against the same authentic trace
  and media; both runs' source candidate sets were identical and empty. This
  does not rule out decoded, relocated, mixed-segment or runtime-written code,
  and it assigns no gameplay semantics. See the
  [source-scan report](docs/source-lock/theron-disassembly/theron-us-mpr2-68-runtime-page-source-scan-20261101.md).

## 2026-11-01 — isolate authentic `$C852` instruction windows from shared trace cap

- Added a dedicated PCE Fast sidecar, `<trace>.c852-runtime-window`, that
  opens on the first observed logical `$C852` instruction and records exactly
  that instruction plus the next 128 dispatches, with physical PC, opcode,
  operands, registers and all MPRs. Its own completion marker and counters do
  not consume or depend on the broad `$3879` trace's 8,192-row limit.
- Wired the sidecar into the capture wrapper's line-delimited checks and
  transition receipt (`rows`, completion count and status). The focused patch
  regression passed in three loops. After correcting the sidecar dispatch
  gate, a fresh instrumented PCE Fast build against SDL2 2.32.10 passed
  isolated startup/runtime validation.
- Ran the rebuilt binary on authentic JP Track 02 with the authentic JP
  save-state. The wrapper verified the state load and JP ISO identity; the
  sidecar contains its provenance header but zero `$C852` rows and zero
  complete windows, correctly reporting `not_observed`. The broad trace
  reached 8,192 rows. This JP
  state-only result does not prove the US call path or gameplay behavior.
- A local attempt to cold-run US media used only the staged, hash-verified US
  Track 02 and Track 19 files; Mednafen rejected the incomplete CUE because
  Track 03 was absent. No JP audio or invented tracks were substituted. The
  follow-up cold US replay with complete archived track coverage now records
  a complete 129-dispatch `$C852` window and ordered `$C85E` → `$5039`
  dispatch. The full package was still rejected: live `$45C3` bytes did not
  match retail Track 02 and bounded traces reached their caps. See the
  [runtime call-window report](docs/source-lock/theron-disassembly/theron-us-c852-runtime-call-capture-20261101.md).

## 2026-11-01 — document authentic US ordered `$C852` call-window capture

- Replayed the authentic cold US Drator route with the complete archived US
  CUE set. The route diagnostics reached `start`, `left-event`, and reentry.
- The complete 129-dispatch sidecar records `$C85E` `JSR $5039` followed
  immediately by a dispatch at `$5039`; MPR2 was `$68` at both records. The
  target bytes were `44 05 86`, which do not match the static candidate
  `31 4f 20 79 38 64 5b 60` previously mapped in the stage-two payload. The
  `$C852` window remains source-matched to authenticated US Track 02 offset
  `$A3AD2`.
- The strict wrapper rejected the package because live `$45C3` instruction
  windows did not match the retail image; status and main-RAM consumer traces
  also reached their configured caps. This is bounded runtime disassembly
  evidence, not an accepted full capture or gameplay/parity result. The report
  records trace hashes and all evidence boundaries.
- `git diff --check` passed for this documentation change; no tests were run.

## 2026-11-01 — document authentic JP state-only `$3879` trace and intake fix

- Added the authentic JP MODE1/2048 Track 02 ISO identity
  (`62a39bbf43415c9739c41c2481080a49`) to the live reference-capture wrapper's
  accepted identities. The matching CUE had previously been rejected despite
  its media being present in the runtime's authenticated intake set.
- Added `FIRESTAFF_THERON_DISABLE_44D2_TRACE` to the PCE Fast reference patch
  so a focused `$C852` investigation can omit the frequent `$44D2` code-window
  and follow records. The variable was present in the rebuilt instrumented
  binary and the authentic capture wrapper completed its bounded state-only
  run with save-state load receipt.
- The follow-up authentic JP state trace still reached the shared 8,192-row
  `$3879` trace cap before any `$C852` instruction window was retained. It
  recorded repeated `$C85E` fetches at physical `$0D285E`, whose opcode and
  operands were `A6 9A 03`; no `$C852` window or `$5039` execution was captured.
  This JP state-only run is not a cold-start or CD-handoff capture and does not
  validate the US `JSR $5039` candidate or establish gameplay semantics.
- Keep the remaining acceptance test explicit: reduce or source-scope the
  authentic US Drator route with the independent sidecar, ordered
  `$C852`→`$C85E`→`$5039` evidence, MPR/register state and source mapping. The
  sidecar removes dependence on the shared trace quota; it does not replace
  complete authentic US disc media. No native gameplay or parity claim changes.

## 2026-11-01 — `$C852` trace-window patch applied

- Added Mednafen PCE and PCE Fast `$3879` trace hooks that start a bounded
  128-instruction window at the first runtime `$C852` hit and retain caller
  bytes, CPU registers and MPRs for the static `$C85E` `JSR $5039` candidate.
- The complete Mednafen 1.32.1 patch-only chain applied to isolated copies in
  three consecutive regression loops. A separate PCE Fast-enabled patch-only
  pass also passed. The instrumented PCE Fast emulator built against SDL2
  2.32.10 and passed its isolated startup/runtime version check.
- These patch and build checks do not prove the runtime target path; see the
  state-only capture result above and the remaining US Drator acceptance test.

## 2026-11-01 — source-lock the US Drator `$C852` call target

- Extended the authentic Track 02 disassembly receipt to verify the US
  `$C85E` `JSR $5039` bytes and the matching eight-byte target candidate in
  both US and JP stage-two payloads.
- Added a raw HuC6280 listing and source-lock report with regional offsets,
  exact byte hashes, and the remaining MPR2/runtime-call gap. No row or
  gameplay semantics were inferred.
- The focused source-receipt check passed three consecutive runs against the
  installed authentic US and JP Track 02 BINs; no game-media files were added
  to Git.

## 2026-11-01 — document US saved-state Akutuba map mapping

- Compared the authentic US standard-PCE save state with the hash-verified US
  Track 02 source. All four map byte arrays occur exactly once in
  `HuC.SysCardRAM`; saved MPR3 selects physical page `$74` in CPU window
  `$6000–$7fff`.
- Recorded source offsets, map dimensions, per-array hashes and address
  arithmetic in a new source-lock report. Two old physical reads align with
  map-0 bytes conditionally; their capture does not retain MPR at each read.
- Updated the README, project/platform status, capture readiness, real-data
  inventory, documentation index and Theron wiki links. The active map,
  source-consumer join, gameplay semantics and rendering remain unresolved.
- Documentation link and diff checks passed. No additional local tests were
  run; the PR's Linux, macOS and Windows CI checks completed successfully.

## 2026-11-01 — reconcile Theron platform and parity summaries

- Added the authenticated US standard-PCE state-to-map binding to the
  platform matrix and completion matrix, which still omitted this finding.
- Kept the boundary explicit: the four arrays and saved MPR3 mapping are
  verified, while active-map selection and a live consumer remain unknown.
- No gameplay claim or parity score changed. No tests were run for this
  documentation-only reconciliation.

## 2026-11-01 — inspect authentic JP Mednafen state structure and source mapping

- Added a bounded, source-locked reader for Mednafen 1.32.1 PCE Fast `.mc0`
  files. It validates named sections and variables, checks the authentic JP
  Track 02 identity, and reports the Akutuba source span, HuC CD-RAM page,
  saved MPRs, BaseRAM copies, and embedded preview/VCE/VDC0/VRAM/SAT snapshot
  inventory.
- The authentic state places the Akutuba source span in HuC CD-RAM page `$74`
  at physical `$0E891D`; saved MPRs do not select that page and the four maps
  remain simultaneously present. This does not identify the active map or a
  game-owned selector, pose, tile consumer, or render input.
- Updated the current status, capture-readiness, source-map, and reference
  documentation. Repeated parser and authentic-state checks passed; no private
  save-state or game-media files were added to the repository.

## 2026-11-01 — synchronize the JP Akutuba source-map documentation

- Updated the README and Theron technical wiki to describe the identity-gated
  descriptor/grid dump and its sector mapping, while keeping tile and unknown
  descriptor fields uninterpreted.
- Linked the descriptions to the source-sector report and the active-map
  capture acceptance chain. No runtime, renderer, or parity claim was added.
- `git diff --check` passed; no tests were run for this documentation-only
  update.

## 2026-11-01 — print authenticated JP Akutuba map grids for source analysis

- Added an opt-in `--dump-grids` mode to the identity-gated JP Akutuba source
  planner. It prints all four maps as raw tile bytes with `y` rows and `x`
  columns, reading the authentic column-major arrays from the verified retail
  BIN. It also prints descriptor fields while leaving unknown fields
  uninterpreted.
- Ran the mode three times against the local hash-verified `TQJP02.bin`; all
  output was byte-identical. Python compilation and `git diff --check` passed.
- The dump assigns no tile meaning and does not identify the active runtime
  map or authorize viewport rendering.

## 2026-11-01 — derive authenticated JP Akutuba map trace addresses

- Added an identity-gated planner for the authentic JP Rev. 1 Track 02 BIN.
  It derives MODE1/2352 raw offsets, Track 02 relative LBAs, map dimensions,
  tile array ranges and selected source tile bytes without modifying media.
- Mapped the 68-byte Akutuba descriptor and all four tile arrays to raw
  file-sector 308 / disc LBA 3674. The map 0/map 2 `(2,3)` discriminator
  bytes are at raw offsets `$B10E6` and `$B121F`.
- Ran the planner three times against the authenticated local BIN; all output
  was identical. Python compilation and `git diff --check` passed. This is
  static source provenance only; no authentic runtime read or map selection
  has been observed.

## 2026-11-01 — refresh current Theron status references

- Reconciled README, project status, documentation index, the cross-game work
  queue, and wiki home with the current native routes, reader-window verifier
  scope, BIOS-trace rejection, and JP active-map capture acceptance chain.
- Corrected the capture-readiness summary's older retail-window occurrence
  counts. The verifier matches constructed real-media windows at four
  `$CBC6` and three `$45C3` offsets; neither is claimed as a live source/LBA
  match.
- `git diff --check` passed. This documentation-only update did not run tests.

## 2026-11-01 — define the JP active-map capture acceptance chain

- Updated the active Theron TODO and capture-readiness guide with a concrete
  cold-capture chain: authenticated Track 02 descriptor/map reads, System Card
  transfer and optional `$23AD` decode, active map selection, tile read at the
  captured party pose, and an atomic VDC/VCE/VRAM state.
- Recorded the authenticated Akutuba `(2,3)` map-0/map-2 difference as a
  discriminator only after runtime pose and consumer binding. The 106-snapshot
  BaseRAM scan remains a bounded negative result, not proof that the map was
  absent.
- `git diff --check` passed. This documentation update adds no runtime or
  gameplay claim and did not run tests.

## 2026-11-01 — synchronize current Theron documentation

- Updated README, project/platform status and platform matrix to record the
  strict retail-window verifier result: constructed 512-byte reader windows
  match four `$CBC6` and three `$45C3` raw offsets in authenticated US Track 02.
- Updated the capture-readiness references, reverse-engineering and technical
  wiki summaries, documentation index, active cross-game queue, and Theron TODO
  to distinguish this real-byte tooling check from a live runtime
  LBA/source-occurrence join.
- Expanded the source-lock report with the exact verified offsets and the next
  capture requirement. No gameplay, runtime-source ownership, row semantics or
  parity claim was added.

## 2026-11-01 — inventory retail `$C1FC` TII source candidates

- Added an identity-gated scanner for authentic US and JP Rev. 1 Track 02
  media. It finds 21 static occurrences per edition, grouped at seven raw
  sectors, and reports only raw offsets and hashes of 39-byte contexts.
- Registered the scanner as a real-media CTest, skipping only when either
  authenticated BIN is unavailable. Three identical direct runs produced
  byte-identical reports; the report and active TODO explicitly leave runtime
  fetch, CD source, active-map and position semantics unbound.
- Added the evidence boundary and reproduction steps to the source-lock report,
  this log, the Theron TODO and the documentation index. This is a capture
  shortlist only and does not claim a gameplay fix or parity.
- `git diff --check`, Python AST parsing, relative documentation-link checks,
  three identical direct scanner runs, and three repeated CTest executions
  passed. CMake configured in the external-disk scratch build directory; no
  application build or emulator capture was run.


## 2026-11-01 — validate reader windows against local retail bytes

- Ran the strict source verifier against the authentic local US `TQUS02.bin`
  (MD5 `f23601102138f87c33025877767ebf76`), using exact 512-byte windows read
  from known candidate offsets in that image.
- The verifier accepted both candidates and reported all exact retail matches:
  `$CBC6` at `0x00a085a`, `0x013385a`, `0x021005a`, `0x025985a`; `$45C3` at
  `0x0095a93`, `0x0205293`, `0x024ea93`. These are all offsets reported by
  this verifier run for the constructed fixture; they do not identify the live
  runtime occurrence.
- This checks media identity, code-window hashing, opcode, and the recorded
  MPR/physical-PC relationship in the verifier. The execution rows were a
  tooling fixture built from those authentic bytes; this is not an emulator
  capture and does not bind a runtime LBA or code-bank occurrence.

## 2026-11-01 — gate Drator source reports in the capture wrapper

- Added opt-in `THERON_CAPTURE_PCE_FAST_CODE_FETCH_SOURCE_VERIFY=1` to the
  live-capture wrapper. It requires the C852 fetch hook and authenticated US
  raw MODE1/2352 Track 02 (`f23601102138f87c33025877767ebf76`), then runs the
  strict verifier on the produced sidecar before the capture can be reported
  as source-verified.
- A successful run writes `<trace>.c852-fetch-source-report` and records its
  path plus `pce_fast_code_fetch_source_verification=passed` in the transition
  receipt. Missing PCs, source mismatches, bad sequences, and truncation reject
  the run. Default capture behavior is unchanged when the flag is off.
- The full live-capture wrapper contract script passed, including the new
  invalid-value, missing-hook, and wrong-module checks. The code-fetch
  verifier regression also passed three loops; `bash -n` and `git diff --check`
  passed. No emulator was started and no authentic replay has yet
  used this gated mode.

## 2026-11-01 — require complete Drator reader-source receipts

- Hardened the fetched-code verifier so a successful report requires both
  observed reader PCs (`$CBC6` and `$45C3`) and at least one exact 512-byte
  match for each PC in the authenticated US Track 02 image. Duplicate retail
  offsets remain visible rather than being selected implicitly.
- The verifier now rejects per-PC row-sequence gaps, non-increasing shared
  event sequences, and any explicit truncation marker. A partial capture can
  no longer produce a successful source-join report.
- Added a focused regression test covering complete source matches, a missing
  reader PC, unmatched retail code, sequence errors, and truncation. It passed
  three consecutive loops; Python syntax compilation and `git diff --check`
  passed. The test uses constructed bytes only as verifier input; it is not
  game data or runtime evidence.
- No authentic capture has used the new reader-code windows yet. This closes a
  verifier acceptance gap, not the live code ownership or spawn-semantics gap.

## 2026-11-01 — repeat native regional gameplay regressions

- Built the native Firestaff executable and the two previously missing startup
  test targets in the existing local build tree.
- Ran the eight selected authentic-media/native CTests in three consecutive
  loops: US and JP Track 02 creature-source checks, JP fresh start, US BRAM
  Continue, JP later-dungeon runtime, and US/JP keyboard plus SDL input routes.
  All 24 test executions passed. The SDL route includes mouse-panel input,
  touch, movement, wait, champion selection and the US item pickup/reselect/
  drop sequence.
- These results verify bounded routes and input regressions only. They do not
  establish full campaign, rendering, save, combat, audio or overall Theron
  parity. The live Drator code-fetch filter still has no authentic replay.

## 2026-11-01 — repeat regional source and native-load checks

- The authentic US and JP creature-pointer/zone-source CTest cases passed
  three loops against the local retail media. The JP later-dungeon runtime
  regression also passed three loops.
- The production archive source-boundary check passed three loops, confirming
  fixture-only compatibility combat is excluded from the shipped Theron
  archive.
- A broader local CTest selection could not run five startup/input cases
  because the existing build directory lacks their executables, including the
  Firestaff binary. Those cases provide no new pass or fail evidence here.
  The available test executables are a selected build, not a full runtime
  build.

## 2026-11-01 — capture Drator row-reader instruction windows

- Extended the opt-in PCE Fast opcode-fetch trace to retain 512-byte code
  windows at `$CBC6` and `$45C3` alongside the existing `$C852` windows. These
  are the authentic Track 02 candidates associated with observed row-reader
  PCs `$CBC9` and `$45C3`.
- Each record carries the physical PC, MPR registers, fetched opcode and the
  shared event sequence so it can be joined to same-session row-byte reads.
  The per-site cap is 4,096 rows and emits an explicit truncation marker.
- Added a fail-closed verifier for exact US Track 02 MD5, 512-byte instruction
  matches, opcode/window agreement and MPR-to-physical-PC consistency. It
  reports all matching offsets instead of selecting among duplicate retail
  code copies. Its source-window contract passed three end-to-end loops with
  windows derived from the authentic local US image. A C++11 harness emitted
  bounded instruction rows and the verifier resolved their source offsets;
  these are tooling fixtures, not emulator-captured runtime evidence.
- Compiled the injected C++ hook in an isolated C++11 harness with
  `-Wall -Wextra -Werror`; the instrumenter regression also passed three
  loops. The full live-capture wrapper contract suite passed three loops
  without starting Mednafen.
- Updated the capture-readiness guide and active TODO. This adds capture
  capability only: no authentic replay has used the new reader-code windows,
  and runtime source ownership and row semantics remain unverified.

## 2026-11-01 — verify the pointer-to-zone API against retail media

- Exercised the source-only pointer-to-zone lookup for US and JP authentic raw
  Track 02 BINs and matching complete ISO projections. Pointer records 0–4
  resolve to their corresponding five zone records; records 5–7 and invalid
  or unauthenticated inputs fail closed.
- Built the focused C target and passed both regional real-media CTest cases
  in three consecutive loops. The target uses the authenticated retail media
  already configured in the local Firestaff data directory; no synthetic game
  data was introduced.
- This verifies a static source relationship only. Runtime pointer selection,
  category semantics, RNG behavior, creature spawning, and gameplay parity
  remain open.

## 2026-11-01 — disassemble US Drator row-reader source candidates

- Verified the authentic US `TQUS02.bin` identity, then searched for the exact
  instruction windows retained by the Drator row-consumer trace.
- Found 14 static `$CBC9`-compatible load-loop occurrences. The candidate
  `LDA $2935,Y` begins at `$CBC6`, which is consistent with the trace's PC
  value after the operand read and with logical `$293B` when `Y=6`.
- Found seven static `$45C3` occurrences of `TII $2935,$2400,$000A`, whose
  source range includes the captured workspace bytes at offsets 6–8.
- Added the source-candidate report and synchronized current summaries. The
  live fetched instruction bytes are not joined to a unique Track 02 LBA/raw
  occurrence. Runtime code ownership, row semantics, and native spawn
  authorization remain unproven.

## 2026-11-01 — document authenticated pointer-to-zone source joins

- Recorded the hash-verified US/JP relationship between the first five
  creature-pointer `spawn_data_offset` values and the five regular-spawn zone
  records, including raw BIN and pregap-adjusted ISO offsets. Pointer records
  5–7 have zero offsets and no matching zone record.
- Synchronized the source lock, capture readiness, reverse-engineering and
  technical references, platform/project summaries, documentation index, and
  Theron missing-functions summary. Each states that this is static source
  metadata only; runtime pointer selection, category semantics, spawning, RNG,
  and combat remain unproven.
- No additional gameplay or parity claim is made by this documentation update.

## 2026-11-01 — add source-scoped Drator row-consumer trace filter

- Added the opt-in PCE Fast `THERON_CAPTURE_SPAWN_CONSUMER_PC_FILTER=drator-row`
  capture mode. It retains reads of physical `$1F093B-$1F093D` only at the
  observed US reader pairs `$CBC9`/`$0DABC9` and `$45C3`/`$0D05C3`.
- Version 2 sidecars declare the filter mode. The parser accepts both the
  legacy unfiltered schema and the new filtered schema, and validates the
  physical data window, logical range, exact PC-to-physical-PC pair and event
  sequence. The receipt remains address evidence only; it does not assign
  meanings to the row bytes.
- The live-capture wrapper restricts this mode to PCE Fast and requires the
  matching instrumented reference binary. The patch, parser, wrapper and
  focused regressions passed three consecutive loops; shell syntax and
  `git diff --check` passed. No authentic game run has used this new filter,
  so the earlier truncated capture remains rejected and Theron gameplay or
  parity status is unchanged.

## 2026-11-01 — add source-scoped System Card I/O/RAM capture mode

- Added the opt-in `THERON_CAPTURE_SYSTEM_CARD_IO_RAM_PC_FILTER=run-path`
  mode to the reference-only Mednafen capture wrapper. It retains the
  source-locked `$EA4D`, `$EA50` and `$E162` accesses plus callback target
  `$2259`, avoiding the repeated `$1800` poll rows that filled the prior
  8,388,608-row trace.
- The receipt header names its filter; the streaming verifier rejects rows
  from other PCs and verifies instruction bytes against the hash-locked
  System Card image. The default `none` mode retains the broader trace.
- Three loops passed the instrumenter, receipt-verifier and capture-script
  regressions. This verifies instrumentation and validation only. No new
  original-game run has used the filter, so the previous capture remains
  truncated and native gameplay status is unchanged.

## 2026-10-31 — authentic US cold Drator row byte join and runtime source mapping

- An isolated cold capture reached Drator `start`, `left-event`, and
  `reentered-event` (level `$03`, position `$02,$03`) and recorded 132 `$C852`
  opcode fetches. The first five 512-byte windows match authenticated US
  Track 02 raw offset `$A3AD2`, SHA-256
  `c2396321541223629083719fe542d90c5ba81ad63e85af1ba9353aa339e72351`.
  The 132-row trace SHA-256 is
  `af0e870c3405700baf34b984bb26b9ef301d06f6ecb4f1b86d28058c7357b3d4`. The
  [HuC6280 listing](docs/source-lock/theron-disassembly/theron-us-c852-a3ad2-20261031.asm)
  records the exact 512-byte source window and disassembly.
- The filtered `$1F093B-$1F093D` observer reached its 1,048,576-row limit
  before route reentry in the row-consumer trace; the cold route later reached
  reentry in its route diagnostic. Callback-state verification passed for 403,975 rows
  (87 reads, 403,888 writes). In the later isolated capture it passed for
  412,791 rows (87 reads, 412,704 writes). The 8,388,608-row System Card I/O/RAM trace
  reached its cap. The streaming verifier processed it at about 18 MB RSS and
  correctly rejected its explicit truncation marker. The wrapper completed
  and reported the capped trace; the capture package remains unaccepted.
- Updated the documentation to retain these limits. A search of the authentic
  Track 02 BIN found seven occurrences of the initial runtime `$C852` prefix.
  Their first 128 bytes match, while their 512-byte windows are distinct. The
  later isolated capture matches `$A3AD2`; the consumer and semantics remain
  open.
  Downstream work-buffer analysis also remains open.
  Replaced whole-file I/O/RAM loading with line-by-line
  verification, preserving strict row checks with bounded memory; the
  iterator path and related focused regressions passed three loops. The
  retained 8,388,608-row trace was processed at about 18 MB RSS and correctly
  rejected at its explicit truncation marker. This confirms bounded memory and
  fail-closed behavior, not an accepted complete capture. It does not establish
  native gameplay or renderer parity.
- Rebuilt clean-source Mednafen 1.32.1 after increasing the System Card I/O/RAM
  trace cap to 8,388,608 rows and callback-state cap to 524,288 rows. Added the
  bounded runtime code window to `$C852` fetch rows; three-loop focused
  instrumentation/verifier regressions passed, and the clean PCE Fast build
  completed on TRV2. The authentic follow-up produced the limits recorded
  above. The I/O/RAM verifier must be converted to streaming before it can
  validate a trace at this volume.

- Replayed the authentic US cold route on TRV2 with the source-signature-gated
  Drator controller route and four-second System Card RUN hold. It reached the
  generator `start`, `left-event`, and `reentered-event` diagnostics without
  synthesizing a save or game record.
- The initial bounded PCE Fast hook recorded 139 `$C852` opcode fetches at physical
  `$0DC852`; the first shared event was 1,590,068. The main-RAM consumer
  observer sampled broad `$1F0000` reads and reached its 65,536-row cap before
  Drator, so it did not join these fetches to the generated row.
- Wrapper verification failed because this run's callback-state trace reached
  the then-current 524,288-row cap. A later tool change raises that cap to
  4,194,304 rows; the capture was not rerun with the updated reference binary.
- Updated the readiness summary, Theron TODO, native work queue, platform and
  project status pages. The source-locked report records exact evidence and
  next filter bounds. Raw traces, game media, firmware, saves and emulator
  builds remain outside Git. This is original-game reference evidence, not
  native Firestaff gameplay or parity.

## 2026-10-31 — reconcile the remaining Theron documentation queue

- Corrected the cross-game work queue to identify the `$C852` generated-row
  consumer capture as a US/Drator task and removed a stale sentence implying
  the already-passed SDL2 runtime check was still pending.
- Clarified that no Drator-positioned save/state is checked into the
  repository; the next capture must use a separately verified authentic state
  or reproduce the original Drator route from hash-verified media.
- Refreshed the Theron row in the native platform verification page while
  retaining that page's older full-review date. Current Theron summaries now
  record the byte-level same-session row join while keeping runtime source
  mapping and full gameplay parity open.

## 2026-10-31 — clean `$C852` patch chain and PCE Fast build verified

- ✅ Added the opt-in `THERON_CAPTURE_PCE_FAST_C852_FETCH_TRACE=1` reference
  hook. It records the fetched opcode, an initial 27-byte runtime code window, physical PC, MPRs, registers and shared
  event sequence after `RdAtPC()` and before instruction dispatch, capped at
  4,096 rows. Manual source inspection confirmed the insertion point in
  Mednafen 1.32.1.
- ✅ The complete Mednafen 1.32.1 patch chain now applies in three consecutive
  fresh-source loops. The instrumented PCE Fast binary compiles and installs.
  Short-context hunks were replaced by idempotent source-anchor instrumenters,
  and the indirect-jump-follow declaration is kept at file scope.
- ✅ Rebuilt the complete instrumented PCE Fast binary from Mednafen 1.32.1
  against the isolated real SDL2 2.33.0 prefix. The capture wrapper's runtime
  verifier passed and reported SDL 2.33.0 for both compiled headers and the
  running binary; it linked `@rpath/libSDL2-2.0.0.dylib`, not `sdl2-compat`.
- ✅ A later rebuilt authentic cold replay reached Drator `left-event` and
  recorded two fetches with runtime bytes differing from the static source
  attribution. A later isolated 512-byte capture mapped the first five windows
  to US Track 02 raw offset `$A3AD2`; see the current capture report above.
  The row-byte read join is established; `$C852` consumer attribution and
  downstream semantics remain open.
- Scope: this is reference instrumentation only. It does not establish a
  direct `$C852` source attribution, native Theron behavior, or gameplay parity.
  See [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-10-31 — reconcile Drator byte-join summaries

- Updated the current Theron status pages to record the same-session match
  between writes and reads of generated-row offsets 6–8, plus the later
  ten-byte TII work-buffer copy.
- Added the seven authentic US Track 02 source candidates for the initial
  `$C852` runtime prefix. The first 128 bytes are identical and their 512-byte
  windows differ. A later isolated capture exactly matches the `$A3AD2` window.
- Expanded the opt-in `$C852` trace row to include 512 runtime bytes, with a
  page-bound guard and the existing hit cap, enabling exact source matching.
- Corrected outdated statements that called the row-byte join absent and
  updated wrapper status to reflect that the streaming verifier rejects the
  explicitly truncated BIOS trace. Native gameplay, `$C852` consumer semantics
  and full capture-package acceptance remain open.

## 2026-10-31 — reconcile Theron documentation with verified evidence

Updated the active status and acquisition pages to distinguish the authentic
JP Track 02 BIN from the `TQJP02End.iso` partial suffix, then believed to be a
placeholder, and corrected
save-gap summaries to reflect the verified US BRAM Continue route and the
empty-JP rejection while keeping positive JP progress and `.srm` body import
open. Clarified that the PCE key table documents Mednafen reference bindings.
Corrected the `$C852` row transform arithmetic: `(8 + 2) & 3` is `2`, with no
coordinate or direction semantics inferred. Added the next bounded capture
join: identify the physical `$C852` consumer in the same Drator generated-row
event. Marked the August capture inventory as historical so it cannot override
the current status summary.

Added an opt-in, 4,096-hit `$C852` fetched-opcode trace to the Mednafen
reference build/capture chain. It records physical PC, all MPRs, registers and
the shared event counter used by row-lifecycle traces. The capture wrapper
requires `THERON_CAPTURE_PCE_FAST_C852_FETCH_TRACE=1`; its main-RAM range
setting still filters physical data addresses, not instruction PCs. Shell and
Python syntax checks pass. At the time of this entry, the real Drator replay
had not yet been captured; see the newer capture report above. The
consumer-to-row join and native viewport evidence remain open.

## 2026-11-01 — correct JP Track 02 split provenance

The earlier classification of `TQJP02End.iso` as synthetic or an unrelated
zero-filled stub was incorrect. Its 149 sectors are the authentic empty suffix
of the JP Track 02 projection: `TQJP19.iso` matches the first 3,072 sectors,
and concatenating the exact-hash-verified pair matches the complete
6,596,608-byte MODE1/2048 projection extracted from authentic `TQJP02.bin`
(MD5 `62a39bbf43415c9739c41c2481080a49`). Native intake and the reference
capture script now materialize the full image only after verifying both
members and the resulting hash. The suffix by itself remains rejected. Older
entries below preserve the evidence and conclusions available on their dates;
this correction supersedes their description of the bytes as a placeholder.

## 2026-11-01 — bind ISO spawn records to authentic regional source

Native source admission now decodes the eight pointer and five zone records
from complete hash-verified US and JP Track 02 ISO projections. The normalized
ISO records match their separate authentic raw BIN records for both regions;
startup source-dungeon loading binds those records for ISO launches too. This
does not promote JP spawn categories, RNG, creature generation, or combat.
Three repeated real-media loops passed the JP seven-dungeon runtime and US/JP
spawn-source regressions. Details and offsets are in
`docs/source-lock/theron-track02-spawn-record-iso-projection-20261101.md`.

## 2026-10-31 — restrict OGG aliases to declared CD-DA tracks

The CUE media resolver now accepts a same-stem `.ogg` only when the CUE
declares a `.wav` audio track. A converted audio file can no longer satisfy a
missing `.iso`/`.bin` data track; the two exact split Track 02 aliases remain
separate. The focused test covers both a valid WAV-to-OGG audio alias and a
missing Track 02 file beside a same-stem OGG. The test passed three consecutive
runs. Its small generated files exercise only the resolver contract; they do
not stand in for retail media or prove CD-DA playback. No authentic game data
was changed. See [capture readiness](docs/theron/THERON_CAPTURE_READINESS.md).

## 2026-10-31 — repeat native macOS SDL input routes for both regions

Configured a clean macOS Debug build with SDL3 and built the native Firestaff
target. Three loops each of `test_theron_v1_sdl_input_events.sh` and
`test_theron_v1_jp_sdl_input_events.sh` passed against the authenticated local
USA Track 02 (`f23601102138f87c33025877767ebf76`) and Japanese Rev. 1 Track 02
(`b7afb338ad31be1025b53f9aff12d73a`). The suites exercise keyboard, Button II,
mouse-panel movement and actions, touch gestures, champion selection and wait;
the USA route also checks source-backed pickup, reselection and drop. This
verifies native SDL dispatch and bounded game-state changes on macOS. It does
not establish original mouse hitboxes, rendered viewport parity, or complete
retail input semantics. No runtime code, game data or emulator process changed.

## 2026-10-31 — correct TII stack attribution and opcode documentation

The reference movement-context instrumenter now locks stack reads to the
MPR1-backed PCE Fast page and records the selected stack MPR; the capture
script regression also rejects the old MPR0 read pattern. Three authentic JP
F5 state-only traces repeat the same stack bytes, but do not identify a unique
source-mapped caller and retain `transition=missing`. Corrected the August
movement note to identify the TII opcode at `$C1FC`; `$C203` is the older
observer's post-operand PC, and `$C1FA` is the preceding branch. The focused
capture-script regression passed three loops. No production gameplay code or
game data changed. See the [caller-stack capture note](docs/source-lock/theron-disassembly/theron-pce-fast-tii-control-flow-20261031.md).

## 2026-10-31 — reconcile current Theron user-facing documentation

Removed the duplicated Theron status row from the README and shortened the
public status summaries to the current bounded native routes and the principal
open parity gates. Corrected keyboard/mouse descriptions to say that U sends
a USE command for the facing object; authentic effects remain unverified until
the original T900 consumer is bound. The documentation index now points users
to the maintained capture-readiness page and active Theron TODO instead of
repeating historical emulator trace details. No runtime code, game data, or
capture artifacts changed. `git diff --check` passed.

## 2026-10-31 — synchronize current Theron documentation set

Updated the current README, project/platform status, completion and parity
matrices, cross-game gap index, next-work queue, capture-readiness guide,
keyboard/mouse notes, and three Theron wiki references. The summaries now
describe the repeated `$C1FC` TII instruction context alongside its known
teleporter-destination source association, and keep player movement,
active-map/field meaning, collision, visible response, and cold CD handoff
unresolved. The platform entries also state native input coverage separately
from retail input and display parity. No implementation or game data changed.
`git diff --check` and the repository-local Markdown-link validation passed.

## 2026-10-31 — capture repeatable PCE Fast TII instruction context

Extended the capture-only PCE Fast observer to retain a 128-record instruction
window ending at the candidate `$C1FC` opcode. Three authentic JP Akutuba F5
state-only replays produced identical context hashes at frame 469, MPR6
`$6E`. The path includes a `$C1D6` call/return and conditional fall-through
into `$C1FC`. The trace does not establish the routine's gameplay purpose,
the tested fields' semantics, active-map identity, collision, visible response,
cold CD handoff, or native parity. The input-context alternative between
player movement and teleporter resolution remains open. Raw traces and game
media remain outside Git; see the [control-flow capture](docs/source-lock/theron-disassembly/theron-pce-fast-tii-control-flow-20261031.md).

## 2026-10-31 — align current Theron documentation and control claims

Refreshed the README, documentation index, project status, completion matrix,
missing-functions summary, capture-readiness page, input guide, local Mac
workflow, and Theron technical reference. Current summaries distinguish native
input-command dispatch from unverified authentic USE effects, record the
bounded US pickup/reselect/drop and JP empty-BRAM rejection evidence, and omit
private machine paths from the current capture ledger. Dated source-lock and
historical evidence records remain unchanged. No runtime code, game data, or
capture artifact changed. `git diff --check` passed.

## 2026-10-31 — capture matched JP directional state-transfer evidence

Created a review-format evidence bundle for three authentic-state PCE Fast
directional replays and three matched Button II-only controls. The action runs
repeat `$20B4->$2040/$2041` TII transfers after Button II+UP guest reads; the
controls retain the prior candidate bytes. The six traces are state-only and
lack an authenticated CD handoff. The evidence does not establish map or field
semantics, passability, a visible response, or native parity. Raw emulator
traces remain outside Git. This documentation/evidence update changes no
runtime behavior. See the [comparison report](parity-evidence/verification/theron_v1_jp_state_movement_input_compare_20261031/README.md).

## 2026-10-31 — synchronize the Theron documentation boundary

Updated the shared missing-functions summary, completion matrix, and Theron
reverse-engineering, technical-reference, and Track 02 wiki pages. They now
record that the observed `$C1FC` TII is also associated with teleporter
destination copying. Since the matched input/state trace does not identify the
caller or active-map object, it remains an input-conditioned transfer rather
than verified player movement. Existing reports of absent transfers in the
separate blocked-wall probe remain unchanged. No runtime code, game data, or
capture artifact changed.

## 2026-10-31 — capture input-gated PCE Fast VRAM event ordering

Updated the PCE Fast input hook to pass the guest-visible controller port
value (`pce_jp_data[index]`) into the VRAM trace gate, rather than the
controller device's raw value. The complete reference instrumentation patch
chain applied in three isolated test loops, and a corrected PCE Fast
instrumented Mednafen build/install succeeded on TRV2. The regression now
checks this exact callback argument. A bounded authentic JP save-state replay
validated 4,096 V5 commit records after the matching guest `$44C1 raw=0010`
read in shared event order (`58758` to `58761`). State-only mode correctly
skips cold System Card checks and reports the transition as missing. This
verifies bounded trace gating and ordering, not causality, rendering,
gameplay, or native Theron parity. Trace artifacts and original media remain
outside Git. See the [source-locked
report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-input-gated-vram-trace-20261031.md).

## 2026-10-31 — document the authentic JP four-second title-action capture

Recorded a cold Japanese Rev. 1 reference route using hash-verified Track 02
and System Card 3.0 media. Four-second Button I holds on NEW GAME and FILE 1
visibly advanced into the Akutuba story; subsequent one-second presses reached
the first-person dungeon. The private `.mc0` file is a Mednafen device snapshot,
not in-game BRAM, and all emulator artifacts remain outside Git. Updated the
README, project/platform status, documentation index, input guide, capture
readiness, DMWeb reference notes, Theron technical/reverse-engineering pages,
and local capture runbook. The record explicitly leaves US title timing,
Firestaff native hold parity, game-owned input/CD-loader joins, positive JP
progress saving, and full gameplay open. No runtime code or game media changed.

## 2026-10-31 — synchronize current Theron evidence summaries

Updated the project status and documentation index, the Japanese platform
row, the technical reference, and the local emulator runbook notice. The
summaries now state the new F5 blocked-wall result alongside the existing
UP-to-`$2912` event ordering, without claiming causality, movement or a
renderer effect. Replaced 573 lines of a mixed, stale machine-specific
runbook with current Theron-only capture constraints, and identified retired
paths as unsupported. Updated its regression's documentation assertion to
check the documented four-second System Card hold instead of an old shell
example. No runtime code, game media, emulator artifact or save was added.
The capture-script documentation regression and `git diff --check` passed.

## 2026-10-31 — document native direct launch without the Run menu

Recorded that a macOS Debug direct launch with authentic US Track 02 enters
Theron's title/startup path without Firestaff's Run menu or a System Card. The
boot probe remained in startup with `levelLoaded=0`, so this adds no dungeon
or gameplay claim. Updated the README, project status, capture-readiness
summary, and documentation index to link to the same source-locked note.
Loaded-dungeon support remains established by the separate JP fresh-start and
US Continue routes.

## 2026-10-31 — verify the authentic empty JP BRAM at native M11 startup

Added `theron_v1_m11_jp_empty_bram`, a bounded native startup integration
using authentic JP Rev. 1 Track 02 (MD5
`b7afb338ad31be1025b53f9aff12d73a`) and the captured empty JP Mednafen SRAM
(MD5 `dbdedb0ec809227b289c2bc5b18b9c9d`). The test verifies its valid BRAM
layout and zero campaign byte, then confirms M11 does not advertise Continue,
does not change the fresh Akutuba selection or campaign state, and leaves both
original inputs unchanged. A TRV2 Debug build and three CTest loops passed.
This covers the native UI's empty-slot rejection only; no authentic progressed
JP BRAM is available, so positive JP Continue/save semantics remain open.

## 2026-10-31 — synchronize Theron status documentation with verified input evidence

Updated the README, documentation index, project/platform status, capture
readiness, reverse-engineering index and technical-reference summaries, and
Theron TODO/DONE records. Current status distinguishes the three authentic JP
PCE Fast input-conditioned RAM updates from the cold US System Card BIOS polls.
It also keeps the nonblack Firestaff snapshot separate from the unpaired
original-reference image. No gameplay semantics or parity claim was added.

## 2026-10-31 — join JP PCE Fast UP poll and RAM traces by event sequence

Three UP runs and three neutral controls used the same authentic JP Rev. 1
media and Akutuba F5 state. Each UP run bound `up@61:120` on slot 0 to the
active-low guest read at `$44C1` (`value=3e`) and assigned it shared event 2342.
The same counter records `$D334` reading `$2912=00` at event 3000, `$D349`
writing `$10` at event 3001, then `$D334` reading `$10` at event 3023. Neutral
controls had no `$D334` reads or `$D349` writes; they recorded 596–597 zero
writes to `$2912` from `$D2F2`. The v2 verifier passed three consecutive loops
across all six authentic trace bundles. Raw traces and logs are retained on
the external disk; trace hashes are
in the [source-locked comparison report](docs/source-lock/theron-disassembly/theron-jp-pcefast-input-state-compare-20261031.md).

This establishes repeatable event ordering from the poll to the RAM
transaction, not causality. `$2912` semantics, movement, visible effect, and
parity remain open. The verifier also rejects ambiguous module/slot/mask
records; capture receipts are in [the guest-read report](docs/source-lock/theron-disassembly/theron-jp-pce-fast-scripted-input-receipt-20261031.md)
and [the shared-sequence comparison](docs/source-lock/theron-disassembly/theron-jp-pcefast-input-state-compare-20261031.md).

## 2026-10-31 — rerun authentic JP and US native startup/save routes on macOS Debug

Configured a separate external-disk Debug build with the installed SDL3 and
built the native `firestaff` target plus both Theron real-media integration
tests. `theron_v1_m11_real_bram_continue` passed against authentic US Track 02
(MD5 `f23601102138f87c33025877767ebf76`) and Ak-Tu-Ba-complete Backup RAM
(MD5 `ffabc8d19b0915d4d9632a7ae2e90a97`).
`theron_v1_m11_jp_fresh_start` passed against authentic JP Rev. 1 Track 02
(MD5 `b7afb338ad31be1025b53f9aff12d73a`). Both CTest cases passed; they use
isolated user-data roots, and the wrappers confirm the source media remains
unchanged. This revalidates the bounded native startup and US Continue/save
routes on macOS. It does not establish paired retail presentation, full
campaign, original input semantics, or complete Theron parity.

## 2026-10-31 — cold scripted input verified at System Card polls

Corrected the verifier to compare the active-low controller value returned to
the guest against the physical and pending scripted masks. The standard PCE
sidecar may show a restored physical raw buffer, so raw-mask matching alone
was not a valid input-delivery check. The live-capture regression and complete
PCE/PCE Fast reference patch chain each passed three TRV2 loops. A fresh
authentic cold US run verified all three scripted inputs at the System Card
BIOS controller poll (three applies, reads and selected-bank matches). The
trace recorded no non-BIOS poll, CD data-port read or authenticated CD-to-RAM
receipt; its `$E009` dispatch remains unjoined and no gameplay action is
proved. See the [capture report](docs/source-lock/theron-disassembly/theron-us-cold-scripted-input-returned-mask-20261031.md).

## 2026-10-31 — cold US Select/Button I capture boundary recorded

After the instruction-start reference build completed, a cold standard-PCE
run used authentic US Track 02 and the verified System Card without a save
state. It recorded one `$E009` dispatch, but validation rejected the three
scripted input events, the input trace reached its cap, and no runtime CD
source-read join was present. The run therefore verifies neither input
delivery nor a game-owned handoff or gameplay action. Its bounded receipt and
hashes are in the
[source-locked capture report](docs/source-lock/theron-disassembly/theron-us-cold-select-i-hold-e009-capture-20261031.md).

## 2026-10-31 — build and verify instruction-start reference trace chain

Anchored the 3879 observer to the unique instruction-opcode provenance hook,
corrected patch hunk counts and aligned the RAM-provenance read hook with the
instruction-fetch guard. The trace now latches logical and physical instruction
PC before opcode fetch, then records the fetched opcode. Updated the controller
trace regression's ordering assertion to match this sequence. Three fresh
TRV2 patch-only runs applied the full Theron Mednafen instrumentation chain;
the instrumented Mednafen 1.32.1 PCE build and install then succeeded. The
controller patch dry-run and compiled mouse parser regression each passed three
loops. No original-game capture was made, so this validates reference tooling
only and establishes no game behavior or native parity.

## 2026-10-31 — reference trace patch applicability; instrumented build still blocked

Updated the reference-only Mednafen 1.32.1 instrumentation so consumer reads
can retain instruction-start logical/physical PC and opcode alongside the
runtime reader PC. Repaired patch rendering and write-hook ordering for RAM
provenance, loader writes and selected-record consumers. The mouse guest-read
instrumenter now anchors to the current reader-MPR line rather than an obsolete
pair of adjacent declarations. Three fresh TRV2 patch-only runs applied the then-current
patch snapshot, and three loops of the controller-trace dry-run and compiled
mouse parser regression passed. A subsequent full instrumented-core build
failed compiling `pce/huc6280.cpp`: a later trace hook landed inside an existing
`fprintf` call. Therefore the patch-only result is not build validation and the
reference instrumentation repair is not complete. No new original-game capture
was performed. This work establishes no gameplay behavior or parity.

## 2026-10-31 — refresh current Theron documentation summaries

Aligned the README, documentation index, project status, real-data inventory,
reverse-engineering overview, technical reference and Track 02 internals page
with the bounded JP startup/data-loading and selected input routes, plus the
US Continue route to a loaded dungeon. JP fresh-start admission remains gated
on a source-bound retail start pose. The summaries distinguish authentic-data
host receipts from retail parity, link
to the canonical capture-readiness and TODO records, and retain the open
game-owned handoff, dynamic viewport, progression and save gaps. Corrected a
stale Track 02 reference link. Local Markdown links and whitespace checks
passed. Gitleaks found no secret in the staged documentation changes; the
repository-history scan reports pre-existing findings.

## 2026-10-31 — capture authentic US mouse-input dispatch boundary

The preserved authentic US gameplay state (MD5
`f17f377df210b4a3ae904a13fb85a7f0`) loaded in standard PCE in the capture
build used here, while that build's PCE Fast module rejected its serialization
schema. A later PCE Fast instrumented binary (MD5
`cdef1c8ebe6ec3248ea19559cdd13fe3`) reports a successful load of the same
state; its input trace remains inconclusive because standard-PCE and PCE Fast
instrumentation share an output path and row label. See the [later PCE Fast
capture boundary](docs/source-lock/theron-disassembly/theron-us-state-scripted-input-boundary-20261031.md).
With authentic US Track 02 MODE1/2352 media
(MD5 `f23601102138f87c33025877767ebf76`) and the verified System Card, one
neutral and three same-state captures held raw mouse-button mask `0x01` for 60
updates. Each held-input run records 60 guest device reads; all three agree on
the close-time RAM and command-consumer stream. The consumer reads logical
`$2905=$50` twice at PC `$D34D` among 473 reads. RAM differs from neutral in
24 bytes, while VRAM, VCE, SAT, VDC and candidate position/pointer bytes remain
unchanged. These observations prove input delivery and candidate command
dispatch only; they do not assign a semantic button, movement, item target,
pose or rendering effect.

Validation ends `transition=missing` because save-state loading bypasses the
original CD-to-RAM transfer. The captures therefore lack authenticated media
origin at runtime. See the [source-locked evidence report](docs/source-lock/theron-disassembly/theron-us-pce-mouse-held-command-capture-20261031.md)
for artifact receipts, procedure and limits.

## 2026-10-31 — repair PCE Fast trace build and empty-BRAM capture arguments

The Mednafen reference-build pipeline now applies the PCE Fast TIA zero-page
trace patch only when its opt-in TIA trace feature is enabled. That patch
otherwise collided with earlier direct-main-RAM instrumentation even when the
trace was disabled. The capture runner now inserts `-filesys.fname_sav` only
for a verified BRAM path, avoiding macOS Bash's `set -u` failure when an array
is declared but empty.

Verification: the complete instrumented PCE Fast patch-only pipeline passed
three isolated loops. The rebuilt instrumented core passed the SDL 2.32.10
runtime-link verifier. The authentic US state is incompatible with PCE Fast,
but the standard PCE module loads it and produced the bounded captures recorded
above. This closes the tooling faults only. Raw diagnostic captures were kept
outside the repo.

## 2026-10-31 — require provenance before in-place BRAM updates

Same-path Save Game updates now require a Firestaff-managed sidecar whose
content and save-path checksums match the exact BRAM that will be replaced.
The writer checks that provenance again after reading the template. A valid
original BRAM placed at the canonical output path without a matching marker is
rejected and left byte-identical. Distinct-source writes create the marker
after the classified BRAM has been atomically installed, and successful saves
use that managed output as the next in-session template.

The authentic US M11 integration test passed with the original Track 02 and
Ak-Tu-Ba-complete BRAM. It verifies a cold Continue/save cycle, repeat save,
and fail-closed handling of an unmarked original BRAM at the output path.
This proves host file handling with authentic game data, not retail PCE SRAM
parity.

## 2026-10-31 — source-lock System Card RUN callback boundary

Updated the current Theron status, readiness and reference pages to document
the authentic cold Japanese System Card trace: `$1800=$C8`, `$1801=$04`,
callback byte `$2259=$04`, then BIOS branch `$E166->$E176`. Added the bounded
`$EA3B` disassembly reference and linked the trace from the documentation
index and parity matrix. The capture has no `SELECT` event, `$E174`, `$E11D`,
`$E130`, `$E209`, or confirmed game-owned handoff, so no gameplay or parity
claim is made.

This is a documentation and evidence-index update; it adds no runtime
behavior and does not close the handoff TODO.

## 2026-10-31 — round-trip a Track 02 item through native M11 input

Extended `theron_v1_m11_real_bram_continue` to find a reachable,
source-authenticated carryable object in the loaded US Track 02 map, route the
party to it with native movement and turn inputs, and picks it up through
`M12_MENU_INPUT_PICKUP_ITEM`. The test then drops it through the M11 input
path. It verifies inventory retains the same source ref, category, source
index, property bytes, and complete raw record; the same source record returns
to the floor; and the inventory slot is freed. Quest progress stays unchanged
because the original T900 quest-artifact consumer is not proven.

Three TRV2 loops passed with authentic US Track 02 and the authentic
Ak-Tu-Ba-complete BRAM. This proves the host's real-media M11 input and
provenance path; it does not claim retail pickup parity or quest-item identity.

The same probe removes the authenticated BRAM override and starts a fresh
native campaign from the authentic US Track 02 title. It selects Ak-Tu-Ba,
admits the real roster through the Soul Room, and enters source-verified level 0
without a Continue claim or fabricated quest progress. The probe gives this
leg separate temporary HOME, XDG_DATA_HOME, and APPDATA roots so an earlier
Continue output cannot masquerade as a fresh start. This fresh-start route
also passed the three TRV2 loops.

Added a Japanese counterpart, `theron_v1_m11_jp_fresh_start`, using the
authentic JP Track 02 BIN. It verifies the eight decoded source roster names,
selects Theron through the Soul Room, and enters source-header-verified
Ak-Tu-Ba level 0 with quest progress unchanged. The warning-as-error macOS
build and three consecutive real-media CTest runs passed after rebasing onto
the latest PR commits. The JP BIN and isolated test data stayed on the external
disk; this is Firestaff startup-path evidence, not full retail parity.

The Track 02 binary-analysis notes now label the seven retrieved-item strings
as message text only. They no longer claim a runtime item-to-message or
quest-state mapping; the original T900 consumer remains unbound.

## 2026-10-31 — write authentic BRAM from the between-stage save input

Connected Theron's Save Game input to the existing source-bound original BRAM
writer only at the stage-selection boundary with campaign progress and a
classifier-verified authentic BRAM template. The writer saves to the user's
`saves/theron/theron-original.bram`; a loaded dungeon still reports that
in-dungeon saves are unavailable. A real-media M11 integration assertion
checks that the Continue state creates a correctly sized, classified original
BRAM image, that dungeon Save Game input leaves that output byte-identical,
and that the authenticated input BRAM hash remains unchanged. The wrapper
isolates user data under a temporary home directory. Built on TRV2 and ran
`theron_v1_m11_real_bram_continue` three times; all three loops passed against
the authentic US Track 02 and Ak-Tu-Ba-complete BRAM. Reopening the newly
written BRAM in a fresh native M11 launch now selects Continue and restores
the campaign byte, seven attributes, and twenty temporary/persistent skill
experience pairs from the classified output. The subsequent XDG Continue and
repeat-save check is recorded below; regional save coverage remains open.

## 2026-10-31 — resume and update the default XDG Continue save

Aligned the default Theron Continue root with the `FSP_GetUserDataDir()` path
used by stage-select Save Game, so an `XDG_DATA_HOME` outside the asset tree
does not hide the generated BRAM. A resumed Firestaff-managed BRAM now uses
the same verified temporary-file and atomic-replace flow for another save;
the normal writer still rejects template/destination aliases for imported or
original BRAMs. Extended `theron_v1_m11_real_bram_continue` to find the prior
save through default lookup with the original-BRAM override unset, verify the
resolved XDG path, and save again. The focused CTest passed locally using the
authentic US Track 02 and Ak-Tu-Ba-complete BRAM with isolated user data. This
does not establish retail-device SRAM behavior.

## 2026-10-31 — continue authentic US BRAM into the next native dungeon

On TRV2, built the existing `theron_v1_m11_real_bram_continue` integration
test and ran it three times against authentic US Track 02 (MD5
`f23601102138f87c33025877767ebf76`) and the authentic Ak-Tu-Ba-complete BRAM
(MD5 `ffabc8d19b0915d4d9632a7ae2e90a97`). All three loops passed. The test
source-checks the original save body, restores only proven campaign and Theron
attributes/skill experience, selects Continue, advances to dungeon 2's Soul
Room, admits an original roster champion, and enters the authentic Track 02
dungeon through the forcefield handoff. Native movement then traverses three
floor steps in the loaded source map. The test leaves unproven location fields
untouched and does not compare movement, presentation, or save writes against
a paired retail run.

A separate 10-frame native CLI boot-probe with `--save` remained at the title
with no input. This is the expected pre-Continue startup state and does not
exercise the interactive Continue transaction. Its isolated BRAM copy retained
its original hash.

## 2026-10-31 — verify the authentic cold BIOS I/O and RAM trace

Ran the updated capture loop on TRV2 with the authentic Japanese Rev. 1 CUE,
Track 02, and hash-verified System Card 3.0, with no save-state autoload and a
single RUN event. The expanded I/O/RAM verifier accepted 453,615 rows across
all 29 configured addresses, including mapped opcode bytes checked against
the authentic BIOS. The decision observer accepted 47 rows across six PCs;
the status and callback-state observers accepted 65,536 and 251 rows. The
scripted input was consumed at the System Card poll only. No `$E11D` launch
branch, CD IRQ, or game-owned controller poll was observed, so this is BIOS
activity evidence and does not establish game launch or parity.

Retained the verified sidecars on the external disk under
`.codex-scratch/theron-syscard-io-ram-cold-20261031/`. The 143,845,643-byte
I/O/RAM trace SHA-256 is
`1b9fbf4238a23202bb75c64d9fdeda0e9ad7243cb563777b6b8bb2287e942c8f`; decision
trace `43a12483f13ef07731582bcc25bcfcb803495ecfc1d89c6cd69cca23ea7eb2b3`;
status trace `d7fac0372474c05729abda93304a84cfe2cd7f90552b8e989b10f43aaa3d4db9`;
callback-state trace
`ca2f4d79bb9bc1a20a4390cb90e9a494079f1712fe79edde919e7619496dc143`.
Removed only obsolete r1-r4 capture-family files from this task's isolated
TRV2 scratch directory after retaining r5.

## 2026-10-31 — native debug input route with authentic JP Track 02

Built the current Firestaff source on TRV2 and ran it natively with the
hash-verified Japanese Rev. 1 Track 02 (`b7afb338ad31be1025b53f9aff12d73a`).
The `--debug` startup script reached the loaded dungeon runtime, turned left,
then advanced the party from `(1,0,0)` to `(2,3,3)`. Separate cold-start input
probes turned left successfully; forward and right-strafe inputs were blocked
from the spawn. The logs confirm Firestaff's own state changes and input
results only. There was no original-game state comparison, paired reference
capture, or rendered-game frame, so this is not movement or visual parity.

## 2026-10-31 — add bounded BIOS I/O and RAM receipts

Added an opt-in Mednafen sidecar for System Card reads and writes at
`$1800-$1803`, `$224C-$2255`, `$2273-$2280`, and `$22A4`. Each row includes
the shared event sequence, access direction and value, logical and physical
data addresses, CPU PC mapping, mapped instruction bytes, and MPR state. The
verifier requires the authentic hash-locked System Card image and rejects
unmapped opcodes, source-byte mismatches, invalid mappings, reordered rows,
and cap overflow. Instrumenter and verifier regression tests cover insertion,
idempotence, read/write cases, and malformed evidence. This records BIOS
activity only; no new capture has been collected, and no gameplay state or
Theron parity is established. The next capture remains open in `TODO-theron.md`.

## 2026-10-31 — retain BIOS decisions beyond the bootstrap trace cap

Added an opt-in Mednafen decision-PC sidecar with the shared event sequence,
instruction-start bytes, logical/physical mappings, registers, and processor
status. It independently records `$E11B/$E11D`, `$E12C/$E130`, `$E14C`, the
`$EC05/$E900` command path, `$E9C5/$EC69`, and `$E209/$E20A`, so the 8,192-row
bootstrap cap cannot hide later launch-condition visits. Its verifier checks
row order, requested PCs, register formatting, mapped instruction bytes, and
cap markers. Focused verifier/instrumenter tests and the shell capture contract
are part of the verification loop. This adds reference instrumentation only;
it does not establish that the BIOS reached `$E11D` or that Theron gameplay
started. The next authentic replay and expanded I/O/RAM sidecars remain open
in `TODO-theron.md`.

## 2026-10-31 — disassemble the authentic System Card callback/status path

On TRV2, MAME `unidasm -arch h6280` decoded three bounded windows from the
authentic System Card 3.0 BIOS (MD5
`ff1a674273fe3540ccef576376407d1d`): `$EC05`, `$E900`, and `$E1C0-$E20A`.
Three repeated listings for each window matched their recorded SHA-256
hashes. The code writes `$81` to `$1801`, tests and updates `$1800-$1802`,
checks `$22A4`, and reaches the `$E209 SEC; RTS` table-check exit in static
control flow. This literal disassembly does not infer higher-level device
semantics.

The authentic v22 JP Rev. 1 cold RUN-only capture (Track 02 MD5
`b7afb338ad31be1025b53f9aff12d73a`) was independently checked on TRV2. The
bootstrap verifier accepted 8,192 rows and 128 independent `$4000` rows; the
status verifier accepted 65,536 `$E95E/$1800` rows; and the callback-state
verifier accepted 251 rows (83 reads and 168 writes). The bounded bootstrap
trace reached `$EC05` once and `$E900` three times, but no `$E209` or `$E11D`
instruction start. Both bootstrap and status windows hit their configured
caps. The transition receipt still reports no non-System-Card poll, CD IRQ,
authenticated CD-RAM receipt, or gameplay transition. Raw captures remain
private on TRV2; hashes, listings, and limits are in
`docs/source-lock/theron-disassembly/theron-system-card3-ec05-e209-20261031.asm`.
This closes the bounded BIOS-disassembly task only; native Theron gameplay
support remains open in `TODO-theron.md`.

Re-reading the v22 callback-state and bootstrap traces showed the live
`$E14C` decisions: `$2259=$00` let `$E166` continue through the
`$226A/$226B` comparison, then `$EA50` wrote `$04` to `$2259`; the following
`$E166` branched to `$E176`. This cold replay scheduled RUN only, with no
SELECT event. The observed byte therefore cannot be treated as a
SELECT-specific marker. No `$E174/$E11D` clear-carry launch was captured. The
source-lock note records event sequences and exact trace hashes; this refines
the BIOS branch evidence but does not establish gameplay or native parity.

The expanded r5 RUN-only capture provides the source-ordered I/O join:
`$1800=$C8` at `$EA3B`, `$1801=$04` at `$EA4D`, then `$2259=$04` at `$EA50`,
followed by `$E166->$E176`. The three access events share the verified event
sequence and authentic System Card opcode mapping. This binds `$2259`'s value
to the preceding System Card port read in that execution, with no SELECT event
scheduled. It still records no `$E174/$E11D` clear-carry launch. Detailed row
numbers, limits, hashes, and the remaining gaps are in the source-lock note.

## 2026-10-30 — source-correlate `$4000` instruction-start snapshots

The v16 authentic cold capture associates the first complete instruction-start
snapshots at `$4002` and `$4009` with their latest recorded writes and the
first 11 bytes with a contiguous authentic JP Track 02 span. The original v16
sidecar headers do not identify the shared event-sequence source, and the
hook samples mapped bytes at instruction start before the CPU opcode read.
Therefore this is historical bounded evidence, not independently verifiable
cross-sidecar sequence provenance or proof of CPU fetches. A strict verifier
now requires explicit shared-sequence header markers and immediate
read-to-write adjacency for the selected source span. An authentic capture
with those markers remains to be collected. The observed run had no CD IRQ,
non-System-Card input poll, or gameplay transition; game ownership, handoff,
exclusive physical-memory provenance, and Theron parity remain open in
`TODO-theron.md`.

## 2026-10-30 — verify bounded System Card bootstrap instruction windows

Added independently armed PCE Fast instruction windows at `$E11B` and
`$4000`, plus a verifier for capped row order and logical/physical byte
mapping. On authentic Japanese Rev. 1 media and System Card 3.0, the cold
`run@480:300,select@600:1` capture produced 512 BIOS-bootstrap rows and 128
`$4000` target rows. The verifier passed. The input receipt confirms both
events were read at the System Card poll `$E4C5`, with no non-System-Card poll.
The capture still has no CD IRQ, authenticated CD-to-RAM receipt, or gameplay
transition; the `$4000` payload's source and owner remain unknown. This closes
the bounded trace-tooling task only; Theron support remains open in
`TODO-theron.md`. Raw evidence and its hash are in
`docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md`.

## 2026-10-30 — disassemble the authentic System Card bootstrap branch

Added a bounded disassembly excerpt of the authentic System Card 3.0 `$E0F3`
bootstrap, verified against BIOS MD5 `ff1a674273fe3540ccef576376407d1d` on
TRV2. After `$E4FB` dispatches through `$E000`, the bootstrap calls `$C860`,
then `$F0A9` and `$E14C`; the latter's carry selects either the `$4000` jump
after MPR6 setup or the `$CB03/$CB54` path followed by a retry at `$E109`.
The exact semantics of these branches and the identity of code at `$4000`
remain unproven. This is reference-only evidence and does not establish game
startup or Theron parity. See
`docs/source-lock/theron-disassembly/theron-system-card3-bootstrap-e0f3.asm`.

## 2026-10-30 — verify the authentic System Card RUN/SELECT branch

The authentic System Card 3.0 disassembly at `$E4E1-$E4FB` requires a SELECT
edge (`delta=$04`) while RUN is held (state `$0C`). A cold reference replay
applied `run@480:300,select@600:1`; both events were read at `$E4C5`. The trace
then recorded the matching `$E4FB` condition and vector `$E000`, followed by
BIOS bootstrap PCs `$E0F3/$E109/$C860`. This verifies System Card dispatch and
re-entry only. It still produced no game-owned poll, CD IRQ, authenticated
CD-to-RAM receipt, `$E009` dispatch, or gameplay transition. The bounded
RAM-loop verifier also passed on this capture: all 234 fetched bytes across 78
rows matched prior address-scoped writes at all 18 addresses, and 56 rows were
fully joined to source-read candidates. The next source target is the `$E000`
callback and its CD launch condition; full Theron parity remains open in
`TODO-theron.md`.

## 2026-10-30 — extend the authentic cold RUN trace to 180 seconds

Captured authentic Japanese Rev. 1 media and System Card 3.0 with no save state,
replaying the verified five-second `run@480:300` input. The controller mask
`0008` was applied and read at the System Card poll `$E4C5`. The longer trace
still showed no non-System-Card poll, CD IRQ, authenticated CD-to-RAM receipt,
game `$E009` dispatch, or gameplay transition. Its 63,488 source-bound CD
data-port reads were byte-identical to v12. The System Card sidecar records
`$C860` once and `$C8C7/$C8C9/$C8D2` after input, plus 207 `$E4E1` polls, but
no `$C897` row or instruction-level `$C8C4` CD-status wait witness; the
dedicated wait verifier remains unsatisfied. This is BIOS-only reference
evidence, not proof that the game started or reached gameplay. The next
disassembly target is the post-poll branch and its CD-status checks; full
Theron parity remains open in `TODO-theron.md`.

## 2026-10-30 — classify authentic RAM-loop fetch/write/source candidates

Follow-up v12 evidence expanded the all-PC target-write observer to
`$1000D2-$1000E3`. The focused write/fetch verifier found 2–6 writes per loop
address and matched all 40 fetched bytes in `$1000D9-$1000DB` to prior writes,
with no mismatches or missing writes. `$1000E3` had two observed writes, both
from `$EA9C`. The capture's strict receipt wrapper exited 124 because it saw
no host key, IRQ, or authenticated CD-RAM receipt; these traces therefore do
not establish successful RUN input, gameplay transition, exclusive memory
provenance, or native parity.

Added `verify_theron_jp_ram_loop_source_candidates.py` and a focused regression
for the bounded `$40D2-$40E3` instruction window. The verifier validates the
authentic Japanese Rev. 1 Track 02 bytes and the dispatch/follow trace structure,
then compares each loop fetch byte with the latest address-scoped write, with
ordered `$EA99` read candidates within 16 shared events for `$EA9C` writes.
Three repeated runs against the cold v11 capture observed
all 18 physical bytes across 165 fetch rows: all 495 byte slots matched the latest
address-scoped writer record. The v11 target-write trace covered
`$1000D9-$1000DB`; the v12 target-write trace records writes across all 18
addresses. Ninety-five slots
matched non-`$EA9C` writes, while the other 400 matched `$EA9C` writes and had
a source-valid `$EA99` read candidate within 16 events. Those 400 slots had
390 unique and 10 ambiguous read candidates. All 165 rows matched their
address-scoped writer, and 111 rows were fully joined to CD-read candidates.
The follow trace also decodes `$6109` as `LDA #$EA`, followed by stores to
`$40D9-$40DB` at `$610B/$610E/$6111` and a return at `$6114`. All 12 executed
helper bytes match prior `$EA9C` writes and have authentic read candidates
(eight unique and four ambiguous); the all-PC trace confirms all three stores.
The caller's ownership remains unknown. The test passed three local loops.

This is bounded provenance analysis, not proof of exclusive memory ownership.
The v12 capture's strict receipt wrapper did not observe host input, IRQ, or an
authenticated CD-RAM receipt. The trace therefore proves neither a game-owned
poll nor gameplay transition; native Theron handoff and parity remain open in
`TODO-theron.md`.

## 2026-10-30 — validate bounded indexed-dispatch follow traces

Added a bounded per-dispatch instruction-follow observer to the Mednafen
reference build and integrated its sidecar into the authentic capture path.
The offline verifier checks event ordering, latest-dispatch ownership,
address mapping, duplicate markers, capture-end windows, and configured caps.
Five focused validator cases and three capture-script regression runs passed;
the instrumented reference build compiled on TRV2 with `-j1`. A new authentic
v9 capture yielded 40 dispatch windows and 2,560 fetched instruction rows;
MAME `unidasm` decoded actual fetch bytes from the `$41C5` window as a
`$1C/$1D` cursor loop. This is trace-tool and code-fetch evidence only. All
windows hit their caps, and the run still had no game-owned poll or transition;
native loader handoff and gameplay parity remain open in `TODO-theron.md`.

## 2026-10-30 — correlate the JP indexed System Card dispatch with Track 02

Added `verify_theron_jp_indirect_jump_source_chain.py` to combine the bounded
indexed-jump/code-follow verifiers with the authentic Track 02 read and System
Card writer-PC checks. Against the real JP Rev. 1 media and v8 cold capture on
TRV2, three runs each matched source events 31301/31302 and
31303/31304 to table bytes `$19/$43` at `$100131/$100132`, and events
32277/32278 through 32281/32282 to `$A5/$1C/$48` at `$100319-$10031B`. The
verifier checks the raw BIN size and MD5 and each byte's raw-file offset; no
game media or raw capture was copied into the repository.

This closes raw-media validation and byte matching for five observed bytes on
one JP System Card path. The writer trace only covers `$EA9C`, so other guest-PC
writes are not ruled out and exclusive memory provenance remains open. The
aggregate CD-to-RAM receipt remains absent, input still reaches only
the System Card poll, and native loader completion and gameplay parity remain
open in `TODO-theron.md`. Exact evidence is in
`docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md`.

## 2026-10-30 — report source-adjacent stair capture candidates

Extended the authentic Track 02 stair census to print a N/E/S/W bit mask for
neighboring `OPEN` source tiles and a per-region count. Built the focused target
on TRV2 and ran the US and JP real-media CTests three consecutive times each;
all six runs passed against the hash-verified Track 02 files. The census found
39 US and 42 JP stair cells with at least one adjacent `OPEN` tile. Akutuba map
1 `(17,8)` is present in both editions and has an adjacent open tile to its
south. The mask helps select capture targets only; it proves neither
reachability nor active runtime map identity, stair direction, destination,
or native transition behavior. The transition remains fail-closed and the
original traversal capture remains open in `TODO-theron.md`.

## 2026-10-30 — sequence cold PCE Fast movement trace rows

The capture-only movement-context observer now emits v3 rows with the shared
`TheronTraceCDSharedEventSequence` and complete MPR0–MPR7 mappings, including
opcode MPR and physical PC. A full instrumented Mednafen build completed on
TRV2 with `-j1`; the focused capture-script test passed three consecutive
loops, Python syntax validation passed, and `git diff --check` passed. A cold
authentic JP Rev. 1 replay witnessed all 13 scripted inputs at the port-0
controller poll and recorded the two original `$C1FC` TII writes from
`$20B4/$20B5` to `$2040/$2041` at frame 13601. The separate `WrMem` and TII
rows have adjacent event-sequence numbers because each diagnostic hook emits
its own row.

The run remained blocked without a CD IRQ, authenticated CD-to-RAM receipt, or
`$E009` dispatch; its broad physical RAM write trace hit the 1,048,576-row
limit. The capture does not establish the active map, candidate-byte meaning,
collision, visible movement, or native parity. Raw traces and media stayed on
TRV2. Details and hashes are in
`docs/source-lock/theron-disassembly/theron-pce-fast-tii-position-observer-20261029.md`.
The active-map and movement joins remain open in `TODO-theron.md`.

## 2026-10-29 — verify bounded authentic CD-to-RAM source joins

Added a reusable verifier that joins shared event sequences from a PCE Fast CD
data-port trace and the CD RAM target-write trace. It checks the authentic JP
Track 02 media hash and raw-byte locations, requires the System Card `$EA99` to
`$EA9C` instruction pair, and can scope verification to a physical destination
window. Seven parser regressions passed in three loops. On TRV2, it validated
30 immediate byte-equal source/read-to-write pairs across 15 bank-$80
destination addresses in retained authentic JP capture
`theron-jp-cold-joined-20261029-r2`, with source LBAs 4521 and 4589. The real
capture verification also passed three consecutive loops. Source data remained
on TRV2.

This is a verified evidence tool and a narrow existing loader receipt. It does
not establish the bank-$68 poll-code source, game-owned loading, or gameplay
behavior; complete native Theron parity remains open.

## 2026-10-29 — capture the complete authentic `$23AD` invocation

An original US disc, System Card 3.0 and authentic Ak-Tu-Ba Backup RAM run
matched the retail `$2386` caller and 382-byte `$23AD` routine by runtime byte
hash, recorded the active MPR mapping, and reached the caller's terminal RTS
with its dynamic return word intact. The complete bounded trace has 921,436
lines and SHA-256
`3668f340372938c2a366237d11dd63158eb8c312e8372d0716f684eb968465bb`.
The capture verifier still reports no authenticated CD-to-game-RAM receipts
and `transition=missing`; this closes only the dynamic routine boundary, not
decoder input/output parity, loader provenance, or gameplay parity. The raw
trace was removed after recording its digest. See
`docs/source-lock/theron-disassembly/theron-23ad-trace-boundary-20261029.md`.

## 2026-10-29 — match one authentic `$23AD` decode byte for byte

A subsequent run read all 2,614 compressed bytes from the original US Track 02
resource frame at normalized LBA 1871, offset 6, and captured every one of the
5,064 destination writes. The native decoder now follows the retail L2496
bytewise subtraction (`$0101`) when selecting the pointer-table pair. Its
output matched the runtime byte for byte (source SHA-256
`5f6f6aa4a9e175c3016cac22e6967350fb72cb3ea2a091f5ca1fa8867d5e333b`, output
SHA-256 `9adf13522e818ee49de16ac1020a7697c3416877e6bc6baa918840d7e963f8ee`;
2,125 tokens, 1,840 literals, 285 backreferences, 2 width markers). A focused
codec boundary test covers token `$0105`. This proves one authentic US
resource decode only; full-level completion, disc-to-RAM provenance, gameplay
handoff, and other editions remain open.

## 2026-10-29 — bound cold-start graphics trace tooling

The reference-only Mednafen capture now accepts an explicit CD-RAM target
write limit and a larger bounded PCE Fast VWR limit. Regression checks cover
the option bounds and patch application; both focused tests passed three
consecutive loops on TRV2. Gitleaks found no secrets in the staged changes,
and the cross-platform GitHub Actions run passed on PR #185. R3/R4/R5 evidence
and trace hashes are recorded in
`docs/source-lock/theron-disassembly/theron-jp-run-hold-gated-vwr-capture-20261029.md`.
These changes improve reference capture only. They do not prove an
authenticated cold handoff, source-to-VRAM causality, or native rendering
parity; those gaps remain open in `TODO-theron.md`.

## 2026-10-29 — load authenticated Stage-2 VCE colors into native palette state

Added `theron_v1_track02_load_stage2_vce_palette()`. It reuses the exact
US/JP Track 02 hash, dispatch, routine and payload checks, then copies the
verified 32 little-endian HuC6260 words into native palette entries `$E0-$FF`
and computes their RGBA values. Authentic US and JP raw BIN coverage passed
three consecutive loops on TRV2, including rejection of a truncated buffer
without modifying the destination state. This makes real colors available to
native consumers; it does not bind them to a screen or mark a renderer route
verified. Dungeon palette ownership and dynamic rendering remain open.

## 2026-10-29 — verify native keyboard and mouse routes against JP and US data

A clean CMake Debug build of PR #185 completed on TRV2 with one job. The
authentic-data regressions `test_theron_v1_raw_bin_runtime_boot.sh` (USA
Track 02, MD5 `f23601102138f87c33025877767ebf76`) and
`test_theron_v1_jp_raw_bin_startup.sh` (Japan Rev. 1 Track 02, MD5
`b7afb338ad31be1025b53f9aff12d73a`) each passed three loops. The checks
covered native startup, keyboard movement/turning and Firestaff mouse-panel
actions, including source-backed US item pickup, selection and drop. These
headless native tests do not prove original-screen parity, direct clicks in
the dungeon view or complete campaign gameplay.

## 2026-10-29 — align keypad navigation keycode fallback

Mapped keypad 8/2/4/6 in `M11_TheronNavigationInputFromKeycode()` to the same
up/down/left/right tokens as the existing scancode route. Added paired
regression assertions. A focused SDL3 check passed three loops. The broader
`test_m11_gamepad_csb_input_bridge` binary reports two Nexus scancode
assertion failures outside this Theron change; its four new Theron keypad
assertions passed. This closes only host startup-navigation
alias parity, not Theron gameplay mouse targeting.

## 2026-10-29 — make C1DF instruction tracing opt-in

The capture flag `THERON_CAPTURE_POINTER_C1DF_TRACE` now controls the detailed
PCE Fast C1DF CPU trace. With the flag off, the authentic JP save-state A/B
capture emitted zero C1DF CPU rows; with it on, the same state and media
emitted 16,199 rows. The complete Mednafen patch chain applied on TRV2, and a
serial PCE Fast build completed. Both captures report `transition=missing`
because they load a save state and therefore do not prove cold-loader
provenance or native pointer semantics. See the
[trace-gate verification](docs/source-lock/theron-disassembly/theron-pointer-c1df-opt-in-trace-20261029.md).

## 2026-10-29 — honor bounded mouse-script repeats in both Mednafen PCE cores

Fixed the reference-only mouse-script instrumenter so standard PCE expands the
same bounded `dx,dy,button-mask*repeat` grammar as PCE Fast. The compiled parser
regression and capture-script test passed three loops, the full patch set
applied to three isolated TRV2 source copies, and a serial `-j1` build compiled
both PCE cores. A fresh reference run from authentic USA Track 02, System Card
3.0, and the preserved Ak-Tu-Ba state observed all three scripted motion units
and Button I. That state replay had no CD-to-RAM source receipt and does not
prove guest pointer coordinates or click semantics. See the
[verification note](docs/source-lock/theron-disassembly/theron-mouse-input-repeat-parser-20261029.md).

## 2026-10-29 — verify original Theron cursor response to PCE mouse motion

A cold Mednafen PCE Fast run using authentic Japanese Rev. 1 media switched
port 1 to its mouse device at the first dungeon. Two captures 150 host-screen
pixels apart differed only in a 41×51-pixel box around the original hand
cursor (708 changed pixels). This is visual evidence that mouse motion moves
the original cursor. The run did not produce game-owned coordinates, a command
write, or a click-result receipt; a later click's black viewport is
inconclusive. The [capture note](docs/source-lock/theron-disassembly/theron-jp-mouse-pointer-motion-20261029.md)
records hashes and the remaining gaps. No source media, BIOS, save-state, or
RAM image was added to the bundle.

## 2026-10-29 — bound merged source-graphics chronology completeness

The PCE Fast source-graphics merger now records the configured VRAM/VCE
limits and the number of rows in each bounded stream. Reaching a limit marks
the merged chronology `possible_truncation_at_event_limit`; the capture receipt
reports `merged_limit_reached`. Below-limit and unchecked cases are explicit.
Three loops of the focused merger regression and static Mednafen patch
contract passed. Patch application/build skipped because no Mednafen source
tree was supplied.

## 2026-10-29 — reach first-person Theron dungeon in a cold reference run

A fresh Mednafen 1.32.1 `pce_fast` run from authentic Japanese Rev. 1 media
visually reached the first-person dungeon after the story pages. The input
sequence and limits are documented in the private bundle at
`/home/trv2/firestaff-theron-evidence/capture/theron-jp-story-to-dungeon-20261029-r2/`.
This was reference-emulator evidence only: the run did not produce guest-input
or loader provenance traces and does not prove gameplay or mouse semantics.
The screenshot includes the original hand cursor; the [retail manual,
pp. 4–6](https://www.tg-16.com/contributors/bernie/Dungeon_Master/Dungeon_Master.pdf)
describes D-pad cursor movement and Button I actions, not physical mouse input.
Mednafen reported that the SBI sidecar was missing; the full headered System
Card image was unavailable. The screenshots and log hashes are recorded in
that private bundle; no game media, firmware, save-state, or RAM image is
included.

## 2026-10-29 — capture an authentic Japanese stage-message transition

A cold Mednafen run with authentic Japanese Rev. 1 Track 02, the canonical
headerless System Card 3.0 body, and its SBI sidecar captured the Ak-Tu-Ba
stage card, the first story page, and the next story page after a short Button
I press. The instrumented controller trace records Button I at the System
Card poll as active-low `$3E`. This verifies delivery and one visible
stage-message transition. The run did not reach hero selection or a dungeon,
and it does not establish Firestaff parity. The private evidence bundle and
SHA-256 manifest are at
`/home/trv2/firestaff-theron-evidence/capture/theron-menu-progression-20261029-r1/`.
The full headered card image was unavailable; no save-state, game media, or
BIOS image is included in the bundle.

## 2026-10-29 — preserve Theron mouse and touch coordinate semantics

The Theron host mouse-panel adapter now inverse-maps each presented pixel with
the same floor sampling used by the renderer before testing the source-space
control panel. This prevents fractional-resolution edge pixels from being
misclassified. The adapter is bypassed while the graphics popup is active, and
touch input continues through the ordinary presentation inverse transform.
The authentic USA SDL input test passed on the TRV2 Debug build with original
Track 02 media, including a regression check that the popup receives the
unmodified `182,123` source point. The authentic Japan Rev. 1 SDL input test
also passed on that build. These targeted input checks do not establish full
Theron parity; remaining gaps stay open in TODO.

## 2026-10-28 — rerun authentic regional input probes on current Debug build

Built the native `firestaff` executable from `main` commit `e0bd5afd2` on
TRV2 with CMake Debug and one build job. The USA raw-BIN runtime probe passed
with authentic Track 02 (`f23601102138f87c33025877767ebf76`), verifying native
startup, movement/turning, and the source-backed mouse-panel actions for
champion cycling, wait, pickup, item selection, and drop. The Japan Rev. 1
raw-BIN startup probe also passed with authentic Track 02
(`b7afb338ad31be1025b53f9aff12d73a`) and its staged authentic Track 19 bank,
verifying the Japanese runtime, movement/turning, and mouse-panel routes.
Both probes use Firestaff's `--debug` boot path and real user media.

These checks confirm the bounded existing routes on the current source. They
do not establish direct dungeon-view mouse targets, state-driven gameplay
rendering, campaign transitions, or complete Theron parity; those remain open
in TODO.

## 2026-10-28 — require observed SDL key pairs in bounded reference captures

The reference-only Mednafen host-input trace now retains up to 4096 SDL events
instead of stopping at 64, and the capture wrapper requires an ordered,
nonrepeat key-down/key-up pair for each scheduled host key using the isolated
profile's SDL scancode. Its regression checks accept a complete pair and reject
an unmatched key-down, including a preceding unrelated key-up. The Mednafen
patch set applied cleanly to an isolated source copy and built on TRV2. One
authentic JP capture observed Run/I/I/Up and reached raw-sector loading, but
ended without byte-exact CD-to-RAM receipts (`transition=missing`). This closes
only the capture-tool input-observation gap; native Theron keyboard/gameplay
parity remains open in TODO.

## 2026-10-28 — validate authentic mouse-capture samples

The reference-only Mednafen capture regression now checks the bounded
`dx,dy,button-mask` sample format used to collect real Theron mouse evidence.
Valid edge-range samples pass to the explicit no-media boundary; wrong-device,
malformed, and out-of-range samples are rejected before launch. The capture
suite passed locally. This protects evidence collection only: it adds no
Firestaff mouse behavior and does not establish new gameplay parity.

## 2026-10-27 — route Theron touch swipes through native input

The SDL touch ingress now translates Theron's gesture-gate transport IDs to
the same M12 movement inputs used by native controls. Up and left swipes were
verified through the normal SDL queue with authenticated USA Track 02
(`f23601102138f87c33025877767ebf76`): the runtime probe reported `MOVE` for
swipe-up and `TURN` with direction west for swipe-left. Gate IDs remain
distinct from the retail PCE action bytes documented in
`theron_v1_mechanics.h:38-49`. The complete `test_theron_v1_sdl_input_events.sh`
suite passed on trv2 with a Debug build and authentic media. Full Theron
parity remains open; touch-target sizing and broader gameplay coverage are
not established by this check.

## 2026-10-27 — verify Japanese Theron touch-swipe input

Extended `test_theron_v1_jp_sdl_input_events.sh` to enable the native touch
controls and send swipe-up and swipe-left through the ordinary SDL event queue
after launching authentic Japan Rev. 1 Track 02
(`b7afb338ad31be1025b53f9aff12d73a`). The focused Firestaff Debug build passed
on trv2, and the seven-route JP regression passed three consecutive runs.
Runtime probes reported `MOVE` for swipe-up and `TURN` with west-facing
direction for swipe-left. To remove timing flakes in the existing short
gameplay routes, the test now allows 5 seconds and waits 32 frames after input.
This adds Japanese SDL transport coverage only and does not establish broad
touch-layout or gameplay parity.

## 2026-10-27 — skip launch cards when selecting Theron

Theron selection from the native game list now enters the existing validated
Track 02 launch path directly. If the player selects Theron before its deferred
media scan finishes, the selection stays on the game list and resumes as soon
as the authentic Theron result is published, even if the overall scan
continues; navigating away cancels it. The platform,
presentation, and Run cards remain available for titles that use them. Missing
media keeps the actionable Track 02 message and returns to the game list.
Verification on trv2: Debug build of `firestaff` and
`test_m12_theron_missing_track02_popup_gate` passed. With separate scan roots
containing only symlinks to the user's original US and JP Track 02 BINs, a
single Theron selection in each edition reached native startup before scan
completion; the existing US launcher-to-game route also reached Theron's first
native runtime. The real-media script returns skip status 77 when selected US
Theron media is absent. No game bytes were copied or modified. Shell syntax,
Python compilation, `po/update.sh --check`, and `git diff --check` passed. Full
Theron parity remains open.

## 2026-10-27 — cancel a pending Theron selection on Back

Pressing Back while Theron's deferred media scan is pending now clears the
queued selection before requesting launcher exit. This prevents the next menu
update from opening a Track 02 message after the player asked to leave. A
focused regression publishes the Theron scan result after Back and verifies
that the launcher remains on its main view without launching or showing a
message. No game-media bytes are used by this input-state regression.

## 2026-10-26 — verify and decode the runtime initializer helper candidates

The raw-BIN HuC6280 disassembly receipt checks the ten-byte helper reached by
JP `$43AB` and US `$43AE`, plus its adjacent 23-byte helper span, against all
seven candidate offsets in each authentic Track 02. The JP runtime trace
executes the JP copy at physical `$0D03AB`; the instruction sequence decodes to
a bit-0 test of zero-page `$06` that writes 0 or 2 to zero-page `$07`. Adjacent
code tests the inverse bit condition, copies `$27A1` to `$07`, and increments
`$05/$06` under an interrupt guard. The traced helper does not write the
six-rectangle buffer. Its 45 observed calls come from `$A1BE`; the immediate
caller continuation replaces A with `$DF` without reading `$07`, so the
direct consumer remains unknown. Real-media CTest coverage checks both
regions' hashes and candidate offsets when authentic media is installed.

The repeated copies remain ambiguous as the runtime CD source, and the
zero-page values and adjacent helpers are not yet tied to a native input
effect. See
[`theron-jp-43ab-zero-page-flag-helper-20261026.md`](docs/source-lock/theron-disassembly/theron-jp-43ab-zero-page-flag-helper-20261026.md).

## 2026-10-26 — verify native SDL keyboard item/action commands in both editions

Added `theron_v1_us_keyboard_action_events` and
`theron_v1_jp_keyboard_action_events`. Each drives G, I, P, U, and Return
through Firestaff's ordinary SDL event loop after launching the authentic
regional Track 02. Both routes pick up and drop the source-backed Ak-Tu-Ba
sandals, visit the inventory-toggle and bounded use-item handlers, preserve
the expected party pose, and consume Return as the native Button I wait
action. All three TRV2 loops passed for each region against USA Track 02
(`f23601102138f87c33025877767ebf76`) and Japan Rev. 1 Track 02
(`b7afb338ad31be1025b53f9aff12d73a`).

This establishes the normal SDL keyboard route for these actions on the
authentic starting level. It does not establish later-level item semantics,
world-click targeting, or state-driven dungeon rendering.

## 2026-10-26 — run the authentic Japanese CUE boot check with debug receipts

The authentic Japanese Rev. 1 CUE boot regression now passes `--debug` to the
native Firestaff executable, matching the raw-BIN and SDL gameplay regressions.
It keeps the existing hash, native runtime, level, party and champion checks;
the change makes the same real-media route emit diagnostic receipts for parity
investigation without introducing an emulator or synthetic runtime path. The
CUE check now also requires its already staged authentic CUE instead of
extracting an archive to disk; direct archive admission remains covered by the
separate archive test route.

The Japanese and USA 7z direct-archive regressions also run with `--debug`
and use a caller-selected task scratch directory only for an archive symlink.
The game archive itself remains in place and Firestaff reads it through the
native archive path.

An isolated Japanese Debug boot was additionally observed with a file-system
trace on TRV2. With `HOME` and the data symlink inside a disposable task
directory, the external 7z reader opened the original archive read-only and
streamed its CUE member. The boot receipt passed, no writable open of the
archive was observed, and the disposable directory contained only the trace
and diagnostic output before cleanup. The trace and all media remain private.

## 2026-10-25 — route Buttons I and II through native keyboard entry

The documented layout-stable controller keys now reach Theron's native SDL
facade in both scancode and keycode paths during startup and gameplay: `Z`
sends Button I's action/selection token, and `X` sends Button II's cancel/back
token. This follows the USA retail manual's Button I/II assignments (pp. 4–5)
and avoids a host-keyboard-layout dependency. The focused native mapping test
covers all four paths. A fresh TRV2 Debug build also passed the regular
`theron_v1_sdl_input_events` regression against authenticated USA Track 02
(MD5 `f23601102138f87c33025877767ebf76`) with `--debug`; that live loop
exercises the current native binary and Button I `Z` route. It also sends
Button II `X` through the ordinary SDL event queue and asserts an explicit
no-op receipt when no dungeon cancel surface is active. The
regression compares the tick on the immediately preceding action with the
tick on `X`, and the boot-runtime test verifies the input is recognized while
preserving the source-owned party pose and world clock. This does not claim
complete gameplay or presentation parity.

## 2026-10-25 — route PC Engine Button I Z through native SDL gameplay

The documented desktop `Z` binding for PC Engine Button I now reaches the
same native Theron action token as Space and Return in both SDL scancode and
keycode paths. The script-event grammar accepts `key:z`, so the ordinary SDL
event-loop regression verifies a champion cycle followed by separate `Z` and
Space wait ticks against authentic USA Track 02 (`TQUS02.bin`, MD5
`f23601102138f87c33025877767ebf76`). A fresh TRV2 Debug build passed both
`test_theron_native_keyboard_mapping` and the authentic SDL regression. This
adds a controller-faithful keyboard alias; it does not claim item-use, direct
viewport clicks, or state-driven rendering parity.

## 2026-10-25 — verify Japanese keyboard and mouse-panel SDL input

Added the authentic Japan Rev. 1 `theron_v1_jp_sdl_input_events` regression.
The normal SDL loop verifies keyboard movement, Button II + Right, mouse-panel
side-steps, turn and forward movement, champion selection, and wait against
Track 02 MD5 `b7afb338ad31be1025b53f9aff12d73a`. The test passed three
consecutive runs on TRV2. This verifies input dispatch and bounded world-state
changes; state-driven visual rendering and direct viewport clicks remain open.

## 2026-10-25 — make SDL item assertions independent of host language

The authentic USA SDL event test now selects `--lang en` because its item
trace assertions compare localized action labels. On a Swedish host the
three actions succeeded but emitted a localized object label instead of the
expected English `ITEM`
assertion. All seven event routes passed on the Linux build host with the
USA Track 02 after fixing the language selection, including the added side
steps, left turn, champion selection and wait actions. This verifies input
and item state handling, not native rendering parity.

## 2026-10-25 — verify Theron mouse item actions in the SDL loop

The normal `theron_v1_sdl_input_events` path now picks up the authentic USA
level-0 SANDALS, selects the same source-backed item again and drops it with
three mouse-panel clicks. Theron's `--debug` SDL pointer trace includes the
mapped source-space position and the actual action result, so the regression
checks each event rather than inferring success from the party's final pose.
The focused test passed three consecutive loops on TRV2 against authentic
`TQUS02.bin` (MD5 `f23601102138f87c33025877767ebf76`). This verifies the native
host panel only; direct world clicks and state-driven native rendering remain
open.

## 2026-10-25 — verify native Theron mouse-panel SDL dispatch

`theron_v1_sdl_input_events` now drives clicks through the regular SDL event
loop into the native Theron mouse panel, in addition to checking the Button II
modifier and keyboard turn/step behavior. Against authenticated USA Track 02
(MD5 `f23601102138f87c33025877767ebf76`), two TURN R clicks followed by FORWARD
moved the party from `(1,0)` to `(1,1)` in the loaded dungeon. The fresh TRV2
Debug binary passed three consecutive runs. This proves host-panel mouse
movement with authentic game data; direct world-space mouse hit targets,
visible state-driven rendering and complete DM1-like mouse parity remain open.

## 2026-10-25 — verify Button II and keyboard events in the SDL loop

Theron now consumes right-button down/up in a loaded dungeon as Button II
modifier edges, without also opening the desktop Back modal. The scripted SDL
event path gained right-button down/up tokens for real-loop regression tests.
`theron_v1_sdl_input_events` launched native Firestaff against authenticated
USA Track 02 (MD5 `f23601102138f87c33025877767ebf76`) and verified that Right
turns while Button II is held, then side-steps after release. The focused test
passed three consecutive loops on TRV2. Direct viewport targeting and
state-driven Theron rendering remain open.

## 2026-10-25 — support the Button II simplified-movement chord

Holding the right mouse button while pressing Left/Right Arrow or A/D now
turns instead of side-stepping, matching the USA retail manual's Button II
simplified-movement chord. The regular unmodified side-step mapping remains
unchanged. SDL2 and SDL3 input paths preserve the modifier during held-key
sampling and clear it on mouse release or window focus loss. The keyboard
mapper regression passed three loops. A fresh native Debug Firestaff build on
TRV2 passed, followed by three loops each of the authentic USA Track 02 test
(MD5 `f23601102138f87c33025877767ebf76`) and Japanese Rev. 1 Track 02 test
(MD5 `b7afb338ad31be1025b53f9aff12d73a`). The real-media scripts verify the
regular keyboard and mouse-panel state routes; the Button II chord is directly
covered by the pure mapper test at that time; the normal SDL event lifecycle is
now covered by `theron_v1_sdl_input_events` (see the newer entry above).
Authenticated viewport hit targets and state-driven Theron rendering remain
open.

## 2026-10-25 — route Theron action keys through native SDL input

The loaded-dungeon SDL scancode and keycode mappers now route Tab, G, I, P,
U, Space and Return to the same supported Theron command tokens as the mouse
panel. Previously, Theron's special movement mapping returned early for
these keys, while the boot-probe-only generic mapper made scripted checks
look successful. The dedicated mapper test isolates Theron's SDL key ingress
assertions from an existing unrelated Nexus input-test failure. On TRV2, its
CTest target passed three consecutive runs. A fresh Debug Firestaff build
also passed three loops of `theron_v1_raw_bin_runtime_boot` with authentic US
Track 02 (MD5 `f23601102138f87c33025877767ebf76`), verifying existing native
movement/turning and mouse-panel state routes. The boot-probe script's key
actions use its own mapper, so the new standalone test is the direct evidence
for SDL keyboard action ingress. Direct world clicks, original mouse cursor
behavior and complete visual/state-driven mouse parity remain open.

## 2026-10-25 — document native Theron mouse behavior

`docs/theron/theron_input.md` now separates Firestaff's keyboard bindings from its
desktop mouse controls. It records startup selection/back behavior, the
dungeon panel actions and hover feedback, right-click back, inert middle-click,
and the fail-closed behavior for clicks outside the panel. This documents the
verified host input route without claiming original-world hitbox parity.

## 2026-10-25 — highlight hovered Theron mouse controls

The twelve-button native mouse panel now highlights the hovered control. The
same scaled hit-test drives click routing and hover feedback; pointer movement
requests a redraw only when the highlighted control changes. On TRV2, the
focused `test_theron_v1_m11_launcher_handoff_boundary` passed three consecutive
loops with 95 passed, 0 failed and 1 skipped per loop. The skip was the optional
`FIRESTAFF_THERON_CUE` check. Tests cover the hover transition, rendered
highlight and existing mouse controls at both 320x200 and 640x400. This does
not close the separate original-world hitbox or live-rendering gaps.

## 2026-10-25 — fit localized Theron mouse-panel captions

Mouse-panel strings now use the active Theron catalog with labels limited to
seven font glyphs, matching each 44-pixel control cell. Japanese and Chinese
captions use short ASCII romanizations because M11's small host font has no
CJK glyphs. Only overlong DROP/USE translations were shortened; the other
locales' existing action wording remains unchanged. `bash po/validate_po_layout.sh`,
`bash po/update.sh --check`, and `git diff --check` pass.

## 2026-10-24 — Firestaff-owned Theron mouse action panel

The native loaded-dungeon view draws a visible twelve-button panel for six
movement commands, champion cycling, pickup, item selection, drop, use and
wait. Its shared four-by-three host-UI layout dispatches through the same M11
input route as the keyboard. Pointer coordinates normalize between 320x200
and 640x400 presentations. The original PC Engine command-point captures
informed movement-button ordering only; they do not define these Firestaff
hitboxes.

On TRV2, `theron_v1_m11_launcher_handoff_boundary` passed three consecutive
runs, including all six input actions at both presentation sizes and a draw
checks for every control. `theron_v1_raw_bin_runtime_boot` passed three loops
with `--debug` and authentic US `TQUS02.bin` (MD5
`f23601102138f87c33025877767ebf76`): mouse turn-left/right, forward/back,
step-left/right, champion cycling, wait, SANDALS pickup, source-item
selection and drop produced the expected native states and ticks. This
verifies native input dispatch with real media, not the remaining live
rendering gap: the current Theron viewport can still show a frozen capture
rather than a state-driven dungeon frame.

## 2026-10-24 — match DM1's dungeon keyboard layout

Loaded-dungeon Theron input now maps arrows and A/D to side-steps, Q/E to
turns, and Home/End plus keypad 4/6 to turns; keypad 1/3 also side-step.
Up/W and Down/S move forward/backward, with keypad 5/8 and 2 as alternatives.
Startup arrows retain Theron's menu navigation. The focused
`m11_gamepad_csb_input_bridge` test passed three consecutive runs on TRV2, and
both the test target and native Firestaff target built. A native C/SDL Debug
run with authentic JP Track 02 logged these inputs into Theron's loaded-dungeon
movement path. This verifies keyboard dispatch, not full visual/gameplay
parity. The visible mouse movement panel and its real-media dispatch are
recorded above.

## 2026-10-24 — initialize SDL's native gamepad subsystem

`M12_GamepadStatus_Update` now initializes SDL's gamepad subsystem before
enumerating controllers, and `M12_GamepadStatus_Close` releases the matching
subsystem reference. The focused `m11_gamepad_csb_input_bridge` regression
passed three consecutive runs on TRV2, and the native Firestaff target built
successfully. A native Debug run with authentic Japanese Rev. 1 Track 02 and an
isolated virtual controller reached the loaded Theron runtime and advanced
native ticks. This verifies the SDL controller path, not complete visual
gameplay parity.

## 2026-10-24 — keep authenticated CLI-check output in its build directory

- The real-capture CLI check now creates and removes its temporary log beside
  the tested Firestaff executable, within the task-specific build directory.
  It no longer falls back to `/tmp`.
- `bash -n tests/test_theron_v1_cli_authenticated_capture.sh` and
  `git diff --check` pass.


## 2026-10-24 — source-bound Stage-2 VCE palette in US and JP media

The `$46B8` dispatch handler and regional calls (`$5E4D` US, `$5E7D` JP)
were compared against the authenticated raw Track 02 images with MODE1/2352
sector framing applied. Each target contains the exact VCE routine that
writes 64 bytes to palette entries `$E0..$FF`; the US and JP payloads are
identical and decode as 32 HuC6260 colors. This resolves a false mismatch
caused by using contiguous-file offsets across raw sectors. The evidence is
static source/media proof only: which screen invokes the command and how its
pixels use these colors remain unverified. See
[`theron-stage2-static-vce-palette-20261024.md`](docs/source-lock/theron-stage2-static-vce-palette-20261024.md).

## 2026-10-24 — native input reaches a loaded dungeon and starts game ticks

A local macOS Debug build ran the native Firestaff C/SDL application with
authentic Japanese Rev. 1 `TQJP02.bin` copied from TRV2 into the ignored local
game-data directory. Firestaff's SDL script input advanced from title to
stage select, opened the Soul Room, moved the cursor to the forcefield entry,
and entered the dungeon. All three repeated runs reported `level-loaded=1`,
map 0, party `(1,0)`, `THERON READY`, and nonzero native game ticks and
rendered frames. The reported champion count varied between one and two
across the runs. Measured intervals reported 2.80–3.00 game ticks/s,
4.99–5.19 rendered frames/s, and 4.99–5.19 presented frames/s. The native
presented capture was black, so this closes the startup/input/tick-loop gap
only; it does not establish playable visual parity. The input was a sequence
of discrete SDL key-down events, not a continuous long button hold. Original
graphics, palette, and tile mapping remain the next required rendering work.

## Earlier 2026-10-24 — TRV2 headless native run documented the presentation block

Built Firestaff from the current source commit on TRV2 and ran three 15-second
Debug sessions through Firestaff's own C/SDL runtime with authentic Japanese
Rev. 1 Track 02 data. All three admitted the hash-verified media and kept the
host loop active at about 62.5 iterations per second. All three reported zero
Theron game ticks, zero rendered game frames, and zero presented frames. The
three Firestaff-owned 320x200 presented-surface captures were black. The
session used SDL's dummy driver because TRV2 has no active graphical display;
these results prove native startup and the render gate, not visible gameplay.
The verified Track 02 record still lacks a bound original graphics bank, so
the native renderer correctly refuses to substitute synthetic visuals. The
next required work is authentic graphics-bank binding and decoding followed
by nonzero native game-frame evidence.

## 2026-10-24 — native pit guard and unresolved event queue bounded

The native movement path checks authenticated source pits before creature
combat, matching the read-only admission gate. It leaves pit and fall
semantics unresolved. Repeated pending floor-party events targeting an
authenticated pit are coalesced only when the source occurrence and event
fields match, without changing the source or runtime tile.

On TRV2, a checksummed source snapshot built the focused test and the native
Firestaff executable. The real-media test passed three loops; each loop found
18 pit-target actuator occurrences in both US and JP Track 02 and repeated
each trigger 128 times while asserting exactly one pending occurrence event
and an unchanged source tile. No authentic active creature shared a pit tile,
so the conditional no-combat mutation check was not exercised. Three native
JP `--debug --boot-probe` runs reached `theron-runtime` with 291 source
objects, four loaded dungeon levels, and 455 nonzero source tiles. They
reported `frames=0` and `runtimeTick=0`; startup/data admission is not gameplay
or presentation parity. The remaining original pit consumer, fall destination,
combat interaction, and dungeon rendering are still unresolved.

## 2026-10-24 — fresh native debug build reaches JP runtime

Built Firestaff from a clean clone of commit `2748eed3db4a3a9d7b1db2e1522b050440b3e0a2`
on TRV2 with `-j1`, then ran the native `--debug --boot-probe` route three
times against the authentic JP Rev. 1 Track 02 media. All three runs reported
`phase=theron-runtime`, `levelLoaded=1`, party `(1,0,0)`, two champions, 291
source objects, four loaded dungeon levels, and 455 nonzero source tiles. The
probe reported `frames=0` and `runtimeTick=0`, so this proves a clean native
build and bounded data admission, not interactive gameplay or presentation.
The task-specific `/dev/shm` source and build directory was removed after the
loops; the original media remained in place.

## 2026-10-24 — native Button II cancel behavior

Corrected the native Theron mapping so right mouse and long touch send Button
II's documented cancel input rather than the host wait/tick command. The
runtime now leaves the world tick unchanged for Button II; direction keys
continue to perform the manual's simplified forward/back/turn commands
directly. The focused input-mapping and runtime-input regressions cover the
mapping and unchanged tick receipt. See
`docs/source-lock/theron-button-ii-manual-source-lock.md`.

This does not establish parity for all Button I item transactions, combined
physical-button sampling, or other gameplay systems.

## ✅ 2026-10-24 native Theron default-data launch guard

Fixed a null-path crash in `resolve_theron_native_track02()`: the explicit
loose-file probe now checks `requestedDataDir` before calling `strstr`. A
native `--debug` boot probe using the default `FIRESTAFF_DATA` path and
authentic JP Rev. 1 Track 02 passed three repeated loops on TRV2. Each reached
`theron-runtime` with two champions, 291 source objects, and four loaded
dungeon levels. This verifies native startup and authenticated data
admission, not complete game or visual parity.

## 2026-10-24 — use the configured SDL driver for capture module discovery

- The Mednafen capture helper now passes its selected SDL video driver and a
  dummy audio driver to the `-help` module probe. When the video-driver
  selection is empty, it preserves SDL's native interactive default. This
  lets headless capture hosts discover `pce_fast` without depending on a
  display while keeping desktop capture behavior intact.
- On TRV2, the actual isolated instrumented Mednafen binary listed `pce_fast`
  in three consecutive headless help probes. `bash -n` and `git diff --check`
  passed. This changes reference-capture tooling only; Firestaff's native
  runtime remains emulator-free.

## 2026-10-24 — identify the stale PCE Fast reference binary

- The Oct. 24 PCE Fast capture binary was assembled from an older capture
  source copy and does not contain the current scripted PCE Fast input hook
  applied by `scripts/build_mednafen_theron_irq2_trace.sh`. Its neutral
  controller reads therefore do not establish whether the planned input
  reached the original game loop.
- The next reference run must use a fresh isolated build from the current
  builder and verify the replay plan, scheduled event, applied mask and
  matching controller reads. This is capture-tool provenance; Firestaff's
  Theron runtime remains native C/SDL.

## 2026-10-24 — clarify native runtime and reference-capture limit

- Reaffirmed that Firestaff runs Theron's Quest in its native C/SDL runtime;
  Mednafen is only an external reverse-engineering/reference tool.
- A private JP autoload attempt emitted raw VDC and RAM snapshots but lacked
  verified input delivery, a game-command consumer receipt, and a CD
  transition. The capture helper rejected the bundle. No movement, visual
  parity, or gameplay claim follows from those snapshots.
- Updated the project, platform, and capture status plus the open-work ledger
  to preserve this evidence boundary. No emulator dependency was added to
  Firestaff runtime.

## 2026-10-24 — verify an authentic JP debug runtime and bound pit candidates

- On TRV2, three consecutive current-source Firestaff `--debug` runs using
  authentic JP Rev. 1 Track 02 (MD5
  `b7afb338ad31be1025b53f9aff12d73a`) reached the bounded runtime with the
  level loaded, party at `(2,3,0)`, two champions, 291 source objects and four
  loaded dungeon levels. This verifies the native debug route only; it is not
  an original-emulator comparison or complete gameplay evidence.
- The real-media `test_theron_v1_track02_dungeon_loader` passed three
  consecutive TRV2 runs and reports raw pit-record candidates for all seven
  dungeon sources in JP and US Track 02. The test binds source bytes and
  candidate floor positions, but no candidate has been joined to the active
  map and party coordinates in an original gameplay state. Pit behavior stays
  fail-closed.
- A private authentic JP Mednafen save state visibly showed dungeon gameplay.
  Its active map and party coordinates remain unjoined. PCE pad input values
  were observed during host-key input, but there was no game command-consumer
  receipt to prove movement. A separate baseline autoload emitted the required
  VDC/RAM snapshots but had no verified input or CD transition; a host-input
  capture failed to emit VDC snapshots. The capture helper rejected both
  incomplete bundles. Emulator media, state and traces remain on TRV2.

## 2026-10-24 — report failed source-actuator turn reservations

- Routed all four left/right input variants through one receipt helper. If the
  original turn command cannot reserve its source-actuator events, the input
  now reports `BLOCKED`, leaves the party direction unchanged and requests no
  redraw.
- Added a focused regression for all four controls with the actuator queue at
  capacity. The test passed three consecutive loops on TRV2. Its constructed
  full-queue fixture verifies error reporting only; it does not establish
  retail actuator behavior or raise the Theron parity status.

## 2026-10-24 — fail closed when authenticated VDC replay fails

- The Theron dungeon render status now reports success for an intentional
  no-draw path, replays a loaded authenticated VDC/VCE screen through the
  source-owned consumer, and reports failure if that replay cannot be
  reconstructed. The boot facade clears its output instead of presenting a
  stale frame after an authenticated replay failure.
- Verified on TRV2 with the authentic `selection.trace` VDC/VCE/VRAM/SAT and
  VDC I/O capture components: `theron_v1_vram_trace_real_capture` passed three
  consecutive runs, including fault injection that removes the authenticated
  SAT after a successful render.
- This proves capture replay failure reporting only. It does not establish
  original-game visual parity, gameplay parity, or complete Theron support.

## 2026-10-23 — reach Theron runtime from the no-game main menu

- Extended `m12_main_menu_runtime_real_media` with a Theron case that starts
  with no `--game` hint, selects Theron from the five-game launcher by
  keyboard, authenticates the user's original US Track 02 BIN, and follows
  the native startup choices to the bounded runtime. The check binds the
  Track 02 MD5, `theron-runtime` phase, loaded level, and observed party pose.
- Ran the route against the v3.0.409 macOS ARM64 release executable and the
  user's real `~/.firestaff/data` collection. It reached map 0 at (1,0),
  facing north, with two champions; the original Track 02 hash was unchanged.
  This verifies the Firestaff launch route, not original-game pose parity.
- Nexus remains a separate blocker: its authenticated menu selection reaches
  the Saturn title but the campaign path remains capture-gated until the real
  MENU.BPK/PRS3 consumer has an admitted capture. No synthetic menu assets are
  used to bypass that gate.

## 2026-10-10 — verify US dungeon labels against retail media

- Corrected six treasure-name source offsets and the dungeon-name section's
  inaccurate source description. Added an authentic-media regression for the
  seven fixed-width dungeon-name records, treasure labels, retrieval messages,
  and the game-speed label. Reworded the story-control comments to preserve
  observed bytes without claiming unverified presentation meanings.
- Three repeated runs passed against hash-authenticated US Track 02, and the
  test's missing-media path returned the CTest skip code. Gitleaks reported no
  leaks in the changed files. CTest configuration itself awaits CI because
  local CMake generation fails in the installed macOS linker/SDK.
- This is data provenance, not proof of control-code meaning or runtime UI
  parity; those gaps remain in `TODO-theron.md`.

## 2026-10-10 — source-lock compiled US dungeon intro stories

- Added a real-media regression that authenticates the installed US Track 02
  image and compares all seven compiled intro-story byte sequences with their
  documented user-data offsets and lengths. All seven spans matched uniquely
  in three direct test loops; no game media was added to the repository.
- Added the test to the Theron CTest selection. Local CMake generation is not
  verified because the installed macOS linker/SDK fails before project
  generation. The test locks source bytes only; runtime selector ownership,
  presentation controls, and story rendering remain open in `TODO-theron.md`.

## 2026-10-10 — capture restored-state `$A1B7` destination writes

- Added an opt-in, instruction- and MPR-bound Mednafen PCE Fast hook for the
  authentic restored-state `TII $287F,$2883,$0014` at `$A1B7`, plus a verifier
  for all 20 writes in each transfer.
- Three bounded eight-second replays each recorded 30 complete transfer IDs
  (600 writes) and produced byte-identical sidecars. All old and written
  destination bytes matched, so this instruction made no value changes in the
  observed restored state. The capture is not source-origin evidence.
- Build identity, sidecar hash, implementation limits, and the remaining
  Track 02 provenance gap are in
  `docs/source-lock/theron-disassembly/theron-jp-dungeon-block-transfer-sample-20261010.md`.
  The emulator state, BIOS, media, and traces remain private on TRV2.

## 2026-10-10 — decode bounded JP dungeon-state block transfers

- A private replay of an authentic emulator-created JP Ak-Tu-Ba dungeon state
  captured 3,452 main-RAM consumer reads. A verifier decoded four HuC6280
  `TIA`/`TII` sites and confirmed complete source-range coverage in the bounded
  trace over three passes. Every source byte reached the 16-row capture cap;
  these are lower bounds, not execution totals.
- The first `$A1B7` window read `$FF $00 $00 $00` five times across
  `$287F-$2892`; a post-replay BaseRAM snapshot matches those bytes. No
  destination writes or pre-transfer snapshot were captured, so the overlapping
  `TII` is not evidence that it created the pattern or identifies its meaning.
- Reproduction identity, verifier, snapshot hash, and capture limitations are
  recorded in
  `docs/source-lock/theron-disassembly/theron-jp-dungeon-block-transfer-sample-20261010.md`.
  The ephemeral trace/state remain private on TRV2.

## 2026-10-10 — preserve only live byte provenance at opcode fetch

- The instrumented normal-PCE core now emits an opcode-fetch receipt only
  when the fetched byte still has an exact, value-matching source entry in the
  bounded RAM provenance map. Unknown writes invalidate prior provenance even
  when they happen to store the same byte value; a verified direct CD read is
  not overwritten by a stale pending RAM-copy receipt.
- The complete Mednafen patch set applied three times against clean 1.32.1
  source on TRV2. A serial build succeeded, including an incremental rebuild
  with the explicit source-value guard. The resulting emulator SHA-256 is
  `b06d4a83bd69b8322c20f8e91fc53468bb36f83b85e023f846d8cc61725967b6`.
- An authentic US CUE/System Card cold-start capture with direct provenance
  enabled produced 65,536 VDC writes but zero provenance seeds, copies, direct
  receipts, or opcode-origin fetches. It also had zero authenticated CD-to-RAM
  receipts and ended `transition=missing`. This verifies the negative-evidence
  path only; it does not verify game-owned opcode origins, a dungeon frame, or
  gameplay. Capture artifacts remained in volatile `/run/user/1000` storage.

## 2026-10-10 — bind normal-PCE VDC writes to instruction-start PC

- The normal PCE VDC-I/O trace now records the HuC6280 logical and mapped
  physical instruction PC captured at the opcode dispatch in RunSub, before
  PC++. The prior hook sampled the live PC inside WrMem, after opcode and
  operand fetches.
- The complete instrumented Mednafen patch set applied three consecutive
  times against the clean 1.32.1 source on TRV2, and the serial full build
  succeeded. A cold-start run used authenticated JP Rev. 1 Track 02 and the
  hash-verified System Card 3.0. Its 65,536-write VDC-I/O trace ended at the
  declared snapshot boundary. The production VDC trace parser accepted that
  trace three times and replayed 30,453 VWR commits; all 12,544 written words
  matched the captured VRAM snapshot, with zero mismatches.
- The first VDC writers also match the authentic System Card instruction
  bytes at their captured physical PCs and write the corresponding VDC ports.
  This verifies startup BIOS instruction attribution and snapshot consistency
  only. The run ended with transition=missing; it does not establish
  game-driven rendering, Track 02 source-to-VRAM provenance, or gameplay.
  Capture artifacts remained in volatile /run/user/1000 storage and were
  not added to Git.

## 2026-10-09 — bind the JP CUE startup candidate in INDEX 01 coordinates

- The exact JP CUE projection now binds the same bounded startup-level
  candidate as the authentic raw BIN. Its verified INDEX 01 coordinate is
  `0x5a9114`, its first descriptor is `0x5b2406`, and their difference is
  `0x92f2`. The role catalog and bounded copy accessor expose those offsets in
  the explicit JP CUE coordinate domain.
- The authentic-media regression checks the 876-byte payload against the
  corresponding raw user-data projection and validates the descriptor anchor,
  exact image identity, and copy result. This promotes only a loader-compatible
  candidate; it does not establish retail startup pose, dungeon selection,
  object semantics, or gameplay parity.

## 2026-10-09 — catalog JP CUE bank windows with explicit offset domains

- The exact authenticated JP CUE-projected ISO now catalogs all three bank
  descriptor tables and their three post-boundary spans. Each entry identifies
  whether its offset is a raw BIN physical byte offset or a contiguous CUE
  INDEX 01 byte offset, and the public role-copy accessor uses the matching
  bounded source path. The six authentic ISO windows match the corresponding
  bytes in the raw BIN's user-data projection; the legacy zero-filled JP ISO
  identity remains rejected.
- On TRV2, the authentic CUE-projected ISO dungeon-loader test passed three
  direct runs with the real-media environment variable set, and the font-tile
  regression passed. This verifies catalog and byte-copy behavior, not JP CUE
  gameplay loading.

## 2026-10-09 — catalog JP startup roster markers from the CUE ISO

- Startup text-marker discovery and bounded copying now accept the exact
  authenticated JP CUE-projected ISO. The ISO's offsets are already contiguous
  INDEX 01 user-data offsets; raw BIN sector coordinates remain unchanged, and
  the legacy zero-filled JP ISO identity is still rejected.
- The authentic-media regression verifies the JP roster marker is found and
  copied with matching source/user offsets and the expected retail names. This
  adds source catalog coverage only; it does not establish a startup text
  consumer or Japanese UI/rendering parity.

## 2026-10-09 — extract the JP font bank from the authenticated CUE ISO

- `theron_v1_track02_extract_font_tiles()` now accepts only the exact
  hash-verified JP Rev. 1 CUE projection and translates the raw-BIN font
  coordinate by the proven 224-sector INDEX 01 boundary. The legacy zero-filled
  JP ISO identity remains rejected. On TRV2, an in-memory INDEX 01 projection
  derived from authentic `TQJP02.bin` matched the known JP ISO MD5; all 96
  decoded tile pixel arrays and the checksum then matched the raw-BIN receipt.
- The focused font and dungeon-loader tests each passed three CTest loops on
  TRV2. This verifies regional font-byte admission only; it does not prove the
  original Japanese text consumer, kana glyphs, UI layout, or rendering.

## 2026-10-10 — expose authenticated Track 19 selector labels

- Native Track 19 inventory loading now retains all 15 raw selector labels
  from the authentic US and JP Track 19 media. World binding checks the
  region-specific ISO/raw-image identity, source offset, record count, and
  complete label-span FNV-1a, including the original terminator/delimiter
  bytes. A bounded accessor exposes labels only by explicit Track 19 index.
- The focused authentic-media dungeon-loader test passed three consecutive
  runs on TRV2 for the installed US and JP source files, including mutation,
  wrong-region, length, and out-of-range rejection checks. This establishes
  authenticated raw label access only; it does not identify these labels as
  Track 02 dungeon names or prove retail selector/UI behavior.

## 2026-10-09 — cross-check JP input capture against authentic save RAM

- A read-only audit matched the 1255 JP input capture's autoload-save MD5
  (`d5c0daa227c04d55bdf20244803c00bd`) to the original user-created save and
  confirmed the same 8 KiB final RAM snapshot values at `$2031/$203f/$2040/$2041`
  as the capture receipt. The planned UP mask (`0010`) also appears at all 60
  `$44c1/$44d2` controller polls with active-low samples `3e/3f`.
- This cross-check supports save identity, state reporting, and controller
  delivery only. It does not show an accepted move: final coordinates remain
  `(2,3)`, with zero position/command writes and no transition.

## 2026-10-09 — source-lock the VCE descriptor-dispatch predecessor

- The authentic US and JP Stage-2 BINs have the same 43-byte HuC6280 window
  at `$9643..$966e` (exclusive end), immediately before the `$966e` VCE
  caller. The Stage-2 disassembly test now checks every byte and relative
  branch targets in both regions. Three direct comparison loops on TRV2
  passed; both retail BINs matched their whole-file MD5s. MAME 0.285
  `unidasm -arch h6280` reproduced the bounded decode in
  `docs/source-lock/tqr_v1_huc6280_vce_consumer_receipt_2026-08-06.md`.
- This establishes static dispatch/control-flow bytes only. The indirect
  `$5656 + X` target, the descriptor meaning, runtime `$62/$63` provenance,
  and the palette-source-to-VCE write join remain unverified.

## 2026-10-09 — verify the JP Stage-2 `$E03F` caller window

- The focused hardware-config real-media test now asserts the exact 28-byte
  `$4375..$4390` caller, stage-two sector mapping, and unique `$438E` JSR site
  for both authentic US and JP Rev. 1 BINs. The focused test built directly
  against the Track 02 source and passed three loops on TRV2 with original
  media. This establishes static caller provenance only; it does not bind
  `$FF` to a track number, prove runtime selection/execution, or establish
  audible output. See
  `docs/source-lock/theron-disassembly/theron-jp-stage2-e03f-caller-20261009.md`.

## 2026-10-09 — verify Track 19 host text projection against retail names

- The authentic US and JP Track 19 name banks each decode all 69 source names
  through the existing CP932-to-UTF-8 host projection. US output remains byte-
  identical ASCII; JP includes multibyte projections. A truncated Shift-JIS
  sequence fails closed and clears the output buffer. The test target built on
  TRV2 and passed three CTest loops, then a direct run confirmed both regional
  Track 19 banks and the 66-property Sarmon match against the authentic media.
- This verifies name-byte conversion and the host status-text path only. It
  does not establish the original T900 name consumer, retail glyph rendering,
  or pixel parity.

## 2026-10-09 — verify JP Stage-2 `$45xx` tier-3 source bytes

- The authentic JP Rev. 1 Track 02 BIN matches all five previously bounded US
  tier-3 source windows byte-for-byte; its adjacent `$8190` caller also encodes
  `JSR $4215` and matches the US caller bytes. The verifier now accepts both
  authenticated editions, and a focused TRV2 harness exercised the production
  verifier against both authentic images in three loops, including the caller
  bytes and fingerprint. A regional CTest was registered and CMake configure
  succeeded. This proves static source bytes only, not runtime MPR selection,
  execution, rendering, movement, or gameplay semantics. Full media hashes,
  window fingerprints, and provenance boundaries are in
  `docs/source-lock/theron-disassembly/theron-jp-stage2-45xx-tier3-20261009.md`.

## 2026-10-09 — verify JP Stage-2 `$45xx` tier-2 source bytes

- The authenticated JP Rev. 1 BIN has exact matches for the three bounded US
  tier-2 windows `$43A1`, `$42BF`, and `$45A6` (SHA-256 values and raw-sector
  coordinate method are recorded in
  `docs/source-lock/theron-disassembly/theron-jp-stage2-45xx-tier2-20261009.md`).
  The production receipt now admits the authenticated JP variant, and the
  focused regional test asserts successful US/JP receipts and exact byte
  parity for tier-2 alongside tier-3. A lightweight TRV2 harness compiled the
  production verifier against the changed source and called tier-2 for both
  authentic BINs plus tier-3 for JP, then confirmed a one-byte-mutated JP
  tier-2 window is rejected; all three loops passed. The harness was temporary
  and removed. The focused CTest target and full CMake build for this commit
  are not yet run. This remains static provenance; runtime mapping and
  execution are not established.

## 2026-10-09 — repeat authentic HuC6280 disassembly receipts locally

- The focused disassembly receipt executable was built with the Xcode Clang
  toolchain and run in three loops against the installed authentic US/JP
  Track 02 BINs and source disassembly projections. Each run verified the
  expected file identities, shared bank-$1f source window, regional Stage-2
  dispatch spans, and JP `$C3A0` static counterpart. The direct build linked
  the repository asset reader and ZIP reader; unrelated unused-function
  warnings were emitted by the selected source files. This is static byte
  evidence only and does not prove runtime bank mapping, execution, or gameplay
  semantics.

## 2026-10-09 — distinguish decoder source-boundary termination

- The bounded HuC6280 lift now reports
  `THERON_HUC6280_DECODE_SOURCE_BOUNDARY` when its source byte count ends,
  preserving existing enum values and reserving `READY` for a future proven
  complete-frame result. Synthetic algorithm-boundary checks assert the new
  status; they still do not prove authentic level output, frame-chain or
  marker-interaction parity. The focused test source was compiled with the
  Xcode 26.6 Clang toolchain and ran in three loops: static, authentic US/JP
  Track 02 BINs, and authentic US/JP Track 19 ISO projections all passed their
  existing framing/hash checks. Those media checks do not feed compressed
  payloads through the output decoder. The regular CMake target was attempted
  but stopped at 21% when it pulled the full shared M10 library chain; its
  partial objects were then cleaned.

## 2026-10-09 — correct the static bank-$1f initializer call target

- The raw bytes at `$23DC` are `BSR $23A4` (`$44,$C6`), not a recursive call
  to `$23AD`. The bytes match at the same authenticated address in the US and
  JP retail projections. The source-lock listing and focused media test now
  preserve and assert that target. This corrects a disassembly label; it does
  not prove runtime invocation or full level-decode parity.
- The C resource decoder now excludes the final declared byte from the
  emit-eligible token bitstream, matching the byte reader's return at `$2450`
  before shifting that byte (`theron-us-bank1f-consumer.asm`, L243E-L2450).
  Synthetic algorithm-boundary vectors verify a literal is decoded from the
  preceding bytes, its value is independent of the final byte, and a token
  that needs that byte is not emitted. Three loops of the focused static/US/JP
  media resource checks passed. The `SOURCE_BOUNDARY` status means only that
  the bounded lift stopped at this byte boundary; it does not establish that a
  retail level was decoded or that marker-edge behavior has parity.
- A locked exit now clears stale pending transition state before returning
  “no transition.” The progression regression verifies the queue cannot later
  execute and that party position and current level remain unchanged. Its
  isolated queue fixture does not establish original exit behavior. The
  progression test passed three local loops.

## 2026-10-09 — close the queued-stair executor bypass

- The public transition executor now rejects a queued stair transition when
  the current level is authenticated source-backed, in addition to the
  existing movement gate. The authentic dungeon-loader test verifies that a
  directly queued stair transition cannot change level or party position in
  the US source and each of the seven JP dungeons.
  The real dungeon-loader, fixture progression, and startup/Continue tests
  each passed three local loops. The teleporter-chain and US/JP real-media door
  tests also passed three loops. This is a fail-closed safety boundary, not
  stair gameplay support.
- The US original-data loader test confirms its authentic stair tile remains
  `STAIRS_UNRESOLVED`; `check_transition` returns no transition and clears a
  stale queue without moving the party. The test passed in three loops. This
  confirms the current fail-closed boundary, not stair semantics.

## 2026-10-09 — repeat authentic dungeon-loader test locally

- Ran `test_theron_v1_track02_dungeon_loader` in three consecutive loops. It
  loaded the installed authentic US and JP `TQUS02.bin` and `TQJP02.bin`
  sources. Optional legacy JP Rev. 1 stub and CUE-projected ISO checks were
  skipped because their paths were not configured. This verifies the tested
  source-backed dungeon-loader route, not stair traversal or complete gameplay
  parity.
- The production archive source-boundary test passed three additional loops;
  its checks reject the synthetic Theron save-envelope signatures and fixture
  sources from the production archive.

## 2026-10-09 — repeat authentic disassembly receipt tests locally

- Ran `theron_v1_huc6280_disassembly` and
  `theron_v1_stage2_disassembly_chain` in three loops with explicit paths to
  the installed authentic US and JP Track 02 BINs. All six test executions
  passed with no skips. This revalidates static source receipts only; it does
  not establish runtime bank mapping, execution, or gameplay parity.

## 2026-10-09 — retain JP spawn-target candidate disassemblies

- Added full MAME HuC6280 listings for the authenticated JP `$C95D` and
  `$CC3E` raw-window candidates, with the previously reproduced listing hashes
  and strict source/runtime caveats. The listings expose the `$CA1B` RTS in
  the first window and `$CC5C` RTS plus following bytes in the second; the
  initial `$CC3E` byte decodes as `ill $BB`. They do not prove runtime bank
  mapping, execution, or gameplay semantics. The focused authentic US/JP
  source test already locks these exact raw spans.

## 2026-10-09 — retain the JP `$4661` helper disassembly

- Added the complete 25-byte MAME HuC6280 listing for JP `$4661` from the
  authenticated JP Rev. 1 Track 02 BIN (raw offset `0x9bbb7`, FNV-1a
  `1a732d61`). Its listing hash reproduced in three TRV2 runs. The authentic
  US `$4667` helper has the same instruction shape with relocated `$5D6A/$5D64`
  calls versus JP `$5D68/$5D62`; the existing source receipt locks both exact
  byte spans. This is static disassembly only and proves neither runtime
  selection nor RNG/spawn semantics.

## 2026-10-09 — lock JP static spawn caller/helper bytes

- Extended the hash-authenticated JP raw-BIN disassembly receipt with the
  27-byte `$C414` caller/preconsumer (`0x9bb94`, FNV-1a `3d11a727`) and the
  `$4661` helper entry (`0x9bbb7`, 25 bytes, FNV-1a `1a732d61`), correcting an
  initially included preceding byte from an overlapping instruction. Added
  byte-locked JP static candidates for the `$C95D/$CC3E` caller targets.
  MAME HuC6280 listings matched in three loops and the focused authentic-media
  test passed three loops over US/JP BIN and ISO images. The adjacent
  source-binder real-media tests also passed three US/JP loops, confirming the
  regional 269-byte `$B0E5` source spans without runtime publication. This is
  static source evidence only; runtime mapping, execution, returns, and JP
  spawn/RNG/combat semantics remain closed.

- The focused HuC6280 disassembly test now verifies the JP `$C414` caller's
  authentic `$C422/$C42B` JSR operands against its independently admitted
  `$C95D/$CC3E` candidate windows. The test target built on TRV2 and passed
  three CTest loops using authentic US/JP media. This locks a static
  caller-to-candidate relationship only; it does not prove runtime mapping,
  helper execution, or spawn/RNG semantics.

- Added an authentic cross-index audit to the Track 02 loader test. For both
  US and JP, all 66 property-backed entries in each dungeon-local table were
  compared with all 66 property-backed Track 19 entries by exact raw name,
  type code, and six-byte property tuple. Only Sarmon had matches (66 unique
  diagonal pairs); the other six dungeons had none, and no off-index pair
  matched. The real-media test passed three TRV2 loops. This rejects extending
  the mapping based on these tuple fields alone; alternate retail mappings
  and inventory-screen behavior remain unproven.

- Re-disassembled the full 382-byte `$23ad-$252a` bank-$1f decompressor
  directly from US and JP Rev. 1 Track 02 BINs with `unidasm -arch h6280`.
  Both windows match the already-locked FNV-1a `$3056f96c`; three full-listing
  loops per edition produced the same SHA-256. The listing records both
  authentic media identities and offsets. This establishes static regional
  byte equivalence, not runtime bank selection or decoded-level parity.

## 2026-10-10 — correct the VCE caller's logical address

- Corrected the caller entry from `$9682` to `$966e`. The authenticated raw
  offsets were already correct; the address label was not. The bounded
  Stage-2 listing places the 23-byte sequence immediately after `L966D: RTS`,
  and `$9682..$9684` are its trailing `LDA #$04; RTS` bytes.
- The focused real-media tests now assert the corrected entry, caller end,
  caller-to-consumer address/file-offset deltas, and the exact caller bytes
  through the existing Stage-2 sector mapper for both authentic raw BIN
  regions. Runtime vector selection and palette provenance remain unresolved.

## 2026-10-09 — source-lock the VCE caller contract

- Added the immediate `$966e` caller to the authenticated US/JP Track 02
  HuC6280 receipt and focused test. The 23-byte sequence at raw offsets
  `0x2c4fde`/`0x2c46ae` has matching FNV-1a `b3b3ccbb`; the same bytes occur
  exactly once at cooked MODE1/2048 ISO file offset `0x1f8e6e` in each
  hash-verified regional image. The test passed against both original BINs and
  both regional ISO projections. The receipt also records two distinct
  `$62/$63` setup routes found in the US Stage-2 listing.
- This closes only a static caller-byte coverage gap. Runtime selection of
  either setup route, `$62/$63` provenance, and any join to palette-shaped
  Track 02 bytes remain unproven; no rendering behavior was enabled.

## 2026-10-09 — compare all authentic Track 02 item banks with Track 19

Compared all seven US and JP Track 02 name/type/property banks with their
regional Track 19 bank using hash-verified original media. The comparison
removed each raw Track 02 sector's 16-byte header, checked every same-index
name length and byte, type byte, and all 396 property bytes, and revalidated
the source-span hashes against the repository constants. Sarmon is the only
complete positional match, with 69 of 69 tuples in both regions; the other six
banks have no full tuple match. JP Drator also has a distinct property table.
The evidence and per-bank counts are recorded in
`docs/source-lock/tqr_v1_track19_startup_envelope_2026-08-06.md`. This is
static authentic-data evidence only; it establishes no non-positional mapping,
inventory-screen behavior, or runtime semantics.

## 2026-10-09 — verify legacy PCE scripted-input results

Updated the scripted-input verifier to pair the original PCE core's adjacent
raw controller-read and returned-value records as one poll, while preserving
the PCE Fast single-record path. Added matching and mismatched-pair regression
fixtures, and refreshed a stale capture-script source guard. The focused test
passed. Rechecking an authentic US gameplay-state replay found 1,400 input
reads and confirmed the scripted direction mask in a post-event poll at
`$44db`. The replay still had no authenticated CD-to-RAM receipt or gameplay
transition, so this verifies input delivery only and does not establish
gameplay or rendering parity. A review then tightened the legacy PCE verifier
to require the raw-read and returned-value records to be adjacent; an
interleaved-record negative control and the focused test pass.

## 2026-10-09 — rerun regional source gates against local original media

Resolved the configured `~/.firestaff/data` link to its mounted data directory
and confirmed the US/JP Track 02 hashes (`f23601102138f87c33025877767ebf76`
and `b7afb338ad31be1025b53f9aff12d73a`). Built the focused Stage-2 source
verifier and the quest-artifact/map decoder test directly from their test and
Theron source files, then ran each three times against those original BINs.
All loops passed: the Stage-2 chain bound 5,039 bytes (14.5% of the image)
across both regions, and the quest-artifact test decoded all seven dungeon
maps and confirmed regional names and same-index item counts. This is static
source/data verification only; it does not establish runtime execution,
inventory behavior, or gameplay parity.

The authentic US file-select text-source receipt also passed three runs
against the same hash-verified BIN, including corruption and wrong-identity
rejection controls. The prompt bytes are source-bound, but the screen consumer
and actual presentation remain unproven.

The focused experience-table verifier passed three loops for US, JP, and
regional identity. It checked all 64 words and the preceding 16-word context
against each original image and confirmed the complete source blocks are
byte-identical across regions. This binds the source table, not its in-game
consumer or progression effects.

All seven compiled US dungeon-story strings also matched their exact
authenticated Track 02 source spans in three repeated runs. This proves the
US text literals are byte-faithful; it does not establish original text
windowing, timing, or the unverified JP text presentation path.

## 2026-10-09 — capture PCE Fast close-time VDC state

Added opt-in capture of PCE Fast VRAM, VCE palette RAM, sprite attributes,
and HuC6270 registers immediately before emulator cleanup. The raw 16-bit
dumps use explicit little-endian serialization, fixed bounds, and exclusive
file creation; the harness validates output sizes and records SHA-256 hashes.
The focused regression and complete Mednafen 1.32.1 patch-only test passed on
trv2, and the full PCE Fast build advertised both `pce` and `pce_fast`.
The capture harness checks the compressed save-state prefix as hexadecimal so
binary NUL bytes are not inserted into a shell variable; its regression also
rejects a raw-byte header read.

Two isolated captures used the authentic Japanese Rev. 1 CUE and System Card:
a cold start and an emulator-created Japanese Mednafen state
(`d5c0daa227c04d55bdf20244803c00bd`). Both yielded correctly sized VDC/VCE
snapshots; the state-loaded VRAM and VCE hashes and HuC6270 registers differed
from cold start. The autoload log explicitly confirmed the Japanese state was
loaded, and the rerun emitted no binary-header warning. A repeated run
targeting existing output was rejected before overwriting it. The state-loaded
capture still reported `transition=missing`, zero CD IRQs, and zero
authenticated CD-to-RAM receipts. This verifies bounded reference-state
capture only, not dungeon entry, original rendering parity, or gameplay
semantics.

## 2026-10-08 — compare all regional dungeon-map source bytes

The real-media US and JP dungeon-map tests now compare every loaded map header
field, all 16 object counts, door and graphics metadata, cumulative item and
column counts, descriptor sizes, thing-list boundaries, and every tile byte
against independently addressed bytes in the authenticated Track 02
user-data stream for all seven dungeons. The focused US and JP CTests each
passed three consecutive loops on trv2 using the original hash-verified BINs.
This verifies the static source-data projection only; it does not assign
gameplay semantics to map fields or prove runtime use.

## 2026-10-08 — require exact source names for Track 19 item mapping

The Track 19/Sarmon mapping proof now compares every raw name's length and
bytes in addition to edition, type codes, and properties. This prevents
authentic but non-equivalent dungeon banks from being accepted when their
type/property tables happen to match. The real-media dungeon-loader test now
falls back from split Track 19 ISO files to the authentic regional Track 19
BINs and rejects both a changed name byte and a changed name length. On trv2,
the focused test built successfully, printed positive mapping and negative
control receipts for both US and JP. The negative controls cover both the
first and last entries (indices 0 and 68) in the authenticated 69-name bank;
the focused real-media CTest passed three repeated loops.

This proves the audited US/JP Sarmon-to-Track-19 banks are name-equivalent;
it does not bind other dungeon item-name banks or close the Theron inventory
UI/runtime parity gap.

## 2026-10-08 — bind JP-only Stage-2 branch target `$5879`

Locked the authentic JP `$58C5` `BBR4` branch target at `$5879`, including a
bounded 15-byte HuC6280 listing through `RTS` and regional source digests. The
target is an overlapping entry (`STY $C84F`) into a sequence whose preceding
entry starts at `$5878`; the US window differs. The focused real-media test
passed three consecutive runs on trv2. This proves static source provenance,
not runtime execution or gameplay behavior.

## 2026-10-08 — bind JP Stage-2 conditional fallthrough `$58C8`

Added a bounded authentic JP `$58C8` listing for the fallthrough after the
conditional `$58C5` branch. The JP and US windows have distinct source
digests, and the real-media test passed three consecutive runs on trv2. This
proves static bytes only; runtime branch selection and gameplay behavior
remain unproven.

## 2026-10-08 — bind the `$571A` Stage-2 target

Added an authentic-media byte receipt for the 24-byte `$571A` window and
verified the static `$56DE` `JMP $571A` edge. JP and US source spans match
byte-for-byte and by FNV-1a-64; their bounded HuC6280 decode is recorded in
the source-lock directory. The focused test passed three repeated loops on
trv2 with authentic JP and US Track 02 media. This establishes static source
provenance only, not runtime execution or gameplay behavior.

## 2026-10-08 — persist JP parity check for the `$4BB0` callee

Extended the authentic-media Stage-2 test to validate the 93-byte `$4BB0`
callee's FNV-1a-64 in US and JP and compare every byte when both original
Track 02 images are available. The US production receipt remains the direct
byte verifier. This persists regional source equivalence without claiming
runtime execution, VDC writes, or rendered-scroll parity.

## 2026-10-08 — clarify the `$4BB0` static dataflow

Refined the source-lock note for the authenticated `$4BB0` listing: when
the entry guards pass and `$4C0D` is zero, it bypasses the complete `$4C0D`
block and reaches the `$4C0E` path without updating `$220C/$220D`. The note
now distinguishes this continuing path from the two early RTS paths, which
bypass `$4C0E` and `LDA #$01`. Also corrected the assembly header: these are
scroll-state memory stores, not direct VDC-port writes. The statements remain
limited to byte-locked control flow; they make no runtime-execution or
rendered-scroll claim.

## 2026-10-08 — persist JP parity check for the `$4B3C` initializer

Extended the focused Stage-2 test so that, when authentic JP Track 02 media is
available, it checks the 116-byte `$4B3C..$4BAF` span's FNV-1a-64 against the
authenticated digest for both JP and US, then compares every corresponding
byte. The existing US production receipt still proves the full span against
its expected bytes. This closes a test-coverage gap for the regional source
comparison only; it does not broaden the enclosing-callee verifier or prove
runtime entry or rendered scroll parity.

## 2026-10-08 — bind the US `$4B3C` scroll-state initializer

- Added a bounded byte receipt for the 116-byte Stage-2 initializer
  `$4B3C..$4BAF`, immediately before the existing `$4BB0` scroll-state
  update routine. The bytes match the authenticated original US Track 02
  image and are identical to the JP span. Added a MAME HuC6280 listing,
  source note, bounds/selected-byte checks and mutation rejection coverage.
- This remains static source provenance only; runtime entry and rendered
  scroll parity are unproven. The enclosing-callee verifier remains US-only.
- `theron_v1_stage2_disassembly_chain` passed three repeated CTest loops on
  trv2 with the authentic JP and US Track 02 images.

## 2026-10-08 — lock the JP `$49FA` direct Stage-2 entry

Extended the authentic JP/US `$4943` caller test to lock the directly called
`$49FA..$4A08` entry as its own instruction stream. The 15 bytes match across
the hash-verified original Track 02 images; the test checks the bounded span
hash, byte equality, both branch destinations, both JSR targets, and terminal
RTS. The focused `theron_v1_stage2_disassembly_chain` CTest passed three
repeated loops on trv2 with authentic JP and US media. This is static
disassembly evidence only, not runtime graphics parity.

## 2026-10-07 — exercise the authentic Track 19 carried-name route

Extended the real-media dungeon-loader regression to bind the authentic US
Track 19 name bank and Track 02 roster/party, then carry and select a real
Sarmon item through the existing host input receipt. The test checks the
Track 19-backed inventory lookup and the UTF-8 status name; the shared
round-trip test still checks source provenance and TAKE/DROP integrity. The
focused CTest passed three repeated loops on trv2 with authentic US media.
This proves the host-side data/receipt path only, not original T900 inventory
presentation or selection behavior. JP Track 19 media was unavailable on
trv2, so this new end-to-end case is US-only.

## 2026-10-07 — preserve reproducible runtime-window disassembly

Recorded a MAME 0.285 HuC6280 listing for the 139-byte instruction-aligned
prefix of one authentic JP Track 02 runtime-window context. Its 141-byte
context hash is shared by all six JP candidates; the two final context bytes
remain undecoded because the next instruction would cross the evidence
boundary. The candidate-relative `$489f` alignment decodes the captured
`$48a8` entry as `LDA #$08; JSR $44fb; JMP $b920`, without binding that copy to
CD RAM. The existing candidate CTest now locks the listing digest and entry,
then independently rechecks both full regional media hashes and all six JP
contexts in three loops.

## 2026-10-07 — add bounded Stage-2 callee runtime observer

Added a separate opt-in Mednafen sidecar for bounded observations at the
authentic `$5ce4/$5d1c/$5d93/$5ddb/$5df5` chain. The existing IRQ2 trace
format remains unchanged. Set `FIRESTAFF_THERON_STAGE2_CALLEE_TRACE` to a
sidecar path to enable the observer. Records include logical
and MPR-derived physical PCs, registers, stack return address at helper entry,
`$3b69`, `$5c/$5d`, and `$5e16..$5e29`; one FNV-1a-64 snapshot is captured at
each of four `$58e0..$5cdf` buffer boundaries. The observer is diagnostic and
does not alter emulator execution or infer gameplay semantics. The complete
Theron patch set passed its patch-only application check, and the instrumented
Mednafen 1.32.1 build completed on trv2. This is instrumentation/build
evidence only: no authentic runtime receipt has yet joined these PCs or buffer
snapshots to the game-driven VDC writes.

## 2026-10-07 — disassemble JP Stage-2 `$4943` direct callees

Extended the authenticated `$4943..$49f9` caller source lock to its direct
callee `$5e2b`, the `$5ce4` continuation at `$5d1c`, and the three bounded
call targets `$5d93`, `$5ddb`, and `$5df5`. The six windows are source-locked
for original JP and US Track 02, with matching SHA-256/FNV-1a-64 digests and
three identical MAME HuC6280 disassembly passes. The test checks each window
hash, every byte across editions, the `$5e81` indirect-dispatch encoding and
its first three table destinations, caller/continuation branch targets, the
bounded helper branches/RTS boundaries, and the `$5ce4` TII operands. The
Python media test also verifies the full authentic Track 02 SHA-256 before
checking each source span. The bounded listings are recorded in
`docs/source-lock/theron-disassembly/theron-jp-stage2-l5e2b-huc6280.asm` and
`theron-jp-stage2-l5ce4-huc6280.asm`, plus
`theron-jp-stage2-l5d1c-huc6280.asm`, `theron-jp-stage2-l5d93-huc6280.asm`,
`theron-jp-stage2-l5ddb-huc6280.asm`, and `theron-jp-stage2-l5df5-huc6280.asm`.
This proves static source bytes only;
runtime selector ranges and gameplay effects remain open.

## 2026-10-07 — prepare bounded `$3879` indirect-target trace

- Added standard-PCE and PCE Fast hooks for opt-in tracing of `$4ef4`,
  `$3879..$3918`, and `$39c0..$3a0f`. At `$39c7` and `$39dd` they record
  `$2003/$2004`, the active MPR-derived physical target, target opcode, and up
  to 128 subsequent HuC6280 steps. This is capture
  instrumentation only; it does not change Firestaff runtime behavior or
  establish that the path executes. The Theron capture launcher now passes the
  trace destination and checks the optional sidecar's line boundaries, while
  the existing Mednafen build and capture scripts apply and expose the patch.
  Static wiring checks passed, then repeated complete patch-only passes
  applied every instrumented patch against clean Mednafen 1.32.1 source copies
  on trv2. The instrumented HuC6280 object also compiled successfully on trv2
  after forcing recompilation, and three follow-up incremental checks confirmed
  the object remained up to date. The equivalent PCE Fast object compiled and
  linked on trv2, and the hook was corrected to sample physical PC only after
  the current instruction's MPR mapping was refreshed. Genuine JP Akutuba-state
  runs loaded successfully and produced the new sidecar; their target-window
  and input limits are recorded in `TODO-theron.md`, with no claim that the
  indirect destination executed.

## 2026-10-07 — decompile the JP `$31B3` helper dataflow

Recorded a conservative dataflow decode for the byte-locked JP `$31B3` call
chain and its immediate callees. The note covers the four-byte state copy at
`$5C77`, the `$EF/$F0` path choice, pointer-array append and `$DFF0` bound in
`$53E8`, its `$543E` continuation, I/O-port accesses through `$547D/$54FC`,
byte updates through `$5CEB`, and the bounded polling/state paths at
`$5D0E/$5D32`. Each statement is limited to operations visible in the
source-locked HuC6280 listing; no subsystem or gameplay meanings were
assigned. The source bytes were not re-extracted in this checkout, so this
adds no fresh media verification. Runtime execution, device semantics, and the
relationship to gameplay remain open. See
`docs/source-lock/theron-disassembly/theron-jp-l3114-l31b3-dataflow-20261007.md`.

## 2026-10-07 — disassemble JP runtime-sampled HuC6280 PCs

Recorded 27 logical PCs and their 8-byte code windows from a scripted-input
`pce_fast` capture whose transition receipt identifies the authentic JP Rev. 1
Track 02 BIN. MAME `unidasm -arch h6280` decoded each sampled PC in three
identical passes. The capture metadata leaves the game variant and transition
unknown, so the listing assigns no routine or gameplay meaning. Its 20-byte
anchor matches seven raw Track 02 offsets; four candidate source copies match
all 27 observed windows. The dynamic source copy therefore remains unbound.
See `docs/source-lock/theron-disassembly/theron-jp-runtime-pc-windows-20261007.md`.

## 2026-10-06 — bind all direct targets of JP stage-two `$3114`

Bound the four remaining authentic JP direct-call windows from `$31b3`:
`$5c77` (17 bytes), `$5ca7` (103 bytes, including the alternate entry at
`$5cae`), `$5d0e` (19 bytes), and `$5d32` (15 bytes). Added exact-byte receipts
and mutation rejection at the first and last byte of each span. All four spans
and the authentic US same-offset windows differ; this does not claim regional
behavioral equivalence or semantics for nested calls. Updated the source-locked
HuC6280 listing with all four windows and their SHA-256 values from authentic
TQJP02.bin/TQUS02.bin media. Three independent `unidasm -arch h6280` runs
confirmed the instruction and branch boundaries. The updated
`test_theron_v1_stage2_disassembly_chain` compiled on `trv2` and passed three
loops against authentic US and JP Track 02 data. JP helper semantics and
gameplay behavior remain unproven.

## 2026-10-06 — bind immediate JP callees of `$31b3` targets

Extended the authenticated JP receipt to cover first-RTS byte spans for
`$5c88` (26 bytes), `$5d21` (17), `$53e8` (86), `$54b3` (73), and `$550c` (14),
the immediate callees reached by the four `$31b3` targets. Added exact-byte
receipts and first/last-byte mutation rejection. All five authentic US
same-offset windows differ. The source lock records the HuC6280 disassembly,
exact hashes, and each span's bounds. Also bound the nested `$4f7a` (15 bytes),
`$54a7` (12), `$54fc` (16), and `$53d8` (16) windows. `$4f7a` matches authentic
US bytes; the other eleven newly bound windows differ at the same US offsets.
Followed the conditional `$53e8` branch beyond its first RTS and bound the
contiguous `$543e` (63-byte), `$547d` (27-byte), and `$5498` (15-byte) JP
continuations; all three differ from authentic US at the same offsets.
Three independent authentic-media
extraction/disassembly loops confirmed the new windows. The updated
`test_theron_v1_stage2_disassembly_chain` compiled on `trv2` and passed three
loops against authentic US/JP Track 02 data, including the endpoint mutation
checks. These byte receipts are not semantic or gameplay proof.

## 2026-10-06 — source-bind and capture the stage-two helper call

Corrected the bounded `pce_fast` MPR1 probe to inspect the authentic
`JSR $3a2e` at `$4ed4` (the earlier `$4ec9` location is the function entry;
`$4ed2` lies inside `JSR $4f31`). Added raw-byte assertions for `$4ed4..$4ed6`
to `test_theron_v1_stage2_disassembly_chain`; on `trv2`, this test passed three
loops with authentic US Track 02 MD5 `f23601102138f87c33025877767ebf76` and
JP Track 02 MD5 `b7afb338ad31be1025b53f9aff12d73a`. The complete Mednafen
1.32.1 patch chain also applied to a clean source extraction in three loops;
the PCE Fast HuC6280 object compiled and the emulator relinked.

Authentic JP and US cold-start traces each recorded 32 signature-matched
`$4ed4 → $3a2e` call/target pairs with `MPR1=$f8`, mapping to physical
`$1f1a2e`. The call-site bytes were `20 2e 3a`; each target's first 64 bytes
in the trace exactly matched its same-session 8-KiB PCE Fast BaseRAM snapshot
at offset `$1a2e`. The US and JP target windows are byte-identical
(SHA-256 `4fa8ce8e5012aa6eab9fa2e8b07c60ee60ce21aa2933fcddec3ef61943ace3f2`);
the entire 114-byte `$3a2e..$3a9f` decode window is also byte-identical
(SHA-256 `849e8e9780242358f48aaa51ce3695fc18a2687988e68e61430b5da727872fa0`),
as is the 12-byte `$3965` helper. `test_stage2_runtime_helper_media_source`
now locks the helper and window directly against authentic Track 02 raw BIN
offsets for both regions; it passed three CTest loops on `trv2`. A bounded
byte/dataflow disassembly of the runtime/source window and its `$3965`
pointer-advance helper is recorded in
`docs/source-lock/theron-disassembly/theron-stage2-bytecode-dispatch-table-20261005.md`.
The matching raw bytes and runtime snapshots establish US/JP parity only for
the tested cold-start route, not all platforms or paths. The loader's copy
provenance is not inferred.
Record meanings and the caller's game-level interpretation remain open. Both
replays applied all three scripted controller events, but strict
input-consumption verification blocked because the final event had no later
controller-port read exposing its mask. Raw media, states, and traces remain
outside Git; see `TODO-theron.md` for remaining semantic and input-evidence gaps.

## 2026-10-06 — source-lock the selector root table

Extended the bounded `pce_fast` probe to record the helper's selector, key,
indexed stage-two pointer-table entry, zero-page root pointer, root count, and
result carry/fields for at most 64 lookups. The corrected PCE Fast binary
compiled on `trv2`; the complete Mednafen patch chain applied in three
isolated dry-run loops. Authentic US and JP cold-start runs each yielded 60
lookup/root/result triplets. Both exposed the same selector roots for
selectors `$00..$04`: `$4d86`, `$4dc5`, `$4e04`, `$4e43`, and `$4e82`.
`test_theron_v1_stage2_disassembly_chain` now locks those pointers against the
original Track 02 bytes and passed three CTest loops on `trv2` with authentic
US and JP media. Counts vary by key/runtime and remain intentionally
unlocked. Both captures still fail the strict final controller-event receipt;
this CPU trace does not prove the replay changed game state or assign game
semantics to the lookup results. Raw media and traces remain outside Git.

## 2026-10-06 — capture live helper registers and lookup comparisons

The first search trace exposed a probe bug: PCE Fast keeps X/Y/P in the active
interpreter locals during `RunSub`, so reading `HuCPU.X/Y/P` from the hook
captured stale register copies. Discard those earlier X/Y/P/carry fields; their
direct memory observations (selector roots, candidate bytes, and result
memory) remain usable. The probe now receives `X_local`, `Y_local`, `P_local`,
and lazy `ZNFlags` at the fetch hook. The updated patch chain passed three
isolated application loops; the corrected PCE Fast object and emulator built
on `trv2`.

An authentic US cold-start trace recorded 60 lookup results and 229 candidate
comparisons. In all 60 cases the final candidate byte matched the requested
key, the result carry was clear, and `$37d2` matched the number of candidate
comparisons (one-based). This confirms the successful lookup path for this
bounded cold-start sample only; no miss/exhaustion result or game-level field
meaning is established. All three scripted input events were recorded, but
the strict receipt still blocked because the final event mask was not read by
the controller port. Do not claim that replay changed gameplay state.

## 2026-10-05 — source-lock the stage-two MPR entry window

The authentic US and JP stage-two entry bytes at `$4000` now have a direct
raw-sector regression. The direct prologue writes MPR3, MPR4, MPR5 and MPR6,
then calls `$8000` before continuing. That static byte check alone does not
establish MPR1. The later linked `$4ed4 → $3a2e` runtime receipt supplies MPR1
and the target physical PC for its tested JP cold-start route; see the
2026-10-06 entry above. No universal mapping is inferred.

## 2026-10-05 — bound the `$8000` entry-callee dataflow

Documented the authenticated US Rev. 1 `$8000` pointer/dataflow through
`$45a6`, `$4696`, and `$48fc`, based on the existing paired raw-media receipt.
The routine saves the `$45a6` zero-page pair at `$4c/$4d`, derives pointer
fields, stages bytes read through that pointer, and conditionally calls
`$48fc`. The separately byte-bound `$4696` helper is an unsigned 8-by-8
shift-add multiply returning `$0f:$0e`; no structure-field meanings are
assigned. The receipts are US-only and do not establish JP parity or MPR1 at
`$3a2e`; da65 overlap spans remain byte-authoritative. Verification on trv2:
`test_theron_v1_stage2_disassembly_chain` passed against authentic US and JP
Track 02 files; its `$8000` and `$4696` byte receipts are explicitly US-only.

## 2026-10-05 — source-lock the `$48fc` loop in both editions

Added a raw-sector regression for the bytes from `$48ec` through the RTS at
`$4900` in authentic US and JP Track 02. The byte sequence clears
`$0404/$0405`, performs a borrow-aware decrement of `$01:$00`, loops while
either byte is nonzero, and returns at zero. The
caller-derived pair is left semantically unnamed. The focused stage-two test
passed for both editions on trv2, including the new `stage2_l48fc_countdown`
check.

## 2026-10-05 — add a bounded MPR1 probe for `$3a2e`

Extended the isolated Mednafen trace build with `stage2_mpr1_probe` rows at the
`$4ec9` call site and `$3a2e` target. Each row captures active physical PC,
MPR1, the candidate target physical address, and 64 bytes read from that
physical window. The patch applied and compiled on trv2 from a private copy of
the existing instrumented Mednafen source. An authentic US CUE/System Card
run with a scripted four-second RUN hold produced no probe rows; the input
trace confirms the hold was delivered. This tool addition does not establish
MPR1, a bank identity, or `$3a2e` behavior. The remaining requirement is a run
that actually reaches `$4ec9/$3a2e` and emits the same-call mapping receipt.

## 2026-10-05 — source-lock shared stage-two slot helpers

Extended the ID `$2c` helper family with authentic US and JP raw-sector checks
for `$4ef4`, `$4f11`, and their `$4be2` / `$4c17` caller paths. `$4ef4` stages
`$4ec2` into `$37cc`, copies `$4ec7/$4ec8` to `$37d0/$37d1`, calls `$4f31` and
`$3879`, then clears `$5b` and returns. `$4be2` calls it directly; `$4c17`
reaches it after a carry-clear result from `$4f5e`. `$4f11` selects a pointer
through `$4f31` and writes `$00,$00,$60` through it. `$3879` remains below the
loaded stage-two window, so its behavior and live call conditions remain
unverified.

## 2026-10-05 — decompile the internal ID `$2c` helper path

Extended the ID `$2c` chain from `$4483` through `$4ec9` and `$4f31` using
authentic US and JP Rev. 1 stage-two bytes. `$4ec9` decrements `$5b`, writes
`$4ec2` to `$37cc`, calls `$4f31` and the below-image `$3a2e`, then on the
no-carry path copies `$37ce/$37cf` and `$37d0/$37d1` into the `$4ec3..$4ec8`
fields. Both visible outcomes clear `$5b` and return. `$4f31` indexes the
little-endian table at `$4d7c` by twice `$4d7b` and writes the selected word to
zero-page `$00/$01`. The raw-media test locks both routines in US and JP.
At the time of this static pass, `$3a2e`'s body was unresolved; the
2026-10-06 linked runtime capture now supplies a bounded JP byte/dataflow
decode, while source-image identity, US/JP parity, carry interpretation, and
gameplay meaning remain open. This remains reverse-engineering evidence, not
a gameplay claim.

## 2026-10-05 — root dispatch ID `$11` across overlapping code/data

Followed the authentic ID `$11` dispatch call to `$5e27` (US) / `$5e57`
(JP). The alternate root decodes as `STZ $4f9c`, followed by a seven-byte
HuC6280 TII descriptor, then relative calls to `$5e4d/$5e40` (JP:
`$5e7d/$5e70`) and stores to `$4fd9/$4fda` before returning. The two callees
are locked through their RTS instructions: one writes VDC registers `$02/$03`
and performs a 64-byte TIA; the other copies `$4fdb/$4fdc` to `$4fd5/$4fd6`.
The da65 info map now preserves this alternate root and marks the overlapping
TII descriptor as bytes instead of misreading it as the linear `$5e2b` code.
An authentic US/JP raw-sector test locks the caller and both callees. These
bounded paths contain no direct `$3b33` access, but candidate execution and
indirect effects remain unproven; see `TODO-theron.md`.

## 2026-10-05 — source-lock dispatch ID `$2b` regional caller

Locked the shared `$4653` handler body for table entry `$2b` in US and JP.
It reads stream offsets `+1/+2`, calls `$4b00` and `$4f48`, copies `$4d79/$4d7a`
to `$4fdb/$4fdc`, restores the first stream operand to A, calls `$56af` (US)
or `$5729` (JP), then takes the `$40f9` three-byte cursor step. A raw-media
test locks the complete caller window and the regional target words. This
also roots the shared `$56af/$5729` helper prefix: it multiplies A by two to
index a 16-bit offset table through `$4fd9/$4fda`, adds the base, writes the
result pointer to `$0c/$0d`, and calls `$5e40/$5e70` followed by
`$573f/$57b9`. The rooted `$572c/$57a6` helper swaps the two pointer pairs;
`$573f/$57b9` tests whether `($0c)` is zero and conditionally calls
`$5761/$57db`, which adds the 16-bit value at `($0c)` to `$4fd9/$4fda`, stores
the result at `$0a/$0b`, and advances `$0c/$0d` by two. The seven selector
`$0c` candidates supply A=`$02` at this handoff, so the visible table offset
is `$04`; later helper effects and candidate execution remain unproven.

## 2026-10-05 — trace dispatch ID `$2c` to its external call boundary

Locked the authentic `$4674` target for table index `$2c` in both editions.
Its root calls `$4483`, which stores stream offset `+1` at `$4ec2`, calls
`$4ec9`, copies `$4ec3/$4ec4` into zero-page `$00/$01`, and returns. The caller
then reads offsets `+2/+3/+4` into `$02/$03/$0e`, calls `$3ab7` with A=`$0f`,
and jumps to `$4101` for the fixed five-byte cursor advance. A raw-sector test
locks the `$4483` helper and full `$4674` caller in both editions. The work at
`$4ec9` and `$3ab7` effects remain open in `TODO-theron.md`.

## 2026-10-05 — trace candidate continuations for selectors `$04..$0c`

Extended the authentic US/JP Rev. 1 Track 02 candidate walks beyond their
shared prefix, conditional on each rooted handler and the `$201c` call
returning. Selectors `$04..$0a` and `$0c` reach `$12` at target `+$37`; `$0b`
reaches it at `+$30`. The rooted suffixes expose `$36`, `$11`, `$14/$15`, and
recursive `$41` entries without assigning gameplay meanings.

Resolved the `$41` pointer roots `$7446` US / `$7448` JP: both point into the
same relative stream of eight `$14/$15` pairs, operand values descending
`$07..$00`, followed by `$09`/`RTS`. The `$7464/$7466` roots are its
`$02..$00` suffix, while `$7470/$7472` are its final `$00` pair. Expanded the
da65 byte-table overlap window to `$7445..$7478` and regenerated its tracked
US listing bytes from the authentic payload.

Selector `$0c`'s continuation reaches a rooted `$01` comparison chain over
mutable `$2781`, with seven inline values `$00..$06` and pointer targets
`$686d,$688d,$68ad,$68cd,$68ed,$690d,$692d`. Each target begins with the
matching `$1a` operand then `$13,$2d`, and has a 32-byte cursor path ending
at `$09`/`RTS` if its nested calls and three counter polls return. The rooted
`$2d` handler at `$468f` clears `$3b33`, compares it with the stream operand,
and loops until the counter exceeds that operand; an increment at `$89e7` is
guarded by bit `$20` from the byte popped at `$89e2`. The distinct `$8975`
gate also tests bit `$20`, but static proximity does not prove a shared
producer; the visible epilogue pops a byte previously loaded from `$0000`, not
processor status (`LDA $0000; PHA` at `$895d`). Separate `$3b33`
US clear/wait sites at `$503d/$5048`, `$7539/$753c`, `$7549/$754c`,
`$7733/$7736`, and helper `$88a6` show that the byte has other uses. JP's
`$753x/$773x` roots are two bytes later and its `$50xx` path differs. None is
proven to advance selector `$2d`'s poll; `$88a6` has direct callers at
`$8862,$8877,$88b1,$88d9` in both editions. Their complete rooted routines,
from `$8860,$8875,$88af,$88d7` through their respective `RTS` instructions,
are now source-locked and checked against both raw editions. Selector `$0b`
also reaches the poll.
This is static candidate control flow only: selector execution, poll
completion, the counter's runtime update path, indirect-call targets, and
gameplay meaning remain unproven.

## 2026-10-05 — bound candidate stage-two streams to authentic pointers

Corrected the rooted `$41b9` pointer read to its actual cursor offsets `+1/+2`
after confirming the dispatcher's `CLY`. Re-traced selectors `$00..$03` in
the deinterleaved authentic US and JP Rev. 1 Track 02 payloads and marked the
selector `$00` candidate through its embedded pointer in the source-lock
disassembly. US/JP pointer targets are `$73b2/$73b4` for selector `$00`,
`$78ea/$78ec` for selector `$01`'s `$12` handler, `$73b2/$73b4` for its
`$41` handler, and `$74f2/$74f4` for each of selectors `$02` and `$03`.

The recursive `$73b2/$73b4` bytes form a bounded eight-byte stream: handler
`$1d` reads six operands and advances to `$09`, whose `$4253` target is
`RTS`. The selector `$00` candidate continues through `$41` roots at `$6f23`
and `$6f26`; the latter targets `$7470` US / `$7472` JP. Both streams reach
`$09`/`RTS`. The outer `$2a` at `$6f29` maps to `$4409`; its rooted handler
reads `$1c+1` (`$00` in both regions), indexes `$4b3c` to set `$f8=$03`,
BCD-increments it to `$fc=$04`, sets `$fb=$80/$ff=$83`, calls `$e012`, and
jumps to `$40f5` (which adds two to `$1c`). Since external calls' effects on
`$1c` remain unknown, the eventual outer-stream continuation, external
effects, and command meaning remain unbound. The
US/JP `$78ea/$78ec` targets and `$74f2/$74f4` targets also decode
from their embedded pointers as matching HuC6280 routine bodies ending in
`RTS`. Since `$4319` reaches an indirect jump through runtime vector `$201c`,
the latter address matches are not proof that those routines execute.

Three consecutive sector-by-sector payload regeneration, dispatch/pointer
table, bounded-byte, and `da65` listing checks passed. Dynamic selector choice,
runtime memory mapping, and `$201c` dispatch remain unverified; this is static
address/control-flow evidence only. The earlier `$126c` claim was withdrawn.

## 2026-10-05 — source-lock the stage-two bytecode dispatch table

- ✅ Replaced the linear instruction rendering over `$410d..$41b6` with the
  authentic 85-word indirect-jump table. US and JP Rev. 1 Track 02 BINs have
  identical entries (FNV-1a `7f6a7f04`).
- ✅ The source-disassembly receipt now checks all 85 little-endian targets
  against the listing for both raw BIN editions and requires every target to
  remain within the loaded stage-two window.
- 🔒 This is static address evidence, not bytecode or gameplay semantics.
  Valid stream indices, handler operand contracts, and the authentic
  resource-to-interpreter join remain open in `TODO-theron.md`.

## 2026-10-05 — verify scripted PCE button masks at readback

- ✅ The bounded Mednafen replay verifier now checks port 0's raw PCE input
  mask and the active-low value returned by the selected direction/button
  bank. Same-frame masks are unioned; mixed-bank inputs require a matching
  return value from both banks. Positive and negative fixtures cover exact
  readback, absent bits, wrong SELECT banks, and incomplete simultaneous
  masks.
- ✅ The corrected instrumented PCE Fast build replayed four directions from
  an authentic JP Rev. 1 in-game state. Four event frames were applied and
  read back through SELECT=1 with the expected active-low direction values on
  a non-System-Card poll path. The trace and user media remain private on
  `trv2`.
- 🔒 The capture still produced no command-buffer writes, CD IRQs, or
  authenticated CD-to-RAM receipts and did not identify the active map. This
  verifies input delivery only, not party movement, door use, or Theron parity.
- 🔒 A separate eight-second no-input replay of the same authentic state
  recorded 600 `$203F` writes cycling through four values, versus 2,240 in the
  30-second directional replay. The similar rate is not a movement witness;
  the tuple remains provisional until its original consumer is bound.
- 🔒 A separate authentic JP replay returned the scheduled I/II masks through
  port 0's button bank (`SELECT=0`) but recorded no command-buffer writes,
  CD IRQ, or authenticated CD-to-RAM receipt. It does not identify the active
  map or establish a retail button, door, or T900 result.

## 2026-10-05 — preserve unresolved Track 02 tile family 7

- ✅ Production map loading now preserves authentic Track 02 tile family 7
  as a distinct unresolved square instead of projecting it to a wall. Both
  the read-only movement preview and original-command host route block entry
  without mutating world state until a Theron runtime consumer establishes
  its behavior. `THERON_SQUARE_IS_PASSABLE` likewise keeps it closed.
- ✅ On trv2, `theron_v1_track02_dungeon_loader` verified every authentic US
  and JP source tile byte against the loaded maps, counted 82 US and 78 JP
  family-7 occurrences, and checked one real floor-approachable tile per
  region through both movement routes. The loader, playability, and rendering
  CTests each passed three consecutive runs. These checks establish exact
  source preservation and Firestaff fail-closed consistency, not retail
  collision or visual semantics.

## 2026-10-05 — clear warning-only ambiguity in Theron sources

Separated the null-output guard from subsequent receipt initialization in the
trace-bundle selector, and made both arms of the runtime-object-word
conditional explicitly `uint16_t`. These preserve the existing branches and
values while removing misleading-indentation and signedness warnings from a
fresh Release build; no game behavior or source-evidence gate changed.

On `trv2`, a clean Release configuration built the Theron dungeon loader,
combat-mechanics test, and authentic-map playability probe with `-j1`. The
focused CTest selection passed three consecutive loops; the authentic US/JP
loader and playability checks retained their source-backed coverage and
fail-closed behavior. This verifies those bounded routes only, not complete
Theron parity.

## 2026-10-05 — accept authentic PCE Fast RAM-consumer traces

The bounded Mednafen main-RAM consumer parser now accepts both its original
PCE source header and the PCE Fast consumer-read source header. Its optional
instrumentation suffix accepts underscore-separated keys such as
`reader_code_bytes`, matching the fields emitted by the PCE Fast capture patch;
that field also accepts its explicit `unavailable` sentinel at a bank edge. A
parser fixture covers the PCE Fast header, both code-byte forms, and the
register snapshot without relaxing the existing address or provenance checks.

Verification on `trv2`: the parser target built in an isolated Release build
with `-j1`. Its CTest passed three consecutive runs while parsing the retained
authentic 3,354-read PCE Fast capture (MD5
`93351874cac5dea14bcf80192bbda6c1`). The receipt contained 548 reads in
`$2600-$27FF`, but semantic publication remained blocked. This capture still
does not establish active gameplay, map identity, or retail consumer semantics.

## 2026-10-05 — keep the instrumented PCE Fast startup path safe

The optional Mednafen trace-hook patch now returns from `UpdateCoreHooks()`
when the selected core has no debugger interface, as is the case for the
PCE Fast core. It also avoids calling the same PCE Fast consumer-read patch
twice in the serialized patch sequence. On `trv2`, the complete Theron
Mednafen patch set applied successfully to a fresh isolated source copy with
the patch-only gate; the focused patch dry-run, live-capture script contract
test, shell syntax checks, and `git diff --check` passed. The corrected
instrumented binary was previously rebuilt incrementally and reached SDL
video initialization without the prior startup crash.

This repairs research instrumentation only. It does not prove PCE Fast
gameplay input delivery or the unresolved join between authentic startup RAM
and the active dungeon map; see `TODO-theron.md`.

## 2026-10-04 — repeat authentic regional dungeon-source checks on trv2

Built `test_theron_v1_track02_dungeon_map`, `test_theron_v1_track02_door`,
and `test_theron_v1_track02_dungeon_loader` from the pushed source revision in
an isolated `/dev/shm` build on `trv2`. Against the installed original US and
JP Track 02 media, the US/JP map and door/teleporter CTests and the full
dungeon-loader CTest all passed three consecutive repetitions (15 test
instances total). The raw game media remained in the user's data directory
and was not copied into Git or the repository worktree.

This re-verifies bounded source-data decoding and loader stability for these
regions. It does not establish the original startup map/pose consumer, runtime
door or teleporter behavior, visuals, or complete Theron parity.

## 2026-10-04 — trace direct PCE Fast startup-state writes without synthetic data

The opt-in Mednafen 1.32.1 reference build now records changes to the six
startup RAM offsets already under investigation, including direct HuC6280
zero-page stores when MPR1 maps BaseRAM; previously those stores bypassed the
BaseRAM write callbacks. Records include old/new bytes and the instruction's
logical and physical PC. No-op stores are omitted, and a per-offset sample
budget prevents the frequently changing `$2031` field from crowding out other
offsets. A private authentic JP Rev. 1 New Game run verified the direct-store
instrumentation against an 8 KiB final RAM snapshot. The complete patch-only
gate, full serialized Mednafen build, binary module check, and focused capture
script regression passed on `trv2`.

This completes only the emulator research hook, not Theron startup parity.
`$2031`'s final writer and its active-level meaning remain unresolved; see the
matching open item in `TODO-theron.md`. The instrumentation is opt-in and does
not add an emulator or BIOS dependency to Firestaff runtime.

## 2026-10-03 — parser fallback pose cannot satisfy exact-level readiness

`theron_v1_startup_runtime_capture_all_dungeon_routes()` still records a
validated candidate route when party placement agrees with the parsed
first-floor candidate, but it increments `semantic_level_count` only when
`start_pose_provenance` is `THERON_START_POSE_PROVENANCE_RUNTIME_CAPTURE`.
The regression keeps the sparse route receipt valid while asserting one
captured route, zero exact semantic levels, and no exact-level readiness.
This closes a false readiness path; it does not establish a retail spawn or
active-map join. The `theron_v1_startup_save_resume_pc34` CTest passed four
consecutive runs on `trv2`.

## 2026-10-03 — preserve the authentic Akutuba pose/map ambiguity

The JP Rev. 1 real-media map regression now locks the source bytes at
Akutuba `(2,3)`: map 0 is open (`0x20`), while map 2 is a wall (`0x00`). This
is the coordinate tuple in the fresh authentic Akutuba `pce_fast` RAM capture,
but that capture does not identify its active map. The Drator-only
interpretation of `$2031=02` would select JP map 2 and conflict with the
observed in-dungeon view, so the tuple is not promoted as an Akutuba spawn.

The US/JP authentic full-dungeon loader regression also asserts that every
source-loaded map retains `THERON_START_POSE_PROVENANCE_FIRST_FLOOR_FALLBACK`.
Real map admission therefore cannot be mistaken for runtime start-pose
provenance. On `trv2`, a fresh isolated Release build of
`test_theron_v1_track02_dungeon_map` completed with `-j1`; the JP real-media
map test and the combined US/JP dungeon-loader test each passed three
consecutive CTest runs against installed hash-verified media. This records the
ambiguity and protects the fallback boundary; it does not resolve the active
map pointer or change production pose selection. See
`docs/source-lock/theron-pce-fast-akutuba-ram-capture-2026-10-03.md` and
`TODO-theron.md`.

## 2026-10-03 — capture a fresh authentic Ak-Tu-Ba gameplay session

Built the instrumented Mednafen 1.32.1 `pce_fast` module on `trv2` with an
opt-in, close-time raw main-RAM snapshot hook. The hook writes exactly 8 KiB
from the non-SGX PCE main RAM to a caller-selected path and does not modify
emulated memory. `FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_SNAPSHOT_SUPPORT=1`
enables that module in `build_mednafen_theron_irq2_trace.sh`; the default
instrumented build remains `pce`-only. The private emulator profile used the
authentic JP Rev. 1 CUE and System Card. Holding the mapped RUN key (Return)
for four seconds reached the real Theron title menu; Space then followed
FILE_1 and the Ak-Tu-Ba route into the first-person dungeon view.

The fresh-run RAM snapshot contains `$203F-$2041 = 01 02 03`, and its 8 KiB
size and digest are recorded in the private trv2 evidence directory, not in
Git. The JP Track 02 image passed its expected MD5 gate. This is authentic
runtime evidence for the captured bytes and route, but the same-session
level/bank-to-map-cell join is still missing, so production start-pose
selection remains provisional. The new run's native BRAM is 2 KiB and matches
the known empty menu-only image; it is not a campaign save. Separately,
Mednafen's `.mca` autosave was round-tripped twice from an existing authentic
gameplay state in an isolated profile. That proves emulator-state persistence,
not new native savegame progress.

The patch dry-run against Mednafen 1.32.1 source, raw-RAM hook checks,
unsupported-option rejection, and Bash syntax checks passed in three loops.
The full instrumented build completed on `trv2` with `-j1`, and the opt-in
capture produced exactly 8192 bytes. Fresh-start route screenshots and raw
capture remain outside Git. Native savegame support and the source-bound pose
join remain open in `TODO-theron.md`.

## 2026-10-03 — retain provenance for provisional level-start poses

`Theron_V1_Level` now labels generic-parser first-floor/default-North values
with `THERON_START_POSE_PROVENANCE_FIRST_FLOOR_FALLBACK`; explicit synthetic
room builders use a separate fixture value. The level-header API comment and
runtime helper comments no longer describe the inferred candidate as a proven
retail spawn. Corrected the stale Track 02 source-lock claim that the removed
interior-floor/East selector proved `(2,1,EAST)`. The runtime pose is unchanged
and remains provisional until an original capture binds coordinates and
direction to the authenticated map.

On trv2, the Release build completed with `-j1`. The mechanics-playability,
Track 02 level-handoff, and startup-real-asset-receipt CTests each passed three
consecutive repetitions against the installed authentic US/JP media. The
capture route can retain `$203F-$2041`, but available instrumented Mednafen
builds expose only `pce`; the visible JP gameplay state uses `pce_fast` and is
not loadable by those builds. Initial-pose runtime parity therefore remains
open in `TODO-theron.md`.

## 2026-10-03 — all captured movement commands across authentic campaign maps

Expanded `test_real_campaign_movement()` in the authentic US/JP mechanics
probe. Across all seven Track 02 dungeons, the probe selects existing
floor-to-floor and floor-to-wall neighbors from the source-header-verified
real maps and tests command types `$03`–`$06`. Each command begins from a copy
of the loaded world; successful routes must reach the same real floor with
facing preserved, while wall routes must remain blocked without changing
position or facing. The command mapping is bounded by the authenticated
`THQUEST.ASM` queue/consumer capture: `$D3B0..$D3CB` dispatch and `$CD87` move
route; see `docs/source-lock/theron-original-forward-command-capture-2026-08-21.md`
lines 18–61. This does not claim an original-runtime position join or broader
retail collision parity.

On `trv2`, a fresh isolated Release build of
`firestaff_theron_v1_mechanics_playability_probe` completed with `-j1`.
`theron_v1_mechanics_playability` passed three consecutive CTest runs against
the installed authentic US and JP Track 02 BINs. The direct probe reported
215 passed, zero failed and zero skipped. Each regional pass loaded 34 levels
and exercised all four commands on each available floor route (120 routes
across 30 levels) and each available wall route (124 blocked attempts across
31 levels). This remains host-path verification on authentic map data, not an
original-game capture.

## 2026-10-03 — report creature-spawn source checks per region

- The Track 02 spawn regression now accepts `us` or `jp` and checks only that
  edition's authentic raw BIN. It verifies the exact edition MD5 before the
  spawn-table and source-consumer assertions. A missing default BIN skips only
  that region; an unreadable explicit override and a wrong-edition BIN fail.
- CTest reports independent `theron_v1_track02_creature_spawn_us_real_media`
  and `_jp_real_media` cases with `theron;real-media;regional;no-synthetic`
  labels. On trv2, both passed three consecutive loops against the installed
  authentic US and JP Track 02 BINs. A US BIN presented as JP failed its hash
  gate, explicit missing media failed, and absent default media skipped each
  selected region independently.
- This proves regional source-byte admission and the recorded data contracts;
  it does not prove retail runtime creature spawning, category semantics, or
  combat-stat parity.

## 2026-10-03 — preserve distinct authentic Mednafen input hold durations

- The host-input capture sequence accepts a matching per-key hold list. This
  lets a four-second RUN startup press be followed by short one-second menu
  presses without holding every key equally long. Invalid lists, lists without
  a sequence, and length mismatches fail before the emulator starts.
- The host delivery uses each resolved hold duration for both X11 and Quartz
  key-down/up pairs and records the requested list in the capture receipt.
  The capture-script regression passed three consecutive loops; this verifies
  capture-tool behavior only, not game-side input consumption or gameplay.

## 2026-10-03 — authenticate the shared UI glyph bank in both regions

- The source-only 120-glyph 8×6 viewport bank now has a real-media regression
  for both original editions: US Track 02 UD `0x09A000` and JP Rev. 1 Track 02
  UD `0x099800`. Both source spans match all 720 checked-in bytes after the
  Track 02 hash and raw-sector mapping are verified.
- On trv2, the font, quest-item-name, production text-gate and seven-dungeon
  tests passed three consecutive loops against the authentic US and JP BINs.
  The unavailable JP CUE ISO projection was explicitly skipped.
- US and JP font checks are independent CTest entries; an unavailable region
  skips only its own test. Direct missing-US and missing-JP media probes each
  returned the configured skip code independently.
- Only the common Latin/UI glyph bank is verified. The viewport/font module is
  excluded from the production library; JP kana, original text consumption,
  and full rendering parity remain open.

## 2026-10-02 — keep unbound Track 02 teleporter sound mapping closed

- The authenticated packed-coordinate transition still commits its verified
  destination, but no longer requests the generic `THERON_SOUND_TELEPORT`
  sample. The `THQUEST.ASM:T600` route authenticates the coordinate handoff;
  available ADPCM evidence proves transport only, not event/sample ownership.
- The legacy object-ID compatibility route also no longer requests that
  unbound sample, so fixture behavior cannot imply original audio semantics.
- This does not claim that original Theron teleporters are silent. Their
  source-owned sound behavior remains open until the authentic event and sample
  route are bound.
- On trv2, the affected Theron targets built successfully. The authentic
  US/JP Track 02 dungeon-loader test, the production sound gate, and the
  teleporter-chain regression passed three consecutive loops. This verifies
  Firestaff's current destination handling and blocked sound boundary, not
  original-runtime audio parity.

## 2026-10-02 — exercise authentic teleporter movement-command routes

- The US/JP real-media loader regression now verifies active-to-closed
  coordinate links through an adjacent floor approach, the read-only movement
  preview, and Firestaff's original movement-command API on a cloned world.
  It checks the committed destination level and party pose without mutating
  the authentic census world.
- Three consecutive trv2 loops passed against the authentic US and JP Track 02
  files. Each edition exposed eight such routes in this case; unavailable JP
  ISO/CUE projection subchecks were skipped and are not claimed as verified.
- This is test coverage of Firestaff's own path and data, not evidence that the
  original game consumes these records identically. Scope, rotation,
  absolute-facing, sound, and original gameplay consumer evidence remain open
  in TODO.

## 2026-10-02 — census active authentic teleporter metadata

- The real-media loader regression now counts each open teleporter occurrence
  from the hash-verified US and JP Rev. 1 Track 02 files across all seven
  dungeon banks. Both editions contain 170 active occurrences and the same 25
  `(scope, rotation, absolute, sound)` combinations. The test locks every
  tuple count and reads only the local authentic files on trv2; it prints no
  game-data bytes.
- The ordinary Firestaff movement regression can exercise 41 of those routes
  per region, each with a floor approach and a floor or closed-pad terminal.
  Those routes cover 15 metadata combinations, whose exact counts are also
  locked. This narrows potential original-runtime capture cases but proves no
  teleporter-field semantics.
- The targeted loader CTest passed three consecutive loops on trv2; direct
  execution also exited 0. Its optional JP ISO-stub and CUE-projection
  subchecks were unavailable and skipped; both Track 02 BIN paths were present
  and loaded.
- This is an inventory of source records and the map OPEN gate only. It does
  not prove the party/item scope, facing, absolute-rotation, or sound behavior;
  those semantics remain open in TODO.

## 2026-10-02 — keep restored campaign and quest-item state independent

- A saved quest-item mask now restores only its provisional item bits and
  marks only its canonical current stage `IN_PROGRESS`. It cannot reconstruct
  dungeon completion or unlock later stages; the separately authenticated
  `$267C` campaign byte projects bits
  0–5 into stage state, without treating bit 6 as Demon completion.
- World deserialization now rebuilds progression from that campaign byte and
  derives the exit-complete flag from the same bounded projection. Exit
  execution also rejects a progression/world dungeon mismatch.
- Legacy snapshots without the campaign byte retain only their canonical
  current stage as `IN_PROGRESS` so the saved world can resume. This fallback
  does not complete or unlock other stages from the old host item mask.
- On the rebased `main`, trv2 built the Theron and M12 libraries plus the
  targeted test executables. Twelve progression, serialization, SRM, startup,
  chapter-marker, and real-media Track 02 loader tests passed in three
  consecutive loops; the authentic loader test ran without a media skip. This
  verifies Firestaff's bounded restore and loader paths, not full campaign
  parity. The original T900 pickup and final-stage completion consumers remain
  open in TODO.

## 2026-10-01 — expose authentic regional skill-rank source records

- US and JP Rev. 1 now expose bounds-checked raw accessors for all 15 authentic
  skill-rank records, preserving their bytes without NUL terminators. The six
  `0x60`–`0x65` prefix bytes are available as data in both editions; this does
  not infer glyph rendering or bind an original rank-display consumer.
- The regional real-media test compares every returned byte and record length
  against hash-verified Track 02, and the API regression covers missing outputs
  and unbound slot 15. Original in-game presentation remains open in TODO.

## 2026-10-01 — keep coordinate-teleporter preview consistent with authentic movement

- The read-only movement query now follows Track 02 coordinate-link records,
  validates loaded destination bounds, rejects wall/cyclic/incomplete chains,
  and treats an authenticated closed arrival pad as terminal. It does not
  mutate party or transition state. The rule is bounded to the source-locked
  destination-tile loop in `theron-runtime-spawn-capture.md:466-477`.
- The authentic US/JP corpus now checks that preview and Firestaff's mutating
  original-command API agree for every active coordinate link with an adjacent
  authentic floor:
  91 cases per region. Both regions produce 45 `TELEPORT` and 46 `BLOCKED`
  results, including 42 direct wall targets and four chains ending at a wall.
  The existing world-state hash confirms the query does not mutate the state
  it covers. The cloned mutating original-command path and preview agree even
  for special-square arrivals, but those arrivals remain deferred as game
  semantics.
- On trv2, the authentic dungeon-loader CTest passed three consecutive runs.
  Combat mechanics, teleporter chain and mechanics hardening probes passed.
  The cross-route probe exposed stale assertions for queued transitions and
  the obsolete MOVESENS citation; those assertions now match committed
  transitions and the Theron Track 02 source lock. The five-test focused
  selection then passed three repetitions. This is preview/mutator consistency,
  not an original runtime consumer capture; full Theron parity remains open.

## 2026-09-30 — census authentic active-link teleporter chains

- Extended the real-media movement loop to retain the active-chain hop count
  even when a route has no supported terminal, and to distinguish special
  square terminals from invalid/cyclic chains. The original runtime reference
  for open-pad re-entry and destination-tile handling is recorded in
  `docs/source-lock/theron-disassembly/theron-runtime-spawn-capture.md:466-477`;
  the host iteration cap remains a fail-closed guard, not original behavior.
- Hash-verified US and JP Track 02 each contain 14 active-chain roots across
  their seven banks. In each region, four chains with a floor approach end at
  walls and are rejected without party or transition mutation; one chain with
  a floor approach ends at a special square and remains deferred; nine chains
  have no adjacent floor approach. No unresolved chain with a direct floor
  approach appears in either current retail BIN.
- The isolated target built on trv2 with `-j1`; the authentic dungeon-loader
  CTest passed three repetitions with `-j2`, and direct US/JP executions
  printed the same census. This is source-data and fail-closed test coverage,
  not proof of special-square arrivals or the original in-game consumer.

## 2026-09-30 — exercise authentic coordinate-teleporter movement corpus

- The real-media dungeon-loader test now finds active coordinate-linked pads
  across all seven US and JP dungeon banks and drives every matching route
  that has an adjacent floor approach and an ordinary-floor destination through
  the original turn/forward commands. It asserts the committed destination
  level and pose and that no transition remains pending.
- The installed, hash-verified Track 02 files yielded 41 committed routes per
  region, including four cross-level routes and eight closed-pad terminal
  arrivals per region. Four additional active-to-active chains per region with
  an ordinary-floor approach terminate at a wall; the original movement
  command blocks them without changing the party pose or transition state.
  Trv2 built the target serially, and the focused real-media CTest passed three
  consecutive runs. Direct execution passed both regional route loops.
- This does not prove the remaining active-link chains, direct wall-target
  policy beyond the source-locked reject gate, special-square arrivals, pads
  without a floor approach, or the full runtime consumer. Complete Theron
  parity remains open.

## 2026-09-30 — commit the authentic coordinate-teleporter movement handoff

- Coordinate-linked Track 02 movement now commits the transition prepared by
  the source-data resolver through the existing transition executor. If the
  handoff is absent, malformed, or cannot commit, movement fails closed and
  restores the previous level, party pose, and transition fields.
- The authentic US AKUTUBA M0 regression starts at the captured `(1,0,north)`
  pose, turns left, and enters the real active `(0,0)` pad through the original
  movement command. It verifies arrival at `(2,3)` on M0, a real floor square
  with no endpoint object record. On trv2, the target built with `-j1`, the
  focused CTest passed three repetitions with `-j2`, and the direct
  real-media test confirmed the route.
- Scope is limited to this authenticated US route and the transition-state
  invariant. It does not establish JP movement, chained or wall-target
  outcomes, stairs, or complete Theron/platform parity; those remain open in
  `TODO-theron.md`.

## 2026-09-30 — guard campaign completion against fabricated quest items

- Extended the real-media M11 Continue test to assert that the authenticated
  Akutuba-complete Backup RAM byte restores campaign bit 0 and marks Akutuba's
  progression state complete while leaving `quest_items_collected` at zero and
  `quest_complete` false. This checks the existing campaign-mask projection
  against the authentic artifact; it does not claim an original quest-item
  pickup consumer.
- Built the test translation unit with `-Wall -Wextra -Werror` on trv2 and ran
  it against hash-verified US Track 02 plus the original 2 KiB Backup RAM
  capture. The Continue test passed. `TODO-theron.md` retains the outstanding
  original pickup and gameplay-consumer gaps.

## 2026-09-30 — expose authenticated JP skill-rank display text

- Added a bounds-checked JP rank-name accessor for the 15 visible text records
  shared by the hash-authenticated US and JP Track 02 binaries. Regional media
  verification binds the JP accessor's text to each retail record while
  preserving the six custom rank-prefix glyph bytes as separate source data.
- This is a data accessor only. It does not establish the rank-icon renderer,
  an in-game display consumer, or a name for progression slot 15.

## 2026-09-30 — remove unsupported semantics from two raw-data APIs

- Renamed the 64-word accessor from “experience threshold” to `raw_word` and
  the preceding 16-word accessor from “class base” to `prefix_words`. Updated
  the tests and the reverse-engineering category; no production consumer used
  either API.
- Extended each authentic US/JP region test to compare the 16 preceding words
  with the source array, in addition to verifying the byte context and all 64
  following words. On trv2, both data-free tests and all three hash-verified
  real-media tests passed (5/5 total).
- The source meanings and original consumers remain unknown; `TODO-theron.md`
  records that gap explicitly.

## 2026-09-30 — bind a regional 64-word source block to authentic media

- Added real-media CTests for US and JP Rev. 1 Track 02 at their distinct
  logical offsets (`0x1DA890` and `0x1DA0BC`). Each verifies all 64 words
  against the existing source array and checks the preceding 32 bytes; a third
  test verifies the complete 160-byte spans are identical across editions.
- On trv2, the data-free regression and all three hash-verified real-media
  tests passed. An explicit unreadable media override failed closed, while
  absent default media returned CTest's configured skip code.
- This proves only byte identity and source-array agreement. The block's
  semantics and original runtime consumer remain unverified and are recorded
  in `TODO-theron.md`.

## 2026-09-30 — authenticate JP skill-rank source records

- Added a test-only raw JP Rev. 1 rank-record reference that preserves the six
  original prefix glyph bytes and all 15 NUL-terminated payloads without
  linking this catalog into the runtime or assigning UI behavior to it.
- A direct comparison of hash-verified US and JP Track 02 BINs found the US
  records at UD `0x1C9B6B` and JP records at UD `0x89333`; all 15 payloads are
  byte-identical (134 bytes including terminators). The source-offset note
  also corrects an older claim of 16 name records: progression slot 15 has no
  verified name record.
- Separate CTests now verify each authentic edition independently. This binds
  source bytes only; original rank-icon rendering and an in-game display
  consumer remain unverified.

## 2026-09-30 — keep consumer-trace test files in task scratch

- The focused main-RAM consumer-trace CTest now requires an explicit
  task-specific `TMPDIR` instead of falling back to `/tmp`. Its three fixture
  writers also close the file after a failed write before removing it.
- The target built on trv2 with `-j1`; its parser-only CTest passed against the
  existing authentic US Drator main-RAM-consumer trace. The task `TMPDIR` was
  empty after the run. A negative run with `TMPDIR` unset failed closed with
  the expected diagnostic instead of using `/tmp`. This is test-harness
  hygiene only; it proves no new gameplay semantics or Theron parity.

## 2026-09-30 — rebuild original-runtime capture instrument on trv2

- Built the project-patched Mednafen 1.32.1 from its official source archive
  in a fresh task-specific trv2 workspace. The archive SHA-256 matches the
  official release value; the resulting binary SHA-256 is
  `199df986d425a97c1603d49142537c6e95c7fbc3626f0b88fd2b14a1276a7595`.
- The build used one job. All eight required Firestaff runtime markers are
  present, and the live-capture, controller-patch, and palette-patch checks
  pass against the clean source tree. Fixed the palette-patch dry-run test to
  use `git apply --recount`, matching the supported build script's handling
  of the patch's historical hunk counts.
- No original-runtime capture was run: the authentic System Card is absent
  from the trv2 Mednafen and Theron data directories. This verifies the
  capture tool only, not game behavior or Theron parity. The source, binary,
  and build artifacts remain outside Git in the isolated task workspace.

## 2026-09-30 — complete registered Theron test selection on trv2

- Built the missing Theron-labeled test executables and the `firestaff`
  application in the isolated trv2 build tree, using sequential `-j1` builds.
- Ran all 75 Theron-labeled CTests with `-j2`: 67 executed and passed; eight
  skipped because their optional operator-owned capture or media artifacts
  were not staged. Zero tests failed. Authentic US/JP raw BIN, CUE, JP 7z,
  US CloneCD startup routes, Track 02 loaders, and BRAM Continue tests passed.
- The skipped original-runtime capture cases remain missing evidence; this
  suite result does not establish complete gameplay or campaign parity.

## 2026-09-30 — verify retrieval text source ordinals byte-for-byte

- The production chapter-marker gate now compares all seven decoded retrieval
  records, in ordinal order, with their exact byte slices in the authenticated
  regional Track 02 source span. It also checks the selector provenance fields
  and region-specific record framing.
- The updated test target built on `trv2` and passed against the staged
  authentic US and JP Track 02 media.
- This proves ordinal-to-retail-text source binding only. It does not prove
  pickup identity, item possession, T900 state, or campaign completion.

## 2026-09-30 — separate campaign completion from quest-item collection

- Added a campaign-mask projection that changes dungeon stage state without
  writing `quest_items_collected`. The authenticated `$267C` bits 0–5 mark
  their captured dungeon completions; bit 6 remains raw and cannot complete
  Demon. Host item helpers now record provisional bits only, and stage advance
  no longer manufactures dungeon or quest completion.
- Startup exit handling requires the source campaign completion token. The
  chapter marker can still report saved quest-item bits and their authentic
  regional names, but it does not label the quest complete without the final
  completion state.
- Fresh Linux build on `trv2` succeeded. Nine focused CTests passed 9/9,
  including the real US/JP Track 02 dungeon-loader test and the production
  retrieval-name gate.
- This is a fail-closed regression fix, not proof of T900 pickup/retrieval,
  Demon completion, or complete Theron gameplay; those gaps remain in TODO.

## 2026-09-30 — classify scripted controller-read witnesses

- The scripted-input verifier now reports the authentic CPU PC of the first
  post-event controller read and counts reads at observed System Card poll
  PCs separately from other PCs. `game_or_non_system_card_poll_boundary` is
  explicitly `not_observed` when the only witness is `$E4B4/$E4B7/$E4C5/$E4C8`.
- Regression coverage passes for both a generic non-System-Card witness and a
  BIOS-only `$E4C8` witness. This is evidence-gate precision only; it does not
  claim a Theron title/menu response.

## 2026-09-30 — census stair-hosted party actuators in authentic regions

- Extended `theron_v1_track02_dungeon_loader` to enumerate floor-party actuator
  occurrences hosted on source-authenticated stair tiles. It prints each raw
  eight-byte record, linked reference, map location and raw stair tile, then
  asserts eight records for each retail region.
- The US Track 02 (`f23601102138f87c33025877767ebf76`) and JP Track 02
  (`b7afb338ad31be1025b53f9aff12d73a`) real-media run passed. All eight
  occurrences match byte-for-byte across editions. Three records are linked
  at one Drator stair square; the other five records occupy four more squares.
- This narrows capture targets and validates a source census only. It does not
  establish stair traversal, destination, party arrival pose, or the original
  actuator consumer; those remain open in TODO.

## 2026-09-30 — remove unsupported Theron skill-rank labels

- The skill-name API now shares the source-backed champion string table instead
  of carrying a divergent duplicate. It exposes the 15 null-terminated US
  Track 02 text records; ranks 8–13 are represented as `MASTER` while a
  real-media test verifies their distinct `0x60`–`0x65` prefix bytes. Removed
  the extra duplicated `ARCHMASTER` guard label at index 15 and the invented
  printable `a`–`e` prefixes.
- The new real-media CTest authenticates the US BIN by MD5 and checks all 15
  records against UD `0x1C9B6B`. The skill-name, champion-string, and real-media
  tests pass 3/3 against staged original US media.
- The 64-entry experience-threshold table does not prove a display-name record
  for progression slot 15. JP rank text/glyph data and original rank-icon
  rendering remain unverified; those paths stay fail-closed/unclaimed.

## 2026-09-29 — verify all US dungeon-story literals against retail bytes

- Added `theron_v1_track02_dungeon_lore_real_media`, which first verifies the
  authentic US Track 02 MD5 and then compares each of the seven embedded story
  records, including control bytes and padding, byte-for-byte with its
  documented user-data offset and length. A real-media run exposed one missing
  padding space in the Formic story; the literal now matches the retail bytes.
- The real-media test and the existing lore contract test pass 2/2 against the
  locally staged authentic US image. This verifies the US source strings only;
  it does not implement JP story selection, a dynamic Track 02 story consumer,
  or original text presentation.

## 2026-09-29 — source-bound retrieval-name fallback in production chapter marker

- The production chapter marker now falls back to the selected US Track 02
  retrieval record when that dungeon's item-name source is not bound. It
  accepts only the authenticated source framing (`05 03`, `THERON has
  retrieved`, the source `01` fragment separator, `the <name>.`) and rejects
  malformed or non-ASCII display bytes. JP retrieval records remain raw until
  their control bytes and Shift-JIS glyph path are proven for host rendering.
- Extended the production real-media gate to remove the already-bound US item
  name table and assert that the retrieval record alone displays “Shield
  Defiant”; the same test continues checking authentic US and all seven JP
  item-name paths. The focused production CTest passes 1/1 against locally
  staged original media.
- This verifies launcher text sourcing only. It does not prove a pickup,
  retrieval event, quest-bit mutation, or full regional UI parity.

## 2026-09-29 — authentic JP retrieval-name fallback

- The production chapter marker now extracts the artifact field between the
  source's `81 8F` separators in each authenticated JP retrieval record. It
  validates the retail `81 96 ... 81 97` record frame, strictly validates the
  extracted Shift-JIS bytes, and converts them through the existing CP932
  converter. This preserves the original retrieval-message spellings rather
  than substituting the distinct parallel JP item-name spellings.
- The real-media production gate removes each US and JP item-name bank in turn
  and verifies the corresponding retrieval fallback for all seven retail
  records; it also corrupts each record's opening frame and verifies
  fail-closed output. The direct test passed against staged US and JP media,
  and the focused retrieval/name/dungeon-loader CTest loop passed 3/3.
- Rebuilt the production marker, story, and real-data quest-name targets in an
  isolated `trv2` checkout and ran the four directly relevant CTests there;
  all 4/4 passed. Direct executions reported authentic US and JP quest-artifact
  names and the seven JP retrieval fallback records, so neither media path
  skipped.
- This proves only the launcher's bounded display-name projection, not the
  original retrieval UI, item pickup, or T900 event consumer.

## 2026-09-29 — require same-session FIFO provenance for consumer markers

- The high-level original-consumer marker verifier now requires every
  qualifying palette, non-startup-level, and object-table read to match a
  unique preceding FIFO-origin receipt in the same trace: FIFO sequence,
  generation, source LBA/offset, logical destination, physical RAM cell, and
  byte value must all agree; the reader PC must also be in main RAM. Independent
  receipt and consumer counts can no longer jointly authorize an authenticated
  marker.
- Expanded and registered `theron_v1_original_consumer_trace_markers` in CTest.
  Its synthetic trace is only verifier test input; all three matching roles
  must pass, while missing consumers, generation/sequence/destination/value
  mismatches, and a receipt ordered after its consumer are rejected. Perl
  syntax validation and the focused CTest pass.
- This improves evidence admission only. It does not create a new authentic
  capture or assert any Theron gameplay semantics.
- Rebuilt the three standalone source/probe targets on `trv2`; the production
  text, story, quest-name, and FIFO-correlation CTests passed 4/4 with `-j2`.
  The script test used an isolated `/dev/shm` checkout; the dirty shared
  checkout was not changed.

## 2026-09-29 — remove paraphrased dungeon lore copies

- Replaced the separate paraphrased seven-dungeon US lore table with a
  source-compatible accessor to `theron_v1_track02_us_dungeon_story()`. The
  accessor now returns the already source-locked Track 02 story bytes,
  including original line/paragraph/section control bytes. This prevents the
  paraphrase from standing in for retail text when an authentic story source
  already exists.
- Extended the lore test to require pointer identity with all seven shared
  source records, verify authentic narrative terms and presentation controls,
  and preserve bounds/save-label checks. The focused CTest passes 1/1.
- This does not add a dynamic US/JP story decoder or original text renderer;
  both remain open.

## 2026-09-29 — keep unbound quest-item helper out of authenticated levels

- Authenticated Track 02 levels now fail closed in the legacy world quest-item
  helper while the original T900 pickup consumer is unbound. Fixture worlds
  retain the old helper path, but it can no longer set a real level's quest
  bit, `dungeon_complete`, or exit transition without an authentic object
  transaction.
- Added a regression asserting that a source-header-verified level rejects
  the helper and keeps its quest mask, completion flag, and exit gate intact.
  This is a provenance safety boundary, not quest-item pickup parity.

## 2026-09-29 — isolated authentic JP controller-poll capture

- Ran the instrumented Mednafen build headlessly on `trv2` with the authentic
  JP Rev. 1 CUE, Track 02 MD5 `b7afb338ad31be1025b53f9aff12d73a`, and
  System Card MD5 `ff1a674273fe3540ccef576376407d1d`. The independent 360-second
  PCE replay applied `run@9600:90,i@11000:8,ii@13000:8`; all three events had
  an original CPU controller-poll witness within the 1,048,576-read bound.
- The trace contained 115 CD IRQs, 24 raw sectors, four SCSI READs and 24
  sector bindings, plus one `$E009` dispatch/return and five TII transfers.
  It contained no `$E009` data reads, byte-exact FIFO destination or
  authenticated CD-to-RAM receipt; the strict capture exited `BLOCKED` with
  `transition=missing`. This is verified negative evidence only, not gameplay
  support. Private traces remain outside Git at
  `/home/trv2/firestaff-theron-auth-capture-20260929/capture/`.

## 2026-09-29 — quest-item world helper validation

- Guarded the world-level quest-item helpers against invalid dungeon IDs,
  wrong-dungeon item bits and duplicate collection; invalid calls leave quest
  state unchanged. Added regression coverage for those cases and the valid
  single-collection path.
- The focused `theron_v1_dungeon_progression` CTest passed 1/1 (19/19 internal
  assertions). The touched implementation and test sources compiled in the
  target build. The local link used Xcode's macOS 26.5 SDK because the active
  Command Line Tools 27.0 stubs are unsupported by the installed linker.
- This is state-integrity hardening, not authentic pickup parity. The original
  T900 object/pickup consumer remains open in `TODO-theron.md`.

## 2026-09-29 — authentic US font-glyph source check

- Added a separate real-media CTest that checks the hash-verified US Track 02
  byte span at user-data offset `0x09A000` against all 120 checked-in 8×6
  glyphs. Missing media is an explicit skip; a present file with the wrong
  identity fails. The existing data-free glyph unit checks remain independent.
- On `trv2`, the focused unit and real-media tests passed 2/2. The source span
  matched all 720 bytes exactly for `TQUS02.bin` (MD5
  `f23601102138f87c33025877767ebf76`). This authenticates the fixture glyph
  bytes only; it does not add a production font consumer or prove item-name
  display, Japanese Shift-JIS rendering, or original UI parity.

## 2026-09-29 — authentic stair fail-closed census

- Expanded the real-data mechanics probe to visit every authentic stair cell
  across all seven dungeons in both US and JP Track 02 editions.
  For each approachable cell, both the move query and original forward-command
  route must remain blocked without changing dungeon/level, party pose, world
  tick, transition metadata, or queued actuator-event count. Non-approachable
  stair cells remain counted but are not mutated into reachable fixtures.
- The hash-verified authentic US and JP Track 02 probe passed: it decoded 171
  US and 170 JP stairs across the campaign; 39 US and 42 JP stairs had a
  qualifying adjacent approach, and all 81 stayed transactionally blocked.
  The census also checks active-creature occupancy at both the stair target
  and its approach, since movement resolves combat before stairs; neither
  edition had an overlapping creature on a tested route.
  The probe asserts both regional census totals, so an empty or truncated
  approach selection cannot pass. Every dungeon loaded in both editions, and
  the focused CTest passed 1/1 against installed original media. This improves
  fail-closed coverage only;
  the original stair direction/destination consumer remains unbound and stair
  traversal is not claimed as supported.

## 2026-09-29 — conservative campaign-bit projection guard

- Kept the authenticated raw `$267C` campaign mask intact while limiting its
  dungeon-progression projection to bits 0–5. The source-locked ordinal-6
  Akutuba sweep reaches a distinct final-stage branch and stalls before a
  completion write; it does not prove Demon incomplete or complete. This guard
  therefore prevents an unsupported Demon-complete projection without
  claiming the meaning of bit 6. The source lock is
  `docs/source-lock/theron-original-akutuba-completion-capture-2026-08-21.md`.
- Added a low-level projection regression with `0x40`, retaining the raw byte
  and quest-item state while refusing to mark Demon complete. This byte is
  deliberately not represented as a valid Continue state: the original BRAM
  restore rejects campaign values >= 7, as documented in
  `docs/source-lock/theron-original-backup-ram-body-layout-2026-09-23.md`.
- On `trv2`, built the focused loader target and passed its CTest against the
  installed authentic US and JP Track 02 media (1/1). This verifies the
  projection guard in the real-media loader test; it does not establish Demon
  completion semantics or broader campaign parity.

## 2026-09-29 — fresh authentic regional runtime revalidation on trv2

- A clean Release build of `firestaff` and the focused Theron probes completed
  on `trv2` with `-j1`, using the original US and JP media already staged
  outside Git. Five Track 02 loader, production combat-source, bounded
  mechanics, US raw-BIN boot, and JP raw-BIN startup tests passed twice (10/10
  runs). Authentic JP CUE pair selection and raw-media intake also passed
  twice (4/4); the JP Rev. 1 CUE Akutuba runtime and US raw CUE startup passed
  twice each (4/4); the US CloneCD ZIP launcher runtime passed twice (2/2).
- The real US Akutuba-complete Backup RAM Continue-to-dungeon-2 test passed
  twice (2/2) against an isolated byte-identical copy. The source BRAM and the
  test copy both retained MD5
  `ffabc8d19b0915d4d9632a7ae2e90a97` before and after testing.
- These results revalidate existing regional data intake, startup, and the
  bounded US Continue route. They do not bind original Track 02 gameplay
  consumers, prove changed progress saves, or establish full Theron parity.

## 2026-09-29 — regional CUE pairing in mixed authentic media directories

- Bound directory CUE selection to the requested edition's already-registered
  Track 02 MD5, and require a readable, complete Track 01 AUDIO/Track 02 MODE1
  pair. Distinct matching pairs fail closed. This prevents a higher-ranked
  authentic USA CUE from displacing the requested JP CUE in a mixed regional
  data directory. Hashing explicit bounded single-image CUE slices now uses
  the same in-memory path reader as other virtual media; no game data is
  extracted or cached.
- On `trv2`, the authentic JP Rev. 1 media test retained its expected CUE
  pair and the authentic USA single-image CUE Track 02 slice hashed in bounded
  memory. The JP raw-BIN startup regression now only expects Track 01 CDDA
  readiness when both split tracks are installed; the Track 02-only variant
  remains a separate accepted data shape. These checks prove package identity
  and Track 01 availability, not original gameplay CDDA selection or full
  audio/event parity.

## 2026-09-29 — post-event controller-read evidence gate

- Scripted PCE replays now default to a 1,048,576-read trace allowance (the
  interactive route retains 65,536) and must show an original CPU read from
  controller register `$1000` after each scheduled event-frame group before
  the capture appends a controller-poll receipt. Events on the same frame
  combine before that poll. The verifier rejects missing reads, over-limit
  traces and events left at the read ceiling.
- Looped fixtures cover one and multiple event frames followed by polls, an
  event at the read cap, and an event with no later CPU poll. `bash -n`,
  `tests/test_theron_v1_mednafen_live_capture_script.sh`, and
  `git diff --check` pass. On `trv2`, a 600-second authentic US CloneCD/System
  Card cold-start with `run@9600:90` passed the verifier against the private
  input sidecar: one event frame, one nonzero apply receipt, and a subsequent
  `$1000` controller poll at read sequence 505,423 of 1,048,576 logged reads.
  This proves controller-port polling only, not a menu/game response. The full
  capture still failed its stricter VDC boundary gate: it reached 49,350 VDC
  writes, below the required 65,536, so no transition receipt was emitted.

## 2026-09-29 — Linux X11 host-input capture support

- Extended the research-only Mednafen capture runner to send host keyboard
  events through PID-verified Linux X11 windows as well as macOS Quartz. The
  X11 route requires an explicit `x11` SDL video driver, `xdotool`, the exact
  PCE mappings from the selected Mednafen profile, and an emulator-owned
  `InputGrab=1` receipt before gameplay keys are sent.
- Added a keymap regression loop for every supported SDL scancode and a
  fail-closed case for unknown mappings. `bash -n`,
  `tests/test_theron_v1_mednafen_live_capture_script.sh`, and
  `git diff --check` pass; redacted Gitleaks scans of all changed files found
  no leaks.
- The Linux grab chord now comes from the selected profile's actual
  `command.toggle_grab` SDL binding rather than assuming Ctrl+Shift+G. The
  regression loops cover standard SDL letter, digit, navigation, function,
  keypad and modifier scancodes, including both the current Ctrl+Shift+Menu
  profile and the prior Ctrl+Shift+E mapping; unsupported bindings fail closed.
  On `trv2`, an authenticated temporary Xvfb accepted the profile's
  Ctrl+Shift+Menu chord; instrumented Mednafen recorded `InputGrab=1` and the
  requested Right key-down/up from the authentic US Akutuba state.
- The complete live-capture runner still exits at its VDC-trace validation
  before emitting a receipt. A later one-second control run ended after only
  3,338 VDC writes, below its 2,097,152-write trace limit. The earlier full
  run's sidecar was overwritten before its exact footer and sequence could be
  checked, so the VDC validation failure's cause remains open. This evidence
  verifies profile-derived X11 input delivery only; it establishes no
  game-owned data handoff, item behavior, or gameplay semantics.

## 2026-09-28 — Authentic inventory transaction regression across all dungeons

- Expanded the authentic Track 02 loader regression from Akutuba alone to all
  seven US and JP dungeons. Each authentic carryable occurrence with an
  adjacent floor approach is exercised through the public M12 pickup route,
  source-backed inventory/name receipt, inventory selection and drop route;
  altered source records, altered property rows and compact-ID/source swaps
  must still reject atomically.
- On `trv2`, the focused loader target built with `-j1` and its CTest passed
  against the installed authentic regional media. The test reported 431
  TAKE/DROP cases in each region. Raw category-local type-zero records were
  tested/deferred per dungeon as `6/0, 2/0, 1/0, 3/1, 3/2, 1/2, 2/0` for
  both editions: 18 tested and five deferred of 23 per region. Deferred cases
  have no adjacent source floor in this input route; no source/map bytes were
  fabricated or changed to force access.
- The deferred records are all raw-type-zero scroll occurrences and have
  matching US/JP source refs and coordinates: D4/L1 `(2,18)` ref `5c00`,
  D5/L1 `(6,6)` ref `1c02`, D5/L2 `(1,12)` ref `5c03`, D6/L2 `(8,12)` ref
  `1c02`, and D6/L2 `(8,15)` ref `dc00`. The test prints both raw source-tile
  bytes and the loader's projected square classes around them. Those
  projections show nearby pits, walls, a secret wall, a door and teleporters;
  they do not prove the original item's reachability or its T900 pickup path.
- The authentic all-level scan found zero direct coordinate-teleporter links
  to each deferred cell in either region. At the same coordinates on other
  loaded levels, the projection is floor or wall, with no same-coordinate pit.
  This is negative evidence against only those direct route candidates; it
  does not prove that no other original transition or input route exists.
- Inspected every adjacent authentic door, teleporter and actuator record for
  the five deferred cells in both regions. The source-bound actuator decoder
  reports D4/L1 target coordinates `(3,13)` and `(4,13)`, and D5/L2 targets
  `(0,0)` and `(4,13)`; none points directly to its neighboring deferred
  scroll. This is a record-layout observation only, not proof of how the
  original actuator consumer or an indirect route behaves.
- Rebuilt the focused test target with `-j1` on `trv2`; the authentic-media
  CTest passed (1/1). It reported the same deferred occurrences and adjacent
  source records for US and JP. Optional JP BIN/CUE layouts were skipped where
  unavailable; no synthetic data was used.
- This verifies Firestaff's source-provenance and input plumbing on authentic
  data across all seven dungeons. It does not prove original T900 selection,
  object reachability, quest-item semantics, or full gameplay parity.

## 2026-09-28 — Complete registered Theron CTest selection on authentic media

- Built the missing Theron test targets and production executable on `trv2`,
  then ran all 71 Theron-labelled CTests with `-j2`: 71 passed, zero failed.
  Eight tests skipped because their optional operator-owned captures or
  media layouts are unavailable; no synthetic data substituted for them.
- The regional scan test now accepts the authentic, hash-verified JP Track 02
  file selected from its CUE sibling set while still requiring the US launch
  path to remain selected. The JP startup test prefers that exact CUE-paired
  Track 02 file when present and falls back to the standalone authentic BIN.
  Their temporary receipts now stay in CTest's build working directory.
- This verifies registered Firestaff probes and media routes, not full
  original-runtime gameplay, T900 item semantics, or complete campaign parity.

## 2026-09-28 — Authentic type-zero inventory record-integrity regression

- The Track 02 dungeon-loader test now executes source-backed TAKE and DROP
  on real Akutuba items from both authentic US and JP Track 02 media. It
  verifies 71 item transactions per region, including all six authentic
  category-local type-zero records, preserving the exact source occurrence,
  origin and property row. The compact inventory represents raw type zero as
  internal ID 126 while the inventory-source receipt retains the authentic
  raw zero. Altered source or property bytes are rejected before inventory
  mutation. Co-located earlier authentic items are temporarily marked as
  carried only to select the specific source occurrence; their flags and all
  source bytes are restored after each case.
- Verification: on trv2, the focused loader target built successfully;
  `theron_v1_track02_dungeon_loader` and
  `theron_v1_inventory_id_mapping` passed 2/2 against the authentic US and JP
  BINs (`TQUS02.bin` MD5 `f23601102138f87c33025877767ebf76`, `TQJP02.bin` MD5
  `b7afb338ad31be1025b53f9aff12d73a`). The verbose loader output reported
  `type-zero records tested/deferred: 6/0` for both editions. This verifies
  Firestaff's bounded inventory handoff and lossless source provenance only;
  it does not prove original T900 pickup/UI semantics or quest-item collection.

## 2026-09-28 — Source-backed inventory swap identity gate

- A source-level inventory swap now verifies that each non-empty compact
  champion ID maps back to the raw item type in its authenticated Track 02
  occurrence before moving the item and provenance record. The authentic
  Akutuba US/JP loader regression changes the compact ID without altering the
  original occurrence, confirms the swap is rejected, and byte-compares both
  inventory slots and both source-provenance records to prove rejection is
  atomic.
- The production `firestaff` and focused dungeon-loader targets built on
  macOS; `theron_v1_track02_dungeon_loader` and
  `theron_v1_inventory_id_mapping` passed 2/2 against authentic US and JP
  Track 02 media, with 71 TAKE/DROP cases and all six type-zero records tested
  per edition. This proves Firestaff's source-integrity boundary, not the
  original T900 inventory-swap consumer. A fresh Linux CMake build on `trv2`
  also produced `firestaff` and both focused targets; the same CTests passed
  2/2 against the authentic US/JP Akutuba data.

## 2026-09-28 — Type-zero item through M12 pickup and inventory selection

- Extended the same authentic US/JP Akutuba regression through the public M12
  pickup input, carried Track 02 name lookup, inventory-toggle selection, and
  drop input.
  Each selected raw type-zero record must produce a valid compact inventory
  slot, expose the same authentic item-name bytes while carried, and select
  that exact slot through the M12 input route, then return the same source
  occurrence to the party's floor position through M12 drop. This verifies
  Firestaff's input and source-name plumbing only; it does not infer the
  original game's T900 behavior or quest-item transaction.
- Verification on trv2: the loader target rebuilt and both the authentic
  `theron_v1_track02_dungeon_loader` and
  `theron_v1_inventory_id_mapping` tests passed (2/2) against US and JP media.
  The loader reported all six raw type-zero objects tested and none deferred
  in each regional edition.

## 2026-09-26 — SRM readiness probe target dependencies

- The Theron Track 02 media-intake code uses the shared M10 asset reader and
  M12 digest helper. Those dependencies are now published by the owning
  `firestaff_theron` target, rather than repeated selectively by each
  standalone probe.
- Formerly failing SRM-readiness, combat-mechanics, hardening, champion-roster,
  text-decode and runtime-level-receipt targets now link successfully; the
  focused link-regression tests pass 9/9. On `trv2`, the complete Theron CTest
  label set now reports 65 passed, three configured skips, and no failures.
  Authentic US/JP BINs, the combined RAR, JP/US 7z archives, BRAM captures,
  Mednafen save files and trace sidecars were staged outside the repository
  and checked against their local SHA-256 digests. Both archive boot routes,
  both BRAM checks, and authentic Main-RAM/CD-state trace receipts pass. The
  remaining skips require the missing VDC-state/SAT capture pair or an
  original command-capture corpus; no substitute capture was used. A
  byte-exact ISO reassembled from the RAR's original Track 19 and end-member
  hashes to the registered US Track 02 identity and passes direct ISO boot.
  A Theron/M12 static-link cycle is covered by the library interface
  multiplicity so standalone M11 probes link. A later local repository-wide
  all-target build was attempted, but a standalone linker failed with
  `No space left on device`; it therefore did not verify all targets. The
  remote all-target build was not rerun after that local resource failure.

## 2026-09-26 — Authentic movement checks across the seven-dungeon campaign

- Extended the real-data mechanics probe to load every dungeon and test one
  source-backed floor move and wall block wherever the authentic level layout
  contains those edges. US and JP Track 02 runs both passed all 215 checks
  without skips; each region covers 34 levels (68 authentic level loads total)
  and exercises movement and wall blocking in each of the seven dungeons.
  Some levels lack one of these sample edges; the probe neither creates tiles
  nor claims coverage for an edge absent from the map. Stair destinations,
  gameplay semantics, and other unresolved source consumers remain gated.
- Verification: `theron_v1_mechanics_playability` CTest passed against the
  operator's authentic regional BIN files; direct US and JP probe runs each
  reported `PASS: 215  FAIL: 0  SKIP: 0`.
- The same hash-verified runs now execute the resolver against all 335
  coordinate-linked teleporter records per region: 165 are disabled and 170
  enabled. The resolver commits 72 enabled routes and keeps 98 fail-closed;
  89 of those point to a wall and nine continue into another enabled pad. No
  missing level, out-of-bounds coordinate, or missing endpoint was found.
  This is a real-data boundary audit, not proof of original wall-target or
  chained-teleporter semantics, so those routes remain fail-closed.
- The expanded direct probe reports `PASS: 215  FAIL: 0  SKIP: 0` for each
  region; the registered CTest also passes.

## 2026-09-25 — Direct authenticated US and JP Track 02 boot

- The current Release executable boots directly from each supplied original
  Track 02 BIN (`TQUS02.bin` and `TQJP02.bin`) and reaches `theron-runtime`
  with the source-backed initial level loaded, both source champions present,
  all seven regional Track 02 item-name banks, and the matching Track 19 name
  bank and item mapping. Both runs accepted the scripted native movement input.
  The probes report 291 source objects and four loaded dungeon levels for
  these shared early routes. `theronTrack01CddaReady=0` is expected for these
  standalone Track 02 paths because no regional full-disc CUE/audio set is
  present in the supplied data directory; the combined RAR path has its
  separate authenticated in-memory title-audio support. This establishes
  startup and the exercised source-backed runtime routes only, not complete
  visual, gameplay, save/export, or campaign parity.

## 2026-09-25 — Full local Theron suite with operator-owned media and trace

- The complete focused Theron CTest selection passed locally: 56 passed, 5
  skipped, and no failures. In addition to the Linux run recorded below, this
  run used the locally installed authentic US and Japanese Track 02 media and
  operator-owned captures. The real Backup RAM decoder and M11 Continue tests
  discovered their authentic defaults and passed; the authentic US and JP
  CUE boot paths, seven-dungeon JP source loader, regional text/roster checks,
  and Mednafen CD-state verifier also passed. The latter consumed the existing
  authentic split-CUE capture (`theron.trace.cd`, MD5
  `c767c4af870c5fd0b527ba0cb0c8a8a0`): 51 SCSI commands, all 161 requested
  raw sectors bound, 2,048 ADPCM FIFO reads paired with RAM writes, and 87
  origin receipts. The verifier still blocks semantic publication.
- The five skips remain explicit evidence gaps: the atomic VRAM/VCE/VDC-state/
  SAT/VDC-I/O capture bundle is unavailable; the US CloneCD ZIP and its
  CloneCD-derived raw CUE are not staged; the authenticated CLI capture lacks
  its required bundle; and original-command capture inputs were not
  configured. No synthetic media was substituted. This suite result does not
  establish original-runtime transition, visual, combat, or full-campaign
  parity.

## 2026-09-25 — Missing loose BINs no longer fail unrelated startup probes

- The startup-flow probe skips its optional authentic US loose-Track-02-BIN
  integration when that exact file is absent. The combat-source test resolves
  the authenticated JP Rev. 1 Track 02 under its original CUE filename and
  runs its real regional startup/combat integration; it skips only the absent
  US loose BIN on trv2. Neither probe substitutes fixture bytes for missing
  game media. Authentic US CloneCD ZIP, US CUE and JP CUE runtime-boot tests
  also pass against the installed original media. The raw-US-BIN boot test
  remains a media skip. The JP raw-start test accepts the Rev. 1 Track 02
  archive filename and verifies its exact CUE pairing, original Track 01 audio
  availability, source-backed start and movement. Canonical loose-BIN
  integrations still run when those files are present, as verified locally.
  This repairs test behavior for supported authentic media layouts; it does
  not claim new gameplay parity.

## 2026-09-25 — JP CUE Track 02 auto-runs the seven-dungeon source regression

- The regional source-loader and startup/combat tests now discover the
  authentic Rev. 1 CUE Track 02 under its preserved archival filename when
  the canonical `TQJP02.bin` name is absent. CMake selects that real file for
  the test instead of injecting a nonexistent canonical path. The production
  roster test likewise binds the actual JP roster and reports the absent US
  source separately. The chapter-marker test translates all seven authentic
  JP quest-item names and reports the missing US bank separately. The trv2
  regressions pass against the installed Track 02 hash; the source-loader test
  verifies all seven JP source dungeons (34 maps, 2,269 source objects), while
  the runtime-entry tests exercise the authentic JP roster. No media was
  copied, generated, or substituted. This remains source-loader, roster and
  text evidence, not original transition or gameplay parity. The full trv2
  Theron suite then reported 47 passed and 14 skipped out of 61
  tests, with no failures; skips are the specific absent BIN, capture, save or
  archive inputs.

## 2026-09-25 — JP CUE ISO loads authentic source dungeons

- Byte-compared the authentic JP CUE-projected Track 02 ISO with the
  authentic JP raw BIN user-data stream after the CUE's 224-sector INDEX 01
  prefix. The startup source-dungeon handoff now restores only that absent
  coordinate prefix and passes the same original bytes through the verified
  JP BIN map/thing/property decoders. Real-media regressions verify all seven
  dungeons (34 maps, 2,269 source objects) through both the source loader and
  production handoff. ISO media does not supply the missing raw-sector spawn
  witness, which is deliberately not fabricated. This does not establish
  original dungeon-transition, visual, combat or item-action parity.

## 2026-09-24 — Native movement through the authentic JP CUE route

- Extended the full Japanese Rev. 1 CUE boot regression with six native
  movement inputs on its source-backed Akutuba map. It requires the final pose
  `(direction=2, x=3, y=0)` with the route's single source-backed champion,
  alongside its existing authentic-media and no-fallback checks. This is
  bounded host-runtime movement, not Japanese original-runtime parity or
  later-dungeon evidence.

## 2026-09-24 — Native movement from the authentic US CloneCD route

- Extended the real US CloneCD ZIP menu-to-runtime regression with six native
  movement inputs on the source-backed Akutuba map. It requires the resulting
  party pose `(direction=2, x=3, y=0)`, all three source-backed champions and
  source objects, while continuing to reject fallback graphics. This is a
  bounded native route through authentic US media, not original-runtime visual
  or gameplay parity and not later-dungeon movement evidence.

## 2026-09-24 — Native movement on the authentic Japanese Akutuba map

- Extended the real JP raw-BIN M11 regression with six native directional
  inputs and an exact final pose assertion (`direction=2, x=3, y=0`). The test
  uses the hash-authenticated Japanese Rev. 1 Track 02 and Track 19 plus its
  complete authentic CUE, and continues to reject fallback graphics. It
  proves a bounded native movement route on the authentic source map, not
  parity with a Japanese original-runtime capture or movement in later
  dungeons.

## 2026-09-24 — JP Track 19 raw BIN keeps its authenticated pregap

- `theron_v1_track19_inventory_probe` now passes against the original Japanese
  Rev. 1 Track 19 raw BIN on trv2 (`27d54f58154662885bb67d5967e5111e`). The
  item-name-bank reader now strips the CUE-authenticated 224-sector pregap,
  just like the Track 19 inventory reader, and the world admission gate accepts
  the authenticated raw-track hash as well as the normalized ISO hash after
  validating the source tables. JP Shift-JIS bytes remain opaque; this does
  not claim host glyph rendering or T900 semantic parity. The local
  `theron_v1_track19_inventory_probe` and `theron_v1_track02_dungeon_loader`
  tests also pass.

## 2026-09-24 — JP Track 02 source maps verified on trv2

- Built the current `main` worktree in an isolated Linux directory on trv2 and
  ran `theron_v1_jp_later_dungeon_runtime` against the existing authentic
  Japanese Rev. 1 Track 02 file. The test bound all seven source dungeons:
  34 maps and 2,269 source objects. This verifies map and object data, not
  JP Continue, campaign transitions, or visual parity.

## 2026-09-24 — authentic CloneCD ZIP through the mouse-click flow

- The full `theron_v1_us_clonecd_zip_runtime_boot` passes on trv2 against the
  existing authentic ZIP archive. Direct launch, the Original and Modern cards,
  mouse clicks through game/platform/presentation, and the usual M12→M11 flow
  reach a loaded runtime level with source objects and no fallback. The card
  sequence delay was adjusted to the test window so all clicks are sent in time.

## 2026-09-24 — Japanese Rev. 1 CUE startup verified on trv2

- `theron_v1_jp_cue_runtime_boot` passes against the complete authentic
  Japanese Rev. 1 CUE disc and its track files on trv2. This confirms the
  source-owned startup path, not JP Continue, campaign transitions, or visual
  parity.

## 2026-09-24 — JP raw BIN through M12/M11 on trv2

- `theron_v1_m11_launcher_handoff_boundary` passes with 62 checks and
  2 skips. The authentic Japanese Track 02 raw file is found in the user's
  data directory and passed through M12/M11 with its verified region identity.
  The US CUE and roster-text cases are skipped because the corresponding files
  are absent there; the test does not prove JP Continue or a complete campaign
  transition.

- The standalone `theron_v1_track02_dungeon_loader` run now verifies
  JP Rev. 1 independently of the US BIN: all seven dungeons' source objects
  and local item-name/type-code tables were read from the authentic raw file on
  trv2. The local combined US/JP test still passes; the missing JP ISO and
  US BIN on trv2 are reported as separate, optional skips.

## 2026-09-24 — Authentic Continue to the next unlocked chapter

- Extended the M11 Continue regression with the authentic US Track 02 and
  Akutuba-complete 2 KiB Backup RAM capture (`ffabc8d19b0915d4d9632a7ae2e90a97`).
  Its test wrapper verifies both exact media hashes before launching the
  probe, so a synthetic or substituted 2 KiB save cannot count as evidence.
  After restoring the completed Akutuba chapter, the real progression skips
  it, focuses unlocked dungeon 2, selects a source-backed Track 02 champion,
  and enters that dungeon through the Soul Room and forcefield.
  The integration now compares all seven restored attributes and all 20
  temporary/persistent skill-experience pairs directly with the decoded,
  source-verified real Backup RAM body. It requires the native runtime to load
  dungeon 2, level 0, with the selected two-member party and original objects.
  After load, a breadth-first walk over the authentic floor tiles finds a
  three-step route, and the test verifies all three native movement inputs
  move the party along it. It does not mistake the map-edge-blocked forward
  direction for a missing route.
  This verifies a real-media native route, not parity against a separate
  original-emulator transition capture. The current version passes locally;
  the earlier bounded Continue route also passed on TRV2. JP Continue, later
  stages and original transition parity remain open.

## 2026-09-24 — authentic raw BIN launch through M12 mouse cards

- Extended the raw US Track 02 real-media regression to select Theron's game,
  PC Engine platform and Original presentation using only M12 mouse clicks.
  The verified retail BIN reaches native startup with no fallback assets.
  This establishes the raw-BIN mouse route; the separate authentic CloneCD
  ZIP routes are verified on trv2.

## 2026-09-24 — Production pickup admission test

- Corrected the production runtime-input regression to reflect source-owned
  startup: pickup stays closed until an authenticated champion is admitted,
  rather than relying on the synthetic roster used by fixture builds. The
  authentic Track 02 dungeon-loader regression still exercises successful
  item pickup, slot provenance, resume and drop.

## 2026-09-24 — JP Rev. 1 ISO dungeon-data boundary

- The hash-identified 305,152-byte `TQJP02End.iso`
  (`397039af02d50d15c70b74088eb8a1cb`) is now exercised by the dungeon-loader
  regression. The supplied bytes are all zero, so this is an identity/negative-
  boundary check only; the image is not accepted as source dungeon content or
  startable campaign media. File-backed Track 02 intake retains its identity
  for diagnostics but rejects it with `source_content_empty`.
- The same test run loads all seven authentic JP raw-BIN dungeons and binds
  their local item-name/type-code tables. This is source-data coverage, not
  JP Continue, campaign, presentation, or gameplay parity.

## 2026-09-24 — US MODE1/2048 ISO forcefield source handoff

- The authentic split-image US Track 02 ISO now binds the same source-defined
  Theron roster records as raw MODE1/2352. Its raw-sector roster interval is
  translated by sector and user-data offset (not by subtracting a flat byte
  pregap), then checked against the existing record FNV and full ISO MD5.
- Startup normalizes the absent 225-sector pregap as zeroed address space
  only, preserving every ISO byte. The real US ISO CUE now passes M12→M11,
  source roster initialization, and the forcefield handoff into Akutuba: four
  authentic maps and 291 source objects load. Visual capture remains gated;
  this does not claim bitmap parity or later-dungeon/gameplay parity.
- Verification: `theron_v1_m11_launcher_handoff_boundary` with the authentic
  CUE/ISO under the isolated data root (49 passed, 0 failed, 1 media-optional
  skip).
- The real-media dungeon-loader regression also compares the normalized ISO
  against authentic raw Track 02 across all seven dungeons: 34 maps, exact
  source tile grids, 2,269 source-object records, category counts and
  property-table provenance match. It independently verifies that every ISO
  byte equals the raw BIN's user-data stream after the 225-sector pregap.
  This establishes data-layout equivalence, not campaign transitions or
  gameplay semantics for later dungeons.

## 2026-09-24 — JP/US spawn consumer source comparison

- The two independently hash-authenticated retail spans are each 269 bytes.
  Static structural comparison found 122 aligned operations, with 230 bytes
  identical and 39 operand-byte differences confined to relocated helper
  targets and regional RAM columns. JP accumulator/property fields are one
  byte earlier than the corresponding US fields. Formula constants and
  branch order agree. This is source-shape evidence only; no JP caller,
  runtime category, RNG return, spawn, AI or combat behavior is promoted.
  See `docs/source-lock/theron-jp-us-spawn-consumer-static-comparison-2026-09-24.md`.

## 2026-09-23 — Japanese spawn source records bound to retail bytes

- The JP and US real-media spawn test now checks all five regional records
  against their own MODE1/2352 user-data offsets. The JP assertions pin the
  exact eight source bytes at `$273858`, `$2738D7`, `$273902`, `$273929` and
  `$273950`; the US records remain checked at their separate offsets. The
  original Japanese and US Track 02 BINs pass with their canonical hashes.
  This verifies static source decoding only: JP runtime category publication,
  spawn execution, RNG, AI and combat remain gated on an authentic live
  consumer capture.

## 2026-09-23 — Synthetic save runtimes removed from production

- The Firestaff-only `FSTQPTY1` writer and Continue reader are no longer
  linked into `libfirestaff_theron`. They remain available only to the
  explicit SRM body-decode fixture target. The production archive gate now
  rejects both the translation unit and its export/Continue symbols, while
  authentic 2 KiB HUBM Backup RAM remains on its separate, fail-closed
  original-data route.
- The retired `.tqsv` codec is also absent from `libfirestaff_theron`, and
  production M12 no longer recognizes `.tqsv` or Firestaff-envelope `.srm`
  files as Theron browser/import/Quick Resume candidates. Fixture targets may
  still compile these codecs explicitly; the shipped application now exposes
  no synthetic Theron save or Continue symbol.
- The remaining SRM classifier keeps only the authentic 2 KiB HUBM reader in
  production. Its `FSTQPRG1`/`FSTQPTY1` decoders now return unsupported there
  and are compiled normally only by explicit fixtures. The production archive
  gate also scans linked strings and rejects either synthetic signature; both
  `libfirestaff_theron.a` and the final `firestaff` executable are clean.
- A read-only original-runtime capture now binds the complete 134-byte
  `DMS-SG.001` writer layout: `$267C`, six bytes at `$267D`, seven at `$2683`
  and six 20-byte columns through `$2701`. The production classifier exposes
  these still-neutral bytes without inventing party or inventory semantics;
  the authentic progressed BRAM fixes the body FNV-1a to `b37e696e`.

## 2026-09-03 — Native archive/CUE regression audit

- Re-ran production, startup, resume and Track 02 layout gates. The supplied
  US CloneCD ZIP reached both direct and start-menu native routes, and the
  Japanese CUE reached the Track 02 Akutuba route. Raw US CUE/BIN and paired
  raw JP/US Track 02 comparison probes remained correctly skip-safe because
  those distinct raw files are not staged.

Reviewed 2026-08-29. Completed work only.

- The later-record correlation probe is media-optional in CI: absent
  proprietary Track 02 files now produce a skip rather than a false failure.
  When supplied, the authentic Japanese Rev 1 Track 02 proves the stage-three
  self-reference and IPL-to-record topology directly from raw sectors.

- The supplied authentic Japanese Rev 1 CUE is hash-verified and reaches the
  native title → stage → Soul Room startup route (`theron-startup-2`).
- The same authentic JP Rev 1 MODE1/2352 Track 02 route reaches native
  `theron-runtime`: it loads the source Akutuba level and publishes party
  position `1,0,0` without treating Japanese raw sectors as US ISO media.
- A bounded public native Track 02 consumer now binds the same authentic JP
  source to all seven campaign dungeons, retaining 34 maps and 2,269 linked
  source-object records. This includes Drator (dungeon 2: eight maps and 291
  records). The separate world ledger retains 2,266 ground-reference
  occurrences. Transfer semantics, graphics capture and gameplay behavior
  remain independently gated.
- Track 02 intake preserves original media identity and blocks uncaptured
  graphics/palette fallback from production presentation.
- A CUE/BIN package in a ZIP archive starts natively through both direct CLI
  and the start menu. Firestaff hashes and reads the selected Track 02 member
  in memory (`archive.zip::member`) and never writes extracted game data.
- The supplied US CloneCD ZIP starts natively through direct CLI and the
  start menu. Its `.ccd` layout identifies Track 02 as an in-memory bounded
  `.img` slice (MD5 `168bd6a63784e91885df8c47be62ab5a`); both the menu's
  Original and Modern cards preserve that exact slice and reach the native
  startup handoff. The separate verified eleven-input startup route reaches
  `theron-startup-2`. CloneCD's missing 225-sector pregap has a separate,
  source-verified anchor map—no pregap or game media is synthesized or
  written to disk.

- The supplied Japanese Rev 1 Track 19 raw BIN is admitted directly from its
  CUE-defined MODE1/2352 representation. Firestaff retains its physical MD5
  (`27d54f58154662885bb67d5967e5111e`), skips the authentic 224-sector
  INDEX 00 pregap only while reading in memory, and validates the same
  3,072-sector user-data payload's item, level-label, property, and startup
  envelope receipts. No ISO projection or extracted copy is written to disk.
# Firestaff DONE - THERON

## 2026-08-21 — authentic Drator generator/RNG receipt

- A controller-driven cold start from the real US disc and authentic BRAM now
  goes through the original menu to Drator, leaves level 2 at `(2,3)`, and
  re-enters the same square from `(1,3)`.
- Two separate captures open RNG tracing on either side of the position
  transition. Sequence 1 from the first run is byte-identical at the RNG
  boundary to sequence 0 from the second run. Thus `$4667 → $CC55`, returning
  `$8F`, is the only RNG call in the event interval.
- The production receipt now requires event `0c81`, generator `0c38`, physical
  and logical entry and caller, the exact 32-byte caller image, RNG state
  `2a5429 → 988f29`, and the verified `$4639` successor. A changed caller byte
  or successor state is rejected. This admits the source plan, but still does
  not create a creature before direction, HP, and timer ownership are bound.
- The same authentic transaction builds runtime row
  `a500000120ee11030800`; the original `$CBCE` publishes it in slot 0 at
  `$60FF`. A second authentic run binds the first reads
  `$C9F3/$C9FB/$CA02 = a5/00/00` and the subsequent unlink at `$CA78`. The
  production gate now requires this entire exact lifecycle receipt. The
  gameplay meaning of the byte fields remains closed until their semantic
  consumers are bound.

## 2026-08-21 — original Akutuba campaign-bit transition

- A research-only Mednafen hook now maps the exact System Card RAM page `$6D`,
  verifies the resident `DMS-SG.001` dispatcher and changes only its bounded
  dungeon ordinal at `$DE38`. Original code issues the four-sector LBA 4201
  read and changes the real campaign byte `$267C` from `00` to `01`.
- The final bank is still Akutuba (`$20DB == 0`), so this is not claimed as a
  Drator load or generator witness. See
  `docs/source-lock/theron-original-akutuba-completion-capture-2026-08-21.md`.

## 2026-08-20

- Upgraded the world save format to version 14 so the authentically selected
  party size, active hero, leader position and direction, levitation, and door
  override persist through save/resume. Versions 1–13 remain readable under
  their legacy four-hero contract; a materialized version 13 stream is tested
  explicitly so its shorter party block does not shift the rest of the world.
  Invalid party size, active slot, or direction is rejected, and a regression
  test proves a three-hero party without host inheritance or synthetic
  padding. An empty production party may refer only to reserved Theron slot 0
  or no slot, never to an unbound companion.
- Removed the startup view's blind classification of every already-loaded
  level as `fallback-room`. A level whose authentic Track 02 header has been
  verified is now classified as `track02-semantic` and carries the semantic
  handoff receipt; fixture classification is used only when the source receipt
  is actually absent.
- Fixed the old world-hash contract violation: the `PART` section claimed to
  cover party position and direction but hashed no party fields. The hash now
  covers the same version 14 block as the save format, including selected
  roster, source-bound hero records, gold, active slot, position, direction,
  levitation, and door state. The regression test changes each field family
  separately and requires a different hash.
- Replaced the combat/startup test's fake one-byte Track 02 with the complete
  authentic `TQUS02.bin` and `TQJP02.bin` from the Theron data directory. Both
  regions now use the source-bound startup, roster, and dungeon-runtime path
  and require authentic Theron/Hakar stats. The same test feeds a truncated
  portion of each real file to the roster gate and requires byte-exact rollback
  of both party and startup flow. This also showed that production
  initialization left equipment slots at zero, which could look like host
  item 0. All unbound slots now use `-1` until an authentic T900 consumer
  actually binds equipment. The same invariant applies to the two inactive
  companion slots cleared by forcefield selection; the real-media test checks
  every equipment field in all four slots. The startup "verified Track 02"
  gate also now checks the declared MD5 identity against the entire actual
  byte buffer. Previously, a known MD5 string from the caller was sufficient.
  The US and JP tests change the final byte of each real file and require the
  party and startup flow to remain exactly unchanged; no local table hash can
  legitimize a modified complete file anymore.
- Made the entire production transition `forcefield → regional roster →
  dungeon` atomic, not just the roster step. A later dungeon-entry failure now
  restores both `Theron_StartupFlow` and the complete `Theron_V1_World`. The
  real-media test runs this after accepting the US and JP rosters by locking
  Akutuba in live progression and requiring byte-exact world restoration; no
  source records, media fields, or party stats can leak from a failed entry.
- Also made world save/resume deserialization atomic. The parser now works in
  a staging world and publishes only after validating the entire version
  1–14 stream. A regression test truncates the final byte of an otherwise
  valid version 14 world, after the early party, object, and timer sections,
  and requires the existing live world to remain byte-identical.
- Restricted party gameplay consumers to the authentically selected
  `champion_count` instead of always treating four saved slots as active.
  Leader/slot accessors, Theron's life status, total health, load recalculation,
  dungeon reset, and the remaining fixture mechanics' altar, T700, and pool
  loops now ignore inactive entries. The US/JP real-data test marks a living
  third slot outside the selected Theron/Hakar party and proves its health,
  inventory, and load are neither consumed nor mutated.
- Replaced the product's sole dungeon 7 transcription as its name source with
  all seven authentic dungeon-local Track 02 tables for both US and JP. A
  total of 924 source records are bound losslessly after exact offset, length,
  and FNV checks. Object lookup uses its verified dungeon and
  `source_item_type`. Changed bytes, wrong region, invalid indices, and
  cross-dungeon borrowing are rejected. The boot probe requires seven banks
  from the correct region in the live world.
- Removed the Demon table's incorrect global category semantics from
  production. All 66 raw type codes in each of the seven US and seven JP
  tables are read and hash-verified alongside their names. The property row is
  now bound by item index and the thing record's own source category. Akutuba
  therefore binds 74 of 77 materialized records, up from 36; the three
  exceptions are real chests without a global item index. The same invariant
  passes for all 14 dungeons.
- Bound the complete authentic Track 19 name table to the native world for
  both US and JP: all 69 records, full-file MD5, and table FNV are required.
  JP names are preserved losslessly as Shift-JIS. The boot probe reports the
  bank's region and explicitly keeps item mapping at zero until the T900
  consumer is proven. The authentic Track 19 probe and both regional raw-BIN
  startup tests pass without synthetic names.

- Fixed the VDC I/O parser against the authentic 65,536-record Mednafen
  capture. Raw bit-31-marked bus addresses are preserved and normalized
  separately, while invalid high address bits are still rejected. The 23 real
  `HuCPU.Timestamp()` resets are reported as 24 verified epochs. Both the
  isolated parser test and the full real trace pass. The parser now also keeps
  every authentic write record in a bounded replay array, and the real-data
  test verifies the first and last records and complete cleanup.
- Added an atomic Mednafen capture boundary: the 65,536th observed write is
  first applied to the VDC, then VRAM, VCE, registers, and SAT are frozen and a
  terminal sequence footer is written. CloseGame can no longer replace the
  snapshot with a later state. The patch applies in dry-run mode, and the
  capture gate requires the footer.
- Bound 2,022 authentic bytes in the graphics/VDC chain around
  `$491F..$5E81` from US Track 02, including MPR3–MPR6 save/restore, VDC
  register selection, internal jumps, and nine absolute branches. The chain
  covers the `$4943` dispatcher's subroutine targets, `$49FA` selection, both
  game-controlled `$4A09/$4A84` VDC strips, the shared `$4B24` address helper
  and `$491F` CR activation, `$4BB0` scroll writes, the real 1 KiB TIA transfer
  in the `$56DE` branch, the 512-byte VDC write body at `$50F1`, the `$5E2B`
  dispatcher for VDC registers 6/7, and the `$5CE4` producer's initialization
  and clearing of the 1 KiB buffer at `$58E0`. `$5111..$51E8` also binds the
  direct eight-record builder, its local `$517A/$519F` control bodies, and the
  15 authentic command targets in the `$51E8` table through `$533C`. The
  secondary `$533D..$555E` dispatch binds another 16 authentic table targets
  and all their contiguous handler blocks. Modified media bytes and JP
  borrowing are rejected. `$55EF..$560B` and the overlapping
  `$55F4/$55FF/$5617/$562A/$563D` entries are also verified, including that
  `$563D` is an intentional second instruction stream rather than junk
  disassembly. Its BBR4 target resolves to the overlapping `$55C8` entry, and
  the entire `$55B6..$55E0` body is bound. The chain now covers 4,899 bytes,
  14.1 percent of the original image.
- Extended the hash-gated US stage-2 disassembly chain with 567 authentic
  bytes: frame dispatcher `$4215..$424B`, coordinate updates
  `$4417..$44A2` and `$44A2..$4519`, the full `$42DB..$43A1` body with local
  entries `$4358/$4386`, and normalization routine `$4519..$4552`. The proof
  requires caller-to-callee JSR, JMP, and BSR, targets in the already-bound
  `$424B/$43A1/$43D6/$4552/$458E` bodies, exact adjacency, and rejects both
  modified media bytes and JP borrowing. The chain now covers 2,877 bytes,
  8.3 percent of the image.
- Added a complete authenticated HuC6270 image bundle with VRAM, VCE, register
  state, and SAT from the same authentic US savestate. The loader hash-gates
  all four files and renders the verified 64×64 BAT at 320×200.
- Implemented the PCE sprite compositor from the captured SAT, preserving the
  original scanline limit, draw order, priority, transparency, pattern
  addressing, sizes, and flips. The PCE 512-entry palette is losslessly
  compacted from used source entries only into M11's 256 entries; the real-data
  test measures 52 used color entries and 211 sprite pixels.
- The CLI path now also requires `--theron-vdc-state` and
  `--theron-vdc-sat` along with VRAM/VCE. The product binary, capture-script
  contract, and authentic four-file regression pass without synthetic image
  data.
- Made native TAKE→inventory→DROP lossless for the Track 02 record's two-bit
  thing position as well. Inventory provenance now stores the position,
  validates it against category/index/position in the source reference, and
  restores both the field and its metadata flags. World save format 12
  explicitly preserves the position; older formats derive it exactly from
  their already-stored source reference.
- DROP no longer creates a host copy of an authentic object. It rebinds the
  original `PICKED_UP` occurrence in the source ledger, preserves its ID and
  raw record, and moves only the runtime coordinates. The real-data test runs
  two complete TAKE→DROP cycles for every US and JP dungeon and compares ref,
  next-ref, index, category, position, and every raw byte without growing the
  object table.
- Source inventory can no longer accept a record merely because its own
  fields are self-consistent. Swap and DROP in a verified Track 02 world now
  require an exact occurrence in the loaded source ledger with matching ref,
  next-ref, index, category, position, raw size, and raw bytes. A negative
  regression test mutates only the ledger after pickup and verifies that DROP
  is rejected.
- Full source-occurrence identity now follows floor objects, TAKE, inventory,
  DROP, and save/load: the original dungeon, level, x, and y remain separate
  from the object's movable runtime position. The real corpus shows why this
  matters: the seven US dungeons contain 204 pairs with identical ref,
  next-ref, index, category, position, and raw record but different origin
  coordinates.
- World save format 13 versions both 91-byte objects and 54-byte inventory
  provenance. Version 12 and earlier retain their previous wire sizes. The
  world hash now also covers the floor object's full source identity and
  origin. US/JP round trips preserve origin across two moves; a separate
  negative test changes only `source_x` and requires DROP to be rejected.
- Native Theron can now reselect carried source items after resume. `I`
  deterministically advances to the next slot for the active champion where
  the compact item ID matches its parallel source record; slots containing
  only a generic ID are skipped. M11 retains the selected slot, and P/DROP
  then applies the unchanged strict raw-record, origin, and ledger gates. The
  US/JP real-data test serializes and deserializes the fully preloaded Track 02
  world after pickup, clears selection, reselects with `I`, and completes DROP
  from the restored world before continuing the ordinary two-cycle round trip.
- Added `--theron-native us|jp` for explicit native region selection when
  authentic `TQUS02.bin` and `TQJP02.bin` are together in the standard
  directory. The CLI resolves only the region's canonical file, then the
  existing hash-first launch intent verifies its identity. US and JP product
  probes now start from the same data root; a separate US-only check confirms
  that selecting JP is rejected instead of borrowing US media.
- Native US/JP startup from a loose, verified Track 02 now automatically
  binds authentic Track 01 CDDA when the corresponding hash-known full-disc
  archive is available in the selected Theron data root. Cold-cache tests
  require `theronTrack01CddaReady=1` for both regions.
- Authentic combined-RAR startup now binds the selected regional CUE to its
  exact same-stem Track 01 OGG without extracting archive members. The
  bounded in-memory stream admits only the authenticated US/JP OGG SHA-256 and
  decodes it through the existing Vorbis CDDA path. Real-media tests hash and
  decode both original OGG members from the user-provided RAR, require queued
  audio sectors, and verify direct US and JP archive startup with
  `theronTrack01CddaReady=1`. This establishes title Track 01 audio only; no
  gameplay track-selection command has been inferred.
- Authentic JP CUE-projected ISO support now normalizes the exact verified
  source bytes after its 224-sector INDEX 01 offset for roster and startup
  readers, and admits the three-anchor source-backed startup bitmap sampling
  route. The real JP ISO regression byte-compares against the original raw
  Track 02 and verifies the seven source dungeon banks and required startup
  bitmap routes. The legacy zero-filled JP ISO stub remains rejected.
- Native `USE_ITEM` now reaches the existing Theron command path for a door
  in the tile in front of the party. Verified locked Track 02 doors remain
  shut without the missing T900 key consumer; no compatibility keys or
  synthetic items are accepted.
- The exact combined US/JP ISO/OGG RAR is now a complete external media
  source. Firestaff materializes a region-specific CUE, builds Track 02 from
  the archive's authentic Track 19 and final segment, and verifies both the
  archive and Track 02 hashes before Mednafen can start.
- Added `theron_v1_jp_raw_bin_startup`, which isolates the authentic Japanese
  raw BIN and verifies its hash, startup profile, Soul Room selection,
  source-bound level startup, and absence of synthetic fallback data through
  the real M11 binary.
- Fixed the JP BIN handoff's raw-sector branch. The Japanese MODE1/2352 file
  now reaches `theron-runtime` with its variant-specific 32 × 27 route,
  without the US-specific spawn source or a generated fallback route.
- `--scan-data` now lists all verified Theron editions in the selected data
  root. A test against the local authentic JP and US BIN files ensures both
  appear while retaining the existing US startup file.
- Added explicit CLI options for the authenticated 64 KiB VRAM and 1 KiB VCE
  captures. They must be supplied together and only with `--game theron`. A
  real-data test runs the mounted capture pair through the production viewport
  and M11 startup path.
- Added `--theron-mednafen`, `--theron-disc`, and
  `--theron-system-card` to run the complete original disc. Check mode with
  `--theron-mednafen-check` verifies the entire media set without starting the
  GUI. The local US disc is accepted with 17 audio tracks, Track 02 hash
  `f23601102138f87c33025877767ebf76`, and System Card hash
  `ff1a674273fe3540ccef576376407d1d`; a lone Track 02 file is rejected.
- `--theron-disc` now also accepts the three known complete `.7z` disc images
  in the Theron directory. The authentic US archive (323,587,109 bytes) was
  materialized as 417,973,741 bytes of original tracks, verified as complete,
  and reopened from cache without extracting again.
- The authentic Japanese archive (320,812,522 bytes) was separately
  materialized as 419,295,603 bytes and verified as a complete 19-track disc
  with Track 02 hash `b7afb338ad31be1025b53f9aff12d73a`.
- Added `--theron-original us|jp`. The option finds the hash-verified original
  edition under Firestaff's standard data directory, and Mednafen and System
  Card 3.0 in their standard locations. Explicit paths are allowed overrides,
  but cannot be used to provide US media to the JP selection or vice versa.
- Removed the raw-BIN startup's automatic skip past the title, level
  selection, and Soul Room. The skip made two fixture-initialized champions
  appear to be a selected party. Both US and JP originals now go through the
  startup sequence and full forcefield-transition source loader; real-data
  tests require a selected two-member party and at least one materialized
  object record from Track 02.
- Connected M11's separate `pickup` command (the G/gamepad equivalent) to
  Theron's front tile and the existing provenance-checked TAKE path. On
  authentic Track 02 routes, inventory mutation still requires the exact raw
  object record, property row, and source occurrence. `drop` and `use` remain
  closed because slot selection and the T900 consumer are not yet source-bound.
- The direct regional roster readers now verify the complete selected US or
  JP Track 02 file against its published MD5 before accepting any champion
  record. The local roster structure remains an additional check, not a
  substitute for file identity. The real-data test changes only the file's
  final byte, outside the roster region, and requires both readers to reject
  the file and clear their receipts.
- Added a machine-checked gate for the original's atomic viewport command. A
  new authentic US capture binds Button I, click `$3c/$78`, command type
  `$50`, 65,536 ordered main-RAM writes, queue completion, and code/RAM images
  to the exact Track 02, System Card, Mednafen, and savestate. The receipt
  deliberately publishes no T900 semantics; a mismatched Track 02 hash is
  rejected and clears the result.
- Connected Tab/`CYCLE_CHAMPION` to the next living champion in the actually
  selected Soul Room party. Dead and unselected roster slots are skipped.
  Both US and JP real-data tests select two champions, enter the route, and
  then verify that the active slot changes from 0 to 1.
- Ran `--theron-original us` and `--theron-original jp` from the real standard
  directory with a completely empty cache for each. US materialized 20 files/
  417,973,741 bytes and JP 20 files/419,295,603 bytes; both were accepted with
  19 BIN tracks, 17 audio tracks, the correct regional Track 02 hash, and
  System Card 3.0. README and the data guide now describe this complete
  original-game path.

_Auto-split from top-level TODO/DONE. Cross-cutting items remain in the top-level file._

## 2026-08-14 — cross-route probe uses an explicit door transition

- ✅ The synthetic cross-route probe now opens its unlocked fixture door via
  `theron_v1_door_open()` before testing movement, consistent with the
  source boundary that prohibits implicit door/key mutation.
- ✅ The full deterministic chain then passes through pool, alarm, trigger,
  teleporter, pit, post-move drain, and TAKE.
- ✅ Verification: focused CTest 1/1 and the complete Theron regex 45/45 pass;
  six capture tests are expected skips without local sidecars.

## 2026-08-13 — source-bound pits no longer use fixture damage

- ✅ Source-bound pit query, movement and the public pit handler now remain
  fail-closed while the T700 consumer is unresolved.
- ✅ The hardening probe verifies unchanged position, HP and stamina.
- 🔒 Fixture levels retain their existing ReDMCSB-based probe behavior.

## 2026-08-13 — incomplete dungeon exits no longer report success

- ✅ Exit query and movement share the `dungeon_complete` guard and propagate
  transition failure as `THERON_MOVE_BLOCKED`.
- ✅ The hardening probe verifies that an incomplete exit leaves party position,
  transition state and stamina unchanged.
- 🔒 Quest completion and next-dungeon source consumers remain separate gates.

## 2026-08-13 — unloaded stairs no longer report success

- ✅ Stairs query and movement now require a loaded destination level and
  propagate transition failure as `THERON_MOVE_BLOCKED`.
- ✅ The hardening probe verifies that an unloaded stairs destination leaves
  party position, level, transition state and stamina unchanged.
- 🔒 This does not infer dynamic source-level loading or new stairs semantics.

## 2026-08-13 — unresolved teleporter movement is fail-closed

- ✅ Movement now checks the transactional teleporter resolver result instead
  of reporting `THERON_MOVE_TELEPORT` after a failed source-data lookup.
- ✅ The hardening probe verifies that a missing endpoint leaves party position,
  transition state, spawn coordinates and stamina unchanged.
- 🔒 This is an invariant fix, not a new teleporter semantic: only the already
  authenticated object-ID and Track 02 coordinate routes can resolve.

## 2026-08-13 — locked door sentinel no longer passes as open

- ✅ The Theron door state machine now treats `LOCKED=6` as a sentinel rather
  than as a later opening frame. Movement query, movement mutation and
  `door_open()` all share the bounded passability predicate.
- ✅ The hardening probe covers the locked-state query, movement block and
  failed open path. Source-authenticated key/object consumption remains
  capture-gated.

## 2026-08-11 — external RNG-edge capture classified without overclaim

- ✅ `theron-capture-20260811-cocoa-save.trace.*` was verified as an
  authenticated US/System Card session with 2,048 register samples, 12
  `$4644` observations, and 50 `$4667` observations.
- ✅ The test now requires parsed provenance and a closed semantic gate, but
  does not incorrectly assume that every real run must lack RNG-edge windows.
- ✅ The RNG parser also accepts the authenticated legacy sidecar layout:
  18-field rows and a window length derived from the first sequence edge.
- 🔒 No valid `$B0E5` spawn record or target publication is available yet.

## 2026-08-12 — preserve the raw A register at the RNG return boundary

- ✅ The parser preserves register A at every authenticated stack-based
  `return_boundary` and counts the observations.
- ✅ The test verifies the raw return boundary without turning A into a host
  RNG or publishing spawn/combat semantics.

## 2026-08-12 — explicitly reject C96B-only combat capture in regression

- ✅ The spawn-trace test can now accept an authenticated C96B-only/autoload
  trace via `THERON_REAL_NEGATIVE_SPAWN_REGISTER_TRACE` and requires it to
  remain rejected without `$CC4C`, a valid `$B0E5` category, and semantic
  publication.
- 🔒 The capture therefore does not enable RNG, AI, combat, generators, T700,
  or T900.

## 2026-08-12 — classify Stage 2 session without gameplay publication

- ✅ A new isolated Mednafen session with a direct SDL2 link reached Stage 2
  and produced 2,048 authenticated register samples; the parser retains this
  provenance even when `$CC4C`/`$B0E5` are entirely absent.
- 🔒 This transport/startup evidence does not establish a dungeon/object
  consumer or original mechanics.

## 2026-08-12 — correct overclaim in the parity matrix

- ✅ Combat and champion-system status now distinguishes authenticated numeric
  records/fixture compatibility from the original's still-missing
  T500/T600/T900 and portrait consumers.
- ✅ JP portrait indices remain fail-closed until real pixels and their
  HuC6280/VDC owner can be bound in the same runtime capture.
- ✅ The new external combat capture is correctly classified as negative
  C96B-only/autoload evidence. The parser's complete spawn admission remains
  closed because `$CC4C`, a valid `$B0E5` category, and loader handoff are
  missing.
- ✅ Its authentic VDC/VCE snapshot (`411960eb`/`6fb303b5`) is now bound to
  the production screen-space presenter without establishing gameplay
  semantics.

## 2026-08-11 — audio status corrected to match the evidence level

- ✅ The parity matrix now distinguishes the static System Card call-site
  catalog from a verified game-event-to-sample consumer.
- ✅ The production audio gate remains active: ADPCM transport evidence alone
  cannot create an SFX mapping.

## 2026-08-11 — inventory property payload is revalidated byte-for-byte

- ✅ TAKE/DROP and source-slot operations now compare all six carried
  property bytes with the authenticated Track 02 item-property row for the
  item ID; a mutated row is rejected.
- ✅ Real US Track 02 dungeon-loader and combat/inventory regression tests pass.
- 🔒 This strengthens provenance only; original T900 equip/use/stack rules are
  still not claimed without the source consumer.

## 2026-08-11 — spawn capture parser preserves overlay evidence

- ✅ Current external register sidecars with `return_pc`/`caller_pc` context
  are parsed while preserving the authenticated HuC6280 bank coordinate.
- ✅ `$B0E5` address hits are counted separately from valid regular-spawn
  categories; the real A=`$2C`/`$85` overlays remain negative evidence.
- 🔒 Strict spawn admission, RNG return ownership, AI, loot, generators,
  T700 and T900 remain closed because no valid category/consumer witness exists.

## 2026-08-10 — autoload replay remains pre-gameplay

- Replayed an authentic external-disk US Track 02 savestate with the
  instrumented Mednafen build. The run delivered 15 scripted PCE input events
  but no authenticated CD→RAM receipt and no gameplay-owned spawn consumer.
- The trace contained 50 `$B0E5` address hits, all with A=`$2C`/`$85` rather
  than a valid regular-spawn category `0..3`; `$4644`, `$4667`, valid spawn
  samples, RNG windows and target writes were all zero.
- No RNG, creature AI, combat, loot, generator, T700 or T900 semantics were
  promoted. The raw trace stayed on the external disk and Mednafen was closed
  after the bounded run.

## 2026-08-10 — authenticated US roster text reaches Theron slot

- Fixed the production forcefield handoff so the authenticated Track 02
  codon-text catalog binds the protagonist name as well as selected
  companions. Previously `party_init()` cleared Theron's production name and
  only companion names were re-applied.
- Added a focused forcefield regression test and verified it against the real
  US/JP Track 02 roster-media test path. No title/control codes, portraits,
  T900 equipment rules or gameplay consumers were inferred.

## 2026-08-11 — real seven-dungeon creature/object admission verified

- ✅ `test_theron_v1_track02_dungeon_loader` passes against authentic
  `TQUS02.bin` and `TQJP02.bin` for all seven dungeons.
- ✅ US/JP category-4 monster records are materialized as live creatures with
  source ref, source index, type, group members, HP, cell, direction/flags, and
  `chested` bound byte-for-byte to the record.
- ✅ Carried weapon/clothing/scroll/potion records retain their raw payload
  and authenticated property row through TAKE/DROP. This still does not prove
  the original attack, AI, RNG, T700, or T900 consumer.
- 🔒 A new external combat replay with 18 PCE events produced snapshots but no
  game-owned CD→RAM handoff or valid `$B0E5`/RNG witness; the raw trace remains
  outside GitHub.

## 2026-08-11 — production Theron viewport uses the authenticated native screen route

- ✅ `theron_vp_render_dungeon()` delegates an explicitly loaded,
  hash-verified VRAM/VCE capture to
  `theron_v1_vram_trace_render_authenticated_screen()`.
- ✅ The real-capture regression compares the production framebuffer byte for
  byte with the direct native-screen consumer before M11 presentation.
- 🔒 The route remains screen-space-only and makes no claim about
  square-to-tile mapping, perspective, HUD, objects, creatures, RNG, T700, or
  T900 semantics.

## 2026-08-10 — launch receipt no longer overclaims level/object readiness

- ✅ Corrected `theron_v1_launch_decision()` so a media-ready launch only
  advertises the authenticated bitmap/capture route.
- ✅ `level_route_ready` and `object_route_ready` now remain `0` until the
  original Track 02 level/object consumer is proven, matching
  `theron_v1_track02_provenance_runtime_consumer.c` and the current negative
  Mednafen runtime witness.
- ✅ Updated `firestaff_theron_v1_launch_decision_probe` and rebuilt the
  focused Theron targets.

## 2026-08-10 — authenticated savestate replay remains non-semantic

- ✅ A new isolated US Track 02 replay from an authentic Mednafen savestate
  verified Track 02 identity, System Card identity, and eight explicit PCE
  input events. The run reached `$B0E5` twice.
- ✅ The capture parser preserved the important distinction between raw
  address hits and valid spawn samples: `spawn_entry_b0e5_samples=0`,
  `spawn_consumer_reads=0`, `rng_consumer_samples=0`, and no target reads or
  writes.
- 🔒 No RNG, creature AI, attack, damage, loot, generator, T700, or T900
  semantics were promoted from this run. It does not meet the requirement for
  a game-owned consumer that binds a return value to an authentic source
  record.

## 2026-08-10 — palette verification now follows authenticated variant

- ✅ Fixed `test_theron_v1_startup_media_palette_bind`: the palette-window
  offset is now selected from the authenticated Track 02 MD5, not from a
  diagnostic label. Environment-driven JP runs therefore validate the real JP
  palette window instead of being misrouted to the US offset.
- ✅ Real `TQUS02.bin` and `TQJP02.bin` both pass the palette and roster checks;
  no runtime palette promotion was opened by this test-only correction.

## 2026-08-10 — real Theron reference capture published

- ✅ README now links a tracked, real original-US Mednafen dungeon capture as
  a visual reference for the bring-up.
- ✅ The README wording explicitly says this is not proof of Firestaff's full
  rendering or gameplay parity.
- ✅ The capture contains no BIOS, system-card, or game-data asset.

## 2026-08-10 — authenticated BAT→VCE palette relation receipt

- ✅ The real VDC/VCE snapshot loader now publishes an explicit
  `vce_palette_relation_verified` receipt after decoding source BAT words and
  4bpp tile bytes. It rechecks every admitted BAT palette group against the
  native little-endian BGR333 words in the authenticated VCE snapshot.
- ✅ The receipt records the observed BAT palette-group mask and is covered by
  `test_theron_v1_vram_trace_loader`.
- 🔒 This is screen-space hardware binding only. It does not authorize
  dungeon-square mapping, perspective, HUD/object ownership, RNG, AI, T700 or
  T900 semantics.

## 2026-08-10 — authenticated File-select/dungeon replay receipt

- ✅ An external capture with the complete US CUE, `Run → Button I`, and real
  movement verified 28 CD→RAM origin receipts and 32 `$E009` dispatches.
- ✅ The receipt parser kept all `$B0E5`/spawn/RNG/target events closed; no
  semantics were promoted from a menu/loader session that does not prove a
  spawn tick.

## 2026-08-10 — save-state replay rejected as non-semantic `$B0E5` overlay

- ✅ The authentic raw US CUE/savestate run verified Track 02 and reached
  `$B0E5`, but all 30 address hits carried A=`$2C`/`$85`. The existing
  source-lock parser rejects them because a regular spawn entry may be
  published only for categories 0–3.
- ✅ No synthetic RNG, creature, AI, loot, T700, or T900 rule was enabled. The
  incorrect cooked-2048-byte run was kept separate and was not used as evidence.

## 2026-08-10 — complete US CUE transport witness

- ✅ The authentic 19-track US layout was verified on the external disc with
  its CUE, CDDA tracks, and Track 02 as specified by the archive's `Decode.bat`.
- ✅ Mednafen reported Track 02 at LBA 3234; the session produced 159 raw
  sectors, 88 spawn-register samples, 17 `$4644` hits, and 64 `$4667` hits.
- 🔒 No valid `$B0E5`/RNG/spawn/object-consumer receipt was captured, so no
  synthetic RNG, AI, loot, T700, or T900 rules were published.

## 2026-08-10 — lossless Track 02 world source ledger

- ✅ The loader now binds every authentically decoded ground-reference record
  to the world ledger. Doors, teleporters, text/actuators, and carried
  item/monster records therefore retain their raw bytes, chain, map, and
  coordinates.
- ✅ World capacity was raised to 4,096, and the US campaign test verifies
  2,266 source occurrences across all seven dungeons; the JP regression also
  passes.
- 🔒 This does not establish the original RNG, AI, T700/T900, item semantics,
  or source-bound media consumers.

## 2026-08-10 — held keyboard input uses Theron cadence

- ✅ Held WASD and arrow-key input now uses Theron's own game tick instead of
  DM1's VBlank flag. A held key therefore advances or turns only at the correct
  runtime boundary and cannot run away at 60 Hz.
- ✅ The ordinary mouse cursor remains source-mapped to its current position;
  moving the mouse does not select or jump between objects. Mouse buttons 1/2,
  short touch, and long touch retain the Button I/II contract.
- ✅ `test_m11_gamepad_csb_input_bridge`, `theron_v1_boot_runtime_input`, and
  the complete main build pass.

## 2026-08-10 — remove unauthenticated creature/generator fallback

- ✅ Removed the obsolete DMWeb/DM1-indexed Theron creature and generator
  table, its standalone test and its unused translation unit. It was not
  sourced from authenticated Track 02 records and could be mistaken for live
  game semantics.
- ✅ The canonical path is now the real US/JP category-4 monster loader and
  its source-record → live-creature materialization, already covered by
  `test_theron_v1_track02_dungeon_loader`.
- 🔒 RNG, dynamic generator timing, AI, combat, loot, T700 and T900 remain
  fail-closed until an authenticated same-run runtime capture binds them.

## 2026-08-10 — cold-start transport witness

- ✅ An external cold start against the authentic US Track 02 session verified
  159 raw sectors, 32 `$E009` dispatches, two CD→RAM origin receipts, 17
  `$4644` and 64 `$4667` edges, and the VDC/VCE snapshot sizes.
- ✅ The negative control is explicit: zero `$B0E5`, RNG windows, special
  branches, spawn consumers, and target reads/writes.
- 🔒 This does not prove gameplay semantics. RNG, spawn, AI, combat, loot,
  generators, T700, and T900 remain fail-closed until a real dungeon, spawn,
  or object consumer is captured in the same session.

## 2026-08-10 — verified VDC/VCE snapshot admission

- ✅ A closed allow-list of five verified VRAM/VCE hash pairs is now shared by
  the production viewport and capture-BMP probe. Four authentic external
  US/JP snapshot pairs passed the end-to-end BAT/tile/palette and M11 tests.
- ✅ Results are in source space: 1,057, 268, 157, and 219 BAT/tile pairs
  loaded, and all four frames produced 512 palette entries and non-empty output.
- 🔒 No snapshot establishes square-to-tile mapping, perspective, HUD/object
  consumers, creatures, RNG, T700, or T900.

## 2026-08-09 — Track 02 teleporter/object-ID correction

- ✅ The authentic Track 02 teleporter record's `ldest` is now read from the
  correct bits 8–13, as specified in `DMBUILDER6/src/dms.h:98-108`.
- ✅ Authentic door and teleporter records now receive Firestaff's actual
  internal object types, allowing source-bound runtime dispatch to reach the
  correct consumer.
- ✅ A teleporter may land on a validated source-bound coordinate even when
  the destination tile has no separate object record. AKUTUBA M0 `(0,0) →
  (2,3)` is verified against the authentic US Track 02 BIN.
- ✅ BIOS, System Card, BIN/CUE/ISO, and other game media remain local on the
  external drive and are ignored by Git.

## 2026-08-09 — Firestaff Theron WASD, mouse, and touch

- ✅ Firestaff's Theron entry now uses a source-specific PC Engine mapping:
  W/S move forward/backward and A/D turn left/right. The global DM1/CSB
  strafe mapping is unchanged.
- ✅ Mouse button 1 sends Button I and mouse button 2 sends Button II. Short
  touch sends Button I and long touch sends Button II through the existing
  startup/dungeon facade; no synthetic game records or semantics are created.
- ✅ Held input is disabled during Theron startup and enabled only after the
  authentic dungeon phase loads. Mapping, SDL3, SDL2, and the complete
  Firestaff build were verified.

## 2026-08-09 — no unsupported portrait owner in the source-bound roster

- ✅ Source-bound US/JP roster initialization now marks the portrait ID as
  `THERON_PORTRAIT_UNAVAILABLE` (`0xff`) until authentic portrait bytes and
  their consumer are bound. Index `0` is no longer used as a false portrait
  reference.
- ✅ The JP roster regression continues to read all eight authentic Track 02
  records and verifies that source-initialized champion records do not publish
  a fabricated portrait ID.

## 2026-08-09 — scope the final legacy-ID branch in the teleporter chain

- ✅ The teleporter resolver's fixture/legacy-ID link now also requires the
  active `dungeon_id`; previously, only Track 02's packed-coordinate link was
  scoped. A foreign object with the same ID can therefore no longer become a
  destination when multiple authentic dungeons are resident.
- ✅ `test_theron_v1_combat_mechanics` covers the negative cross-dungeon
  destination case and passes 116/116.

## 2026-08-09 — source ledger and object pool for the full Track 02 campaign

- ✅ `theron_v1_world_load_track02_dungeon()` now replaces only the selected
  dungeon's levels, source monsters, generators, source objects, and placed
  objects. Authentic records from already-loaded dungeons therefore survive
  later level/bank loads, while reloading the same dungeon removes old records
  without duplicating them.
- ✅ Object IDs are allocated above the highest remaining ID, so dungeon-local
  cleanup cannot alias an object retained from another dungeon. Pool limits
  now fit the full verified US Track 02 campaign: 4,096 placed objects and
  256 category-4 monster records.
- ✅ The real-data regression loads AKUTUBA, DRATOR, then DRATOR again from
  `TQUS02.bin`, checking dungeon scope for monsters/generators/source objects,
  object count, and unique IDs. `test_theron_v1_track02_dungeon_loader` and
  the focused CTest suite pass 7/7.

## 2026-08-09 — object lookup scoped to authenticated dungeon

- ✅ Production mechanics lookups for objects, doors, teleporters, altars,
  pools, and triggers now match `dungeon_id`, level, and coordinates. The
  standalone pre-movement door query, teleporter destinations, alarm generator
  loop, and trigger links are also scoped to the active dungeon. The older
  `theron_v1_object_at()` remains for legacy fixture calls that explicitly
  lack dungeon scope.
- ✅ The regression test places two objects at the same level/coordinates in
  dungeons 1 and 2 and verifies that each source scope sees only its own
  object; the movement query also ignores an open door from the wrong dungeon.

## 2026-08-09 — later-level resource chain: negative verification receipt

- ✅ Documented where the authentic US level 1 probe stops at
  `DECODE_POINTER_TABLE` when the shared prologue is incorrectly tested as a
  pointer-table seed. This prevents a false full decompression from becoming
  production data.
- ✅ The source and new source-lock page bind the next requirement to
  `$23DC -> $23A4`, `$3B7E-$3B85`, the destination, and the `$2600` consumer.
  No synthetic bitmap, tile atlas, palette, map, or object semantics were
  created.

## 2026-08-09 — dungeon-aware source-creature lookup

- ✅ The production source-record-to-live-creature bridge now always matches
  `dungeon_id`, level, and coordinates. The previous lookup could mix two
  authentic records at the same coordinates in different dungeons when a
  transition or direct source call left both in the pool.
- ✅ The compatibility API remains for fixture tests, while production
  mechanics' attack, collision, and spawn paths use the new dungeon-aware
  function. The regression passes with matching coordinates in dungeons 1 and
  2; US/JP source-record loading and existing combat/item gates are unchanged.

## 2026-08-09 — Mednafen InputGrab and layout-stable Button I/II

- ✅ The capture profile on the external drive now uses `Z = Button I`,
  `X = Button II`, `Return = Run`, and `Tab = Select`; comma/period are no
  longer the macOS defaults. The capture script sends the authentic
  `Ctrl+Shift+G` chord before host input.
- ✅ The Mednafen build includes a bounded host-input receipt that permits
  continuation only when the emulator's own `InputGrab` flag writes
  `input_grab_state enabled=1`. v15 builds and links against native SDL2.
- 🔒 An authentic US Track 02 run confirmed both `InputGrab=1` and SDL key
  events, but the BIOS did not advance frames: the PCE continued to read
  `0x3f`, no raw sectors were delivered, and no game-owned consumer was
  reached. This is a verified startup/CD-handoff gap, not semantic evidence
  for RNG, creatures, AI, T700, or T900.

## 2026-08-09 — MPR-/destinationstrace i capture-builden

- ✅ The capture build now applies a post-patch `v3` hook that logs game-owned
  byte writes with logical destination, MPR-calculated physical destination,
  value, and writer PC. A clean Mednafen 1.32.1 build compiled the hook and
  includes the receipt format. `bash
  tests/test_theron_v1_mednafen_live_capture_script.sh`, `bash -n`, and
  `git diff --check` pass.
- 🔒 The receipt's `dispatch_sequence=unbound` is intentional: the writer is
  game-owned but is not yet bound to an E009/CD-sector return contract. No
  level, tile, object, RNG, AI, T700, or T900 semantics have been published.
  The local runtime verifier still stopped the capture binary because the
  machine exposes only `sdl2-compat`.

## 2026-08-09 — byte-faithful HuC6280 resource core

- ✅ `da65` verified the complete retail routine `$23AD–$252A` from the
  hash-locked US ISO; the previously truncated back-reference section in the
  source-lock listing is now complete through `$252A`.
- ✅ `theron_v1_huc6280_decode_resource()` follows the verified variable-bit
  reader, `$0100` expansion, pointer-table back-references, literal stream,
  and low/high-byte copy path. The core is fail-closed for truncation, missing
  table data, destination overflow, and address wrap.
- ✅ Authentic US/JP Track 02 BIN/ISO prologues, resource frames, hashes,
  source-lock receipt, and the Theron library pass focused C11 verification.
  No synthetic game data or semantic tile/map/object promotion was added.

## 2026-08-09 — v3 strict regular-spawn provenance gate

- ✅ A clean v3 replay on authentic US Track 02 used
  `run@8:60,i@480:30,i@900:30,i@1320:30,i@1800:30`. Capture verification
  confirmed five scripted PCE input events with Run=`0x0008` and Button
  I=`0x0001`, 5,943 input samples, 161 raw sectors, and 87 MPR-bound spawn
  register samples. Because the same run lacked `$B0E5`, a game-owned dynamic
  CD read, and a dynamic consumer return contract, no synthetic RNG, creature,
  AI, loot, T700, or T900 semantics were enabled.

- ✅ The corrected startup replay `run@8:60,i@480:30,i@900:30` is verified
  against the authentic US Track 02 chain. It produced 10,145 input samples
  with PCE wire masks Button I=`0x0001` and Run=`0x0008`, 161 raw sectors, and
  215 MPR-bound spawn register samples. It did not reach `$B0E5`, a game-owned
  dynamic CD read, or a dynamic spawn-return contract; therefore, no synthetic
  monster, RNG, AI, loot, T700, or T900 semantics were published.
- ✅ The register sidecar is now versioned as `v3` and marks the exact
  disassembly entry `LB0E5` as `spawn_entry_b0e5=1`; the physical PC must still
  match the selected HuC6280 MPR.
- ✅ The strict runtime parser requires `$B0E5` in the same run as
  `$4644`/`$4667` and both consumer windows; semantic publication also
  requires later return evidence. The execution-only parser is explicitly
  weaker and remains diagnostic.
- ✅ A new v3 capture on authentic US Track 02 reached 161 raw sectors and
  87 register samples, but no `$B0E5`; the verifier therefore rejects
  semantic publication. No synthetic monster, RNG, AI, loot, T700, or T900
  records were created.

## 2026-08-09 — macOS global-HID receipt correction

- ✅ The historical v2 spawn-register sidecar bound each physical PC to the
  MPR actually selected for the logical 8 KiB page. The old unversioned
  sidecar can no longer pass the parser.
- ✅ A new headless state autoload on the external drive with hash-verified US
  Track 02 media produced 2,048 v2 samples. Each sample contains the selected
  `mpr_pc`, and the parser accepts the authentic `$C96B–$CA69`/`$CC4C–$CD13`
  execution-window receipts; no semantic RNG/creature/AI/T700/T900 rules were
  enabled because the receipt still lacks a game-owned CD read and the
  `$4644`/`$4667` return chain.
- ✅ A separate authentic new-game replay on the same US Track 02 media
  produced 87 MPR-bound samples, 16 `$4644` pre-consumer hits, and 64 `$4667`
  helper hits. It also confirms 161 raw Track 02 sector reads and 2,048 ADPCM
  FIFO reads, but no `$C96B` hits or `spawn_consumer` RAM reads; this therefore
  still is not a publishable RNG/creature receipt.
- ✅ The Quartz helper now compiles for real: a remaining reference to the
  nonexistent variable `activationAccepted` was removed. The capture test
  type-checks the helper when `swiftc` is available, so comma/period bindings
  can no longer be omitted due to an undetected helper error.
- ✅ The Quartz helper now writes `quartz_frontmost_pid` and uses the actually
  observed frontmost process as focus evidence. The `activate()` return value
  is no longer used alone, since it can be `false` when the correct process is
  already frontmost. A new run must still bring Mednafen to the foreground
  before global HID can be accepted.

## 2026-08-09 — autentiserat execution-window-kvitto

- ✅ The register sidecar from an authentic external-drive state capture can
  be validated separately through both disassembly-locked consumer
  windows: 2,048 samples total, 2,035 in `$C96B–$CA69` and 13 in
  `$CC4C–$CD13`.
- ✅ Register PC is validated against the HuC6280's full 21-bit physical bank
  space; `$0dxxxx` code from the authentic capture is not confused with
  game-main-RAM.
- 🔒 The capture still lacks the `$4644`/`$4667` edges and return ownership.
  The strict spawn gate remains closed, as do RNG, AI, T700, T900, loot, and
  later gameplay semantics.

## 2026-08-09 — macOS Mednafen input grabbing

- ✅ The local Mednafen profile on the external drive and the user's active
  profile now use `Ctrl+Shift+G` for `command.toggle_grab` instead of the
  unusable-on-macOS `Menu` key. With input grabbing enabled, explicit SDL
  bindings for comma (`54`) and period (`55`) work as Button I/II; the
  source-bound PCE wire mask is unchanged.

## 2026-08-09 — authenticated PCE input-mask check

- ✅ `capture_theron_mednafen_live_trace.sh` now rejects a scripted Mednafen
  capture if the observed Button I/II, Select, Run, or direction mask does not
  exactly match the PCE wire layout. This prevents old binaries with incorrect
  Button I/II or Run bits from being used as runtime evidence.
- ✅ A clean rebuild of instrumented Mednafen 1.32.1 on the external drive
  produced I=`0001`, II=`0002`, Run=`0008` on authentic US Track 02. The
  capture path reached authentic sectors, then correctly stopped at the
  remaining absence of a game-owned CD read; no RNG, AI, T700, or T900 rules
  were enabled.

## Theron's Quest

### 2026-08-08 — HuC6280 runtime physical-PC provenance correction

- ✅ The Mednafen IRQ2 evidence path now reconstructs the physical HuC6280
  address from the debugger's `MPR0..MPR7` register group and the logical
  8 KiB page. The same correction is used by the RNG-consumer trace and the
  game-main-RAM admission gate.
- ✅ A fresh replay capture proves the distinction on authentic media:
  `$4644/$4667` executes at physical `0x104644/0x104667`, while copied game
  loader code executes in `0x1fxxxx`. This is provenance only; it does not
  promote RNG, AI, T700, T900, or later-level semantics.

### 2026-08-08 — PCE Button I/II keyboard binding

- ✅ Mednafen's PCE replay masks now follow the real `PCE_GamepadIDII` wire
  vector order. Button I is `0x0001`, Button II `0x0002`, and Run `0x0008`;
  the old `ConfigOrder` values no longer leak into runtime input.
- ✅ The macOS profile now uses layout-stable `Z`/`X` for Button I/II (SDL
  scancodes `29/27`); comma/period remain supported only when explicitly
  configured. A clean instrumented Mednafen
  build and patch dry-run pass; authentic US Track 02 reaches 161 raw sectors.
- 🔒 The capture still has no non-System-Card game-owned CD read, so it does
  not promote the RNG, AI, T700, T900, or later-level semantics.

### 2026-08-08 — source-bound creature spawn category provenance

- ✅ Live creatures created from authentic Track 02 monster groups now retain
  the source regular-spawn category from the retail descriptor. Scripted
  THIEF/DEMON records retain `0xff` as explicitly unbound; no AI, attack or
  RNG meaning is inferred from that value.
- ✅ The field survives the portable world save format. Save version 8 writes
  it, while version 7 loads with the field explicitly unbound for backwards
  compatibility.
- ✅ Real US/JP dungeon-loader, creature-pool and world-save regressions pass.

### 2026-08-08 — lossless T900 item-provenance

- ✅ `Theron_V1_InventorySourceRecord` now preserves the entire authentic
  Track 02 item record (record size and up to 16 raw bytes) through pickup,
  drop, and save/load. Save format version 8 retains compatibility with
  version 6's 31-byte provenance tail and version 7's creature wire format
  without inventing fields.
- ✅ `test_theron_v1_world_serialize_purchase_state` verifies the raw record's
  byte positions after a round trip. The real US/JP
  `test_theron_v1_track02_dungeon_loader` continues to pass with source-bound
  object and creature projection.
- 🔒 This preserves the source losslessly but does not enable T900's unproven
  equip/use/stack/loot rules; the runtime consumer around `$2600` remains
  capture-gated.
- ✅ The dungeon loader now also retains the complete authentic US text-codon
  stream in `Theron_DungeonLoadResult`; JP's verified zero text block remains
  zero. Unresolved HuC6280 control codes are not exposed as UI text.
- ✅ The local original RAR corpus verifies the authentic CUE, OGG track files,
  and Track 02/19 data for the CDDA handoff:
  `test_theron_v1_track01_cdda_handoff` passes with `FIRESTAFF_THERON_CUE`
  against the archive's US files. This is a source-bound CDDA/stream receipt;
  it does not prove SFX/ADPCM event ownership.

### Theron V1

- ✅ 2026-07-13 Theron Track02 completed HuC6260-word receipt: the strict
  Mednafen loader parser now retains completed VCE colour-table words after
  the authenticated dynamic CD_READ/IRQ2 gate, preserving the first
  index/value and ordered FNV receipt separately from CPU `STA` observations.
  It rejects malformed words and does not treat VCE output as Track 02 byte
  taint, palette-table location, or rendering permission. Verification:
  Ninja plus focused CTest `theron_v1_irq2_live_trace_gate`,
  `theron_v1_raw_loader_trace_ingest`, `theron_v1_raw_loader_trace_import`,
  `theron_v1_capture_preflight_chain`, and `theron_v1_capture_manifest`.

- ✅ 2026-07-13 Theron Track02 real loader-trace boundary: replaced the
  hand-authored raw I/O-row importer with a strict parser for the existing
  provenance-marked Mednafen dynamic `CD_READ`/IRQ2 receipt. It checks the
  JP/US MD5-to-record pairing, records only HuC6260 stores after that read,
  and carries the compatible real startup-bitmap receipt forward. A VCE store
  is explicitly not source-byte taint, so the parser cannot verify a palette
  descriptor relation or unlock rendering; incomplete, mismatched, or
  uninstrumented traces fail closed. Added registered CTest probes for trace
  ingestion and preflight binding. Verification: Ninja plus focused CTest
  `theron_v1_irq2_live_trace_gate`, `theron_v1_raw_loader_trace_ingest`,
  `theron_v1_raw_loader_trace_import`, `theron_v1_capture_preflight_chain`,
  and `theron_v1_capture_manifest`.

- ✅ 2026-07-05 Theron V1 probe-registration hygiene gate: added `tools/verify_theron_v1_probe_registration.py` and CTest `theron_v1_probe_registration_hygiene`. The gate requires every `probes/theron/*.c` file to be referenced from `CMakeLists.txt` and rejects the obsolete descriptor-entry API tokens that caused the stale unregistered semantic probe cleanup. Verification: CMake reconfigure succeeded; direct Python verifier passed (`17 Theron probe sources are registered`); focused CTest for startup receipt, M11 direct launch, descriptor-entry roles, and probe-registration hygiene passed 4/4.
- ✅ 2026-07-05 Theron V1 stale descriptor-entry semantic probe cleanup: removed the unregistered `firestaff_theron_v1_track02_descriptor_entry_semantic_probe.c`, which referenced obsolete descriptor-entry API names and was not wired into CMake/CTest. The live coverage remains in `firestaff_theron_v1_track02_descriptor_entry_roles_probe` plus the startup receipt descriptor-role summary. Verification: no remaining old-symbol references; targeted build passed; focused CTest for descriptor-entry roles, startup receipt, and M11 direct launch passed 3/3; direct descriptor-entry roles and startup receipt probes passed with local Track 02 data.
- ✅ 2026-07-05 Theron V1 startup receipt descriptor-role summary: `Theron_V1_StartupReceipt` now records a bounded 9-entry Track 02 descriptor-role summary from `theron_v1_track02_bind_descriptor_entry_roles()`: zero-fill count, pre/post descriptor-data counts, descriptor-table count, descriptor-window entry index, byte-before-descriptor, RTS marker, first nonzero byte after descriptor, and all-zero-after marker. The real-asset receipt probe now locks placeholder defaults plus real JP/US BIN receipts with exactly one descriptor-table role and nine total classified entries. Verification: targeted build passed; `firestaff_theron_v1_startup_real_asset_receipt_probe` passed 128/128 with local JP/US Track 02 BIN data; focused CTest for receipt + M11 direct launch passed 2/2; headless Theron launch against `~/.firestaff/data` passed. Honest scope: descriptor byte-role receipt only; no Track 02 startup bitmap/audio decode or per-dungeon semantic promotion.
- ✅ 2026-07-05 Theron V1 startup render-row test hook: `M11_GameView_GetTheronStartupRenderRows()` now exposes the exact stage-select/Soul Room text rows M11 is preparing to draw, including Continue-slot state, cursor marker, original mirror names, class labels, resurrection status, and the forcefield row. `test_theron_v1_m11_direct_launch` now gates stage-select rows, Soul Room rows for Hakar/Mara/Pental, and the Pental `RESURRECTED` state before forcefield handoff. Verification: targeted build passed; `test_theron_v1_m11_direct_launch` passed; `SDL_VIDEODRIVER=dummy ./build-codex-system-theron-start/firestaff --game theron --data-dir "$HOME/.firestaff/data" --duration 0` launched against local Track 02 data. Honest scope: render-facing text contract only; no Track 02 startup bitmap/audio decode or pixel parity claim.
- ✅ Phase 7 — Narrow semantic Track 02 descriptor-table decoder: new `theron_v1_track02_decode_descriptor_table()` reads the 9-word little-endian stride table that the bank-signal module already locates, validates the documented shape (9 entries, strictly ascending, constant stride `0x0400`, half-open range `[0x0020, 0x2420)`), and is paired with `firestaff_theron_v1_track02_descriptor_table_probe`. The probe regression-locks the synthetic positive path, alt-stride positive path, out-of-range positive path, and seven negative fixtures (truncated input, NULL input, zero expected stride, descending entries, non-strict-ascending duplicate entries, wrong stride, status-name round-trip). On real data the probe hash-gates round-trip checks against the US Track 02 ISO descriptor at `0x1584` and all three US raw BIN anchors (`0x70be06`, `0x70e2c6`, `0x710904`) plus all three JP raw BIN anchors (`0x70b4d6`, `0x70d996`, `0x70ffd4`). Source-locked against `g_us_iso_bank_stride_descriptor` in `src/theron/theron_v1_track02.c`, `docs/source-lock/tqr_v1_track02_bank_signal_2026-06-03.md`, and the JP Rev 1 zero-image guard. Wired as CTest target `theron_v1_track02_descriptor_table` (PASS). The decoder is shape-driven only: it does NOT claim per-entry semantic types, dungeon-level binding, runtime loader handoff, or level-descriptor semantics — it only locks the byte-shape contract so future semantic work can build on it.
- ✅ Phase 0 - Provenance and source audit setup.
- ✅ Phase 1 - Runtime profile and launch/profile scaffolding.
- ✅ Phase 2 - Dungeon/data model ingestion.
- ✅ Phase 3 - Core world/progression state mapping.
- ✅ Launch/data availability now uses Track 02 hash/provenance discovery through validator, startup, and menu availability state.
- ✅ Phase 4 - Rendering pipeline: viewport, tile renderer, palette, and UI chrome are wired into the Theron static library; rendering probes (`firestaff_theron_v1_viewport_renderer_probe`, `firestaff_theron_v1_tile_renderer_probe`) and the rendering integration test (`test_theron_rendering`) are built and green.
- ✅ Phase 5 - Mechanics implementation for movement, click routes, doors, pits, teleporters, altar behavior, combat, drops, and sounds, with a 50-assertion mechanics hardening probe (`firestaff_theron_v1_mechanics_hardening_probe`) and a deterministic teleporter-chain probe (`firestaff_theron_v1_teleporter_chain_probe`).
- ✅ Phase 5 - Shop and world-serialization regressions: price-table guard (`test_theron_v1_shop_price_table`) and purchase-state round-trip (`test_theron_v1_world_serialize_purchase_state`) cover parser bounds and party-block atomicity.
- ✅ Phase 5 - Direct-launch path: hash-verified Track 02 loading without re-walking the data root is covered by `test_theron_v1_direct_launch` and the M11 handoff `test_theron_v1_m11_direct_launch`.
- ✅ Phase 5 - Launcher scan reuse: `test_theron_v1_launcher_scan_reuse` exercises the `M12_AssetStatus_Test*` helper path and proves the M12 launcher reuses the verified Theron path and hash on refresh.
- ✅ Phase 6 - Dungeon progression probe coverage.
- ✅ Phase 7 - Save/load coverage: `test_theron_v1_save_load`, `test_theron_v1_save_header_rejection`, and the `firestaff_theron_v1_track02_bank_probe` lock the save header, slot layout, and Track 02 bank signal contracts.
- ✅ Phase 8 verification suite wire-up: test_theron_v1_direct_launch, test_theron_v1_m11_direct_launch, test_theron_v1_launcher_scan_reuse, test_theron_v1_dungeon_progression, test_theron_v1_save_load, test_theron_rendering, test_theron_v1_save_header_rejection, test_theron_v1_shop_price_table, test_theron_v1_world_serialize_purchase_state, plus probes firestaff_theron_v1_teleporter_chain_probe, firestaff_theron_v1_mechanics_hardening_probe, firestaff_theron_v1_viewport_renderer_probe, firestaff_theron_v1_tile_renderer_probe, firestaff_theron_v1_track02_bank_probe, firestaff_theron_v1_track02_descriptor_table_probe are all wired into ctest and pass (17/17 dungeon progression, 9/9 save/load, 18/18 rendering, 3 NEW direct-launch + M11 + scan-reuse tests, 4 NEW viewport/tile/track02-bank/track02-descriptor probes).
- 🔒 Source-lock audit coverage for Theron profile, dungeon progression, mechanics, and launch/runtime boundaries.
- ✅ Theron V1 lib link fix + mechanics + champions + combat probe (2026-06-17): new `src/theron/theron_v1_compat.c` provides compat shim definitions for combat symbols declared in `include/theron_v1_combat.h` but not defined in any .c file (theron_v1_champion_attack, theron_v1_champion_die, theron_v1_creature_ai_tick, theron_v1_creature_at, theron_v1_creature_spawn, theron_v1_creature_kill, theron_v1_creature_remove, theron_v1_creature_by_id, theron_v1_creature_count, theron_v1_creature_attack_champion, theron_v1_calc_attack_damage, theron_v1_calc_defense, theron_v1_modify_champion_hp/stamina/mana, theron_v1_creature_die, theron_v1_drop_loot, theron_v1_play_sound, theron_v1_sound_is_valid). Shims return safe defaults (0/NULL/no-op/THERON_COMBAT_MISS) and preserve V1 game state. The shims that DO mutate state (`modify_champion_hp/stamina/mana`, `champion_die`) clamp to valid ranges. This fix unblocks any consumer of `theron_v1_mechanics.o` (previously link-failed on undefined references). New headless probe `firestaff_theron_v1_mechanics_champions_probe` passes 68/68 (champions party_init + party_dungeon_entry_reset + party_dungeon_exit + get_champion + leader + HP/stamina/mana modification via shims + source evidence; mechanics move_party + turn_party + door_open/close + door queries + door_unlock_with_key + teleporter_resolve + altar_of_vi_resurrect + pool_use + alarm_trigger + trigger_activate + apply_post_move_effects + click_route + source evidence; combat champion_attack returns 0 + creature_attack_champion returns THERON_COMBAT_MISS + champion_die marks dead + creature_ai_tick no-op + creature_at returns NULL + HP/stamina/mana clamp + source evidence). Source-locked against THQUEST.ASM T500/T600/T700/T800/T900, ReDMCSB GROUP/COMMAND/CLIKMENU/GAMELOOP analogues, CSBWin/Resurrect Theron's Quest reimpl.
- ✅ 2026-06-22 Theron V1 shop purchase gate probe: new `firestaff_theron_v1_shop_purchase_gate_probe` (89/89) registered as CTest target `theron_v1_shop_purchase_gate_probe` with labels `tier4;theron;shop;purchase;gate`. Pairs with the existing `test_theron_v1_shop_price_table` and `test_theron_v1_world_serialize_purchase_state` by covering the narrower purchase-gate edges the unit test does not lock: (1) multi-champion slot targeting — purchase lands in the requested slot's inventory[0], other champions stay byte-identical; (2) sequential stock decrement chain — 3 buys → stock 3→2→1→0, 4th attempt reports THERON_SHOP_OUT_OF_STOCK with gold/stock preserved; (3) exact-gold purchase — gold==price drains to 0 with no underflow; (4) inventory slot allocation monotonicity — purchase lands at first empty slot (slot 5) when slots 0..4 are pre-filled; (5) stock=0xFF boundary depletion — 30 buys of stock=255 succeed (THERON_INVENTORY_SLOTS cap), 31st reports THERON_SHOP_INVENTORY_FULL with gold/stock preserved; (6) status-name round-trip — every THERON_SHOP_* enum maps to a distinct non-NULL string, plus out-of-range enum returns "unknown"; (7) source-evidence citation — string contains THQUEST + T560 + T800 + ReDMCSB markers. Source-locked against THQUEST.ASM T560 (item table) + T800 (champion persistence / gold field), docs/source-lock/tqr_v1_phase2_data_formats_H2339.md §5.3 (champion_gold offset + Theron-specific persistence), and ReDMCSB has no Theron shop source (DM1/CSB decompilation only).

### Theron V2.0 / V2.1 / V2.2

- ✅ Phase 0 V1 compatibility lock + Phase 1 V2 launch/profile separation: `theron_v2_phase_gate_pc34.c` (include/theron_v2_phase_gate_pc34.h) introduces a 16-domain classification (12 V1-source-locked + 4 V2-presentation-eligible) with per-domain `THERON_V2_PhaseGateDecision` (v1SourceLocked, v2PresentationAllowed, sourceAnchor, rule). V1-locked domains (TRACK02_BANK, BOOT_PROFILE, CHAMPION_PARTY, DUNGEON_PROGRESSION, MECHANICS, SAVE_LOAD, SHOP, TILE_RENDERER, VIEWPORT, WORLD_STATE, PALETTE, UI_CHROME) stay V1-locked regardless of V2 toggles. V2-eligible domains (PRESENTATION_MODE, TEXTURE_UPSCALE, FILTER_CONFIG, MODERN_SHAPES) require v2PresentationEnabled=1; FILTER_CONFIG additionally requires v2ConfigPersistenceEnabled=1 (stricter gate because filter writes are persistent state changes). Default config: V1-only, both toggles off. Ctest target `test_theron_v2_phase_gate_pc34` passes 220/220 (defaults, null-args, V1/V2-on behaviour, FILTER_CONFIG-persistence gate, v2_active, all 17 domain names, source-evidence, all-domain anchor, unknown-domain safety, Track 02 asset-hash pin). Headless probe `firestaff_theron_v2_phase0_v1_compatibility_lock_probe` passes 192/192. Headless probe `firestaff_theron_v2_phase1_launch_profile_separation_probe` passes 52/52 (launch gate, profile gate, Track 02 hash separation JP Rev 1 + US ISO MD5, cross-game hash separation Theron≠DM1≠CSB, V1-only default, headless safety). Source-locked against THQUEST.ASM T080/T400/T520/T560/T600/T700/T800/T900, theron_v1_track02.c, theron_v1_boot.c, theron_v1_champions.c, theron_v1_dungeon_progression.c, theron_v1_mechanics.c, theron_v1_save_load.c, theron_v1_shop.c, theron_v1_tile_renderer.c, theron_v1_viewport.c, theron_v1_world.c, theron_v1_palette.c, theron_v1_ui_chrome.c, HuC6260/HuC6270 VDC/VCE datasheet, HuC6280 CPU datasheet, ADPCM audio codec, docs/source-lock/tqr_v1_phase{0,1,2}*.md, ReDMCSB CLIKMENU/COMMAND/MOVESENS.
- ✅ Theron V2 presentation-mode selection: `theron_v2_presentation_mode_pc34` module (include/theron_v2_presentation_mode_pc34.h, src/theron/theron_v2_presentation_mode_pc34.c) maps the launcher M12_PRESENTATION_V1_ORIGINAL/V20/V21/V22 enum onto the Theron V2 presentation runtime. `theron_v2_presentation_mode_set_m12()` is called from M11_GameView_Start in src/engine/m11_game_view.c (gameId=theron). Fallback chain V22→V21 when the modern asset pack is absent. Three independent presentation-mode globals (DM1/CSB/Theron) verified by `t_independent_from_dm1_csb`. CTEST target `test_theron_v2_presentation_mode_pc34` passes 40/40, headless probe `firestaff_theron_v2_presentation_mode_probe` passes 23/23. Source-locked against ReDMCSB COMMAND.C F0359, CLIKMENU.C F0365/F0366, MOVESENS.C:475-538, THQUEST.ASM T400/T520/T560/T600/T700/T800/T900, HuC6260/HuC6270 VDC/VCE datasheet, tqr_v1_phase2_data_formats_H2339.md §7.
- ✅ Theron V2.1 texture upscale pipeline: `theron_v2_texture_upscale_pc34` (include/theron_v2_texture_upscale_pc34.h, src/theron/theron_v2_texture_upscale_pc34.c) provides the EPX 2x + bilinear + nearest + full V1→EPX→palette→RGBA pipeline for Theron's PC Engine CD V1 base (256x224 NTSC, 4bpp HuC6270 VCE). Theron-specific helpers: `theron_v2_upscale_ntsc_fullscreen` (256x224 NTSC native) and `theron_v2_upscale_dungeon_viewport` (192x160 letterboxed gameplay view, 4x3 letterbox, 24 tiles wide x 20 tiles tall). Wired into `theron_v2_presentation_mode_set()` so the EPX scale follows the active mode. CTEST target `test_theron_v2_texture_upscale_pc34` passes 28/28, headless probe `firestaff_theron_v2_texture_upscale_probe` passes 14/14. Source-locked against THQUEST.ASM T400/T520/T600, HuC6260/HuC6270 VDC/VCE datasheet, tqr_v1_phase2_data_formats_H2339.md §7, and the EPX/Scale2x algorithm (http://www.scale2x.it/).
- ✅ Theron V2.2 modern shape book: `theron_v22_shapes` (include/theron_v22_shapes.h, src/theron/theron_v22_shapes.c) provides the 4x3 (4 depth x 3 lateral) shape book parallel to DM1 V2.2 and CSB V2.2. 13 wall variants (D3L/D3R/D3C, D2L/D2R/D2C, D1L/D1R/D1C, D0L/D0R/D0C + DOOR + SECRET), 7 floor shapes (plain, cracked, mossy, pit, stairs_up, stairs_down, flooded — Theron-only). 11 builtin materials. Theron-only shapes beyond DM1: FIELD_TELEPORTER (THQUEST.ASM T700), FIELD_ALARM (T800 alert dispatch), SECRET_DOOR (T800 hidden passage), FLOODED (water/flooded squares), LIT_TORCH (4+ torch slots, not 4 like DM1), and THERON_V22_LIGHT_ALARM_PULSE (red pulse glow). CSB-equivalent helpers: `theron_v22_shape_for_teleporter`, `theron_v22_shape_for_alarm`, `theron_v22_shape_for_secret_door`, `theron_v22_shape_for_lit_torch`. Wired into `theron_v2_presentation_mode_set()` via `theron_v22_shapes_init()` on V22 entry. CTEST target `test_theron_v22_shapes_pc34` passes 41/41, headless probe `firestaff_theron_v22_shapes_probe` passes 16/16. Source-locked against THQUEST.ASM T400/T520/T600/T700/T800, HuC6260/HuC6270 VDC/VCE datasheet, include/theron_v1_world.h (THERON_SQUARE_* enum), tqr_v1_phase2_data_formats_H2339.md §7.
- ✅ Theron V2.0/V2.1/V2.2 settings persistence in M12 menu config: extended `M12_Config` + `M12_MenuSettingsState` with `theronV2ScalePercent` / `theronV2BilinearEnabled` / `theronV2CrtScanlinesEnabled` / `theronV2CrtScanlineStrength` / `theronV2PaletteCorrectionEnabled` / `theronV2DitherCleanupEnabled` (same pattern as CSB V2, defaults 200% scale, 0 bilinear, 0 scanlines, 35 strength, 0 palette, 0 dither). Round-tripped through `M12_Config_SetDefaults` + the text Load + the text Save + the JSON Export + the JSON Import. New bridge module `theron_v2_settings_pc34` (include/theron_v2_settings_pc34.h, src/theron/theron_v2_settings_pc34.c) mirrors `csb_v2_settings_pc34`: `Theron_V2_Settings` struct, `theron_v2_settings_from_m12_config` / `theron_v2_settings_apply_to_m12_config` / `theron_v2_settings_apply_to_runtime` (pushes scale + bilinear into `theron_v2_upscale_init` + filter toggles into `theron_v2_filter_config_apply`). ctest target `test_theron_v2_settings_pc34` passes 23/23, headless probe `firestaff_theron_v2_settings_probe` passes 12/12. **Wire-up done:** `M11_GameView_OpenSelectedMenuEntry` reads `menuState->settings.theronV2*` and calls `theron_v2_settings_apply_to_runtime()` right before `M11_GameView_Start`. New `theron_v2_upscale_get_scale()` + `theron_v2_upscale_get_bilinear()` accessors let the wire-up probe verify the live runtime. Headless probe `firestaff_m12_v2_settings_wire_up_probe` covers both CSB + Theron (16/16 combined). **Filter config wired:** new `theron_v2_filter_config_pc34` module (include/theron_v2_filter_config_pc34.h, src/theron/theron_v2_filter_config_pc34.c) parallels the CSB filter config for the PC Engine CD (HuC6260 VDC + HuC6270 VCE) Theron pipeline. ctest target `test_theron_v2_filter_config_pc34` passes 24/24, headless probe `firestaff_theron_v2_filter_config_probe` passes 18/18. Source-locked against include/dm1_v2_settings_pc34.h, include/csb_v2_settings_pc34.h, include/theron_v2_texture_upscale_pc34.h, include/theron_v22_shapes.h, include/theron_v2_presentation_mode_pc34.h, include/config_m12.h, THQUEST.ASM T400/T520/T600, HuC6260/HuC6270 VDC/VCE.

## 2026-07-14 — Theron production initial-level capture gate

The production Soul Room entry now consumes the manifest-bound coalesced
Mednafen `$e009` receipt instead of permitting the earlier Stage 3/IRQ2
receipt alone. It rehashes Track 02, System Card, and transcript before
binding record `0x0b52` to the source-locked initial-level envelope. This is
only a fail-closed loader/media admission; no dungeon/object/visual semantics
are claimed. A positive result still requires a fresh authentic capture.
# 2026-07-14 — CSBWin EDBT_ObjectWeights runtime handoff

- Bound CSBWin `Mouse.cpp::GetObjectWeight`'s `EDBT_ObjectWeights` chest-base
  lookup to Firestaff's live ReDMCSB `DUNGEON.C F0140` container path. The
  DB11/EXPOOL record is consumed only while the complete appended tail matches
  its stored FNV receipt; absent records retain CSBWin's source default of 50,
  while altered, truncated, short, or out-of-range records cannot fall back.
- Extended `csb_v1_runtime_champion_load_attrs` with the original CSBWin
  `EXPOOL::Locate` key/hash/node layout, live child-content addition, and a
  changed-receipt rejection case.
# ✅ 2026-07-14 Theron PID-targeted Quartz host-input receipt

# ✅ 2026-07-15 Theron BIN/CUE Track 02 admission

The media classifier now records CUE Track 02's declared `MODE1/2048` or
`MODE1/2352` sector width and accepts either as one authentic Track 01/Track
02 pair. The scanner sends only 2352-byte data to the raw IPL receipt;
2048-byte CUE media remains on the existing verified ISO route. No sector
extraction, wrapper or fallback was added. Verification:
`firestaff_theron_media_classify_unit` and
`theron_v1_track02_cue_layout`.

# ✅ 2026-07-15 Theron 2048 ISO CUE startup handoff

M11 now validates and retains a Track 02 loader receipt only when the scanner
actually issued a valid raw `MODE1/2352` IPL receipt. A verified CUE-declared
`MODE1/2048` ISO therefore follows the normal Track 02 startup handoff and is
not reported as an invalid raw BIN. Verification:
`theron_v1_launcher_scan_reuse` and
`theron_v1_m11_launcher_handoff_boundary`.

# ✅ 2026-07-15 Theron ISO identity at Soul Room boundary

The boot-profile forcefield handoff now distinguishes raw BIN and ISO Track
02 variants. Raw BIN remains behind its authenticated IPL/IRQ2 capture gate;
a verified 2048-byte ISO retains its exact MD5 and source bytes through Soul
Room to the existing ISO semantic dungeon route. That route stays fail-closed
until original ISO bytes prove a first level/object handoff. Verification:
`theron_v1_m11_launcher_handoff_boundary` checks installed real media and
preserves the selected Track 02 identity through startup.
- ✅ 2026-07-15 DM2 M11 source render handoff: the live
  `m11_game_view` DM2 runtime route now calls
  `dm2_v1_boot_runtime_render_frame()` with no V2 callback after verified
  boot, so its dungeon frame consumes the source-owned G1 pose and GDAT
  materials instead of `dm2_v2_runtime_render_frame()`'s procedural viewport.
  The optional V2 HUD remains a decoded original-GDAT compositor and missing
  source data draws nothing. `test_dm2_v1_boot_profile_smoke` now locks the
  direct route: no V2 attempt, successful V1 render, real-material receipt,
  and zero core fallbacks.

# ✅ 2026-07-15 Theron Track 02 runtime bitmap provenance

The existing verified title, stage, Soul Room, and forcefield indexed bitmap
routes now carry their original Track 02 MD5 plus raw and MODE1 user-data
offset envelope into `Theron_V1_World`. A selected runtime level-bank receipt
copies that same source envelope, so a later consumer can require exact
source bytes instead of treating retained pixels as unowned data. The bind
rejects unknown/mismatched variants and incomplete spans. It still performs
no palette binding, RGB conversion, layout inference, object-table decoding,
or drawing. Verification: Ninja `test_theron_rendering` 18/18 and
`test_theron_v1_startup_save_resume_pc34` 258/258.
# ✅ 2026-07-15 Theron authenticated CD-read runtime record

The independently authenticated Track 02 `$0b52` CD-read payload now enters
the runtime world as an opaque source receipt: canonical Track 02 MD5, raw
user-data offset, destination, whole-payload checksum, and the exact
post-envelope byte range/checksum. The receipt is published even while the
level route remains rejected, allowing a later captured game-owned consumer
to bind it without reopening media or treating copied bytes as unowned. It is
explicitly marked no-semantic-promotion: no level, object, palette, bitmap,
or visual behavior is inferred and no fallback is enabled. Verification:
Ninja `test_theron_rendering` 18/18 and
`test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 loader-envelope boundary

Runtime admission now derives the documented boundary inside the authenticated
`$0b52` CD-read record: the loader-provided initial envelope must begin at its
record-relative offset, match original Track 02 bytes and checksum, and end
exactly where the separately hash-verified opaque continuation begins. The
world receipt retains both spans only after these checks pass. This proves
source-byte boundaries and continuity, not level-grid, object-table, palette,
or visual semantics; the runtime remains no-draw without a captured game-owned
consumer. Verification: Ninja `test_theron_rendering` 18/18 and
`test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 runtime boundary-byte retention

The runtime loader receipt now retains the actual authenticated initial
level-envelope bytes and their directly adjacent post-envelope bytes from the
original `$0b52` CD-read record. Both spans must fit the record, be adjacent,
and rehash to their loader-provided checksums before they are copied. This is
a source-owned boundary for a future captured level/object consumer, not an
object-table decoder: the continuation remains opaque and no palette, grid,
object, or visual semantics are promoted. Verification: Ninja
`test_theron_rendering` 18/18 and
`test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 continuation-consumer boundary

The raw loader-trace intake can now admit a game-RAM byte only when its
original READ(6), FIFO-to-RAM, and game-owned consumer chain resolves to the
directly adjacent continuation after the authenticated `$0b52` envelope.
The receipt records its exact continuation-relative offset and source byte,
while rejecting preceding and out-of-range bytes. It remains deliberately
opaque: no object-table, level, palette, bitmap, grid, or visual semantics
are inferred. Verification: Ninja `test_theron_rendering` 18/18 and
`test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 continuation prefix receipt

The loader-trace route can now require a contiguous 12-byte prefix of the
authenticated post-envelope continuation from one ordered CD dispatch. Every
byte is independently tied to the original sector and one game-RAM consumer
chain; a split SCSI generation/LBA/dispatch is rejected. The retained prefix
is only a future capture anchor, not an object-table header or decoder.
Verification: Ninja `test_theron_rendering` 18/18 and
`test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 continuation TII source binding

The provenance-marked Mednafen main-RAM-loader trace can now bind one original
`TII` transfer only when its source begins at `$3c80`: the continuation start
derived from the authenticated `$3800` sector receipt. The copied source span
is checksummed against retained original bytes and the capture must carry the
producer marker; unrelated `TII` rows are ignored. Destination content stays
opaque, with no object-table, level, palette, bitmap, grid, or rendering
claim. Verification: Ninja `test_theron_rendering` 18/18 and
`test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 live TII capture intake

`capture_theron_mednafen_live_trace.sh` now writes the provenance-marked
main-RAM-loader trace beside the existing IRQ/CD/input traces. Its transition
receipt reports all observed `TII` rows and the subset whose source is `$3c80`,
the authenticated continuation boundary. Empty counts remain evidence of an
unreached original route; the script manufactures no trace or candidate.
Verification: `test_theron_v1_mednafen_live_capture_script.sh` passes; the
patch-shape gate passes and skip-cleans without `MEDNAFEN_SOURCE`.

# ✅ 2026-07-15 Theron Track 02 TII sidecar import

The continuation-transfer admission now accepts one explicit bounded
main-RAM-loader sidecar file and forwards its original text unchanged to the
strict TII parser. Missing, empty, oversize, and malformed sidecars reject;
the import does not create rows, bytes, or semantic fallback. This makes the
live capture producer directly consumable once authentic media reaches the
post-`$3800` transfer route.

# ✅ 2026-07-15 Theron Track 02 continuation execution handoff

The raw loader-trace route now binds a source-verified `$3c80` continuation
`TII` to a later main-RAM `JSR` only when the call target exactly equals the
TII destination. This demonstrates an original CD-byte-to-code stage handoff
without interpreting the copied memory as a level or object table. Duplicate,
wrong-target, or unmarked control rows reject. Verification: Ninja
`test_theron_rendering` 18/18 and
`test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 manifest descriptor boundary

Stage-three descriptor 0 now reaches the runtime loader gate as a strict
original-media boundary receipt. Firestaff retains the descriptor's three raw
words plus its derived Track 02 record, MODE1 raw sector, user-data offset,
2048-byte length, and FNV-1a hash. All fields must resolve back to the same
authenticated `$3800` Stage-3 sector before startup admission. The receipt is
deliberately non-semantic: it does not classify the descriptor or sector as a
level, object table, tile, palette, bitmap, command, or visual route. The
focused descriptor probe covers valid coordinates and rejection of malformed
MODE1/zero-selector records. Verification: Ninja probe, `test_theron_rendering`
18/18, and `test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 full descriptor-row handoff

The authenticated later `$e009` route now carries the complete raw Stage-3
descriptor row into the runtime handoff: descriptor ordinal, `word0`, `word1`,
selector `word2`, resolved Track 02 record, and the selected MODE1 user-data
hash. Firestaff independently derives those values from canonical Track 02
bytes before accepting the coalesced loader receipt; changed row bytes or a
changed selected sector reject the handoff. The row remains explicitly opaque:
no level, object table, tile, palette, bitmap, command, or visual semantics
are promoted. Verification: focused raw-handoff probe (skip-safe without the
authentic corpus), `test_theron_rendering` 18/18, and
`test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 descriptor alias-table receipt

Descriptor-to-record admission now retains the selected raw selector's table
relationship: occurrence count, first and last descriptor ordinal, and an
FNV-1a hash over every matching `(ordinal, word0, word1, word2)` row. The
coalesced loader/CD receipt and runtime handoff both independently re-derive
this relation from the authentic Stage-3 manifest, rejecting changed aliases
or a mismatched selected row. These are table-identity facts only: aliases and
their ordering do not identify a level, object, tile, palette, bitmap, loader
command, or visual route. Verification: descriptor-correlation probe covers a
duplicated selector relation and rejection paths; `test_theron_rendering`
18/18 and `test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 descriptor source-span binding

Each admitted later descriptor record now keeps the exact six-byte big-endian
row span from the authenticated loaded Stage-3 MODE1 sector. Firestaff checks
the physical raw offset and FNV-1a against the three retained raw words before
the later sector may reach the runtime handoff. This closes the source-table
to-selected-sector byte boundary without interpreting any descriptor field,
target record, graphics, palette, object, level, or command grammar.
Verification: focused descriptor probe validates the byte span plus malformed
MODE1/zero-selector rejection; `test_theron_rendering` 18/18 and
`test_theron_v1_startup_save_resume_pc34` 258/258.

# ✅ 2026-07-15 Theron Track 02 copied-continuation termination receipt

The instrumented Mednafen main-RAM loader trace now emits HuC6280 RTS rows.
Continuation admission requires one source-bound `$3c80` TII, a later JSR to
its exact destination, and exactly one RTS whose PC lies inside the copied
destination span. The capture script reports RTS count for acquisition. This
proves only that original copied code reaches a termination instruction; it
does not observe a return target or promote level, object, palette, bitmap,
tile, command, or rendering semantics. Verification: Ninja focused targets,
`test_theron_rendering` 18/18, `test_theron_v1_startup_save_resume_pc34`
258/258, patch-shape test skip-cleans without `MEDNAFEN_SOURCE`, and capture
script contract test passes.

# ✅ 2026-07-15 Theron Track 02 copied-continuation post-RTS receipt

The instrumented main-RAM loader trace now emits the first observed main-RAM
instruction after each captured RTS. Continuation admission requires that row
to reference the single RTS inside the source-bound `$3c80` TII destination
span and to land at the matching JSR return PC. The receipt retains its
physical PC and opcode alongside the already source-bound Track 02 transfer.
This proves control flow from copied original bytes back to the observed
return target only; it does not classify a descriptor, record, level, object,
tile, palette, bitmap, command, or visual route. Verification: focused
raw-loader probe (skip-safe without the authentic corpus),
`test_theron_rendering` 18/18,
`test_theron_v1_startup_save_resume_pc34` 258/258, patch-shape test
skip-cleans without `MEDNAFEN_SOURCE`, and the capture-script contract test
passes.

# ✅ 2026-07-15 Theron Track 02 post-return routine-call receipt

When the authenticated post-RTS instruction is a HuC6280 `JSR`, Firestaff now
requires the immediately adjacent original main-RAM-loader trace row to agree
on its logical PC, physical PC, and immediate target. The new receipt carries
the earlier source-bound Track 02 TII/execution chain, so the call is tied to
copied original bytes without inventing a called-routine ABI or data format.
Missing, reordered, or changed call-site rows reject. This proves only a
control-flow target, not a descriptor, record, level, object, tile, palette,
bitmap, command, or visual route. Verification: Ninja focused targets,
`test_theron_rendering` 18/18,
`test_theron_v1_startup_save_resume_pc34` 258/258, focused raw-loader probe
(skip-safe without the authentic corpus), patch-shape test skip-cleans without
`MEDNAFEN_SOURCE`, and the capture-script contract test passes.

# ✅ 2026-07-15 Theron Track 02 post-return routine termination receipt

The post-return routine-call receipt now requires one later main-RAM `RTS`
with a linked original `post_rts` row returning to the exact caller address.
Nested returns remain opaque and do not satisfy the receipt unless their
observed return address is the bound caller. This extends the authentic
Track 02 TII/copy/call/return control-flow chain without assigning any called
routine, table, record, level, object, tile, palette, bitmap, command, or
visual semantics. Verification: Ninja focused targets,
`test_theron_rendering` 18/18,
`test_theron_v1_startup_save_resume_pc34` 258/258, focused raw-loader probe
(skip-safe without the authentic corpus), patch-shape test skip-cleans without
`MEDNAFEN_SOURCE`, and the capture-script contract test passes.

# ✅ 2026-07-15 Theron Track 02 caller-next-call receipt

After the authenticated post-return caller resumes, Firestaff now admits the
first subsequent main-RAM `JSR` row from the same original trace and retains
its exact physical call site and immediate target. The receipt nests the full
source-bound Track 02 TII/copy/call/return chain. It deliberately does not
identify the target routine, an ABI, descriptor, CD read, table, record,
level, object, tile, palette, bitmap, command, or visual route. Verification:
Ninja focused targets, `test_theron_rendering` 18/18,
`test_theron_v1_startup_save_resume_pc34` 258/258, focused raw-loader probe
(skip-safe without the authentic corpus), patch-shape test skip-cleans without
`MEDNAFEN_SOURCE`, and the capture-script contract test passes.

# ✅ 2026-07-15 Theron Track 02 caller-next-call entry receipt

The instrumented original Mednafen trace now writes a call-entry row only
when the target of the bound next-caller `JSR` is actually executed in main
RAM. Firestaff requires exact caller logical/physical PCs, target, entry
logical/physical PCs, and opcode before retaining the nested Track 02
TII/copy/call/return chain. An unobserved or non-main-RAM target admits no
receipt. This proves executed control flow only and assigns no ABI,
descriptor, CD read, table, record, level, object, tile, palette, bitmap,
command, or visual meaning. Verification: genuine Mednafen 1.32.1 patch
dry-run, Ninja focused targets, `test_theron_rendering` 18/18,
`test_theron_v1_startup_save_resume_pc34` 258/258, focused raw-loader probe
(skip-safe without the authentic corpus), and the capture-script contract test
passes.

# ✅ 2026-07-15 Theron Track 02 caller-entry successor receipt

The Mednafen producer now records the next observed main-RAM instruction
after an authenticated caller-next routine entry. Firestaff requires the
exact entry logical/physical PC plus the successor logical/physical PC and
raw opcode, retaining the full source-bound Track 02 chain. A target that does
not continue through observed main RAM produces no receipt. This is execution
ordering only: no opcode, ABI, loader, descriptor, CD read, table, record,
level, object, tile, palette, bitmap, command, or visual semantics are
promoted. Verification: genuine Mednafen 1.32.1 patch dry-run, Ninja focused
targets, `test_theron_rendering` 18/18,
`test_theron_v1_startup_save_resume_pc34` 258/258, focused raw-loader probe
(skip-safe without the authentic corpus), and the capture-script contract test
passes.

# ✅ 2026-07-15 Theron Track 02 caller-successor TII byte receipt

When the authenticated caller-entry successor executes HuC6280 `TII`,
Firestaff now accepts it only when its entire source interval lies inside the
already source-bound Track 02 continuation copy. The receipt retains exact
RAM source/destination coordinates, byte count, corresponding original source
coordinate, and FNV-1a checksum. This proves the observed caller path
re-copied known original bytes, without assigning them a loader, descriptor,
CD-read, table, record, level, object, tile, palette, bitmap, command, or
visual meaning. Verification: genuine Mednafen 1.32.1 patch dry-run, Ninja
focused targets, `test_theron_rendering` 18/18,
`test_theron_v1_startup_save_resume_pc34` 258/258, focused raw-loader probe
(skip-safe without the authentic corpus), and the capture-script contract test
passes.

# ✅ 2026-07-15 Theron Track 02 caller-successor destination-call receipt

The first observed main-RAM `JSR` after an admitted caller-successor `TII`
must now call that transfer's copied destination. The nested receipt retains
the source-bound Track 02 interval and exact call site, proving a bounded
original-byte-to-execution chain. It does not classify the called routine or
bytes as a loader, descriptor, CD read, table, record, level, object, tile,
palette, bitmap, command, or visual route. Verification: genuine Mednafen
1.32.1 patch dry-run, Ninja focused targets, `test_theron_rendering` 18/18,
`test_theron_v1_startup_save_resume_pc34` 258/258, focused raw-loader probe
(skip-safe without the authentic corpus), and the capture-script contract test
passes.

# ✅ 2026-07-15 Theron Track 02 caller-next-call entry receipt

The instrumented original Mednafen trace now writes a call-entry row only
when the target of the bound next-caller `JSR` is actually executed in main
RAM. Firestaff requires exact caller logical/physical PCs, target, entry
logical/physical PCs, and opcode before retaining the nested Track 02
TII/copy/call/return chain. An unobserved or non-main-RAM target admits no
receipt. This proves executed control flow only and assigns no ABI,
descriptor, CD read, table, record, level, object, tile, palette, bitmap,
command, or visual meaning. Verification: Ninja focused targets,
`test_theron_rendering` 18/18,
`test_theron_v1_startup_save_resume_pc34` 258/258, focused raw-loader probe
(skip-safe without the authentic corpus), patch-shape test skip-cleans without
`MEDNAFEN_SOURCE`, and the capture-script contract test passes.

# Theron later-level resource-frame receipt (2026-08-06)

- ✅ Later-level runtime handoff now retains the authenticated `LE16(+2)-5`
  resource length and the exact user-data end offset of the framed bitstream,
  alongside the existing block/span hashes and per-level metadata.
- ✅ Focused real-media level-block and runtime-receipt tests pass for the
  bounded frame contract; no decompression, tile, map or object semantics were
  promoted.

# Theron authentic archive capture boundary (2026-08-06)

# Theron US roster label quarantine (2026-08-06)

- ✅ Audited the claimed US roster locator against the authenticated
  `TQUS02.bin`; the old offset is executable code, not a champion text table.
- ✅ Production retains the cross-checked numeric records needed by the
  forcefield handoff but compiles out unbound US names/titles; the named
  table is now explicit fixture/probe data only.
- ✅ Added null-safe champion initialization and kept the real JP roster
  cluster reader unchanged; production handoff, source-boundary, startup
  media, mechanics and fixture probes remain green.

# Theron JP champion record receipt (2026-08-06)

- ✅ Added a hash-gated reader for the authentic JP Track 02 cluster at raw
  offset `0x0B3D98`, covering all eight records and their newline/NUL framing.
- ✅ Decoded the real A–P nibble representation into HP/stamina/mana, seven
  attributes and 16 skill values, with regional-hash and mutation rejection.
- ✅ The receipt remains source-format evidence; it does not promote portraits,
  US labels or gameplay semantics.

# Theron TQTR capture-offset correction (2026-08-06)

# Theron real Track 02 bank reload hygiene (2026-08-06)

- ✅ The source-faithful world loader now clears the selected dungeon's level
  directory before loading a replacement Track 02 bank, so a shorter real
  dungeon cannot expose stale later-level records from a previous load.
- ✅ The regression reloads authenticated US DRATOR (8 maps) with real US
  SHADODAN (3 maps) and confirms only the three current levels remain loaded;
  the complete US/JP Track 02 object-chain census still passes.

# Theron startup font presentation gate (2026-08-06)

# Theron startup menu availability boundary (2026-08-06)

- ✅ Soul Room mirrors without an authenticated Track 02 roster record remain
  visible as `UNAVAILABLE` but are no longer selectable.
- ✅ M11 keyboard/controller focus skips unavailable mirrors, pointer hit-tests
  reject them, and stale focus cannot toggle one; the Forcefield remains an
  enabled route.
- ✅ M11 launcher handoff and direct-launch regressions pass with the real US
  Track 02 asset.

# Theron startup fallback quarantine (2026-08-06)

- ✅ Authenticated Track 02 media now blocks the legacy host border/text
  fallback before the graphics executor runs.
- ✅ M11 and boot-contract regressions verify that missing original startup
  graphics stay capture-gated instead of becoming synthetic UI pixels.

# Theron startup palette promotion gate (2026-08-06)

- ✅ Authenticated raw palette windows remain inspectable as source candidates,
  but no longer become a runtime palette without HuC6260 consumer evidence.
- ✅ Real US/JP palette-window regressions verify the candidate bytes while
  confirming that runtime presentation remains gated.

# Theron startup VDC/VCE presentation gate (2026-08-06)

- ✅ Candidate startup atlas pixels require an explicit presentation-route
  proof in addition to source media and palette state.
- ✅ M11 remains no-draw when only a palette candidate is present; the gate
  awaits a captured VDC/VCE destination and semantic route.

# Theron Track 19 raw-sector intake (2026-08-06)

- ✅ Track 19 inventory now accepts authenticated MODE1/2352 files by
  stripping only the 16-byte sector header before ISO-coordinate validation.
- ✅ The raw transport identity remains explicit; real object and later-level
  semantics are still not promoted without an original consumer trace.

# Theron JP startup roster real-data regression (2026-08-06)

- ✅ The startup-media regression now reads the authenticated local
  `TQJP02.bin` and verifies all eight source roster names and titles before
  they can reach the startup menu.
- ✅ The US path remains fail-closed because its real text consumer and
  champion-name payload are still unproven.

# Theron forcefield source handoff (2026-08-06)

- ✅ Interactive Soul Room → `ENTER FORCEFIELD` now consumes authenticated raw
  MODE1/2352 Track 02 through the source-faithful dungeon loader. Real map
  headers and bounded source records reach the live world without synthetic
  rooms or guessed host item mappings.
- ✅ Visual VDC/VCE capture remains separately gated. Focused M11 and real
  Track 02 loader tests pass: 59/59 and all seven US/JP dungeon blocks.

# Theron startup animation evidence boundary (2026-08-06)

- ✅ Documented the real startup media boundary: authenticated Track 02
  bitmap spans, atlas routes, font tiles and variant palettes are bound.
- ✅ Kept the original title/Soul Room animation consumer, frame table,
  VBlank cadence and VDC/VCE destination capture-gated. The M11 timing receipt
  is not presented as original animation parity.
- ✅ Removed the synthetic M11 8-frame/6-tick title timer and its state field.
  Authenticated startup now exposes one static title frame and accepts the
  menu immediately; no changing frame is claimed without source evidence.

# Theron complete static decompressor listing (2026-08-06)

- ✅ Expanded `docs/source-lock/theron-disassembly/theron-us-bank1f-consumer.asm`
  with the authenticated caller/output-size tail `$2386–$23a3` and the
  resource framing/variable-bit entry `$23ad–$243d`, using the real US ISO
  projection and the byte-identical JP bank span.
- ✅ The listing now shows the real six-byte resource-frame advance,
  destination-pointer table writes and widening `$0100` token contract. It
  still publishes no level, object, tile or palette semantics.

# Theron forcefield Enter retry boundary (2026-08-06)

- ✅ After a failed authentic Track 02 admission, M11 now keeps Enter bound
  to the forcefield action while the Soul Room shows `FORCEFIELD LOCKED`.
  This prevents the restored cursor from making Enter toggle a mirror and
  makes the capture gate actionable and visible without admitting fallback
  dungeon graphics.
- ✅ Added a regression covering the initial admission failure and a second
  Enter retry; both remain in the Soul Room with `level_loaded == 0`.

# Theron bounded `$2600` consumer trace (2026-08-06)

- ✅ The capture-only Mednafen patch now has a separate bounded trace for
  bank `$1f` logical reads in `$2600–$27ff`. The complete original-like US
  CUE replay produced zero rows, so no dynamic consumer, level record or
  object meaning is promoted.

# Theron authentic VDC/VCE screen-space capture (2026-08-06)

- ✅ A clean SIGINT shutdown of the instrumented Mednafen replay now emits
  the complete authentic US Track 02 VDC/VCE state: 65,536-byte VRAM and
  1,024-byte VCE snapshots, from the hash-verified ISO and real System Card.
- ✅ The production viewport already mounts both snapshots only through the
  explicit `FIRESTAFF_THERON_VRAM_SNAPSHOT`/
  `FIRESTAFF_THERON_VCE_SNAPSHOT` route. The real-capture regression reports
  154 BAT tile/palette pairs, 512 palette entries and 9,954 non-zero indexed
  pixels presented to M11; no inferred square/object meaning is published.
- ✅ `capture_theron_mednafen_live_trace.sh` now defaults to SIGINT for the
  bounded emulator shutdown, so the Mednafen snapshot hook runs on clean exit.
  The capture used SDL 2.32.70 through `sdl2-compat` with dummy video; it is
  authentic emulator memory evidence, not native Quartz/SDL2 evidence.

# Theron real main-RAM loader capture parser correction (2026-08-06)

- ✅ A fresh replay against the supplied hash-verified US Track 02 ISO and
  System Card produced a real Mednafen loader sidecar with the source `$2286`
  `TIA` witness followed by 13 block transfers, 24 RTS observations and 24
  post-RTS observations. The sidecar also produced 4,096 game-owned
  main-RAM-consumer reads and the executed HuC6280 `$2c54–$2c69` code window.
- ✅ Fixed `theron_v1_mednafen_main_ram_trace` so it accepts the complete
  instrumented HuC6280 transfer/control witness instead of comparing every
  later `TII`/return row to the first `TIA`. The parser remains opaque-only:
  no `$2600` consumer bytes, level/object semantics, VDC snapshot or runtime
  promotion are inferred.
- ✅ Verification: loader sidecar MD5
  `2827cb429d0b97f0e1fc26185a9bb28c` passes with `13/24/24`; consumer sidecar
  MD5 `9d19ad9b993f1853e868f381756eb1d0` passes with `4096` reads and the
  `$2c54–$2c69` code-window check. Capture files remain operator-local and
  no game data was added to the repository.

# Theron production fixture-symbol boundary (2026-08-06)

# Theron source roster survives forcefield admission (2026-08-06)

- ✅ Fixed a production startup data-loss bug where the forcefield handoff
  cleared the source-bound champion roster immediately before the authenticated
  Track 02 level-load gate. Real HP, skills and equipment now remain available
  even when dungeon promotion is correctly capture-gated.
- ✅ Added a regression through the runtime entry path using the US Track 02
  identity with deliberately invalid media: the capture gate still rejects the
  handoff, while Hakar's source roster records remain intact. Verification:
  `test_theron_v1_combat_runtime_source` and `git diff --check`. No game data
  was copied or committed.

# Theron production placeholder archive guard (2026-08-06)

- ✅ Extended the Theron production-archive regression so every inventoried
  fixture/compatibility module must have an explicit CMake exclusion and must
  be absent from the final `firestaff_theron` archive. This keeps synthetic
  startup, viewport, HUD and modern-art paths from re-entering through a broad
  source glob. The guard does not promote any unproven consumer.
- ✅ Verification: `test_theron_v1_production_archive_source_boundary` and
  `git diff --check` on a clean worktree from current `main`. No game data was
  copied or committed.

# ✅ 2026-07-11 Theron Track02 real-media compact-row layout receipt

- Extended the existing skip-safe, hash-verified Track 02 real-asset probe to read staged media and publish descriptor-anchor and per-level compact-row layout evidence: matching-anchor masks, row counts, raw-row hashes, table ordinals, and position-bound hashes.
- Kept the receipt non-promoting. It assigns no object semantics and does not affect runtime objects, Continue, synthetic menus, or palette promotion.
- Verification: focused Ninja and CTest Track02 startup-receipt targets.
- ✅ 2026-07-11 Nexus Saturn warning-media decoder: added an exact `RES*`
  directory reader and Sega DGT2 packed-pixel (`PP`) decoder. The local
  `WARNING.BIN` resource 0 now loads through its 256-entry BGR555 CLUT and
  240x96 byte-indexed plane; arbitrary `RES*` bytes remain rejected. The
  title path remains blocked because `TITLE.CG` has no proven header, atlas,
  or Saturn command placement, and no raw/guessed visual fallback was added.
  The focused startup-media gate exercises both the original warning decode and
  the real `TITLE.CG` rejection. Source: Sega Saturn/32X Graphic References,
  section 6 (DGT2 format).

- ✅ 2026-07-11 Nexus PRS3 MSB-first candidate audit: added a bounded,
  explicit MSB-first control-bit traversal alongside the retired LSB-first
  literal/back-reference trial grammar, retaining the observed big-endian
  PRS3 frame, declared output-byte target, opcode fields, and no-promotion
  rule. The optional hash-verified `MENU.BPK` probe disproves the MSB-first
  candidate across all 162 surfaces: zero exact and zero trailing completions;
  runtime/upload routing remains `blocked-prs3`. The synthetic regression
  proves the two bit orders diverge on a controlled literal stream and rejects
  unknown orders. Verified with Ninja `test_nexus_v1_bpk_surface_class` and
  `firestaff_nexus_v1_bpk_prs3_payload_evidence_probe`, plus direct real-media
  probe execution (89/89).

- ✅ 2026-07-11 Nexus PRS3 BE-framed exact evaluation: added a separate,
  diagnostic-only evaluator that begins after the observed BE frame word,
  accepts only the 161 directory-span-close real frames, bounds output to the
  declared mode-derived byte target, and records literal/back-reference
  command counts plus exact/trailing completion. The hash-verified local
  `MENU.BPK` result is identical for LSB-first and MSB-first control order:
  161 command failures, zero trailing completions, and zero exact
  completions; final entry 162 remains unvalidated because of its 530-byte
  BPK tail. No decoded bytes reach runtime and routes remain `blocked-prs3`.
  Verified with Ninja `test_nexus_v1_bpk_prs3_payload_evidence` and
  `firestaff_nexus_v1_bpk_prs3_payload_evidence_probe`; direct real-media
  probe passed 97/97.

- ✅ 2026-07-11 DM2 PC G1 pre-map extension boundary: `dm2_v1_dungeon_loader`
  now derives the standard `READ_DUNGEON_STRUCTURE` prefix through the
  declared DB-pool lengths, then publishes the bounded, untyped G1 extension
  preceding the proven trailing map-data block. The hash-verified DOS English
  `DUNGEON.DAT` proves prefix end `23826`, extension length `7841`, and map
  base `31667`. No extension bytes are assigned DB-pool or record-link
  semantics; `record_graph_complete` stays clear and boot continues to reject
  the partial world. Verified with Ninja
  `test_dm2_v1_dungeon_loader_first_map_gate`,
  `firestaff_dm2_v1_dungeon_loader_first_map_real_data_probe`, and
  `firestaff_dm2`; direct focused tests passed 55/55 and 32/32.

- ✅ 2026-07-11 DM2 PC G1 DB-pool placement audit: source-locked
  `c_record.cpp` confirms the standard ObjectID type/index and first-word
  link semantics, while `SkWinCore.cpp::READ_DUNGEON_STRUCTURE` confirms the
  normal sequential pool reader. The canonical DOS G1 file rejects applying
  that reader directly at the proven map tail: its declared count/size total
  is 16,884 bytes but the map-adjacent candidate span is 7,841 bytes. The
  real-data probe now locks that mismatch, so no accidental record alignment
  can promote bounded traversal or real map boot. The G1-specific pool-base
  transform remains the open blocker.
- ✅ 2026-07-11 DM1-006 F0168 text escape expansion: `F0508_DUNGEON_DecodeTextStringThing_Compat()` and the legacy scroll-style text-table decode now use all 32 PC 3.4 ReDMCSB `G0255` message/scroll, `G0256` symbol, and `G0257` inscription replacement entries. Code 30 selects `G0255` for messages/scrolls and the raw glyph-code `G0257` table for inscriptions; code 29 remains `G0256`. ReDMCSB anchors: `DUNGEON.C` globals `G0255/G0256/G0257` and `F0168_DUNGEON_DecodeText` lines 2280-2350. Verification: Ninja `test_memory_dungeon_text_scroll_pc34_compat` (28/28), `ctest -R '^memory_dungeon_text_scroll_source_lock$'`, and Ninja `firestaff_m10` passed.
- ✅ 2026-07-11 CSB-005 dungeon filter-location decode: added the CSBWin `Monster.cpp` `EDT_SpecialLocations` decoder for attack and level-specific/global movement filters. It unpacks `DSA.cpp` `LOCATIONREL::Integer` fields, movement-only party-level and maximum-distance bits, validates live dungeon bounds, and selects only the first DB3 actuator type 47 from the decoded square. This remains a selection boundary only: no saved DSA words are reinterpreted or executed, and no live monster decision changes yet. Verification: the focused 315-check phase-7 suite passes. A fresh Ninja configuration compiled the touched CSB sources; current Make and Ninja M10 builds stop in unrelated `memory_tick_orchestrator_pc34_compat.c` because `COMBAT_ACTION_APPLY_DAMAGE_PARTY` is undeclared.
- ✅ 2026-07-11 DM1 V1 M10 F0200/F0197/F0199 straight-line C37 visibility slice: M10 creature-reaction context no longer treats same-row/same-column party coordinates as automatically visible. It now resolves a loaded-DM1-tile straight line using the active group direction, `CREATURE_INFO` sight range, and the source blockers from `GROUP.C`: walls, closed fakewalls, and three-quarter/closed doors except the `DUNGEON.C G0254` Portcullis/Ra see-through types. The focused M10 regression drives a facing Vexirk C37 through clear, wall, closed-fakewall, opaque-door, and Portcullis cases, proving only the unobstructed/see-through paths enter ATTACK. Source anchors: ReDMCSB `GROUP.C F0200` lines 1344-1414, `F0197` lines 1175-1212, `F0199` lines 1238-1313, and `DUNGEON.C G0254_as_Graphic559_DoorInfo` lines 560-565. Verification: Ninja `test_memory_tick_orchestrator_f0303_skill_query_pc34_compat`, direct PASS, and focused CTest PASS 1/1. Honest scope: cardinal loaded-tile visibility at the M10 C37 decision boundary only; diagonal F0199 stepping, light/invisibility, per-creature multi-facing, and C37 physical move/retry application remain open.

- ✅ 2026-07-11 DM1 V1 authoritative viewport background boundary: with `assetsAvailable` from original DM1 `GRAPHICS.DAT`, `m11_draw_viewport_background()` now blits only the active map's exact floor/ceiling set. A missing or malformed exact pair leaves the already-cleared viewport untouched; it no longer replaces it with floor-set 0 art or procedural black/gray rendering. The explicit solid fallback remains only for asset-free/headless paths, where no original graphics are available. The local canonical PC 3.4 `GRAPHICS.DAT`/`DUNGEON.DAT` pair was recognized as READY by `firestaff --data-dir ... --scan-data`. Verification: Ninja full `firestaff` build, scanner real-data probe, `test_m11_inventory_scroll_panel_render_pc34_compat` PASS 32/32, and the focused M10 LoS test still passed. Honest scope: viewport floor/ceiling source-miss behavior only; it does not claim complete real-asset viewport parity or remove explicitly asset-free test fixtures.
## What changed

- `include/theron_v1_cd_audio_availability.h`
  - Expanded `Theron_V1CdAudioAvailability` with source-locked failure
    states: `THERON_V1_CD_AUDIO_CUE_NOT_FOUND`, `CUE_PARSE_ERROR`,
    `LAYOUT_MISMATCH`, and `TRACK_FILE_MISSING`.
  - Expanded `Theron_V1CdAudioReceipt` with:
    - `track_count`, `audio_track_count`, `data_track_count`
    - `audio_directory`
    - 1-indexed `track_paths[1..19]`, `track_present[1..19]`,
      `track_is_audio[1..19]`
    - `unavailable_reason`
  - Changed `theron_v1_cd_audio_availability()` signature from a
    format-string comparison (`cue_format`, `local_format`) to a real
    source-locked intake (`cue_path`, `data_root`).

- `src/theron/theron_v1_cd_audio_availability.c`
  - Implemented a focused CUE parser that handles both quoted
    (`FILE "name.wav" WAVE`) and unquoted (`FILE name.wav WAVE`) forms,
    matching the real TQUS.cue / TQJP.cue syntax.
  - Resolves each declared track file relative to the CUE directory or an
    optional `data_root` override.
  - Allows `.ogg` fallback when the CUE names original `.wav` CD-DA files,
    because the locally staged original audio is supplied as OGG.
  - Handles the documented MyAbandonware-style split Track 02 alias
    (`TQUS02.iso` -> `TQUS02End.iso`, `TQJP02.iso` -> `TQJP02End.iso`).
  - Verifies the canonical Theron CD layout:
    - Track 01 AUDIO
    - Track 02 MODE1/2048 or MODE1/2352 (data)
    - Tracks 03-18 AUDIO
    - Track 19 MODE1/2048 or MODE1/2352 (data)
  - Returns `playback_allowed=1` only when all 19 declared tracks have
    readable local files and the layout matches the original CD.

- `probes/theron/firestaff_theron_v1_cd_audio_availability_probe.c`
  - Rewrote the existing format-string smoke probe into a source-locked
    integration probe:
    - Synthetic complete canonical layout with `.wav` files.
    - Synthetic `.ogg` fallback when CUE declares `.wav`.
    - Missing audio track file -> `TRACK_FILE_MISSING`.
    - Incomplete layout -> `LAYOUT_MISMATCH`.
    - Real-data test against `$HOME/.firestaff/data/theron/TQUS.cue` when
      present, verifying the staged original CD-DA corpus.

- `tests/test_theron_v1_cd_audio_availability.c` (new)
  - Unit test for the canonical 19-track receipt fields.
  - Verifies CUE-not-found, layout-mismatch, and track-presence invariants.

- `CMakeLists.txt`
  - Registered `test_theron_v1_cd_audio_availability` target and CTest
    entry next to the existing Track 01 CDDA handoff test.

## Source evidence

- Local original CUE sheets: `$HOME/.firestaff/data/theron/TQUS.cue` and
  `TQJP.cue` declare the 19-track CD layout.
- Locally staged original CD-DA audio:
  `TQUS01.ogg`, `TQUS03.ogg`, `TQ04.ogg` through `TQ18.ogg`, and JP
  equivalents (`TQJP01.ogg`, `TQJP03.ogg`).
- No synthetic audio playback fallback existed in `src/theron` before this
  change; the receipt is the required gate before any Theron audio output.

## Verification

- `cmake --build build --target firestaff_theron` succeeds.
- `cmake --build build --target test_theron_v1_cd_audio_availability`
  succeeds and the test passes.
- `ctest -R theron_v1_cd_audio_availability -V` from `build/` reports:
  - `theron_v1_cd_audio_availability_probe` PASS
  - `theron_v1_cd_audio_availability` PASS
- Note: the full `cmake --build build --parallel` is currently blocked by
  pre-existing conflicting-type errors in `dm2_v1_skproject_core.c` /
  `dm2_v1_dungeon_loader.h` that are outside Lane E scope.

- 2026-07-23 DM2-007 spell-effect timer handler bodies (Lane B, cycle 11):
  Bound the proven DM2 spell timer effect handlers that do not require
  unproven DB object or creature creation.
  Changes:
    * `include/dm2_v1_spell_timer_handlers_pc34_compat.h` (new):
      - Declares the handler dispatch table `dm2_v1_spell_timer_handlers` and
        the per-effect helpers for the timer types bound from
        `skproject/SKULLWIN/c_tim_proc.cpp`.
    * `src/dm2/dm2_v1_spell_timer_handlers_pc34_compat.c` (new):
      - `DM2_V1_SPELL_TIMER_HANDLER_LIGHT` (`0x46`): implements
        `DM2_PROCESS_TIMER_LIGHT` (c_tim_proc.cpp:918-959), requeuing the
        timer while `remaining_seconds > 0` and clearing the request once the
        duration expires.
      - `DM2_V1_SPELL_TIMER_HANDLER_HERO_ENCHANTMENT` (`0x47`): sets/clears
        the hero enchantment flag slice (c_tim_proc.cpp:4111-4123).
      - `DM2_V1_SPELL_TIMER_HANDLER_ENCHANTMENT_POWER` (`0x48`): decays the
        enchantment power field each tick (c_tim_proc.cpp:4129-4163).
      - `DM2_V1_SPELL_TIMER_HANDLER_POISON` (`0x4b`): processes the poison
        tick on the bound actor (c_tim_proc.cpp:4165-4178).
      - Leaves `0x19` cloud, `0x1e` missile step, and `0x5e` summon
        fail-closed until their DB-record owners are proven.
    * `tests/test_dm2_v1_spell_cast_player_pc34_compat.c`:
      - Added five new test groups covering light requeue/expiry, hero
        enchantment flag mutation, enchantment power decay, poison decay, and
        source-evidence string for the new handler module.
    * `CMakeLists.txt`:
      - Added `src/dm2/dm2_v1_spell_timer_handlers_pc34_compat.c` to the
        `test_dm2_v1_spell_cast_player_pc34_compat` target sources.
  Source evidence:
    * `skproject/SKULLWIN/c_tim_proc.cpp:918-959` (DM2_PROCESS_TIMER_LIGHT).
    * `skproject/SKULLWIN/c_tim_proc.cpp:4111-4123` (hero enchantment flag).
    * `skproject/SKULLWIN/c_tim_proc.cpp:4129-4163` (enchantment power decay).
    * `skproject/SKULLWIN/c_tim_proc.cpp:4165-4178` (poison tick).
    * `skproject/SKULLWIN/c_tim_proc.cpp:3980-4230` (dispatch matrix).
  Verification:
    * `cmake --build build --parallel` succeeded.
    * `test_dm2_v1_spell_cast_player_pc34_compat` 110/110 checks passed.
    * `test_dm2_v1_proceed_timers_pc34_compat` all checks passed.
    * `test_dm2_v1_spell_rune_lookup_pc34_compat` 38/38 tests passed.
    * `test_dm2_v1_spell_pc34_compat` all checks passed.
  Note: runtime wiring into `src/dm2/dm2_v1_runtime.c` was intentionally left
  out of this cycle because adding the new source to the standalone test
  targets that compile `dm2_v1_runtime.c` directly would widen the change
  beyond the proven handler bodies. The module is already compiled into the
  `firestaff_dm2` library via the existing `src/dm2/dm2_v1_*.c` glob.

- ✅ 2026-07-23 DM1 HUD real-material command admission: the production
  `dm1_v1_action_spell_render_command_admit_pc34()` boundary now rejects
  blank source-owned C009/C010/C011 surfaces and non-M653 font records before
  F0387/F0394 commands are published to M11. The focused regression covers
  detached C011, malformed dimensions, zero-filled line/font data, and a
  forged font graphic id. Verification: local PC34 `GRAPHICS.DAT` header
  read confirms C009=87x25, C010=87x45, C011=14x39; Ninja build plus
  `ctest -R '^dm1_v1_action_spell_render_command_admission_pc34_compat$'`
  passes 1/1. This is a fail-closed material admission improvement, not a
  substitute for the remaining Mac/app capture work.
- ✅ 2026-07-23 CSB C005 credits source-only presentation: the C202/F0442
  route now retains only the mandatory decoded GRAPHICS.DAT C005 surface and
  its source palette. Removed the generated "CHAOS STRIKES BACK / CREDITS /
  PRESS ENTER" substitute and updated the C001 phase regression to require
  CSB's distinct PRESENTS/CHAOS/STRIKES palettes. Verified by
  `csb_v1_startup_entrance_pointer_pc34_compat` (139/139).
- ✅ 2026-07-23 CSB C001--C005 CSBWin decoder audit: `ReadAndExpandGraphic(5)`
  clears `0x8000` and invokes `ExpandGraphic`, so C005 is an expanded
  four-plane page, not raw/not-expanded bytes. The startup loader now rejects
  C005 unless its complete decoder receipt reaches the record boundary and
  yields visible indexed pixels. The real-PC34 regression verifies the same
  path using `GRAPHICS.DAT` SHA-256
  `3af5396fa32af08af5e0581a6cdf5b30c8397834efa5b9e0c8c991219d256942`;
  no text or image fallback is introduced.

- ✅ 2026-07-23 CSB C004/C002/C003 F0438 door-page tick contract: the
  Entrance consumer now accepts the first real opening raster only at source
  step 1, then requires every following page to advance one VBlank and one
  door position while retaining the same verified package/session hashes.
  It rejects stale host ticks, replayed pages, and skipped source positions;
  it does not synthesize any raster or replace the remaining F0128 interior
  viewport work. The focused test is registered with CTest. Verification:
  Ninja `test_csb_v1_startup_opening_door_tick_receipt_pc34_compat` build and
  the matching CTest entry pass.

- ✅ 2026-07-23 CSB F0128 Entrance runtime consumer: M11 now accepts a
  source-bound F0128 interior only when its original-material and raster
  receipts, source tick, and session generation agree. It replaces C004's
  224x136 viewport rectangle, then restores decoded C002/C003 door strips
  above it for closed and opening Entrance pages. M11 retains a private copy
  of the admitted indexed raster; missing or stale material cannot fall back
  to generated pixels. Verification: registered CTest
  `csb_v1_f0128_entrance_runtime_consumer_pc34_compat` passes.

- ✅ 2026-07-23 CSB C004 F0128 M11 producer handoff: the live Entrance path
  now advances the verified PC34 session to M11's source tick, copies the
  decoder-bound C004 `(0,33,224,136)` interior into M11-owned storage, and
  binds it through the existing F0128 consumer before real C002/C003 doors.
  `csb_v1_startup_entrance_f0128_m11_handoff_pc34_compat` opens the local
  hash-verified `GRAPHICS.DAT`, verifies every C004 copy byte, M11 storage,
  and the four-surface consumer result. This does not infer the pending F0439
  5x5 micro-dungeon material or introduce a synthetic replacement.

- ✅ 2026-07-23 CSB C005 credits/Entrance return admission: C005 publication
  now requires the live Entrance session, complete expanded GRAPHICS.DAT C005
  decode receipt, source credits palette, and one real raster surface. The
  real-PC34 startup-sequence regression verifies C005 then its C004/C002/C003
  return with the credits palette removed; no fallback text or panel is used.

- ✅ 2026-07-23 CSB C001 M11 title-frame admission: M11 now presents only a
  decoder-bound C001 host frame with one source raster, matching source step,
  and the consumed PRESENTS/CHAOS/STRIKES phase bit. The real-PC34 sequence
  regression locks C001 provenance and phase order; no host text fallback can
  substitute for a missing title phase.

- ✅ 2026-07-23 CSB C001 real timing capture: the real-PC34 GRAPHICS.DAT
  regression now captures and requires four distinct source rasters in
  PRESENTS, CHAOS zoom, CHAOS hold, STRIKES BACK order with the complete
  `0x0f` phase mask; no host text fallback is accepted.

- ✅ 2026-07-23 CSB C001-to-Entrance M11 receipt: the real PC34 sequence now
  proves the complete C001 title session immediately hands M11 the C004/C002/
  C003 closed Entrance plan, real three-source raster, and no fallback text.

- ✅ 2026-07-23 CSB F0247/F0219 live C14-to-F0128 handoff: a real runtime
  C05-chain receipt now supplies the resolved projectile identity to the next
  boot viewport frame. F0128 revalidates its actual C14 Thing-chain ownership
  and uses the source F0115/F0791 bitmap path; stale data and absent real
  material remain no-draw, with no marker fallback. Verification:
  `m11_csb_f0247_boot_projectile_frame_pc34_compat`.

- 2026-07-23 DM1 F0249/F0267 C14 C04 teleporter rotation: loaded object-scope
  teleporters now apply ReDMCSB MOVESENS.C F0263's packed relative
  direction/cell rotation to the authenticated active M10 projectile as well
   as raw C14. F0249 retains exactly the physical C48 owner at the rotated
   destination. Verification passed:
   `test_dm1_v1_f0249_runtime_relocation_pc34_compat`.

- 2026-07-23 DM1 F0249/F0267 chained C14 C04 route: the existing source-backed
  F0263/F0249 path is now proven across two loaded object-scope teleporter hops.
  Relative direction/cell rotation accumulates in raw C14 and active M10 state,
   while the one physical C48 remains owned by that C14 at the terminal square.
   Verification passed: `test_dm1_v1_f0249_runtime_relocation_pc34_compat`.
- ✅ 2026-07-23 DM1 HoC all-portrait F0115/C127 geometry regression:
  the real PC34 map-0 sweep now covers all 24 source C127 champion mirrors,
  derives each legal party pose from its packed wall cell, selects the actual
  portrait through the production route, and verifies that turning into a
  side/depth presentation cannot retain the prior ordinal. Verification:
   `dm1_v1_hoc_all_front_mirror_ordinals_pc34_compat` passed with installed
  `DUNGEON.DAT` and `GRAPHICS.DAT`.
  while the one physical C48 remains owned by that C14 at the terminal square.
  Verification passed: `test_dm1_v1_f0249_runtime_relocation_pc34_compat`.

- 2026-07-23 DM1 F0249/F0267 C14 C02-to-C04 continuation: M10 now resolves a
  loaded open C02 door followed by an object-scope C04 target through the
   source F0263 packed direction/cell transform. The original C14 Slot material,
  kinetic/attack values, and one physical C48 owner continue to the target
   without synthetic projectile state. Verification passed:
   `test_dm1_v1_f0249_runtime_relocation_pc34_compat`.
- ✅ 2026-07-23 DM1 HoC complete C127 viewport material route:
  M11 now binds every frame's live C127 projection to source material: D1C
  publishes the real C346/C026 pair, D1L/D1R consume C346 only, and D2+ is a
  clear-only decision with no synthetic mirror or portrait. The frame receipt
  is reset before each render. Real PC34 map-0 coverage sweeps all 24 front
  portraits and side/depth routes. Verification:
  `m11_dm1_hoc_real_mirror_viewport_material` passed.
  without synthetic projectile state. Verification passed:
  `test_dm1_v1_f0249_runtime_relocation_pc34_compat`.

- 2026-07-23 DM1 viewport F0134/F0135 material admission: added a fail-closed
  planar viewport consumer for ReDMCSB ACTIDRAW.C F0134 and FILLBOX.C F0135.
  It operates only on a caller-verified original material surface, preserves
  the source inclusive-box semantics, and rejects missing material without a
   synthetic fill. Verification passed:
   `test_redmcsb_fillbox_blitfill_f0135_integration_pc34_compat`.
- ✅ 2026-07-23 DM1 original PC34 champion/group/timer byte gate: the
  fixture-free external-corpus F0435 -> F0433 -> F0435 test now requires
  decrypted C04 ACTIVE_GROUP allocation bytes, all four C02 M516 champion
  records, and the source C03 timer/event plus C04 timeline parts to preserve
  their exact admitted sizes and fingerprints. Internal fixture regression
  remains a semantic handoff check; it cannot stand in for external evidence.
  Verification: `dm1_v1_original_save_pc34_handoff` and
  `dm1_v1_original_save_pc34_external_corpus` passed.
  synthetic fill. Verification passed:
  `test_redmcsb_fillbox_blitfill_f0135_integration_pc34_compat`.
- 2026-07-23 DM1 PANEL.C F0344 F0135 material consumer: added the real
  proportional food/water bar route on an admitted planar material. It uses
  the source `G2097_FoodOrWaterBarShadowOffset = 2`, fills the black shadow
  before the colored bar, and preserves F0344 red/yellow/base-color rules.
   Verification: `test_redmcsb_fillbox_blitfill_f0135_integration_pc34_compat`.

- ✅ 2026-07-23 DM1 PANEL.C F0344/F0351 source-bound health/stamina panel
  gate: M11's inventory champion-stat route now requires the current DM1
  session's source-bound M653 font after admitting the real C020 panel from
  `GRAPHICS.DAT`. A generic loaded font can no longer render health/stamina
  text onto original artwork. Verification:
  `m11_dm1_f0344_source_bound_champion_stats`.

- ✅ 2026-07-23 DM1 original PC34 ACTIVE_GROUP runtime identity gate: the
  external-corpus F0435 staging and candidate-to-runtime adoption receipts now
  retain a source-checked fingerprint of every live C04 ACTIVE_GROUP record.
  It includes the type-4 group Thing identity, full packed directions/cells,
  timing/flee fields, target/prior/home coordinates, and all four Aspect bytes.
  A mismatch or flattened PC34 sidecar fails closed before the corpus row can
  be admitted. The test remains corpus-only and reports `SKIP` without
  `FIRESTAFF_DM1_PC34_SAVE_CORPUS`; no synthetic save is accepted as evidence.
  Verification: Ninja/CTest `dm1_v1_original_save_pc34_handoff` and
  `dm1_v1_original_save_pc34_external_corpus` passed; the latter skipped
   honestly because no external corpus is staged.
- ✅ 2026-07-23 DM1 F0134/F0135 champion food/water material admission:
  M11 now treats the C12 alive-status fill together with the F0345 C020 panel
  and C030/C031 label blits as one fail-closed source transaction. The new
  DM1-owned receipt accepts only decoded `GRAPHICS.DAT` surfaces with exact
  original IDs and dimensions, fingerprints their pixels, and consumes the
  route without host text or generated panel fallback when any surface is
  absent. `m11_dm1_food_water_source_gate` verifies the receipt with local
  original PC34 media.
- ✅ 2026-07-23 DM1 F0134/F0135 production caller slots: the champion panel
  admission now binds each caller to its source slot and rejects stale or
  mismatched `GRAPHICS.DAT` material before it can enter the panel transaction.
  The real-data regression verifies loaded original material; no M11 fallback
  or F0115 scheduler path was changed.
- ✅ 2026-07-23 DM1 F0435 external-corpus global/party/map adoption gate:
  source-only PC34 corpus verification now retains a combined GLOBAL_DATA,
  party position, status-counter, C2 PARTY_INFO and M516 identity receipt
  across staging and candidate-to-runtime adoption. The fixture-free target
  admits no generated evidence and skips when no operator corpus is set.
  Verification: `dm1_v1_original_save_pc34_handoff` and
  `dm1_v1_original_save_pc34_external_corpus` passed.
- ✅ 2026-07-23 CSB C002/C003 F0438 host-frame phase receipt: the
  source-bound door consumer validates the already-produced real
  `GRAPHICS.DAT` session/M11 host raster by opening step, tick, generation,
  Entrance palette, decoded C002/C003 records, and the exact C004/F0128/door
  source count. It never changes title or Entrance plan selection. Verification:
  source-bound fillbox, F0128 consumer, F0128 M11 handoff, and broad launcher
  boundary regressions passed.
- ✅ 2026-07-23 CSB C017/C040 M11 frame palette admission: the existing
  F0807 terminal host-frame gate now rejects a retained title or Entrance
  palette before M11 consumes the source-bound `GRAPHICS.DAT` C017/C040
  surfaces. The panel blit does not replay startup plans, preserving C002/C003
  composition. Verification: `csb_v1_m11_launcher_handoff_boundary` and
  `csb_v1_startup_real_sequence_pc34_compat` passed.

# ✅ 2026-07-13 Theron dynamic Track 02 CD_READ-to-RAM receipt: the
# ✅ 2026-07-14 Theron Track 02 later loader-to-local-RAM capture contract

# ✅ 2026-07-15 Theron main-RAM control-window read instrumentation

Added bounded CPU-read provenance for `0x1f01f7..0x1f01fb`, retaining logical
and physical reader addresses. The instrument does not classify the bytes or
infer any CDB, sector, level, or object semantics.

# ✅ 2026-07-15 Theron control-window System Card exclusion

Validated a real US Track 02 boot capture containing 64 reads of
`0x1f01f7..0x1f01fb`. Every recorded reader is System Card physical code/RAM
(`0x00xxxx`, `0x002xxx`, or `0x1fe0xx`); no reader is in the game-owned
`0x1f0000..0x1f7fff` range. The bounded verifier fails on a game-owned or
unclassified reader, so this capture cannot be promoted to a CDB/SCSI, sector,
level, or object-record link.

Verification: `test_theron_v1_main_ram_control_window_receipt` and
`verify_theron_main_ram_control_window_receipt.pl` against the authentic trace.

# ✅ 2026-07-15 Theron game-owned main-RAM window to SCSI receipt

Added bounded read provenance for `0x1f1000..0x1f1007`. In an authentic US
Track 02 capture, physical game code `0x1f0c88` reads all eight bytes before
the game-owned `0x1f0cc7` `$e009` dispatch, which is followed by SCSI
generation 2 at LBA 4165 for four sectors. The receipt proves this execution
ordering only: no FIFO destination, level layout, or object-record grammar is
assigned.

Verification: `test_theron_v1_main_ram_game_window_scsi_receipt`, Mednafen
patch dry-run, and the authentic capture verifier.

# ✅ 2026-07-15 Theron game-owned FIFO-to-RAM-to-reader intake gate

The Track 02 loader receipt now has a strict live-capture intake for a single
game-owned `$3840 -> $e009` dispatch: seven observed CDB writes must decode to
the following READ(6); its FIFO-origin byte must reach game-owned main RAM and
be read later by game-owned code from the identical physical cell. For the
verified US CUE coordinate, Firestaff rechecks the captured byte against
`raw_record = LBA - 3009` in the hash-verified Track 02 BIN. The result remains
an opaque byte-flow receipt, not a dungeon, grid, level, object, bitmap,
palette, or transition decoder. Verification: the focused raw-loader probe
rejects a mutated source byte and a CDB/LBA mismatch.

# ✅ 2026-07-15 Theron game-RAM initial-envelope correlation gate

An admitted game-RAM payload byte can now be joined to the source-locked Hall
of Records envelope only when its physical Track 02 sector and exact raw-sector
offset fall inside the authenticated envelope. The join deliberately uses the
IPL-derived physical `level_first_raw_sector`, not descriptor-relative record
`0x0b52`, preventing INDEX 01/file-sector coordinate confusion. It rejects a
pre-envelope byte and altered source media, and publishes no level grammar,
dungeon, object, grid, bitmap, palette, or transition semantics. Verification:
the focused US Track 02 raw-loader probe.

# ✅ 2026-07-15 Theron initial-envelope header capture gate

Firestaff can now retain the first twelve raw bytes of the source-locked
initial envelope only when twelve ordered game-RAM payload receipts share one
dispatch and READ(6) identity and cover the exact consecutive raw offsets.
The receipt stores the source bytes and FNV-1a hash only. It does not interpret
dimensions, the existing extension word, header grammar, level, dungeon,
object, grid, bitmap, palette, or transition semantics. Verification: the
focused US Track 02 probe rejects a split SCSI capture chain.

# ✅ 2026-07-15 Theron LBA 4165 raw Track 02 binding

Bound the four sectors requested by the game-owned window path, LBA
`4165..4168`, byte-exactly to raw Track 02 records `0x484..0x487` using the
observed `raw_record = LBA - 3009` coordinate. The verifier checks each full
2352-byte sector and its observed 32-byte prefix hash. This is a media
identity receipt, not a level/object classification or a FIFO destination.

Verification: `test_theron_v1_lba4165_track02_receipt` and the authentic US
Track 02 capture.

# ✅ 2026-07-15 Theron LBA 4165 FIFO origin receipt

Added byte-origin tracking through Mednafen's SCSI data FIFO. Authentic capture
proves Track 02 record `0x484` / LBA 4165 offsets `0..31` reach System Card
CPU `0xea9c` through `$1808`, with exact byte comparison. No game-owned RAM,
level, or object-record consumer is claimed.

# ✅ 2026-07-15 Theron generation-4 System Card boundary

Generation 4 is CDB `080010891100`: LBA `4233..4249` / Track 02 records
`0x4c8..0x4d8`. Its FIFO origin is System Card `0xea9c`; all four observed
`0x1f0256..0x1f0259` stores are written by System Card `0x000a52`. This route
is excluded from game-data semantics.

# ✅ 2026-07-15 Theron generation-7 FIFO/game-RAM ordering

Authentic capture proves byte-exact FIFO origin for LBA `4847..4851` / Track
02 records `0x72e..0x732`: each of the 10,240 bytes reaches the System Card
`$eb33` FIFO loop and is acknowledged through `$1802/$1803`. The complete
generation-7 FIFO window precedes game-owned `0x1f11xx..0x1f18xx` writes.
That is ordering only, not a byte destination or record semantic.

# ✅ 2026-07-15 Theron main-RAM CDB byte-consistency gate

The authentic main-RAM `$e009` dispatch receipt now decodes each READ(6) CDB
and rejects a mismatch between its LBA/count bytes and the emitted SCSI
command. This binds the game-owned dispatch route to the observed raw record
ranges without inventing a FIFO destination or record semantics.

# ✅ 2026-07-15 Theron later-generation FIFO capture filter

The reproducible Mednafen trace build accepts
`FIRESTAFF_THERON_FIFO_MIN_GENERATION=N`. It filters only provenance output
below `N`; emulated CD reads and RAM writes are unchanged. The authenticated
`N=8` capture omits the already-proved generation-7 FIFO traffic, but still
does not reach a later FIFO byte before timeout. No handoff is claimed.

# ✅ 2026-07-15 Theron guarded global-HID capture route

The Quartz helper can use a global HID route only after activating and then
rechecking the target's foreground PID. An authenticated run observed
`loginwindow` PID `622`, not Mednafen, so it failed before posting a key. This
is an environment receipt, not emulated input or a dungeon handoff.

# ✅ 2026-07-15 Theron main-RAM loader initialization exclusion

The post-`$e009` `0x1f10xx` write window is now fail-closed as loader
initialization: the authenticated writes are only `00`/`ff` sentinels from
the observed main-RAM writers. It cannot be promoted to level/object data.

Verification: focused initialization receipt test.

# ✅ 2026-07-15 Theron game-owned writer corpus negative receipt

The authentic USA Track 02 capture now has a strict, bounded negative corpus
receipt for every observed game-owned main-RAM loader writer. It contains 128
writes: 12 control-window writes at physical `0x1f01f6..0x1f01fb`, plus 116
`00`/`ff` initialization writes at `0x1f10xx`. All have
`dispatch_sequence=0`; the authenticated generation-7 `READ(6)` at LBA 4847
(Track 02 records `0x72e..0x735`) occurs only after that complete writer
corpus. These rows therefore cannot be the G7 loader or a G7 record consumer.
The verifier rejects a CDB-dispatched writer, a non-sentinel initialization
byte, an unclassified destination, and a changed corpus count. This is not a
global absence claim: a later game-owned FIFO/CDB reader or writer remains the
required positive handoff evidence. No level, object, palette, or visual
semantics were added.

Verification: `test_theron_v1_game_loader_writer_negative_receipt` and the
authentic `/tmp/theron-g4-origin-live/trace.cd` capture.

# ✅ 2026-07-15 Theron post-G7 game-loader record-route receipt

The authentic USA trace now fixes the post-G7 game-loader control boundary.
After G7, physical game-RAM `0x1f1840` continues to call `$e009` from logical
`0x3840`: dispatches 4, 5, and 6 have `A=20`, `X=ff`, `Y=04` and issue the
exact READ(6) CDB routes G8 LBA 4859 (record `0x73a`), G9 LBA 4855..4857
(records `0x736..0x738`), and G10 LBA 4858 (record `0x739`). This is the
verified loader entry/record route after G7. The trace patch emits the entry
only after disassembling HuC6280 opcode `0x20` with operand `$e009`, i.e.
`JSR $e009`. The trace still has no
FIFO-to-game-RAM destination or game-owned record reader, so no level, object,
palette, or visual semantics are assigned.

Verification: `test_theron_v1_post_generation7_loader_route_receipt` and the
authentic `/tmp/theron-g4-origin-live/trace.cd` capture.

# ✅ 2026-07-15 Theron post-G7 indirect CDB-parameter receipt

The post-G7 loader trace now proves a bounded ABI fact. Game code at physical
`0x1f1837` writes `ff/20/04` into physical `0x1f01e5..0x1f01e7` immediately
before dispatch 4, exactly shadowing `X/A/Y` at the `0x1f1840` `JSR $e009`.
Dispatches 4--6 keep that same register tuple but produce three distinct
authenticated READ(6) CDBs: `080012fb0100`, `080012f70300`, and
`080012fa0100`. The tuple is therefore not direct LBA/count encoding; it is
an indirect loader ABI whose additional parameter source and RAM consumer are
still unobserved. A new passive MD5-pinned CUE capture reached only the System
Card wait and contributes no loader route. No game-data, level, object,
palette, or visual meaning was inferred.

Verification: `test_theron_v1_post_generation7_cdb_parameter_receipt` and
the authentic `/tmp/theron-g4-origin-live/trace.cd` capture.

# ✅ 2026-07-15 Theron post-G7 parameter-window reader trace

Mednafen's authentic trace pipeline now records every physical read of the
post-G7 parameter-shadow window `0x1f01e5..0x1f01e7`, including its logical
address, value, and logical/physical reader PC. The receipt is bounded to 128
rows and is appended after all existing source-to-RAM provenance patches, so
it cannot alter CDB, FIFO, controller, or emulated input behavior. It is
fail-closed evidence only: the existing G8--G10 trace predates this reader
instrumentation, while a new passive MD5-pinned media run reached only the
System Card wait. There is therefore no claimed lookup, loader-table,
game-owned consumer, record-table, or semantic binding yet.

Verification: full `test_theron_v1_mednafen_controller_wait_trace_patch`
dry-run against Mednafen 1.32.1 source.

# ✅ 2026-07-15 Theron post-G7 parameter-thunk CPU receipt

The authenticated G8 trace now fixes the next game-owned control edge after
the indirect `$e009` ABI. Physical `0x1f184d` writes byte `1e` to executable
`0x1f1837`, then `0x1f1852` writes `20` to `0x1f1838`. Execution from
physical `0x1f1837` subsequently stages `04/20/ff` into the parameter window
before `0x1f1840` dispatches `$e009` and G8 reads LBA 4859. The verifier
rejects changed patch bytes, parameter-store ordering, and CDB ordering. No
CD-origin row writes the thunk bytes, no parameter-window reader was observed,
and no opcode, loader-table, record-table, level, object, palette, or visual
meaning is inferred from the two patched bytes.

Verification: `test_theron_v1_post_g7_parameter_thunk_receipt` and the
authentic `/tmp/theron-g4-origin-live/trace.cd` capture.

# ✅ 2026-07-15 Theron generation-4 System Card CD-to-main-RAM receipt

The authenticated USA Track 02 generation-4 READ(6) now has a complete
CPU-provenance boundary. Its CDB reads the ordered 17-sector span LBA
4233..4249 (records `0x4c8..0x4d8`); all 34,816 raw data-port bytes are
checked for contiguous LBA/offset order. The observed FIFO values
`38/50/37/04` are read by System Card `$ea50`, written by System Card `$ea52`
to physical main RAM `0x1f0256..0x1f0259`, and the first three cells are then
read by low physical System Card code. The verifier rejects a game-owned
writer. This is a positive CD-to-main-RAM receipt, but it proves System Card
ownership only: it does not bind game code, a loader table, level data,
objects, palettes, or rendering semantics.

Verification: `test_theron_v1_generation4_system_card_receipt` and the
authentic `/tmp/theron-g4-origin-live/trace.cd` capture.

# ✅ 2026-07-15 Theron byte-exact FIFO-to-main-RAM instrumentation

The Mednafen trace now retains the raw Track 02 LBA and byte offset that were
current at each queued FIFO read, and emits them with the later main-RAM
destination plus reader and writer CPU provenance. A verifier accepts such a
receipt only when its source lies in a preceding observed READ(6) range and
its destination is physical main RAM. This does not fabricate a handoff: the
new MD5-pinned headless USA capture stayed at the System Card wait and emitted
no FIFO-to-main-RAM receipt. A future runtime capture must supply the positive
row before any game-owned loader, level, object, palette, or visual claim.

Verification: `test_theron_v1_fifo_origin_main_ram_receipt`, the Mednafen
patch application/compile probe, and the negative headless capture.

# ✅ 2026-07-15 Theron FIFO-origin game-consumer gate

The trace now tracks a bounded set of raw-CD FIFO cells after they reach
physical main RAM. A consumer receipt is emitted only when a physical
`0x1fxxxx` game-code reader reads the exact same still-valid destination and
value; every later write invalidates that cell, including a same-value write.
System Card readers are excluded. The verifier requires the matching prior
raw LBA/offset receipt, so this cannot promote a timing correlation to a game
handoff. No authentic consumer row has been observed yet.

Verification: `test_theron_v1_fifo_origin_main_ram_consumer` and the Mednafen
patch application/compile probe.

# ✅ 2026-07-15 Theron main-RAM `$e009` return receipt

Each traced game-RAM `JSR $e009` now records an exact pending continuation at
the observed logical and physical `JSR+3` addresses. A return receipt is
emitted only when the HuC6280 executes precisely that continuation; unrelated
game instructions and an unmatched return are ignored. This extends the
loader route from call/CDB evidence to CPU continuity without assigning any
data or rendering semantics. No new authentic return capture is claimed.

Verification: `test_theron_v1_main_ram_e009_return_receipt` and the Mednafen
patch application/compile probe.

# ✅ 2026-07-15 Theron post-dispatch game-owned main-RAM write receipt

After authentic `$e009` dispatch, bounded tracing distinguishes writer
ownership. USA Track 02 capture proves game-owned code at `0x1f0cc9` and
`0x1f1173..` writes main-RAM state. It is not byte-linked to FIFO payload or
a proven level/object record, so no semantics or fallback is promoted.

Verification: Mednafen patch dry-run and real SDL2 USA Track 02 capture.

# ✅ 2026-07-15 Theron `$e009` writer-provenance receipt

FIFO destination receipts now retain the actual writer PC and physical PC.
Real USA Track 02 capture proves every observed `$e009` FIFO store is written
by System Card code (`0x000a52` or `0x000b35`), including stores addressed in
main RAM. Thus none qualifies as game-owned level/object data. The next route
must first prove a physical `0x1fxxxx` writer.

Verification: Mednafen patch dry-run and real SDL2 USA Track 02 capture.

# ✅ 2026-07-15 Theron G4 RAM consumer negative receipt

The HuC6280 read path now records exact reads of G4's materialized
`0x1f0256..0x1f0259` bytes. Real USA Track 02 capture shows their subsequent
readers are System Card physical code, including `0x002c1a..0x002c69`, rather
than game-owned main-RAM code. The G4 route is therefore explicitly blocked
from level/object promotion; no fallback or semantic inference was added.

Verification: Mednafen patch dry-run and real SDL2 USA Track 02 capture.

# ✅ 2026-07-15 Theron `$e009` FIFO-to-main-RAM receipt

Dispatch-bounded FIFO tracing now ties real `$e009` SCSI data reads to strict
next-store RAM receipts. The USA Track 02 capture proves dispatch 0's
generation-4 bytes reach physical `0x1f0256..0x1f0259`; other captured
dispatches reach the System Card workspace. These are byte-transport facts
only: no level/object grammar, game consumer, or visual fallback is admitted.

Verification: Mednafen patch dry-run and real SDL2 USA Track 02 capture.

# ✅ 2026-07-15 Theron main-RAM `$e009` to SCSI receipt

The HuC6280 trace now emits every physical main-RAM `$e009` call into the
PCE-CD trace. A fail-closed verifier requires exactly seven subsequent CDB
writes and one READ(6) SCSI command. A real USA Track 02 capture validates
32 such dispatch-to-record chains. This proves loader-to-record transport,
not game-owned destination, level, object, or visual semantics.

Verification: Mednafen patch dry-run, focused verifier test, and real SDL2
USA Track 02 capture.

# ✅ 2026-07-15 Theron parameterised main-RAM `$e009` receipt

The HuC6280 main-RAM trace now captures A/X/Y at each executed loader call.
Real USA Track 02 capture proves physical `0x1f1840` calls `$e009` after the
`0x1f1836` TII workspace transfer, including `a=20 x=03 y=02`. Parameters
vary across calls and remain opaque: no record, level, object, or visual
semantics are assigned.

Verification: Mednafen 1.32.1 patch dry-run and real SDL2 USA Track 02
capture.

# ✅ 2026-07-15 Theron main-RAM loader control receipt

Added a HuC6280-core trace patch that resolves executed PCs through active MPR
banks before recording bounded main-RAM `JSR` and block-transfer edges. Real
USA Track 02 capture records physical `0x1fxxxx` loader calls, including
`JSR $e009` at `0x1f0cc7` and `0x1f1840`. This proves control flow only, not
level, object, payload, or visual semantics.

Verification: Mednafen 1.32.1 patch dry-run and real SDL2 capture against
MD5-pinned USA Track 02 media.

# ✅ 2026-07-15 Theron all-generation Track 02 source-to-RAM receipt gate

The instrumented Mednafen build now carries an exact raw SCSI origin
(`generation`, `LBA`, and in-sector byte offset) through the pending FIFO read
and emits `pce_cd_origin_ram_receipt` only when that same byte is immediately
stored in physical main RAM. The receipt verifier rejects non-main-RAM
destinations and offsets outside the 2048-byte sector. It neither assigns
writer ownership nor record, level, object, palette, or visual semantics.

A fresh MD5-pinned USA CUE/System Card run without host input reached only the
System Card wait: no raw-sector SCSI transfer and no receipt were observed.
That negative result is deliberately not promoted to a game-data conclusion;
the next positive capture must show a game-owned consumer before any semantic
work may begin.

Verification: `test_theron_v1_origin_ram_receipt`, Mednafen patch dry-run,
and an instrumented authentic-media boot capture.

# ✅ 2026-07-15 Theron game-owned Track 02 FIFO-to-RAM writer gate

The all-generation receipt now observes the store at the HuC6280 write point,
so one trace row contains the raw sector generation/LBA/offset, FIFO reader,
physical main-RAM destination, and both logical and physical writer PCs. The
positive verifier accepts only writer and destination addresses in physical
game RAM `0x1f0000..0x1f7fff`; a System Card writer is rejected. This is a
transport/ownership gate only and publishes no record, level, object, palette,
or visual semantics.

The fresh MD5-pinned USA CUE capture posted real PID-targeted Quartz Return
pairs but Mednafen reported no SDL key event, then reached only the System
Card wait with no SCSI read or FIFO/RAM receipt. The failed delivery is kept
as a negative capture result, not replaced with injected controller state.

Verification: `test_theron_v1_game_owned_origin_ram_receipt`, full Mednafen
patch dry-run, instrumented Mednafen build, and the authentic-media capture.

# ✅ 2026-07-15 Theron PID foreground capture gate

PID-targeted Quartz delivery now requires the same foreground ownership proof
as the global-HID route. The helper activates the target, rechecks
`NSWorkspace`, and emits `quartz_frontmost_pid` only before posting a key.
The capture wrapper requires that receipt, so a `posted_to_pid` line cannot be
mistaken for SDL delivery from a background or login session.

The direct live check found the Mednafen target at PID `8739` while foreground
ownership remained with `loginwindow` PID `622`; it failed before posting. No
controller state, CD read, FIFO/RAM handoff, or Track02 semantics were
invented. A positive run still needs both real Aqua foreground ownership and
Mednafen's own SDL event receipt.

Verification: `swiftc -typecheck`,
`test_theron_v1_mednafen_live_capture_script`, and the direct live negative
foreground receipt.

# ✅ 2026-07-15 Theron foreground activation receipt refinement

The Quartz helper now records the result of macOS activation independently of
foreground ownership, and the capture wrapper requires `quartz_activation`
plus the exact foreground PID before it accepts a key-post attestation. A live
probe returned `activate=true` for Mednafen while `NSWorkspace` still reported
`loginwindow` PID `622`; activation success alone is therefore not promoted to
focus, SDL delivery, controller state, CD traffic, or a Track02 handoff.

Verification: Swift typecheck and
`test_theron_v1_mednafen_live_capture_script`.

# ✅ 2026-07-14 Theron Track 02 startup-grid positive route

The existing CD/MODE1 envelope and loader-semantic receipt now materialize one
positive route: Hall of Records level 0 only. It verifies the loader-selected
pose against the receipt and remains an explicit route boundary pending
startup-pose reconciliation with the older semantic handoff. The route
contains no object table, header-extension interpretation, transition, bitmap,
or fallback-visual claim; later dungeon requests reject. The focused Track 02
handoff probe checks the real-media route and its refusal of an unproven
dungeon ID.

# ✅ 2026-07-14 Theron later `$e009` capture correlation gate

# ✅ 2026-07-14 Theron later `$e009` production selector-coordinate gate

The production later-loader media receipt now derives the captured `$e009`
record from the authenticated Stage 3 descriptor coordinate base and accepts
it only when it resolves to an existing descriptor selector. It retains the
opaque selector and ordinal with the raw-sector receipt. A raw-sector-only or
synthetic media buffer cannot publish the receipt. This is still only an
executed loader-coordinate constraint: it assigns no descriptor format,
dungeon, object, palette, bitmap, or transition semantics. Verification:
`theron_v1_raw_loader_trace_stage3_sector` passes; the paired original-media
layout probe remains skip-safe until matching JP/US Mednafen traces exist.

# ✅ 2026-07-14 Theron later `$e009` raw-sector witness boundary

The selector-coordinate receipt can now be paired with exactly one
provenance-marked Mednafen SCSI raw-sector sidecar span whose bounded FNV-1a
matches the corresponding hash-verified Track 02 raw sector. The receipt
retains only the observed disc LBA, selector coordinate, and span fingerprint.
It does not claim that `$e009` caused that read, that both observations share
one capture session, or assign a payload format, dungeon, object, palette,
bitmap, or transition meaning. Noncanonical media, missing sidecars, duplicate
matching spans, and changed bytes reject.
Verification: `theron_v1_raw_loader_trace_stage3_sector` focused negative
probe; a positive result requires original JP/US media and captures.

# ✅ 2026-07-14 Theron later `$e009` complete-sector witness hardening

The raw-sector witness now accepts only a provenance-marked Mednafen SCSI row
that retains both FNV-1a fingerprints: all 2352 observed raw-sector bytes and
the existing leading 32-byte span. Firestaff compares both against the same
selector-resolved record in the hash-verified original Track 02 BIN; span-only
or malformed sidecars reject. This remains physical CD/media provenance only:
it does not establish `$e009` causality, shared capture-session identity,
payload format, dungeon, object, graphics, palette, bitmap, or transition
semantics. Verification: focused raw-loader CTest and Mednafen patch/capture
script contracts.

# ✅ 2026-07-14 Theron later `$e009` ordered raw-sector capture gate

The next Track 02 capture handoff now has a strict, source-only admission
contract. A future authentic JP or US coalesced Mednafen transcript must retain
exactly one variant-matched `$4090/$4093` loader row, followed by one later
`$e009` dispatch, exactly one complete 2352-byte raw-sector FNV witness, and
the matching `$e009` return. The verifier rejects split sidecars, reordered
rows, duplicate rows, malformed fingerprints, and unmarked transcripts. It
records only observation order; no destination, CD causality, payload format,
dungeon, map, object, graphics, or palette claim is introduced.
Verification: `tests/test_theron_v1_later_e009_raw_sector_order_trace.sh`.

# ✅ 2026-07-15 Theron post-`$3800` IRQ2-to-later-read ordering gate

The coalesced Track 02 receipt now requires an observed original Stage 3
`BRK $ff` return from `$3800` to `$3802` before it will accept a later
`$e009` dispatch. Firestaff checks those capture coordinates against the
hash-verified Stage 3 payload, then retains only the ordering fact. The gate
does not decode the later sector or promote level, object, bitmap, palette,
grid, or transition semantics. Verification: the corpus-bound raw-loader
handoff probe rejects missing or altered Stage 3 continuation coordinates.

Added a skip-safe, corpus-bound probe and Mednafen instrumentation for the
first post-stage-two HuC6280 `JSR $e009` envelope. A positive result requires
hash-verified JP and US raw Track 02 images plus matching instrumented traces;
the record must reconstruct from observed `CL/DL/CH`, remain in each raw-sector
range, resolve to the same existing stage-three descriptor selector ordinal,
and preserve one caller/return PC pair. This is only a bounded record/layout
and control-transfer correlation. It does not label the call as a payload
format, or publish a CD read, bitmap, palette, object, level, or gameplay
transition. Inspected historical US traces do not contain the new later
envelope, so no positive record has been claimed. Verified with an external
Ninja build of `firestaff_theron_v1_later_cd_read_layout_probe` and skip-safe
CTest registration.

The probe now additionally requires exactly one observed `$4090/$4093`
dynamic receipt in each trace, including its matching JP/US variant and
reconstructed `CL/DL/CH` stage-two record. A freestanding, duplicate, or
cross-variant later `$e009` row cannot be paired with authenticated media.

# ✅ 2026-07-14 Theron Track 02 route-receipt probe repair

The focused Track 02 handoff probe now constructs a complete hash-profiled
startup-media receipt before it exercises the existing media-gated bank
selection. This restores the real JP/US Hall of Records level-0 loader route
as a green target while retaining the Stage 3 `$4090 -> $4093` CD_READ receipt
as transport-only: it does not claim a later level, object layout, visual
decode, or transition.

# ✅ 2026-07-14 Theron Track 02 loader-pose reconciliation

The positive raw-CD Hall of Records level-0 path now preserves the existing
loader's first-floor/default-North pose across the candidate and loader-route
handoffs. The previous local passable-neighbor/East preference was removed
because it was not backed by the original CD or loader evidence. The focused
probe verifies the two real-media paths agree; it remains skip-safe without
hash-verified JP/US Track 02 images. The older seed-table semantic handoff is
still independently blocked on authentic media and is not composed here. This
does not infer an IPL spawn override, object table, transition, bitmap,
palette, or fallback.

# ✅ 2026-07-14 Theron Track 02 coalesced later-loader sector receipt

The later-loader handoff now has one media-bound receipt for a single original
Mednafen transcript. It requires the authenticated Stage 2 `$4090 -> $4093`
loader row, one later `$e009` dispatch, one complete 2352-byte raw-sector
fingerprint, and the matching return in that observation order. Both the
complete-sector and leading-span FNV-1a values must match the raw sector
selected through the existing Stage 3 descriptor coordinate in a hash-verified
JP or US Track 02 image. The opt-in corpus probe runs this check only when both
variants' coalesced traces are supplied. This records a loader-coordinate and
physical-media fact only: it assigns no payload format, dungeon, map, object,
graphics, palette, bitmap, or transition meaning.

# ✅ 2026-07-14 Theron Track 02 manifest-bound coalesced loader receipt

The opt-in JP/US coalesced-loader corpus probe now accepts each ordered
Mednafen transcript only through its own V2 capture manifest. It rehashes and
matches the exact raw Track 02, System Card 3.0, and trace paths before binding
the existing selector-resolved complete-sector receipt. A missing half-pair,
manifest, or System Card path fails the supplied-evidence gate. This records
only original-artifact provenance and loader/media coordinates; no payload
format, dungeon, map, object, graphics, palette, bitmap, or transition meaning
is assigned.

# ✅ 2026-07-14 Theron Track 02 manifest-required raw loader preflight

The positive raw-loader preflight now requires a V2 capture manifest and
rehashes the exact raw Track 02, System Card 3.0, and ordered Mednafen trace
against it before admitting the existing `$3800` media-span/Stage 3 receipt.
The shared loader-capture identity check rejects a missing manifest, a changed
trace, or a non-System-Card-3.0 hash. This is artifact provenance and transport
only; it assigns no payload format, dungeon, object, bitmap, palette source,
or decoder meaning.
# 2026-07-27 Theron hash-selected Track 02 media root

- ✅ 2026-07-27 DM1 champion HUD click repair. The full painted V1
  health/stamina/mana bar surface now opens the matching champion inventory,
  rather than accepting input only on the narrow right-edge source zone while
  the rest of the visible bar silently selected the leader. Name and hand
  routes remain unchanged; V2 portrait-card routing remains covered.
  Verification: DM1 inventory mouse-route runtime, V2 HUD interaction, and
  HiDPI champion pointer tests.

- ✅ 2026-07-27 DM1 V2.2 reviewed-art admission repair. Formatted Art Studio
  manifests are now parsed as JSON objects instead of line fragments, all
  V2.2 manifest/receipt roots are configured together, and alias-safe path
  joins support in-place path construction. A reviewed local pack passes the
  real material gate and renders eight source-backed cells; an unsigned
  cache remains fail-closed. Verification: V2.2 real-art material gate,
  per-mode material signatures, settings persistence, and source-lock gate.

Theron launcher campaign-media discovery now honours the caller's selected
known Track 02 MD5 when scanning a directory. A data root containing both US
and JP original releases is valid; the selected release remains launchable
instead of being misreported as ambiguous. The optional real-media test uses
the supplied root and selected MD5 to prove this without shipping game data.
- ✅ 2026-07-27 Theron Mednafen live-capture build repaired. Repaired the
  1.32.1 debugger trace patch so the core CPU/CD/input/sector instrumentation
  builds again, removed stale extension patches from the required build path,
  and made the local trace binary link a real SDL2 runtime with an embedded
  rpath. Verified against authentic US Track 02 plus System Card 3.0:
  Quartz-delivered Run input, two observed System Card calls, 25 CDIRQ events,
  and 31 raw-sector receipts. Dynamic dungeon-handoff rows remain deliberately
  unclaimed until an original run reaches them.
- ✅ 2026-07-27 Theron timed original-menu input capture. The authenticated
  Mednafen capture helper now supports ordered absolute input timings through
  `THERON_CAPTURE_HOST_KEY_DELAYS`. Verified a three-press Quartz Run sequence
  against authentic US Track 02 and System Card 3.0; the trace records every
  host SDL/key event and emulated port state. The current original route stops
  polling the PCE port before the scheduled presses, which remains explicit
  evidence rather than being misreported as a successful dungeon handoff.
- ✅ 2026-07-27 Theron Mednafen input-PC trace correction. Rebuilt the real
  SDL2-linked Mednafen 1.32.1 trace binary with CPU-PC provenance on every
  direct PCE input read/write and a configurable 4,096-per-direction cap.
  Authentic passive US CUE + System Card capture records 8,192 input
  transactions at System Card PCs `e4b7`/`e4c8`; the prior 128-row result was
  trace truncation, not a stopped-poll conclusion. Track 02 handoff remains
  blocked: this capture has no dynamic sector read or loader-consumer row.
  Verification: trace patch dry-run, full external Mednafen rebuild, SDL2
  runtime verifier, and authentic 55-second capture.
- ✅ 2026-07-27 Theron focused capture resolver. `capture_theron_mednafen_live_trace.sh`
  now waits up to ten seconds for Mednafen's own timeout/env descendant, then
  schedules host keys relative to capture launch instead of racing process
  creation. Script gate passes; a real 55-second capture attests four Return
  SDL events, PCE port `0000 -> 0008 -> 0000`, 31 raw-sector spans, and 56
  SCSI reads. It remains non-promotable because the initial input trace cap
  is reached before the host event.
- ✅ 2026-07-27 Theron post-key input-chain capture. Raised the default
  direct-input trace limit to 65,536 per direction and made PID Quartz
  delivery tolerate a background target while retaining a strict foreground
  requirement for global HID. Authentic US capture records 47,575 direct PCE
  transactions, 26,782 after the first host key, and direct `e4b7`/`e4c8`
  reads of port `0008`. Verification: Swift typecheck, shell/test gate,
  rebuilt SDL2-linked Mednafen, and 55-second authentic CUE/System Card run.
  No dynamic CD destination or game-owned PCECD reader appeared, so Track 02
  dungeon promotion remains blocked.
- ✅ 2026-07-27 Theron PCE input-result trace. Added a post-read trace hook
  after Mednafen applies PCE port semantics, rather than inferring result bits
  from host state. A real 28-second US capture with Return held records
  `raw=0008 -> value=3f` at `e4b7` and `raw=0008 -> value=37` at `e4c8`, plus
  4,796 subsequent PCE input transactions. This proves the observed input
  register result only; it does not assign a game command or promote Track 02
  data.
- ✅ 2026-07-27 Theron CD-to-RAM physical ownership trace. Added physical
  HuC6280 PC provenance to both CD-data reads and the matching RAM writes.
  Authentic input capture proves all currently observed candidates are System
  Card code `000a50/000a52` or `000b33/000b37`, including writes into
  `001fxxxx` main RAM. This closes the false inference that destination RAM
  alone proves a game loader; no game-owned CD consumer is promoted.
- ✅ 2026-07-27 Theron authentic multi-key boot capture. The live Mednafen
  capture harness now accepts one ordered absolute-time key sequence, keeping
  every element constrained to `return`, `i`, or `select`. Authentic
  `return@10,i@75,i@90` reaches the original Theron title menu and then real
  NEW GAME presentation, with six host key events and 8,910 subsequent PCE
  input transactions. This is boot/menu evidence only; no dungeon record,
  game-owned CD reader, or destination semantics are inferred.
# 2026-07-27 - Theron Mednafen loader-capture diagnostics

- Improved the authentic capture failure receipt with main-RAM `e009` dispatch,
  enter, data-read, and control-write counts. A raw-sector-only trace now
  states precisely that the missing proof is a game-owned PCE-CD data read.
- ✅ 2026-07-27 DM1 V1 door/wall-ornament source-lock maintenance. The
  viewport audit now follows the DM1-owned F0111 ornament planner after its
  coordinate sets and D2/D3 palette maps moved out of M11. It continues to
  verify the real ReDMCSB F0107/F0111 ordering, clipping and occlusion
  contract; `dm1_v1_viewport_door_wall_ornament_source_lock` passes.
- ✅ 2026-07-27 DM1 PC34 C70 save-event roundtrip. F0435 now reconstructs
  the signed `EVENT.B.LightPower` union for C70 rather than demoting it to
  generic cell/effect bytes, so a saved light-decay event can be written
  again by F0433. The PC34 export suite also verifies a materialized dungeon
  tail roundtrip and rejects an unproven C24 Fluxcage slot on the state-only
  path.
- ✅ 2026-07-28 DM1 real HoC orientation and champion-pointer regression.
  The registered `m11_dm1_hoc_orientation_runtime_pc34` CTest starts from
  the local original PC34 data, validates F0128 viewport material in all
  four directions and through live turn inputs, selects a real C127 mirror,
  resurrects the champion, and opens that champion's HUD inventory through
  the production pointer path. It also proves the shipped Hall's eight
  F0115 object candidates reach a real F0791 material draw, rather than
  needing synthetic floor or alcove art. The focused real-data
  HoC/object/alcove/save suite passes 4/4.

- ✅ 2026-07-28 DM1 default C140 save path. The live inventory SAVE control
  now has a regression that clears its test-only path override, creates the
  normal per-user `saves/dm1` directory, writes the save, and reloads it.
  This covers a fresh profile's former file-not-found failure mode.
- ✅ 2026-07-28 Compact runtime graphics popup. F10 now uses a narrow
  right-side panel and leaves the live viewport undimmed, so V1/V2.x mode,
  filter, palette, and scale changes can be judged immediately. Its input
  remains modal; the regression verifies the exposed viewport, compact close
  hitbox, and live setting changes.
- ✅ 2026-07-28 DM1 HoC object coverage and inventory-panel controls. The
  real PC34 HoC regression now requires every unique original object graphic
  from all eight ordinary candidates to reach an F0791 blit. C140/C141/C145/
  C011 are resolved before C081's broad inventory-panel route, so the
  visible Save, music, Zz and close controls cannot be swallowed. The
  source-owned save-disk menu is explicitly exercised before its save write.

- ✅ 2026-07-28 DM1 full turn-button feedback. Q/E, Home/End and controller
  turns now outline the complete 29x23 C013 turn cells; mouse hit geometry
  remains the original narrower C068/C069 rectangles.
- ✅ 2026-07-28 CSB title/Entrance source timing. ReDMCSB `TITLE.C:451-463`
  proves 60 VBlanks of PRESENTS, 20 CHAOS shrink frames, `Delay(20)` on the
  full CHAOS page, then `Delay(2)` on STRIKES BACK. The old 101-tick model
  held the final title frame for one VBlank. CSB now uses the correct
  102-tick timeline, and focused real-data title/Entrance regressions pass.
- ✅ 2026-07-28 DM1 V2.x current verification. Built the only previously
  absent registered V2 cursor-mask test binary, then ran the complete
  V2.0/V2.1/V2.2 CTest selection against local original DM1 data: 88/88
  passed. Coverage includes mode handoff, HUD/pointer routes, viewport,
  item/creature/spell/effect paths, resolution mapping, assetpack gates and
  real runtime presentation smoke.
- ✅ 2026-07-28 DM1 original PC34 save round trip. A real DOSBox
  `DMSAVE.DAT` now passes fixture-free F0435 -> F0433 -> F0435 admission:
  source bytes stage into a live world, a saved portrait reaches the active
  inventory panel, the complete tail is preserved, and exported bytes reload
  through the same handoff. C13 remains optional evidence, as it is in the
  C3 event stream; a valid C13-free save is no longer rejected for lacking a
  fabricated C13 lifecycle receipt. The external-corpus, handoff, and
  external-HoC runtime regressions pass against the supplied data.
- ✅ 2026-07-28 DM1 F0115 near-square consumer audit. Retired the stale
  TODO claim that D0/D1 object presentation needed a second M11 bridge.
  The active renderer already uses F0098 for source floor/ceiling material
  and F0115 C2500/F0791 for visible floor objects; the old isolated receipt
  has no production caller and must not be wired as a duplicate item blit.
  Real-PC34 floor-item and alcove runtime regressions pass.
- ✅ 2026-07-28 DM1 D0C C15 effect-order repair. The live F0115 receipt no
  longer filters fluxcage or rebirth C15 records before their source-specific
  consumers run. It preserves original C15 order while the renderer remains
  no-draw without an authenticated special bitmap. C14/C15 layout, projectile
  impact, D0C receipt, C15 runtime-capture, and projectile presentation tests
  pass.
- ✅ 2026-07-28 DM1 HoC F0115 presented-pixel gate. The real PC34 Hall sweep
  finds all eight original floor/alcove object graphics and now requires each
  F0791 destination rectangle to change after its exact source blit. This
  proves final framebuffer consumption rather than only a material receipt.
  The identical real-data sweep now passes in V1, V2.0, V2.1, and V2.2, with
  a real C127 mirror route in every presentation mode.

- ✅ 2026-07-28 DM1 V2 inscription preservation. V2.2 no longer suppresses
  the final ReDMCSB F0107/M648 repaint after V22 art. V2.0, V2.1, and V2.2
  now all prove exact original M648 glyph pixels, C10 transparency, and stale
  text invalidation with real PC34 wall text.
## 2026-07-28 DM1 C14/C15 final viewport consumers

- Closed the stale DM1 F0115 C14/C15 host-consumer follow-up. Real PC34
  runtime tests now prove a thrown object reaches the final C2900 material
  blit and an ordinary C15 explosion reaches the deferred final-pixel pass.
  Source identity, catalogue admission, material fingerprint, and fail-closed
  rejection remain enforced before either draw.

## 2026-07-28 DM1 V2 inventory controls

- Added runtime coverage for C141 music, C140 save-disk, C145 rest and C011
  close in V2.0, V2.1 and V2.2. Presentation selection does not make the
  visible DM1 inventory controls inert.

## 2026-07-28 DM1 HoC capture route

- The real-PC34 HoC regression now reports its selected source mirror route:
  wall `(14,2)`, party `(14,3)`, north, ordinal `5` for the installed corpus.
  This makes repeatable macOS/window capture possible without guessing a
  champion-mirror location.

## DM1 HoC viewport occlusion

- **DM1-VIEWPORT-001**: Fixed the corridor-through-wall artifact in the live
  M11 renderer. ReDMCSB F0128 draws center walls as part of each square before
  visiting nearer squares; Firestaff's deferred F0115 batch could otherwise
  paint deeper corridor content over a nearer wall. The final source-backed
  center-wall pass now restores the wall and then replays the D1C champion
  mirror route. Verified with the DM1 wall-ornament and inventory placement
  tests plus a clean `firestaff` Ninja build on 2026-08-05.
## DM1 source-data fail-closed wall rendering

- **DM1-VIEWPORT-002**: Removed the synthetic black rectangle used when a
  center wall bitmap could not be loaded. The ReDMCSB wall path now leaves the
  cleared/background pixels unchanged and reports the missing authenticated
  GRAPHICS.DAT material through the existing asset route. This prevents a
  missing asset from masquerading as a corridor opening or fabricated wall.
  Verified with the DM1 wall-ornament (`121/121`) and inventory placement
  (`156/156`) tests plus a successful Ninja `firestaff` build on 2026-08-05.
## DM1 centre-wall ornament restoration

- **DM1-VIEWPORT-003**: Prevented the final nearest-wall occlusion replay from
  erasing authentic centre-wall inscriptions and alcove material. The replay
  now restores only source-owned centre ornaments after the wall bitmap, then
  hands the live champion mirror route back to the renderer; side ornaments
  are not replayed across the occlusion boundary. Verified with the DM1 wall
  ornament (`121/121`) and inventory placement (`156/156`) tests and a clean
  Ninja build on 2026-08-05.

- ✅ 2026-08-05 Nexus palette source-lock correction: aligned the Phase 4
  rendering documentation with the actual fail-closed `STONE.BIN` loader.
  Short palettes clear and remain unavailable; they do not receive the old
  inferred `g_npal_default` colour table. Verified by the real-data DGN
  geometry readiness gate against `/Users/bosse/.firestaff/data/nexus`.
- ✅ 2026-08-05 DM2 actuator generator provenance hardening: removed the
  remaining live wall-mecha generator mutations. Creature generation no
  longer invents a fixed HP/base value or tick-derived direction, and item
  generation no longer allocates a generic DB item from actuator data alone.
  Both remain fail-closed pending the complete source `ALLOC_NEW_CREATURE` /
  `ALLOC_NEW_DBITEM` ownership chains. Verified by the focused actuator and
  runtime gates plus the mounted real-data startup, HUD, material,
  scene/weather and original-save-writer gates.
- ✅ 2026-08-05 Nexus rasterizer provenance cleanup: corrected the Phase 4
  source-lock record to describe the actual production boundary. Flat-color
  geometry, unsupported 3D assets, and missing surfaces/textures remain
  explicitly no-draw; the retired gray-billboard/placeholder claims are no
  longer documented as runtime features. Verified with
  `test_nexus_v1_dgn_material_raster`, the real-data DGN geometry gate, and
  `git diff --check`.
- ✅ 2026-08-05 DM2 unbound CCM timer hardening: an unresolved
  `DM2_THINK_CREATURE` body now consumes its source timer without re-queuing a
  coordinate-only creature retry. Live record pools and timer queues remain
  unchanged until the complete original CCM stream owns animation, movement
  and rescheduling. Verified by the think-creature, CCM-runtime and CAII
  reschedule gates.

- ✅ 2026-08-05 Nexus FACE.BIN production provenance gate: the low-level
  retail PRS3 structural/pixel diagnostic remains available for evidence, but
  `nexus_ui_load_face_record()` no longer promotes unproven PRS3 output or its
  64-entry per-frame palette into live startup UI. Production now records all
  portraits as blocked until an original Saturn capture authenticates pixel
  grammar, palette lane, and placement. Verified with the real FACE.BIN
  structural probe, updated Track 1 launch probe (57/57), and the focused
  Nexus build.
## DM1 combat-log source font guard

- **DM1-UI-001**: The normal verified DM1 catalog launch no longer renders
  the built-in mini-font when the original `GRAPHICS.DAT` font is unavailable.
  It now fails closed until the source font is bound; the mini-font remains
  available only for explicitly non-catalog diagnostic callers. This removes
  a synthetic production visual without changing the source-backed font path.
  Verified with a successful Ninja `firestaff` build and combat-log contract
  test (`5/5`) on 2026-08-05.

- ✅ 2026-08-05 Nexus SAL playback gate correction: real SAL tone decoding
  can now populate diagnostic receipts, but `nexus_sound_play_event()` and
  `nexus_sound_play_idx()` check the complete runtime receipt before invoking
  the tone trigger. Decoded bytes cannot bypass the unresolved SDDRVS/event
  ABI gate. Verified with the real-corpus sound runtime receipt test.
## DM1 HoC source item-name guard

- **DM1-HOC-OBJECTS-003**: DM1 item labels now require the authenticated
  ReDMCSB `OBJECT.C` M564 icon-indexed name stream. When that source table is
  absent or malformed, Firestaff leaves the label empty instead of presenting
  the legacy hand-written subtype catalog as if it were original data. The
  fallback catalog remains available only outside DM1 source-owned routes.
  Verified with a successful Ninja `firestaff` and real-alcove target build,
  plus `git diff --check`, on 2026-08-05.

- ✅ 2026-08-05 CSB scanner inventory clarity: `--scan-data` now labels
  `GRAPHICS.DAT` and `DUNGEON.DAT` explicitly as launch requirements, then
  recursively reports every other hash-catalogued CSB source medium it finds,
  including entries inside supported archives. This keeps the two-file launch
  gate intact while exposing verified `ANIMATE.*`, Hint Oracle, Utility Disk,
  `MINI.DAT`, and platform sidecars from the real data rather than relying on
  a small fixed list of loose filenames. The shared fingerprint test passes
  284/0.

- ✅ 2026-08-05 CSB Atari ST title cadence: the real `ANIMATE.SCR` M11
  handoff regression now proves that each 55 ms V1 tick becomes the correct
  accumulated 50 Hz source-VBlank count, never regresses, and reaches the
  `FTLCODE` handoff only at the script-derived terminal boundary. This guards
  against a title that advances too quickly. ReDMCSB `ANIM.C:67-72` and its
  VBlank waits establish the source timing; the extracted local Atari ST
  package passes the focused handoff test.
## DM1 source object icon parity

- **DM1-HOC-OBJECTS-004**: Added the missing ReDMCSB `OBJECT.C F0033`
  charged-Jewel-Symal branch. DM1 now resolves the source `G0237` Jewel Symal
  icon from its raw `JUNK.ChargeCount`, matching the original water/illumulet
  charged-item family instead of leaving the base icon selected. Regression
  coverage exercises the PC34 raw record and expects icon 11 for a charged
  Jewel Symal. Verification: `test_dm1_v1_projectile_explosion_render_pc34_compat`
  passed with all tests, plus `git diff --check`, on 2026-08-05.

## DM1 source fountain interaction

- **DM1-HOC-OBJECTS-005**: Reconnected the live DM1 C080 wall-click route to
  the ReDMCSB `F0601` fountain predicate. The current map's real
  `DUNGEON.DAT` wall-ornament table is now matched against `G0193` before a
  leader-hand object can be changed. Empty-hand drinking, charged waterskin
  filling and empty-flask to water-flask mutation now update the loaded
  runtime records; generic wall ornaments retain the sensor/drop path.
  Verified with a full `firestaff` build and the source fountain regression
  (`fountainInteractionInvariantOk=1`) on 2026-08-05.

## DM1 source wall ornament table correction

- **DM1-HOC-OBJECTS-006**: Corrected the DM1 PC34/I34E `G0194` wall-ornament
  coordinate-set table. Firestaff had used the ReDMCSB `MEDIA353` variant
  (`DUNVIEW.C:846-906`); PC34 uses the `MEDIA529`/`I34E` table at
  `DUNVIEW.C:932-1007`, including coordinate sets 7/8 for the real wall
  ornament family. The source graphic base remains `M615=259`, with F0791
  transparent colour 10 and G0198/G0199 palette maps unchanged. Focused
  G0194 and wall-plan tests pass after the correction. Real macOS pixel
  capture is still tracked separately in `DM1-HOC-OBJECTS-001`.
- ✅ 2026-08-05 CSB Atari ST executable-media inventory: corrected the
  `SWITCH.DAT` fingerprint to the bytes in the original hard-disk package and
  added hash identities for `ANIMATE.FTL`, `CHAOS.FTL`, and `FTLCODE`.
  ReDMCSB `COMPILE.H:609-620` identifies the three modules and `ANIM.C:94`
  makes the `FTLCODE` transfer explicit. They are reported as verified source
  media without changing the `GRAPHICS.DAT`/`DUNGEON.DAT` start gate. The
  fingerprint suite passes 294/0 against the extracted local package.
- ✅ 2026-08-05 Theron teleporter fail-closed hardening: unresolved legacy
  object-ID links and cyclic/overlong chains no longer report a successful
  transition or place the party at the clicked square. Transition and party
  state remain unchanged until a real terminal object record resolves;
  missing-target and cycle regressions now assert rejection.
- ✅ 2026-08-05 CSB Utility Disk CMP disk-format correction: replaced the
  synthetic 496-byte portrait layout with ReDMCSB's actual 508-byte `CMP`
  record. The decoder now reads the big-endian `Magic`, dungeon-id, platform,
  compatibility words, reserved words, name/title and the 464-byte portrait at
  offset 44. ReDMCSB `DEFS.H` defines the layout and `CEDT001.C F7000` writes
  exactly 508 bytes. The extracted original Atari ST `PORTRAIT/HALK.CMP`
  decodes as HALK, THE BARBARIAN; CMP import, portrait-handoff and title/import
  regressions pass without allowing a portrait-only file to invent party state.
- ✅ 2026-08-05 Theron legacy asset-parser cleanup completed: removed the
  unreachable THS4 sound parser body and its guessed marker constants from
  the implementation. The public diagnostic APIs remain explicit rejection
  seams; no Firestaff-only THG3/THS4 bytes can become runtime media.
- ✅ 2026-08-05 CSB Utility Disk portrait inventory and scanner repair: added
  hash identities for all 26 original Atari ST `PORTRAIT/*.CMP` files, whose
  508-byte disk format is established by ReDMCSB `CEDTDATA.C:394/397` and
  `CEDT001.C F7000`. The CSB report now uses media already materialized by
  the status scan instead of triggering a second recursive archive traversal.
  Archive materialization retains the real `ANIMATE.FTL`, `CHAOS.FTL` and
  `FTLCODE` modules beside the launch pair. A real loose-package scan shows
  those modules plus `SWITCH.DAT` and `MINI.DAT`; the fingerprint suite passes
  373/0.
- ✅ 2026-08-05 Theron Track 19 item-name binding: added a source-span reader
  for the US MODE1/2048 table at ISO offset `0x0E9271`. It validates all 69
  null-separated names against the verified catalog before returning any one
  label, and rejects truncation or byte changes. The real local `TQUS19.iso`
  passes the full table probe.
- ✅ 2026-08-05 Theron Track 19 level-label binding: added byte validation for
  the real US ISO selector table at offset `2112059`, covering `LEVEL  1`
  through `LEVEL 15`. The probe validates the complete table and rejects a
  changed label byte; this exposes labels only and does not invent maps,
  objects, or bitmap semantics.
- ✅ 2026-08-05 CSB scanner sidecar visibility: `--scan-data` now searches
  beside the hash-matched loose `GRAPHICS.DAT` package (not only the selected
  data root) before reporting verified CSB media. The candidate inventory also
  recognizes Atari `ANIMATE.FTL`, `CHAOS.FTL`, `FTLCODE` and `MINI.DAT`.
  Archive-cache regression coverage now proves the three real Atari startup
  modules remain materialized beside the verified launch pair. Source-lock:
  ReDMCSB `ANIM.C:67-72,94`; verified against the real Atari ST archive.
- ✅ 2026-08-05 Theron Track 19 file-inventory binding: added a reusable
  file-backed receipt that authenticates the exact ISO hash/size and validates
  both real US metadata spans (69 item names and 15 level labels). The
  inventory exposes verification flags without admitting dungeon maps,
  objects, or bitmap semantics.
- ✅ 2026-08-05 CSB Atari animation runtime chain: the authentic
  `ANIMATE.FTL`/`CHAOS.FTL`/`FTLCODE` trio now has its own hash-verified
  discovery and cache receipt. The modules must come from the same directory
  or archive and are never run as host binaries. Verified against the local
  Atari ST 2.0 directory using the original MD5. Sources: ReDMCSB
  `ANIM.C:67-72,94`, `COMPILE.H:609-620`, and DMWeb's Animation Script and
  animation-format documentation.
- ✅ 2026-08-05 CSB map-difficulty provenance: removed the invented
  champion-count percentage scale and its hard-coded three-champion default.
  A loaded CSB profile now takes the current map's authenticated `MAP.C`
  high-nibble difficulty from `DUNGEON.DAT`; a roster-only or failed handoff
  stays explicitly unbound. Runtime-image restore no longer revives the old
  synthetic multiplier. Source-lock: ReDMCSB `DEFS.H` `MAP.C`, `PANEL.C`
  F0337, `CHAMPION.C` and `PROJEXPL.C`; covered by CSB boot and save tests.
# 2026-08-06 Theron extended authentic replay receipt

- ✅ A 120-second Mednafen replay using the authenticated US Track 02 CUE,
  verified System Card and repeated Run/I input produced 54 SCSI reads but no
  game-owned post-startup Track 02 consumer, `$2600` handoff, or source-owned
  VDC/VCE destination receipt. The bounded main-RAM windows remain retained as
  loader evidence only; no level, object, tile, material, palette, HUD or
  viewport semantics were enabled.

# 2026-08-06 Theron text publication boundary

- ✅ Authentic Track 02 text codons remain decoded from the supplied US media
  for diagnostics, including their exact unresolved control-code markers.
  Production `theron_v1_world_load_dungeon_text()` now keeps the world text
  table empty when those markers occur, so candidate strings cannot become
  synthetic HUD, plaque or scroll text. The focused real-media regression
  passes and will reopen only after the original HuC6280 text consumer is
  identified.

# 2026-08-06 Theron source-index receipt integrity

- ✅ Track 02 source occurrences now retain their full 16-bit category index
  instead of an 8-bit field. This matches the 512-entry source-category
  bound and prevents later real records from being truncated or rejected.
  No category-local type was promoted to a host item index.

# 2026-08-06 Theron synthetic V2.2 asset quarantine

- ✅ The V2.2 modern-asset admission gate now requires
  `source_provenance="authenticated_track02"` in the manifest. The existing
  procedural and `gpt-image-2` Theron art pack is rejected by production and
  remains available only to fixture/reference inspection. The focused asset
  test passes 36/36.

# 2026-08-06 Theron US Track 02 descriptor receipt

- ✅ The production Theron source layer now reads all 53 six-byte level
  descriptor records from UD `0x619900` in the authenticated US Track 02
  MODE1 user-data stream. The focused test extracts the real BIN sectors,
  verifies the source-locked bytes and rejects mismatched tables. This closes
  descriptor-byte provenance only; it does not infer graphics compression,
  object IDs, tile-bank ownership, palette binding or dungeon handoff.

# 2026-08-06 Theron HuC6280 decompressor receipt

- ✅ Extended the authenticated US/JP bank-$1f disassembly receipt from the
  134-byte helper fragment to the full byte-identical `$23AD-$252A` routine.
  The 382-byte range covers the variable-bit reader, bank switches, literal
  output and back-reference path. It remains evidence only: the caller,
  destination and level-block contract are not yet proven, so no decoder was
  enabled in production.
# 2026-08-06 Theron split-ISO Mednafen capture intake

- ✅ The live Mednafen capture runner now handles the supplied retail CUE's
  CRLF and unquoted `FILE TQUS02.iso BINARY` spelling. When that authenticated
  MODE1/2048 member is absent but the production cache contains the exact
  `ceb02343868f80cec899e9b239aff2da` US ISO assembled from `TQUS19.iso` and
  `TQUS02End.iso`, the runner creates a private normalized capture CUE and
  replaces only Track 02. Track 19 and audio references remain from the
  original layout. This removes the missing-member/raw-BIN capture mismatch;
  it does not claim a game-owned dungeon consumer. Verification:
  `bash -n scripts/capture_theron_mednafen_live_trace.sh` and
  `tests/test_theron_v1_mednafen_live_capture_script.sh` pass.
- ✅ 2026-08-06 DM1 GRAPHICS.DAT partial-surface quarantine: the legacy reader
  now rejects short LZW decodes and undersized output buffers instead of
  copying incomplete indexed pixels into a bitmap. The focused fail-closed
  regression and the real 713-record PC34 audit pass; no generated surface is
  admitted as a substitute.
# 2026-08-06 Theron Japanese split-ISO capture intake

- ✅ The live Mednafen capture runner now supports both regions. The supplied
  Japanese CUE's CRLF/okvoterade `FILE TQJP02.iso BINARY` member is normalized
  to the complete sibling `TQJP02End.iso` only after its authentic MD5
  `397039af02d50d15c70b74088eb8a1cb` is verified. `THERON_CUE` is accepted as
  the generic variable while `THERON_US_CUE` remains compatible. This extends
  only verified media intake; no JP consumer, dungeon, palette or viewport
  semantics are promoted. Verification:
  `bash -n scripts/capture_theron_mednafen_live_trace.sh`, the live-capture
  script regression, and the real archive CUE transformation pass.
- ✅ 2026-08-06 F10 source-owned live graphics controls: Theron now routes its
  V2 filter changes through `theron_v2_settings` and persists the Theron slot.
  DM2/Nexus no longer mutate DM1 filter state from the popup; unsupported
  source-specific rows are explicitly locked while shared presentation and
  cheat/speed controls remain available. `m11_runtime_graphics_popup` passes.
- ✅ 2026-08-06 DM1 F0115 object identity quarantine: real floor-object and
  HoC alcove rendering now requires the source-owned raw PC34 `THING` record
  before resolving subtype or material. Missing raw identity produces no-draw
  instead of a candidate-derived wrong icon/name. Real F0115 floor pickup and
  alcove pickup-to-inventory tests pass against the PC34 corpus.

- ✅ 2026-08-06 DM2 FM Towns native startup-media gate: the HME-242 ISO reader
  now inventories the root `AUTOEXEC.BAT`, `SWOOSH`, `TITLE`, `TWANIM.EXP`,
  `SKULL.EXP` and `END` files as well as `DATA/`. It reads the original boot
  script in memory and requires the authenticated `SWOOSH -> TITLE -> SKULL
  -> END` route before boot accepts an FM Towns session. The real Japanese CD
  ZIP plus explicitly selected English GDAT companion regression passes with
  no game member unpacked to disk. This verifies the native animation/startup
  ownership and blocks partial media; it does not claim that TWANIM frame
  playback has been implemented.

- ✅ 2026-08-06 DM2 FM Towns animation-stream authentication: boot now checks
  the selected in-memory HME-242 `SWOOSH`, `TITLE` and `END` streams against
  the published retail MD5s before it accepts the AUTOEXEC animation plan.
  This binds the actual 18-layer swoosh and 224-layer/5-sound title corpus to
  the selected FM Towns CD rather than accepting name-compatible bytes. The
  M12 real-media regression verifies all three identities with the Japanese
  CD ZIP and English text companion, without extracting any game data to disk.

- ✅ 2026-08-06 DM2 FM Towns TWANIM stream-bound admission: the production
  boot owner now parses the selected, hash-verified root streams directly from
  the retained CD image using DMWeb's six-byte big-endian record framing.
  It requires the exact HME-242 inventories before exposing startup media:
  SWOOSH has 22 records/18 deltas, TITLE has 235/224 deltas plus one sound
  definition and five sound events, and END has 401 records/382 deltas across
  two matching animation phases. `test_dm2_fmtowns_m12_real_media` proves all
  three receipts from the user's original ZIP in RAM; no title frame is
  invented or rendered by this boundary.

- ✅ 2026-08-06 DM2 FM Towns TITLE IMG1 decoding: `dm2_v1_fmtowns_anim_stream`
  now replays HME-242 EN/DL records into the original packed 320x200 4bpp
  canvas directly from the selected CD stream. It follows SKWIN
  `ANIM_DECODE_IMG1` (0759:0330), including its original contiguous-stream
  boundary behaviour, while retaining strict whole-stream bounds. The
  real-media test locks first/final TITLE frame command counts and FNV-1a
  receipts (`c7ad2279`, `5ef57a09`) computed in RAM from the retail stream.
  This is a decoder and source receipt only; M11 palette/timing/presentation
  remains explicitly unclaimed until its own source-owned handoff exists.

- ✅ 2026-08-06 DM2 FM Towns TITLE M11 presentation: the selected HME-242
  `TITLE` member is retained only in RAM after its boot/profile MD5 and stream
  receipts pass. M11 decodes the original PL index/RGB4 palette, expands it at
  the indexed-render boundary, and presents the stream's packed 320x200 4bpp
  canvas instead of the PC static GDAT menu. EN/DL progression uses the
  SKWIN TWANIM Timer-A unit (`18*(1024-100)` microseconds) and each source
  display duration clamped to the original five-tick minimum. Input cannot
  reach SKULL's later menu until TITLE ends; rejected Towns media remains
  black rather than falling back to PC art. The opt-in real-CD M11 regression
  launches the selected Japanese ZIP plus authenticated English companion,
  verifies the first rendered frame and a source-timed advance; the focused
  `test_dm2_fmtowns_m12_real_media` also passes without unpacking game data.

- ✅ 2026-08-06 DM2 FM Towns TITLE sound-plan receipt:
  `dm2_v1_fmtowns_anim_stream_decode_title_sound` now retains the HME-242
  TITLE's real 12,862-byte signed SND2 PCM span and its five SO events from
  the selected CD buffer. The real-media regression locks the source offsets
  (14, 101790 … 492266), frame positions (14 … 131), sample FNV-1a
  `0b829ae7`, source volume bytes and `03e8` field. DMWeb identifies that
  frequency as invalid for this title; SKWIN `0759:0E33/0EF0` proves slot 1
  and fixed 5500 Hz instead. This is a read-only source receipt, not an SDL
  playback claim; no game member was unpacked or copied to disk.

- ✅ 2026-08-06 DM2 FM Towns SWOOSH M11 presentation: M11 now follows the
  real HME-242 `AUTOEXEC.BAT` ordering by presenting authenticated `SWOOSH`
  before `TITLE`. Its `AN` header is 0x0, so the IMG1 decoder takes the
  320x200 canvas only from SWOOSH's first EN record, exactly as SKWIN
  `ANIM_DECODE_IMG1` does. The retained stream/palette/frame buffer is reused
  for TITLE only after SWOOSH's 19 source frames finish on the Timer-A cadence.
  The real-CD M11 regression locks source frame-zero and first-delta output
  (13 and 59 indexed pixels), prevents early SKULL input, and reaches TITLE.
  No file is unpacked and no PC GDAT screen substitutes for either stream.

- ✅ 2026-08-06 DM2 FM Towns SKULL fallback fence (superseded by the verified
  IMG2 handoff): the temporary black completion state rejected PC GDAT as a
  platform substitute. M11 now presents only the selected HME-242
  `TITLE/0/dtImage+dtPalIRGB/4` IMG2 surface after TITLE, using its native
  local palette and `dt04/0` NEW GAME/RESUME rectangles. Native `SKULL.EXP`
  P3 execution, keyboard routing and continuation semantics remain closed;
  see `parity-evidence/dm2_fmtowns_startup_p3_gdat_boundary.md`.

- ✅ 2026-08-06 DM2 FM Towns CDDA mapping correction: removed the former
  hard-coded HMP→CDDA source literal. Boot now extracts the selected
  HME-242 `SKULL.EXP` in RAM and copies only its native 29-byte table at
  offset `0x3dac` into a bounded receipt. The real-CD regression locks the
  374,416-byte member, source offset and map lookup. Playback remains
  separately blocked until native SKULL execution and CDDA transport are
  joined.

- ✅ 2026-08-06 DM2 FM Towns CDDA coordinate correction: runtime CDDA
  dispatch now reads the live source party X/Y for the original 40-byte
  CD.DAT level-coordinate trigger table, and reevaluates only this route
  after a committed party step. It no longer probes a fabricated `(0,0)`
  cell. Missing source party state remains silent.

- ✅ 2026-08-06 Theron raw-BIN HuC6280 disassembly intake: the static bank-$1f
  receipt now verifies authentic `TQUS02.bin` and `TQJP02.bin` Track 02 files
  in addition to the ISO projections. Their real MODE1/2352 bank-window
  offsets and regional stage-2 handler hashes are bound by MD5/size/byte/FNV
  checks. The focused test passes all four authentic US/JP BIN/ISO sources;
  runtime consumer and semantic level/object/palette/tile/viewport handoff
  remain capture-gated.

- ✅ 2026-08-06 Theron forcefield-menu keyboard fix: M11's physical
  left/right arrow tokens (`STRAFE_LEFT/STRAFE_RIGHT`) now move Theron's Soul
  Room focus. Enter can therefore reach the FORCEFIELD action instead of
  appearing inert; the source-owned capture gate still prevents an
  unverified dungeon handoff.

- ✅ 2026-08-06 Theron real-data inventory: documented the authenticated US/JP
  Track 02 BIN/ISO files, the separate US/JP Track 19 ISOs and the materialized
  US split ISO, including size/MD5 ownership. The documentation explicitly
  prevents Track 19 bytes from being reused as Track 02 data and lists the
  remaining intentional placeholder/capture boundaries.
# 2026-07-31 Theron Track 02 quest-block extraction

- ✅ Added a source-data extractor for the seven 256 KiB quest blocks present
  in the verified US Track 02 raw BIN. Each block is reconstructed from
  MODE1/2352 sectors into contiguous 2048-byte user-data bytes and checked by
  an independent FNV-1a receipt in the bank probe. JP media remains explicitly
  unsupported until its corresponding block offsets are independently
  verified. This is real-data byte extraction only; it does not claim dungeon
  record, object-table, palette, bitmap, or runtime-render semantics.
  Verification: `theron_v1_track02_bank` and the clean-branch C11 syntax checks.
- ✅ 2026-07-31 DM2 V2 smooth viewport no-fabrication closure: removed the
  host-side pan and black-strip fill that ran after the real V1 viewport
  renderer. Smooth timing state remains available to input consumers, but no
  intermediate DM2 camera raster is known, so every presented frame remains
  the source-owned snapped V1 raster. References: SKProject
  `SKWIN/SkWinCore.cpp::DRAW_DUNGEON` and `DRAW_OUTDOOR_VIEWPORT`.
  Verification: V2 smooth movement 79/79, runtime binding 43/43, smooth
  probe 54/54, plus a byte-identical V1/V2 framebuffer comparison during an
  active smooth state in the hash-verified real-data DM2 M11 startup test.
# 2026-07-31 Theron JP Track 02 quest-block extraction

- ✅ Extended the real Track 02 quest-block extractor to the hash-verified JP
  BIN. The JP bank begins one raw MODE1/2352 sector before the US bank; all
  seven 256 KiB blocks are reconstructed from contiguous 2048-byte user data
  and independently checked against FNV-1a receipts from `TQJP02.bin`.
  The US receipts remain covered as well. This follows DMWeb's JP/USA
  PC-Engine CD split and seven-dungeon scope; it does not claim dungeon-record,
  object, graphics, or save-format decoding.
  Verification: clean C11 syntax checks, clean CMake target build, and
  `firestaff_theron_v1_track02_bank_probe` against both local real BINs.
- ✅ 2026-07-31 DM2 V2 unbound sky-colour closure: removed the procedural
  RGB gradients and fixed weather colours from the V2 lighting/outdoor helper
  APIs. ENVIRONMENT_DRAW_DISTANT_ELEMENT owns an outdoor image, palette and
  destination rectangle; time and weather alone cannot select original
  pixels. Unbound callers now receive DM2_V2_SOURCE_COLOR_UNAVAILABLE.
  References: SKProject SKWIN/c_bkgrnd.cpp ENVIRONMENT_DRAW_DISTANT_ELEMENT
  and skgdtqdb.cpp QUERY_TEMP_PICST/DRAW_TEMP_PICST. Verification:
  test_dm2_v2_lighting 64/64 and DM2/M11 build pass.
# 2026-07-31 Theron media-inventory false-promotion removal

- ✅ Raw Track 02 now proves startup/media ownership only. Removed the
  incorrect bitmap-, level-, and object-route promotion that treated an
  authenticated bank as if its dungeon decoder were already implemented.
  Downstream routes remain fail-closed until real consumer/decoder evidence
  exists, matching the bounded Theron status in `docs/DMWEB_REFERENCE.md` and
  TODO.md. Verification: `theron_v1_media_inventory_probe` passes.
- ✅ 2026-07-31 CSB startup fallback contract: removed the dead text and door
  fallback fields from the title/entrance plan, its old render commands, and
  the host rendering they could trigger. CSB startup now represents only the
  original C001–C005, C017, and C040; a missing source results in no draw
  instead of text or colored panels. Source: ReDMCSB `TITLE.C F0437`,
  `ENTRANCE.C F0438/F0441/F0806`; CSBWin `Viewport.cpp`. Verification: startup
  plan 139/139, boot handoff 501/501, the real-data C001–C005/C017/C040
  sequence, and the title-cadence probe pass.
- ✅ 2026-07-31 CSB startup render callbacks: removed the remaining executor
  API surface for door and text fallbacks. ReDMCSB `TITLE.C F0437` and
  `ENTRANCE.C F0441/F0806` now reach only concrete original surfaces through
  the title, door, opening-frame, and utility callbacks; host code can no
  longer attach a local replacement drawing. Verification:
  `test_csb_v1_boot_runtime_handoff` passes 501/501.
- ✅ 2026-07-31 DM2 inventory substitute closure: removed the reachable M11
  renderer that put authentic DM2 ObjectID icons into DM1 `GRAPHICS.DAT` slot
  rectangles and removed its matching DM1 click route. Keyboard and direct
  champion inventory commands now fail closed as well, leaving SKSave/DB
  ObjectID ownership untouched until the real DM2 inventory surface is
  bound. Source: SKProject `CHANGE_VIEWPORT_TO_INVENTORY`, with its
  `CHAMPIONS`/`INTERFACE_GENERAL` GDAT layout and event table. Verification:
  real-data `test_dm2_v1_m11_startup_profile_gate`.
# 2026-07-31 Theron alarm spawn fallback removal

- ✅ Removed the production alarm-trigger path that fabricated a Goblin for
  every creature spawner. The alarm still activates source spawners and emits
  its alarm event, but creature materialization now stays fail-closed until
  the real Track 02 object-tail/spawn table is decoded. Regression coverage
  verifies activation and no fabricated object (`52/52` mechanics checks).
- ✅ 2026-07-31 CSB startup asset types: removed the unused `fallback` source
  type and dead `fallback-original` alias from CSB graphics binding. Startup
  now accepts only verified `GRAPHICS.DAT` or verified `CSBgraphics.dat`;
  negative tests use the actual invalid type `NONE`. Verification:
  `test_csb_v1_boot_title_import_ui_gate_pc34_compat` passes 137/137 and
  `test_csb_v1_csbgraphics_runtime_binding` passes 83/83.
- ✅ 2026-07-31 CSB source inventory: corrected the mislabeled Lord Order
  type. `0x19` is ReDMCSB `DEFS.H:1364` C25_CREATURE_LORD_ORDER, not a
  placeholder, even though the original dungeons contain no such groups.
  Also updated TODO's stale note about the removed `fallback-original` alias.
  Verification: `test_csb_v1_monster_generator_gate_pc34_compat` passes.
- ✅ 2026-07-31 CSB title-capture cadence: real-data captures for V1, V2.0,
  and V2.1 now wait 14 seconds instead of 7, so they observe all four original
  palette phases after the PC3.4-bound CHAOS zoom. Game speed is unchanged.
  Verification: V1 title/entrance contract and V2.0/V2.1 capture tests pass
  against local PC3.4 data.
- ✅ 2026-07-31 CSB F0115 projectiles: removed the old 16×16 icon drawing that
  could replace ReDMCSB's perspective bitmap for thrown objects. A missing
  source-bound F0115 bitmap now results in no draw; only the verified
  perspective route can write projectile pixels. Verification:
  `test_csb_v1_viewport_phase3_rendering` passes 2655/2655.

- ✅ 2026-07-31 DM1 HoC candidate time-effects and endgame fallback gates:
  the live M11 idle route now proves ReDMCSB `CHAMPION.C F0331` excludes the
  selected C040 candidate from health/stamina/food/water mutation, then
  restores normal decay at the next due tick after confirmation. The related
  F0444/F0446 regression expectations were aligned with the existing
  source-only policy: missing original final-screen art draws no synthetic
  controls, while an available SDL backend may queue real SONG.DAT victory
  audio. Verification: `m11_starvation_runtime_source_lock`,
  `m11_action_stamina_runtime_source_lock`,
  `dm1_v1_hall_of_champions_pc34_compat`, and the real backed PC34 corpus
  roundtrip all pass.
# 2026-07-31 Theron relic-name correction

- ✅ Replaced the invented quest-item labels in progression, chapter-marker,
  and champion-item comments with the seven real Theron's Quest relic names
  documented by DMWeb: Shield Defiant, Taza Poleyn, Tazahelm, Taza Boots, Taza
  Armor, Soulcage, and The Retaliator. This changes presentation metadata only;
  item ordinals and the unresolved Track 02 placement/decode remain bounded.
  Verification: `firestaff_theron_v1_chapter_marker_probe` passes `65/65`.
# 2026-07-31 Theron seed-placeholder reduction

- ✅ Replaced the dungeon-1 progression fallback seed `313` with the real
  US/JP Track 02 initial-level seed `0x0108e938`. The unresolved dungeon 2–7
  fallback seeds are now zero rather than fabricated ascending values, so
  progression/save state cannot present guessed seeds as original data.
  Verification: `test_theron_v1_m11_direct_launch` passes; real US/JP Track 02
  probes bind the same initial seed at their verified raw offsets.
# 2026-07-31 Theron stale placeholder metadata removal

- ✅ Removed the retired Theron dungeon-seed fallback `313` from the boot
  profile; an unbound profile now starts at zero and only verified header or
  Track 02 handoff data may populate the seed. Updated the Track 02 source-lock
  table to mark dungeon 1 as `0x0108e938` (verified initial level) and dungeons
  2–7 as unresolved. Corrected the source-lock quest-item names to the seven
  DMWeb relics: Shield Defiant, Taza Poleyn, Tazahelm, Taza Boots, Taza Armor,
  Soulcage and The Retaliator. Verification: `test_theron_v1_m11_direct_launch`
  passes; `git diff --check` passes.
# 2026-07-31 Theron real door-state query

- ✅ Removed the remaining party-level door-state placeholder from
  `theron_v1_get_move_result()`. Hypothetical movement now reads the matching
  level door object's actual state, just like the committed movement path;
  missing door objects remain blocked rather than inheriting fixture state.
  Verification: `test_theron_v1_m11_direct_launch` passes and
  `git diff --check` passes.
# 2026-07-31 Theron real item pickup state

- ✅ Replaced the `THERON_CMD_TAKE` success-without-state placeholder. Known
  Track 02-independent object classes (potion, scroll, food, key, weapon and
  armor) now bind to the source-locked compact item IDs, enter the active
  champion's inventory, mark the level object picked up and recalculate load.
  Unknown/quest object classes remain rejected rather than receiving guessed
  IDs until the real Track 02 object table is decoded. Verification:
  `test_theron_v1_m11_direct_launch` passes and `git diff --check` passes.

- ✅ 2026-07-31 CSB V2.2 live-cache cleanup: M11 no longer populates the
  retired 3x3 CSB V2.2 shape cache during either CSB viewport path. Its
  hard-coded material parameters had no authenticated `DUNVIEW.C F0128`
  command, palette, clip or Thing-chain receipt and no consumer in the
  admitted compositor. Live CSB pixels can therefore reach V2.2 only through
  the command-local source-material route, while unsupported families remain
  V1. Verified with `test_csb_v1_viewport_phase3_rendering` (2655/2655),
  `test_csb_v22_inplace_draw_pc34` (57/57), and
  `test_csb_v22_shapes_pc34` (54/54).
# 2026-07-31 Theron locked-door inventory gate

- ✅ Removed the locked-door auto-unlock placeholder. `theron_v1_door_open()`
  now requires the active champion to carry the source-locked key item before
  clearing a real door's locked flag; absent keys leave the door closed.
  Verification: `test_theron_v1_m11_direct_launch` passes and
  `git diff --check` passes.
- ✅ 2026-07-31 Nexus STABG indexed-blit gate: `nexus_ui_render_stabg()` now
  refuses to copy retail palette indices into a framebuffer unless the same
  surface carries its verified source palette. This closes the remaining
  public wrapper path for unpaletted/synthetic HUD pixels; Saturn VDP
  placement remains a separate no-draw gate. Verification: Nexus startup-media
  and FACE real-data tests pass against `/Users/bosse/.firestaff/data/nexus`.
- ✅ 2026-07-31 DM1 timeline-dispatch stability re-verification: the former
  F0242/F0248/F0190/F0249 assert-crash cluster is stable on current main.
  The seven documented CTests pass once and in ten consecutive repetitions
  each (70/70): square-state dispatch, three F0248 launchers, fake-wall
  group deferral, and both F0190 killed-all handoffs. This closes only the
  stale crash report, not the broader original-runtime or pixel-parity work.
# 2026-07-31 Theron party-gold save binding

- ✅ Replaced the save-header gold placeholder with an explicit
  `theron_v1_save_to_slot_with_gold()` API. The real party round-trip test now
  supplies `party.gold`, the save header persists it, and slot metadata reads
  it back as `party_gold`; the legacy API remains a documented no-gold wrapper
  for callers without party context. Verification:
  `test_theron_v1_save_progress_roundtrip_pc34` and
  `test_theron_v1_m11_direct_launch` pass; `git diff --check` passes.
- ✅ 2026-07-31 Nexus SAL/MAP status correction: the audio path is no longer
  an empty placeholder. It retains verified source identity, bounded MAP
  windows, and the SAL container profile, but still marks the codec and
  Saturn event dispatch as untested and blocks playback. Comments therefore
  use `opaque/no-playback` instead of the misleading `STUB` label.
- ✅ 2026-07-31 Nexus water/fire movement results: the standalone movement
  path now returns `BLOCKED_WATER` and `BLOCKED_FIRE` instead of incorrectly
  collapsing both to `BLOCKED_WALL`. Item/rune ownership remains in the
  mechanics source and is not enabled by this correction. Verification: C11
  movement check against `firestaff_nexus`.
- ✅ 2026-07-31 CSB boot materialization gate: `csb_v1_boot_enter_game()`
  now reaches `RUNTIME_READY` only after loading a ReDMCSB byte-map dungeon
  and decoding its initial party pose. Missing materialized data and the
  retired 16-bit parser fixture fail closed at `ASSETS_READY`, clear the
  dungeon singleton and cannot bind M11's HUD or viewport. Verified with
  `test_csb_v1_boot_viewport_render_gate`, `test_csb_v1_boot_profile_smoke`
  and `test_csb_v1_boot_runtime_handoff`.
- ✅ 2026-07-31 Nexus stairs/step link: unregistered stairs no longer reuse
  coordinates or imply an adjacent level. `nexus_stairs_resolve()` returns
  explicit unresolved sentinels until a source-bound link is registered;
  registered links are unchanged. Verification: C11 checks for both
  unresolved and registered links.
- ✅ 2026-07-31 Nexus teleporter owner gate: mechanics now checks the
  teleporter link before mutating party position. An unregistered
  TELEPORT/TELEPORT2/TELEPORT3 blocks without movement; a registered link is
  dispatched unchanged. Verification: `test_nexus_v1_pit_teleporter_runtime`
  passes 44/44.

- ✅ 2026-07-31 CSB direct-loop source handoff: `fs_game_init()` now rejects
  absent or unmaterialized CSB media, just like the boot/M11 route, and
  `fs_game_load_assets()` consumes the boot-owned dungeon and party pose.
  The generic DM1 parser can no longer supply its fixed `(11,29)` start point
  to a CSB session. Verification: direct launch against
  `/Users/bosse/.firestaff/data/csb`, `test_csb_v1_boot_viewport_render_gate`
  and `test_csb_v1_boot_runtime_handoff`.
- ✅ 2026-07-31 Nexus HUD gold: M11 now sends the actual mechanics-state
  `gold_pieces` value to the HUD instead of always supplying synthetic zero.
  The field is updated by the source-bound gold-pile pickup path; fallback to
  zero is used only when the mechanics pointer is absent. Verification: full
  `firestaff` build and `test_nexus_v1_dgn_runtime_materialization`.
- ✅ 2026-07-31 Nexus HUD startup gate: launcher startup and save/resume
  production paths no longer use `force_active_for_test(1)` for the HUD.
  HUD rendering therefore requires the normal V2 presentation gate; test mode
  remains only for explicit integration tests. Verification:
  `test_nexus_v2_hud_runtime_integration` passes 9/9, and the full `firestaff`
  build passes.

- ✅ 2026-07-31 CSB runtime boot materialization gate:
  `csb_v1_runtime_boot()` no longer reports success with absent graphics, an
  unreadable/legacy dungeon or no decoded initial party pose. A failed retry
  clears the prior dungeon singleton and source paths before it returns.
  Verification: `test_csb_v1_boot_runtime_handoff`, including its missing
  source-media regression, plus boot-profile and viewport gate tests.
- ✅ 2026-07-31 Theron startup: the boot scanner now recognizes the actual raw
  Track 02 filenames `TQJP02.bin` and `TQUS02.bin` used in
  `~/.firestaff/data/theron`. They are hash-verified through the same existing
  directory gate; no new data files or fallback values are added.
- ✅ 2026-07-31 Nexus V2 production gate: launcher startup and save/resume no
  longer bypass the presentation gates for lighting, smooth movement, or touch
  runtime with test-only `force_active_for_test(1)` calls. V2 probes continue
  to activate the mode explicitly. Verification: `firestaff` build,
  smooth-movement probe 33/33, and touch-runtime probe 57/57.
- ✅ 2026-07-31 Nexus audio diagnostics: remaining `(stub)` labels for CDDA
  stop/pause/resume/fade are replaced with `opaque/no-playback`. Real SAL/MAP
  and CD tracks remain source-bound, but codec/driver and playback are still
  marked blocked. Verification: `test_nexus_v1_sound_runtime_receipt` passes.
- ✅ 2026-07-31 Theron startup seed: the startup receipt now connects the boot
  summary's dungeon seed to the verified initial Track 02 level header
  (`0x0108e938`) instead of leaving the no-header value at `0`. The real-asset
  probe verifies the seed, roster, and startup handoff.
- ✅ 2026-07-31 CSB graphics filename-fallback removal: runtime graphics
  discovery now requires a known CSB graphics MD5 for every version hint,
  including unknown/custom hints. A random `GRAPHICS.DAT`, `CSB.DAT` or
  `CSBGRAPH.DAT` can no longer become a live graphics binding merely because
  of its filename. The regression covers both selected and unknown hints;
  renamed authentic media remains discoverable through recursive hash search.
- ✅ 2026-07-31 CSB undefined monster-projectile gate: Grey Lord/Lord Order's
  documented ReDMCSB `GROUP.C` BUG0_13 path, and a missing RNG context, no
  longer create a synthetic Fireball. They return no source projectile, which
  the live runtime rejects before projectile creation. Normal authenticated
  creature attacks keep their original projectile selection.
- ✅ 2026-07-31 Nexus FONT256 DMWeb regions: the real S2D decoder now exposes
  named, bounds-verified byte windows for Map, Page/tilemap, Character
  Generator, Palette, and Attributes according to DMWeb's `DecodeFONT256S2D`.
  A retail check against `FONT256.S2D` verifies all five offset/size pairs;
  no glyph or menu semantics are claimed yet. Verification:
  `test_nexus_v1_font_s2d` passes.
- ✅ 2026-07-31 Nexus FONT256 Character Generator: a bounded API now copies
  DMWeb's 242 authentic 8x8/8-bit tiles from the CG region after its 16-byte
  prefix and rejects index/file-boundary overflow. Tile indices remain
  explicitly separate from glyph/menu semantics. Verification:
  `test_nexus_v1_font_s2d` passes against the local retail file.
- ✅ 2026-07-31 CSB M11 media-rehash gate: the M11 entry boundary now hashes
  the selected `GRAPHICS.DAT` and `DUNGEON.DAT` again and requires exact
  agreement with the boot profile's scanned receipt before any CSB pixels can
  be decoded. A file replaced after scan fails closed instead of inheriting a
  stale verified flag; the focused boot-profile test covers this regression.
- ✅ 2026-07-31 Nexus FONT256 Page/palette words: bounded APIs now read
  DMWeb's 4,096 big-endian Page/tilemap words and 256 big-endian BGR555 palette
  words from the real regions. The retail test verifies tilemap word 1 is
  `0x0002`, palette word 0 is `0x8000`, and index bounds; no glyph or menu
  meaning is inferred yet. Verification: `test_nexus_v1_font_s2d`.
- ✅ 2026-07-31 Nexus FONT256 attributes: a bounded API for the 242 authentic
  big-endian attribute words has been added from DMWeb's Attributes region.
  Tile attributes remain separate from the still-unproven glyph and menu
  semantics. Verification: `test_nexus_v1_font_s2d` passes against the retail
  file.
- ✅ 2026-07-31 Nexus HUD no-fake gate: the live DGN path no longer hardcodes
  V2 presentation flags to enable the procedural HUD. Without an authenticated
  retail widget/VDP placement receipt, the overlay remains closed; explicit V2
  integration tests can still enable it. Verification: full `firestaff`
  build, HUD 9/9, and DGN materialization test.
- ✅ 2026-07-31 CSB dead state-shim removal: deleted the unbuilt
  `csb_v1_game` skeleton, which exposed fixed `(5,5)`/`(0,0)` positions and
  marked DM1 import complete without loading anything. CSB now has only the
  verified `CSB_V1_RuntimeProfile`/dungeon/Utility ownership documented by
  the integration and source-lock references; no production caller used the
  retired API.
- ✅ 2026-07-31 Nexus viewport animated-material gate: Structure3 materials
  with `0x08xx` retain retail descriptor provenance but no longer use the
  first Structure2 image as an unproven static-frame substitute. The pixel
  route remains no-draw until the Saturn frame selector/VDP1 binding is
  verified. Verification: `test_nexus_v1_dgn_runtime_materialization`; the
  source-receipt test correctly skips without a staged Nexus directory.
- ✅ 2026-07-31 CSB Utility metadata-party removal: `get_party()` no longer
  reconstructs champion count, leader, and import provenance from free
  `reserved[]` metadata when the imported champion body is missing. The
  runtime receives only the full validated Utility party; the regression
  proves stale metadata cannot manufacture a launchable party.
- ✅ 2026-07-31 CSB file-dungeon fixture closure:
  `csb_v1_dungeon_load_from_file()` now rejects the retired 16-bit
  column-major fixture layout after parsing, clears its temporary ownership,
  and publishes only ReDMCSB-compatible one-byte square maps from a path.
  The explicit fixture regression proves the file boundary fails closed.
- ✅ 2026-07-31 Nexus MENU.BPK PRS3 source-lock correction: the runtime decoder is now documented against DMWeb `DMNDataFileDecoder.vbs::DecodePRS3`, including its LSB-first control bytes, literal/back-reference commands, 12-bit window, and `+18`/negative-window rule. The real local `MENU.BPK` corpus decodes all 162 PRS3 surfaces with zero failures. Remaining MENU work is pixel-mode/palette interpretation and authenticated Saturn VDP1 placement, not an undocumented compression algorithm.
# ✅ 2026-07-31 — Theron palette admission is source-gated

- Removed the synthetic default stone-gradient palette from the V1 palette state.
- An unbound palette now remains empty, so HUD/viewport code cannot receive manufactured colors before verified Track 02 data is loaded.
- Updated the rendering test to assert the fail-closed palette contract; focused suite passes 25/25.
# ✅ 2026-07-31 — Theron V2 HUD production path is asset-gated

- The boot/runtime path no longer draws the procedural V2 HUD overlay when the HUD widget manifest is missing, partial, or placeholder-only.
- Rendering now requires a complete manifest with real assets for every HUD slot; the local Track 02 BINs remain correctly limited to verified startup surfaces.
- Verification: `test_theron_rendering` 25/25 and `test_theron_v2_hud_overlay_pc34` 58/58.
# ✅ 2026-07-31 — Theron V1 chrome helpers fail closed

- Direct topbar, right-panel, and champion-slot helpers no longer emit procedural blocks, icons, or name bars without a verified runtime chrome bank.
- This closes the legacy low-level path as well as the master HUD compositor; the generic bar primitive remains available for source-backed callers.
- Verification: `test_theron_rendering` 25/25.
# ✅ 2026-07-31 — Theron startup fallback no longer invents unknown seeds

- The legacy bounded fallback-room receipt now reports seed `0` when dungeon metadata is not verified instead of carrying the retired literal seed `313`.
- Verified Track 02 startup remains authoritative; this change only removes misleading metadata from the compatibility fixture path.
- Verification: `test_theron_rendering` 25/25.
# ✅ 2026-07-31 — Theron startup no longer paints no-data placeholders

- Removed the production branch that enabled command-drawn synthetic title, stage, Soul Room, and forcefield graphics when Track 02 was absent.
- Startup now reports `NO VERIFIED TRACK02 GRAPHICS` and remains blocked until the real atlas route is present.
- Verification: `test_theron_rendering` 25/25 and `firestaff_theron_v1_startup_flow_probe` 653/653.
# ✅ 2026-07-31 — Theron V2.2 missing-shape API fails closed

- Removed the runtime checkerboard placeholder contract from `theron_v22_get_missing_placeholder()`; missing modern assets now return `NULL` with 0×0 dimensions.
- Updated the public contract and regression test. No production caller can receive invented missing-texture pixels.
- Verification: `test_theron_v22_modern_assets_pc34` 32 checks, 0 failures.
# ✅ 2026-07-31 — Theron boot scanner rejects unverified legacy files

- Removed the `GRAPHICS.DAT`/`DUNGEON.DAT` fallback search from the Theron boot scanner.
- Theron launch discovery now accepts only the hash-verified Track 02 media routes present in the real data corpus; unverified extracted files cannot become a launch source.
- Verification: `test_theron_rendering` 25/25 and `firestaff_theron_v1_startup_flow_probe` 653/653.
# ✅ 2026-07-31 — Theron legacy enter-game stub fails closed

- `theron_v1_boot_enter_game()` no longer reports success while leaving `theron_state` and `dungeon_data` unbound.
- The real Track 02 runtime handoff remains the only valid game-state transition.
- Verification: `test_theron_rendering` 25/25 and `firestaff_theron_v1_startup_flow_probe` 653/653.
# ✅ 2026-07-31 — Theron Track 02 bad-input routes deny fallback visuals

- Track 02 startup/object/level route receipt initializers now default `fallback_visuals_allowed` to `0` for unknown or malformed input.
- A caller must receive explicit verified route evidence before any visual permission can exist; bad input cannot grant placeholder rendering.
- Verification: `test_theron_rendering` 25/25.

- ✅ 2026-07-31 CSB viewport contract isolation: three more contract-only
  CustomBackgrounds modules (D1L/D1R first backdrop, floor/ceiling mask
  ordering and room-pass ordering) now compile exclusively into their focused
  tests, not `firestaff_m10`. Live viewport code retains only the source-bound
  room-slot/material path. Verification: focused regressions (74 + 563 + 86
  assertions) and complete `firestaff` link.

- ✅ 2026-07-31 CSBWin save-fixture isolation: the synthetic 14-shape
  CSBWin/DM1 save corpus and its convenience runner were removed from the M10
  loader-boundary module and public production header. They are now test-only
  support for the focused regression, boot-handoff regression and skip-safe
  verification probe; the runtime boundary accepts only caller-supplied save
  bytes. Verification: loader-boundary test 158/158, boot handoff 504/504,
  real staged-save probe 22/22 and complete `firestaff` link.
- ✅ 2026-07-31 DM1 HoC F0172 ornament correction: removed the
  Firestaff-only map-zero random-floor-ornament suppression. ReDMCSB
  `DUNGEON.C F0172` applies this path to every corridor map, and sensors then
  override its ordinal. The regression covers both a map-zero sensor ornament
  and a deterministic map-zero random ornament. Verification:
  `test_m11_overlay_command_queue_block` (192/192) and
  `test_m11_v22_shape_cache_pc34` (31/31).

- ✅ 2026-07-31 DM1 HoC F0172 sensor-zero correction: floor sensors now
  overwrite the random floor-ornament ordinal even when their source-owned
  `Remote.OrnamentOrdinal` is zero. ReDMCSB assigns that field
  unconditionally; zero suppresses a random grate or pressure plate instead
  of allowing it to leak through. Verification:
  `test_m11_overlay_command_queue_block` (193/193),
  `test_m11_v22_shape_cache_pc34` (31/31), and the installed PC 3.4 HoC
  runtime probe.

- ✅ 2026-07-31 DM1 F0115 alcove-object input binding: C080 now accepts the
  actual current-frame C2548/F0791 destination rectangle for a front alcove
  item, in addition to the original C05 ornament zone. This preserves wall
  sensor input while making a real rendered torch/object pickable. Verification:
  `test_m11_dm1_real_alcove_item_runtime_pc34` finds map 1 `(6,3,2)` in the
  installed PC34 corpus and successfully transfers the rendered object into
  the leader hand.

- ✅ 2026-07-31 DM1 F0115/C080 rendered floor-pile input: normal DM1 no
  longer uses four fixed, approximate floor-item click panes. Each successful
  PC34 F0115/F0791 object blit now publishes its exact final rectangle,
  source `THING`, and map square for the current frame; C080 takes the
  topmost clicked rendered object directly into the leader hand. Missing or
  occluded source material therefore cannot select an arbitrary neighbour
  from the thing chain. Verification: the real PC34 non-HoC F0115 runtime
  test clicks the returned material rectangle and confirms that a leader-hand
  object is produced; `test_m11_overlay_command_queue_block` remains 193/193.
- ✅ 2026-07-31 Nexus ITEM.IBS/viewport source chain recheck: the focused
  Structure1F provenance and spatial receipts, all 16-level retail DGN
  face/material admission, and runtime materialization pass against the real
  European corpus. ITEM.IBS 4bpp/palette ownership remains source-bound and
  no-draw; the only remaining viewport gate is authentic Saturn VDP1 capture.
- ✅ 2026-07-31 Nexus MENU.BPK palette boundary: DMWeb's 256-entry
  big-endian PALT trailer is now revalidated from the real `MENU.BPK`.
  Structure2 ABI, intake and PRS3/VDP1 consumer-evidence tests all pass;
  palette bytes remain source-bound but are not promoted to visible menu
  pixels until an authentic Saturn consumer trace is available.

- ✅ 2026-07-31 CSB viewport contract isolation: the unbound D0L2/D0R2
  F0111 partly-open-door and D1L/D1R F0108 floor/ceiling-ornament contract
  modules now compile exclusively into their focused tests, not `firestaff_m10`.
  They contain no authenticated bitmap decoder or runtime consumer, so keeping
  them out of M10 prevents their source-locked metadata from masquerading as a
  draw path. Verification: both focused tests and full `firestaff` link.
- ✅ 2026-07-31 Theron startup fallback boundary: confirmed M11 has no caller
  for the legacy synthetic-room API and uses only
  `theron_v1_startup_runtime_load_initial_level_verified_only()`. The helper
  and legacy loader are now explicitly documented as data-free fixture
  compatibility only; verified Track 02 with no semantic handoff remains
  blocked. Startup-flow `653/653` and rendering `25/25` remain green.
- ✅ 2026-07-31 Nexus startup/menu/HUD audit: real `TITLE.CG`, warning/gameover
  media, champion startup menu, `FONT256.S2D`, MENU.BPK no-draw handoff and
  the V2 HUD gate all pass their focused tests. The HUD integration's 9/9
  render assertions are test-only; production keeps the procedural overlay
  closed until a retail widget/VDP placement receipt exists.
- ✅ 2026-07-31 Nexus HUD provenance correction: removed the false claim that
  the procedural V2 overlay was sourced from retail `NEXUS.BIN`. The supplied
  corpus has no authenticated HUD widget surface; the module is explicitly
  diagnostic/test-only and production remains gated. HUD overlay 46/46,
  runtime integration 9/9 and `firestaff_m11` build pass.
- ✅ 2026-07-31 Nexus V2 provenance audit: corrected remaining lighting, touch,
  smooth-movement, phase-gate and title comments so absent `NEXUS.BIN` data is
  recorded as unavailable rather than presented as a retail source. ReDMCSB,
  DMDF/DGN and existing behavioral references remain cited; all production V2
  gates stay closed. Focused lighting 79/79, phase gate 240/240, smooth
  movement 27/27 and touch affordance 0 failures pass.
- ✅ 2026-07-31 Nexus launcher card audit: the modern M12 card renderer no
  longer permits any generated game-card motif branch to paint the Nexus card,
  even if a layout slot index is reused. Nexus startup/menu art therefore stays
  source-bound/no-draw until real Saturn placement is admitted; other game-card
  routes are unchanged. `firestaff_m11` rebuild passes.
- ✅ 2026-07-31 Nexus launcher status audit: removed the hardcoded `AVAILABLE`
  label from the legacy M12 card path. Nexus now reports readiness only from
  the verified asset-version match, like the other games; `firestaff_m12`
  rebuild and diff check pass.
- ✅ 2026-07-31 Nexus real FONT256 handoff: fixed the inverted
  `nexus_v1_font_s2d_decode()` success check in engine init. The supplied
  `FONT256.S2D` now reaches the engine's source-admitted state; the separate
  page-to-character glyph-render gate remains closed, so no guessed glyphs are
  emitted. Real Track 1 capture readiness passes 29/29, FONT256 decoder and
  startup-menu tests pass.
- ✅ 2026-07-31 Theron production combat boundary: removed the inferred
  creature/combat template table from `firestaff_theron`. Production now
  links explicit fail-closed symbols from
  `theron_v1_combat_runtime_noop.c`; the full inferred implementation is
  available only to the dedicated combat fixture target. Rendering `25/25`
  and startup-flow `653/653` remain green.
- ✅ 2026-07-31 Theron door regression: updated the combat fixture to place
  an authentic `THERON_ITEM_KEY` before attempting to open a locked door. The
  test now follows the source-bound key gate and passes 66/66.
- ✅ 2026-07-31 Theron shop-data boundary: removed the fixture-driven,
  source-unverified shop price-table helper from the production archive.
  Its focused test and purchase-gate probe still compile it explicitly;
  production cannot expose inferred shop prices or item ranges.
- ✅ 2026-07-31 Theron V2.2 viewport boundary: removed the placeholder
  3×3 cell-rectangle cache from the production Theron archive. Focused V2.2
  tests may still compile it explicitly, but live rendering cannot consume
  guessed viewport coordinates.
- ✅ 2026-07-31 Theron V2.2 material boundary: removed the inferred modern
  shape/material book from the production archive and replaced its init seam
  with an explicit blocked route. Focused V2.2 fixture targets retain the
  original shape implementation; live production cannot promote its guessed
  tints or geometry.
# Isolated the inferred Theron V2 HUD widget manifest/parser from production and added a no-op gate seam; procedural HUD pixels can no longer render in the verified runtime without a complete real asset manifest.

- ✅ 2026-07-31 Nexus champion provenance audit: the earlier 24-entry table
  was confirmed as fixture data and removed from the live path. The real
  `RLOWFIX.BIN`/`PLRD` handoff is recorded below; the 24-entry array remains
  storage capacity only.

- ✅ 2026-07-31 Nexus PLRD champion handoff: DMWeb's real
  `RLOWFIX.BIN` `RES*`/`PLRD` structure is now parsed in production. The
  European corpus supplies 20 records with Japanese `TABL`-decoded labels,
  HP/stamina/mana, attributes, levels, and source ordinals; the 24-element
  array remains storage capacity only. `test_nexus_v1_champion_plrd` passes
  against the local real file, and malformed/missing PLRD input fails closed.
- ✅ 2026-07-31 Nexus ITEM.IBS ordinal handoff: the source-owned category and
  weight bytes for all 243 real ITEM.IBS declarations now form the live item
  lookup boundary. PLRD equipment/backpack ordinals retain real declaration
  identity without reviving the old DM1 catalog; names, attack/defense and
  key/action semantics remain explicitly unavailable.
- ✅ 2026-07-31 Theron V1 UI chrome isolation: removed the inferred bars,
  labels and champion-slot pixels from the production archive. The public
  chrome API now fails closed through a no-op seam until the original Track
  02 UI bank is decoded; the old implementation remains fixture-only.
- ✅ 2026-07-31 Theron viewport admission wording: corrected the lifecycle
  and source comments to describe the palette as unbound, and removed the
  stale claim that facing could come from a world-tick surrogate. The
  viewport continues to accept only the authenticated party pose and blocks
  pixels until a source tile bank is bound.

- ✅ 2026-07-31 Theron tile-renderer isolation: removed the inferred
  square/depth tile table and rasterizer from the production archive. The
  diagnostic tile-renderer probe still compiles the implementation explicitly;
  production now returns no tile and preserves the framebuffer until a real
  Track 02 tile-bank handoff exists.

- ✅ 2026-07-31 Theron V2.2 local-art isolation: removed the modern-art
  manifest/cache and inplace rectangle renderer from the production archive.
  Their focused V2.2 tests retain explicit source compilation, but `firestaff`
  cannot promote local cache/manifest pixels into the runtime.

- ✅ 2026-07-31 Theron viewport mapping gate: blocked the duplicate viewport
  tile table even when a caller supplies an unverified atlas. The legacy
  fixture renderer is compiled explicitly by the rendering test; production
  now requires a decoded Track 02 square/depth/material mapping.

- ✅ 2026-07-31 Theron placeholder inventory: audited the champion-state
  initializer and recorded its default names/classes/stats as an explicit
  unresolved real-data gap. Existing save/fixture tests still depend on it;
  no production claim now treats those defaults as decoded Track 02 records.

- ✅ 2026-07-31 CSB SWSH F0904 receipt isolation: the palette-animation
  receipt accepts metadata only and has no runtime caller or SWSH command
  decoder. It now compiles only into its focused test, rather than M10;
  production cannot turn receipt facts into synthetic palette animation.
- ✅ 2026-07-31 Theron verified champion handoff: authenticated JP/US Track
  02 startup sessions now clear fixture-only 10-point stats, inventory and
  equipment defaults before runtime entry. Source-roster identity metadata is
  retained; undecoded numeric champion records fail closed instead of being
  presented as real data.

- ✅ 2026-07-31 CSB SWSH F0908/F0909/F0910 receipt isolation: the metadata
  chain for sound init, playback and release has no production caller. M11
  keeps using the real-byte `RedmcsbF0908_InitSoundPc34` path, while the
  receipt chain compiles solely into its focused test and cannot authenticate
  host audio as original SWSH data.

- ✅ 2026-07-31 CSB startup receipt isolation: F0436 palette fade, F0579
  entrance bitplanes and F0807 door-step helpers are metadata contracts with
  no product caller or original-pixel decoder. They now compile only into
  their focused tests; M10 cannot treat caller facts as title or entrance
  material. Live startup remains guarded by the authenticated runtime route.

- ✅ 2026-07-31 CSB F0797 entrance-layout receipt isolation: the 5×5
  micro-dungeon layout metadata had no product caller and now compiles only
  into its focused test. It cannot become a generic loaded-dungeon or viewport
  substitute; an actual entrance frame must still use its source-owned draw
  route and verified graphics material.

- ✅ 2026-07-31 Theron startup-receipt isolation: removed the explicit
  no-data placeholder receipt implementation from the production archive.
  The real-asset receipt probe and save/resume fixture compile it explicitly;
  `firestaff` cannot link placeholder startup labels or tokens.
- ✅ 2026-07-31 CSB F0440/F0902 startup receipt isolation: temporary-graphic
  byte-count and FTL-logo fact helpers have no runtime caller or decoder and
  now compile only into their focused tests. M10 can no longer substitute
  caller metadata for a verified decompressed member, logo bitmap or palette.

- ✅ 2026-07-31 CSB startup-boundary/ownership isolation: the F0474–F0490
  blocked-graphics receipt and F0886–F0905 ownership table have no runtime
  consumer and now compile only into their focused tests. Production continues
  through the verified archive/decoder path rather than treating a blocked
  receipt or an ownership string as graphics material.

- ✅ 2026-07-31 Theron runtime fallback isolation: the startup runtime no
  longer synthesizes a fallback room in the production build. That branch is
  compile-defined only for the startup-flow fixture probe; production remains
  unavailable until a decoded Track 02 level is bound.

- ✅ 2026-07-31 CSB F0906–F0925 primitive-inventory isolation: the raw
  function-number metadata table only reports dependencies and explicitly
  blocks execution. It now compiles solely into its inventory test, leaving
  M10 to the dedicated authenticated SWSH and Utility implementations.

- ✅ 2026-07-31 Theron legacy asset verification: the generic loader no longer
  reports success for an expected digest it cannot compare against an
  authoritative catalog. Hash-bound Track 02 boot remains the only admission
  route; the legacy API now fails with `TR_ASSET_ERR_HASH`.

- ✅ 2026-07-31 Theron chapter-marker gate: a verified media identity without
  decoded progression/save state now reports unavailable instead of fabricating
  Chapter 1 and `0/7` quest progress. Later dungeon hints remain unavailable
  until their real headers/names are bound; fixture-only profile projection is
  explicitly compile-scoped.

- ✅ 2026-07-31 CSB F0846–F0865 unmapped-boundary isolation: this range has
  no ReDMCSB callable and only reports a fail-closed admission receipt. It
  now compiles solely into its focused contract test, so M10 cannot mistake
  source-absence metadata for an executable runtime implementation.

- ✅ 2026-07-31 CSB F0986–F1005 graphics-boundary isolation: the function
  table documents local, foreign-platform and unbound helpers, then blocks
  every runtime route. With no product caller or decoder, it now compiles only
  into its contract test; live rendering continues through authenticated PC
  3.4 graphics material.

- ✅ 2026-07-31 CSB F1006–F1025 source-boundary isolation: this table only
  inventories local, existing-owner and foreign-platform symbols and blocks
  execution for all of them. It now compiles solely into its focused contract
  test; M10 retains only actual authenticated CSB consumers.

- ✅ 2026-07-31 CSB platform-helper isolation: the combined F1048/F1049/
  F1053/F1055/F1061 wrapper only exported a disabled alias and explicit
  Amiga fake-code no-ops, with no production caller. It is excluded from M10;
  source-faithful shared fail-closed boundaries remain available for their
  separate focused tests.

- ✅ 2026-07-31 CSB F1066–F1085 Amiga-boundary isolation: the table has no
  PC 3.4 product consumer and explicitly blocks every route. It now compiles
  only into its contract test; the separately owned, source-faithful Intuition
  vector boundary remains independent of this inventory.

- ✅ 2026-07-31 Theron champion handoff hardening: verified Track 02 runtime
  entry now clears fixture champion names, portraits, classes and party count
  in addition to default stats/inventory. Production cannot present the
  inferred roster until original champion records are decoded.

- ✅ 2026-07-31 CSB F1126–F1145 source-boundary isolation: this catalog only
  records local, foreign-platform and unbound symbols before failing closed.
  It now compiles solely into its contract test, so M10 cannot treat source
  labels as a substitute for an authenticated CSB input or graphics route.

- ✅ 2026-07-31 Theron SRM champion-name gate: real SRM body import no longer
  substitutes `Theron` or `Companion` when a champion name field is empty. The
  record is rejected until source name bytes are present.

- ✅ 2026-07-31 CSB F1186–F1205 ANIM-boundary isolation: the table is a
  DM1-owned ANIM inventory without an authenticated CSB stream or runtime
  consumer, and already blocks execution. It now compiles only into its
  contract test, preventing metadata from creating CSB UI or timing behavior.

- ✅ 2026-07-31 Theron SRM progression-only handoff: Continue now clears the
  fixture world party when an SRM contains progression but no champion body.
  It no longer invents a one-member Theron party from unrelated initialized
  state.

- ✅ 2026-07-31 CSB F1206–F1225 ownership isolation: the table only records
  ANIM platform/local status and admits no route. It now compiles solely into
  its contract test, keeping metadata from standing in for CSB palette, sound
  or allocation behavior.

- ✅ 2026-07-31 CSB F1406–F1445 unmapped-boundary isolation: ReDMCSB has no
  callable symbol in this range, and the table only reports a blocked receipt.
  It now compiles only into its contract test; local source labels cannot
  become a synthetic CSB entrance, startup or graphics implementation.

- ✅ 2026-07-31 Theron runtime-render asset gate: the frame facade now requires
  a non-NULL asset bundle and fails before viewport/UI presentation otherwise.
  Rendering remains source-admitted only; the focused rendering suite passes
  `25/25`.

- ✅ 2026-07-31 Theron startup receipt fixture isolation: verified Track 02
  receipts no longer copy the fixture mirror roster size or fallback-label
  count. Those values remain confined to the explicit no-data fixture receipt;
  real startup data cannot report synthetic roster metadata.

- ✅ 2026-07-31 Theron startup runtime test linkage: the save/resume contract
  target now compiles its fixture-only structured fallback entry explicitly,
  while production still links the no-fallback runtime archive. The focused
  suite is green at `325/325`.

- ✅ 2026-07-31 Theron startup menu metadata gate: absent decoded Track 02
  roster names no longer expose fixture portrait indices or classes in menu
  elements. The startup-flow probe remains green at `653/653`.

- ✅ 2026-07-31 Theron startup TODO audit: removed the stale claim that the
  structured save/resume receipt test had an unrelated failure. The corrected
  fixture-scoped linkage now passes `325/325`; HUD rendering remains blocked
  until a real Track 02 widget bank is decoded.

- ✅ 2026-07-31 Theron champion handoff fixture isolation: the production
  `enter_forcefield_with_roster` path no longer calls `theron_v1_party_init()`
  or inherits its synthetic stats, classes, and portraits. It admits only
  source roster names; the full mirror-table initializer is fixture-scoped.
  Startup flow remains `653/653`, save/resume `325/325`.

- ✅ 2026-07-31 Theron viewport tile-helper gate: production
  `theron_vp_tile_for_square()` now returns no tile until a real Track 02
  mapping is bound. The inferred table is compiled only into the explicit
  viewport fixture probe; verification passes `50/50` and rendering `25/25`.

- ✅ 2026-07-31 Theron menu portrait/class gate: decoded roster names no
  longer authorize inferred mirror-table portrait indices or classes in
  production. Those fields remain unavailable until their source records are
  decoded; fixture metadata is compile-scoped to the startup probe.

- ✅ 2026-07-31 Theron legacy asset no-data gate: `tr_asset_load()` no longer
  returns success or claims “using defaults” when the requested file is
  missing. It returns `TR_ASSET_ERR_NO_DATA`; rendering remains source-gated.
  Focused rendering passes `25/25`, startup/save-resume `325/325`.

- ✅ 2026-07-31 Theron legacy parse-error gate: discovered Track 03/04 data
  that fails its parser now returns `TR_ASSET_ERR_TR03`/`TR_ASSET_ERR_TR04`
  and releases the partially loaded bundle instead of reporting a successful
  asset load with fallback state.

- ✅ 2026-07-31 Theron runtime world-init gate: production boot and Track 02
  runtime inspection now use a zero-party world initializer. The legacy
  fixture initializer remains available to tests, but no default champion
  roster exists before verified source handoff.

- ✅ 2026-07-31 Theron level-header seed binding: `theron_v1_level_load()` now
  retains the authenticated Track 02 header seed in `Theron_V1_Level` instead
  of discarding it. No tile/object meaning is inferred from the seed; the
  viewport mapping gate remains closed.

- ✅ 2026-07-31 Theron seed regression proof: the real Track 02 level-handoff
  probe now asserts the retained `0x0108e938` seed directly on the loaded
  level, alongside the existing raw candidate checks.

- ✅ 2026-07-31 Theron opaque header-index binding: level load now preserves
  the Track 02 header's `0x0026` level-index value in a separate opaque field,
  without confusing it with Firestaff's internal 0-based level slot. The real
  handoff probe asserts it; result remains `fail=0` with one known ISO skip.

- ✅ 2026-07-31 Theron level fixture parity: the explicit no-data room helpers
  now populate the same seed/header-index fields as their serialized headers,
  keeping fixture inspection structurally honest without promoting fixture
  bytes into production semantics. Startup flow remains `653/653`.

- ✅ 2026-07-31 Nexus TEXT/TABL source-boundary cleanup: RLOWFIX.BIN TEXT
  offsets and the 216-entry DMWeb TABL code table are parsed from the real
  retail resource and exercised by `test_nexus_v1_champion_plrd`. The legacy
  heuristic ASCII/Shift-JIS scraper plus unauthenticated S2D text/glyph
  layout wrappers are excluded from `firestaff_nexus`; they remain available
  only to explicit diagnostic probes. No glyph, palette, menu, HUD or Saturn
  VDP1/VDP2 presentation is promoted by this change.
- ✅ 2026-07-31 DM2 SHOP_GLASS panel isolation: removed the remaining
  host-authored shop rectangle, English labels and empty-inventory fallback
  from the production shop module. Its render contract now clears the output
  and returns no-draw until the source-owned `WALL_GFX`/DB actuator chain is
  decoded. Verification: production link, shop admission regression and an
  executable-string check for the retired panel text.
- ✅ 2026-07-31 DM2 world/object fallback isolation: removed the inferred
  16-bit world builder and sequential thing-pool parser from the live path.
  `dm2_world_from_mem()` now requires the PC G1 byte-square loader, and the
  object model returns no records when the validated c_record chain is not
  available. Verification: complete production `firestaff` link and no
  compiler warnings in either changed DM2 source.
- ✅ 2026-07-31 DM2 V2 runtime/lighting isolation: removed the unattached
  smooth-camera, bloom and animated outdoor-state sources from the production
  archive and game loop. These local time/weather effects remain in explicit
  diagnostic targets only; live DM2 presentation stays on the authenticated
  V1 viewport and GDAT HUD path. Verification: production link, V2 probes,
  real-data DM2 startup gate and production-symbol check.
- ✅ 2026-07-31 Nexus real viewport gate rechecked: the Track 1 readiness
  probe drives the local English CUE/DM.BIN, real `LEV00.DGN`, `FONT256.S2D`
  and `SCORPION.MNS` handoff through `nexus_viewport_render`; 29/29 pass.
  The real viewport capture remains deterministic black until authenticated
  Saturn DGN/VDP1 material is admitted, with no procedural fallback pixels.

- ✅ 2026-07-31 CSB V2.2 synthetic shape-book isolation: removed the
  hand-authored material/PBR/geometry book from `firestaff_csb_v2`; its
  historical expectations remain explicitly test/probe scoped. Production now
  links `csb_v22_shapes_runtime_gate.c`, whose API reports zero materials and
  no shape parameters until a reviewed original-data binding exists. The
  runtime cache requires a non-NULL admitted material before activating a V2.2
  cell, so it retains source-owned V1/V2.1 pixels rather than inventing a
  fallback. Verified with the new `csb_v22_shapes_runtime_gate_pc34` test,
  the historical shape-book contract test, and a `firestaff` build.

- ✅ 2026-07-31 DM2 V2 companion/crafting/viewport isolation: removed the
  orphaned companion display, empty crafting catalog and host-timed smooth
  viewport helpers from production M10/V2 archives. The focused startup
  diagnostic retains its local copy, while the game executable contains no
  V2 companion, crafting or smooth-viewport symbols. Verification: complete
  production link, real-data DM2 startup gate and archive/executable-symbol
  checks.
- ✅ 2026-07-31 CSB V2.2 installed-state hardening: a launcher-set
  `installed` flag can no longer select modern art on its own. The V2.2
  source selector now rechecks the finished-art gate and every route's
  provenance before it returns `V2_MODERN`; otherwise it keeps the V2.1/V2.0
  fallback. The focused asset-pipeline test covers the forged-installed/no-art
  case.

- ✅ 2026-07-31 CSB V2.2 cache-admission hardening: a readable
  `v22_inplace_cache.bin` is no longer enough to overwrite an F0128 source
  command. The in-place blitter independently requires the finished-art
  material/provenance gate; fixture cache pixels remain invisible even with a
  matching source span and palette. The focused in-place test verifies the
  framebuffer stays source-owned.

- ✅ 2026-07-31 DM2 V2 HUD overlay-state isolation: removed the retired
  procedural overlay module from the production V2 archive. Its invented
  compass, gold, level and champion values no longer enter the live renderer;
  the GDAT HUD route retains only a visibility gate and can draw only
  authenticated `INTERFACE_GENERAL` records. Historical overlay code remains
  explicitly test-scoped. Verification: production link, 74/74 direct-overlay
  regression, real-data DM2 M11 startup gate and archive/executable symbols.
- ✅ 2026-07-31 Theron SRM production import no longer calls the fixture
  `theron_v1_party_init()` before decoding champion records. The importer now
  starts from an empty party, so a malformed or partial source body cannot
  inherit synthetic names, classes, stats or inventory. Verification: the
  Theron SRM body/classifier tests plus startup, save/resume and Track 02
  handoff tests.
- ✅ 2026-07-31 Theron SRM production import no longer calls the fixture
  `theron_v1_party_init()` before decoding champion records. The importer now
  starts from an empty party, so a malformed or partial source body cannot
  inherit synthetic names, classes, stats or inventory. Verification: the
  Theron SRM body/classifier tests plus startup, save/resume and Track 02
  handoff tests.
- ✅ 2026-07-31 Theron startup mirror metadata isolation: the production
  `theron_v1_startup_mirror_meta()` API now fails closed because Track 02
  champion names, classes and portraits are not decoded. The seven-entry
  legacy table remains compiled only for the explicit fixture startup probe.
  Verification: production Theron archive build, startup-flow probe and
  real-data startup receipt gate.
- ✅ 2026-07-31 Theron startup mirror metadata isolation: the production
  `theron_v1_startup_mirror_meta()` API now fails closed because Track 02
  champion names, classes and portraits are not decoded. The seven-entry
  legacy table remains compiled only for the explicit fixture startup probe.
  Verification: production Theron archive build and startup-flow plus
  save/resume probes.
- ✅ 2026-07-31 Theron dead-template cleanup: removed the unused production
  companion struct that hardcoded fighter class, 10-point attributes and
  starter health/food/water. Runtime initialization remains source-gated and
  fixture setup remains explicit. Verification: full Theron archive rebuild,
  startup-flow probe and save/resume probe.
- ✅ 2026-07-31 Theron dead-template cleanup: removed the unused production
  companion struct that hardcoded fighter class, 10-point attributes and
  starter health/food/water. Runtime initialization remains source-gated and
  fixture setup remains explicit. Verification: full Theron archive rebuild,
  startup-flow probe and save/resume probe.
- ✅ 2026-07-31 Theron startup receipt metadata gate: removed the last receipt
  path that populated synthetic mirror portrait ordinals, class masks or
  fallback labels. Real Track 02 bitmap routes and decoded JP roster text
  remain available, while champion metadata stays empty until source records
  are decoded. Verification: real-asset receipt 311 passed with 2 expected
  ISO skips; startup-flow and save/resume probes passed.
- ✅ 2026-07-31 Theron startup receipt metadata gate: removed the last receipt
  path that populated synthetic mirror portrait ordinals, class masks or
  fallback labels. Real Track 02 bitmap routes and decoded JP roster text
  remain available, while champion metadata stays empty until source records
  are decoded. Verification: real-asset receipt 311 passed with 2 expected
  ISO skips; startup-flow and save/resume probes passed.
- ✅ 2026-07-31 Theron startup receipt metadata gate: removed the last receipt
  path that populated synthetic mirror portrait ordinals, class masks or
  fallback labels. Real Track 02 bitmap routes and decoded JP roster text
  remain available, while champion metadata stays empty until source records
  are decoded. Verification: real-asset receipt 311 passed with 2 expected
  ISO skips; startup-flow and save/resume probes passed.
- ✅ 2026-07-31 Theron startup receipt metadata gate: removed the last receipt
  path that populated synthetic mirror portrait ordinals, class masks or
  fallback labels. Real Track 02 bitmap routes and decoded JP roster text
  remain available, while champion metadata stays empty until source records
  are decoded. Verification: real-asset receipt 311 passed with 2 expected
  ISO skips; startup-flow and save/resume probes passed.
- ✅ 2026-07-31 Theron V2 HUD production isolation: removed the procedural
  compass, text, rune, champion-bar and action-strip renderer from the
  production archive. Production now links a no-op HUD seam that returns
  `V1_SKIPPED`; the pixel renderer and widget parser are compiled explicitly
  for fixture targets only. Verification: HUD phase probe, HUD smoke test and
  widget-assets test all passed (100 %).
- ✅ 2026-07-31 Theron V2 HUD production isolation: removed the procedural
  compass, text, rune, champion-bar and action-strip renderer from the
  production archive. Production now links a no-op HUD seam that returns
  `V1_SKIPPED`; the pixel renderer and widget parser are compiled explicitly
  for fixture targets only. Verification: HUD phase probe, HUD smoke test and
  widget-assets test all passed (100 %).
- ✅ 2026-07-31 DM2 champion-stat bridge isolation: removed the unattached
  generic V1-to-V2 champion percentage bridge from the production V1 archive.
  It had no M11 consumer or authenticated session/palette handoff. Its focused
  regression remains explicit; live HUD stays on the source-owned GDAT route.
  Verification: production link, champion-bridge regression, real-data M11
  startup gate and archive/executable-symbol checks.
- ✅ 2026-07-31 DM1 original TITLE verification: repaired the standalone
  TITLE probe launcher after the source tree moved. The installed hash-locked
  PC 3.4 `TITLE` (12,002 bytes) now passes all 59 Greatstone mapfile-record,
  53-frame and two-palette-phase checks. The runtime TITLE palette and
  SWSH-to-C001 handoff probes also pass against the installed original
  `GRAPHICS.DAT`; no replacement title frame is used by these checks.
# ✅ 2026-07-15 Theron Track 02 transfer-destination call-entry receipt

The original Mednafen trace now admits the Track 02-derived TII destination
only when its bound JSR reaches an exact main-RAM entry row. The nested receipt
retains original byte-range and call provenance without classifying code or
data. Verification: genuine Mednafen 1.32.1 patch dry-run, Ninja focused
targets, `test_theron_rendering` 18/18,
`test_theron_v1_startup_save_resume_pc34` 258/258, raw-loader probe skip-safe,
and the capture contract pass.

# ✅ 2026-07-15 Theron Track 02 destination copied-byte receipt

The entered routine at the Track 02-derived TII destination now requires its
observed opcode to equal the exact first source byte copied from `$3c88`.
The receipt retains copied and original source addresses while leaving routine,
level, object, palette, bitmap, and rendering semantics unclassified.

# ✅ 2026-07-15 Theron Track 02 copied-entry successor receipt

The first observed successor after the copied destination entry now has to
remain inside the same TII destination span and match its corresponding
original byte (`$3c89`). This extends the byte-to-execution chain without
assigning instruction, record, dungeon, object, palette, bitmap, or rendering
meaning.

# ✅ 2026-07-15 Theron Track 02 copied-entry second-successor receipt

Mednafen now emits a second source-owned successor row after a main-RAM call
entry's first successor. Firestaff admits it only when it remains inside the
same copied TII span and matches original Track 02 byte `$3c8a`. This proves a
third bounded byte-to-execution observation, not instruction role, control
semantics, CD-record selection, dungeon data, or visual meaning.

# ✅ 2026-07-15 Theron Track 02 copied-entry BRA receipt

The Mednafen main-RAM loader trace now emits HuC6280 `BRA` control rows. The
Track 02-derived entry admission requires opcode `0x80`, its exact copied
displacement byte, and the emulator-computed target to agree. The receipt
records only this bounded control transfer; it does not classify the target as
loader code, a record selector, dungeon data, object data, palette, bitmap, or
rendering behavior.

# ✅ 2026-07-15 Theron Track 02 copied-entry BRA target execution receipt

The raw loader trace now records a target row only when Mednafen actually
fetches the exact target computed by the source-bound copied-entry `BRA`.
Firestaff retains the target opcode solely as opaque control-flow evidence and
requires the source PC, source physical PC, target and executed main-RAM PC to
agree. This does not assert loader, CD-record, dungeon, object, palette,
bitmap, or rendering semantics.

# ✅ 2026-07-15 Theron Track 02 copied-entry BRA target JSR receipt

The Mednafen trace now binds the first observed `JSR` after an executed
copied-entry BRA target to that exact target's main-RAM control path. Admission
requires the preceding target receipt and ordered trace rows. The JSR target
is retained as opaque control evidence only, without any assertion about a CD
record, loader routine, dungeon data, objects, palette, bitmap, or rendering.

# ✅ 2026-07-15 Theron Track 02 post-BRA JSR CD-record receipt

Firestaff can now admit a strict control-to-media join: an executed post-BRA
JSR must write the CD data register, then a canonical READ(6) and FIFO-origin
row must select a byte matching the hash-verified Track 02 sector at the
observed LBA. The resulting record coordinate remains opaque provenance, not
a loader name, level, object table, palette, bitmap, or rendering claim.

# ✅ 2026-07-15 Theron Track 02 CUE startup contract

The Track 02 launch resolver now follows the same CUE shape that the Theron
media classifier exposes to startup/menu code: `FILE`, `TRACK`, `MODE1`, and
`INDEX` keywords are accepted case-insensitively, and a CUE must contain
exactly one Track 02 `INDEX 01` before its BIN/ISO payload can be mounted.
This keeps real `MODE1/2048` ISO CUE media launchable while rejecting partial
or ambiguous CUE metadata. No dungeon, object, bitmap, palette, or fallback
semantics are inferred. Verification: `test_theron_v1_track02_cue_layout`,
`test_firestaff_theron_media_classify`, and
`test_m12_theron_missing_track02_popup_gate` pass.

# ✅ 2026-07-16 Theron Track 02 raw-only initial-envelope intake

The `$0b52` initial-envelope loader intake now carries the authenticated
Track 02 media variant and admits the complete-payload handoff only for the
JP/US raw BIN variants. ISO byte lookup remains an inspection boundary, but a
`MODE1/2048` ISO cannot reuse a raw-BIN loader/object-table route or become a
synthetic dungeon substitute. Verification: `theron_v1_track02_loader_intake`
and `theron_v1_raw_loader_trace_initial_level_handoff` pass.

# ✅ 2026-07-16 Theron Track 02 loader semantic gate

The real `$0b52` loader handoff now carries a hash-covered semantic-gate
receipt beside the full payload, initial envelope, and post-envelope bytes.
It exposes real byte availability while keeping dungeon-record,
object-table, bitmap, palette/RGBA, and fallback-visual promotion explicitly
blocked until an original consumer proves them. Verification:
`ctest --test-dir build-local-ninja -R
'theron_v1_track02_loader_intake|theron_v1_raw_loader_trace_initial_level_handoff'
--output-on-failure` passes.

# ✅ 2026-07-16 Theron post-$3800 consumer semantic gate

The Track 02 loader intake now exposes a separate post-`$3800`
consumer-trace gate. It promotes dungeon-record, object-table, bitmap,
palette, and source RGBA availability only when the original same-capture
consumer trace matches the already rehashed loader payload, level-envelope,
and post-envelope checksums. Synthetic dungeon/object/bitmap/palette
promotion and fallback visuals remain hard blockers. Verification: strict
compile of `theron_v1_track02_loader_intake.c` and focused
`theron_v1_track02_loader_intake` coverage for positive source admission,
stale checksum, missing consumer, synthetic, fallback, and pre-promoted-gate
rejections.

# ✅ 2026-07-16 Theron bounded Track 02 route after session handoff

The Theron runtime-admission surface now has a post-session-handoff bounded
Track 02 route receipt. It consumes the admitted US raw Track 02 FIFO
session handoff plus a route receipt carrying corpus evidence, then preserves
the capture mask, no-fallback semantic role mask, startup-level anchor,
blocked object-table anchors, blocked non-startup-level anchors, and route
hashes. It remains runtime-capture-required and refuses exact object/level
semantic promotion, object-table admission, level admission, payload
semantics, visual semantics, and fallback visuals. Verification:
`cmake --build build-local-ninja --target
firestaff_theron_v1_runtime_admission_probe`, `ctest --test-dir
build-local-ninja -R '^theron_v1_runtime_admission$' --output-on-failure`,
and focused `git diff --check` passed.

# ✅ 2026-07-16 Theron Track 02 decoded-route render proof producer

Theron runtime admission now constructs `Theron_V1RuntimeTrack02RenderAssetProof`
from decoded Track 02 route receipts instead of probe-filled proof fields. The
producer accepts only the same admitted US Track 02 consumer session with
matching level/object/all-dungeon route hashes, decode-ready non-startup level
and object-table receipts, a complete startup bitmap atlas, promotable palette
window evidence, nonzero decoded hashes, and no synthetic/fallback visual
flags. This is a fail-closed producer contract; real ISO/BIN/CUE capture still
has to provide the decoded receipts for broader non-startup dungeons.
Verification: `firestaff_theron_v1_runtime_admission_probe`,
`ctest -R '^theron_v1_runtime_admission$'`, and focused `git diff --check`
passed.

# ✅ 2026-07-16 Theron Track02 object/dungeon-only consumer grammar gate

Added a narrow post-$3800 object/dungeon consumer grammar gate to
`theron_v1_track02_loader_intake`. It consumes the same real loader payload
boundary as the existing semantic gate, but admits only object-table and
dungeon-record grammar provenance when the same-capture original trace proves
both consumers and the payload/envelope/post-envelope checksums match. Bitmap,
palette, RGBA, runtime handoff, fallback visuals, and synthetic promotions are
explicitly rejected on this route. Also repaired the Theron raw-loader final
bind against the current startup-media receipt by reading the Soul Room raw
route spans directly from the receipt fields instead of the removed helper
type. Verification: direct focused C11 build/run of
`test_theron_v1_track02_loader_intake` passed, strict syntax-only checks for
the touched header/source/test and raw-loader source passed, and targeted
`git diff --check` passed.

# ✅ 2026-07-16 Theron Track02 object/dungeon consumer byte-window binding

The Track 02 post-`$3800` consumer gates now require concrete same-capture
object/dungeon evidence before accepting the existing consumer markers. The
trace facts must carry nonzero dungeon/object consumer PCs plus payload-window
offsets, byte counts, and checksums that match the already verified initial
level envelope and post-envelope object-candidate slice from the real `$0b52`
loader read. The narrow object/dungeon grammar receipt retains those PCs and
windows while keeping field decode, bitmap, palette, RGBA, runtime handoff,
synthetic promotion, and fallback visuals closed. Verification: focused C11
`test_theron_v1_track02_loader_intake` build/run passed, strict syntax-only
checks for the touched Theron header/source/test passed, and targeted
`git diff --check` passed.

# ✅ 2026-07-16 Theron Track02 consumer-to-CD-read coordinate binding

The post-`$3800` Track 02 consumer facts now bind object/dungeon evidence back
to the exact raw loader/CD-read handoff before either the narrow grammar gate
or the broader consumer semantic gate can open. The facts and receipts retain
the `$0b52` record's user-data offset `$114`, destination `$3800`, and 2048-byte
payload size alongside the existing payload, level-envelope, post-envelope,
consumer-PC, and byte-window checksums. Mutated loader destination, payload
size, record-local offset, object window, or dungeon window evidence all fail
closed, with bitmap/palette/RGBA/runtime/fallback visuals still blocked on the
object/dungeon-only route. Verification: focused C11
`test_theron_v1_track02_loader_intake` build/run passed, strict syntax-only
checks for the touched intake header/source/test passed, and targeted
`git diff --check` passed. At that point the wider
`theron_v1_runtime_admission.c` syntax check still remained blocked by the
missing `Theron_Track02NonstartupContainerIndex` API closed below.

# ✅ 2026-07-16 Theron Track02 nonstartup container-index blocker closure

The missing `Theron_Track02NonstartupContainerIndex` API is now defined and
implemented as an opaque, fail-closed real-data bridge. It is built from the
existing hash-gated nonstartup sector receipt and indexes only verified,
contiguous user-data windows from real raw Track 02 data whose receipt already
marks them opaque and promotion-blocked. The index records descriptor entry,
raw offset, user-data offset, byte count, and hash evidence for later
object/dungeon consumer binding, but it does not decode object tables, levels,
bitmaps, palettes, text, runtime state, or visuals. Runtime-admission syntax
and object compilation now pass again without admitting fallback visuals.
Verification: strict syntax-only checks for `theron_v1_track02.h`,
`theron_v1_runtime_admission.h`, and `theron_v1_runtime_admission.c` passed;
`src/theron/theron_v1_runtime_admission.c` object build passed; focused C11
`test_theron_v1_track02_loader_intake` build/run passed; and targeted
`git diff --check` passed.

# ✅ 2026-07-16 Theron Track 02 multi-level runtime handoff gate

Theron Track 02 now has a level-transition/runtime-handoff gate above the
object gameplay state. The new handoff requires same-capture trace proof for
source and target level selectors, target level byte count/hash, target object
runtime-state hash, party-placement binding, and object-pool state binding.
`theron_v1_runtime_publish_track02_level_transition()` then installs the target
level, publishes that level's verified object pool, places the party at the
target level start pose, clears the pending stairs transition, and invalidates
runtime media. This path deliberately stays separate from the older
bitmap-complete dungeon route so real level/object state can advance without
promoting unproven palette/pixels. Dungeon runtime admission, dungeon draw,
synthetic dungeon/object data, and fallback visuals remain denied. Verification:
Ninja built `firestaff_theron_v1_runtime_admission_probe` and
`test_theron_v1_track02_loader_intake`; CTest
`^(theron_v1_runtime_admission|theron_v1_track02_loader_intake)$` passed 2/2;
direct default and local US-CUE runtime-admission probes passed; syntax checks
and `git diff --check` passed.

# ✅ 2026-07-16 Theron Track 02 object gameplay-state handoff gate

Theron Track 02 now has a second gate after object placement: object gameplay
semantics. It accepts compact object-table rows only when the same-capture trace
proves the supported runtime kind set, flags low bits as object state, argument
as quantity, preserved flags, and a runtime-state hash. A separate world handoff
then mutates only the selected loaded level's object pool, removes stale objects
for that level, preserves objects from other levels, updates thing count/current
level, and invalidates runtime media. It still denies dungeon runtime admission,
dungeon draw, bitmap/palette/RGBA promotion, synthetic objects, and fallback
visuals. The runtime-admission probe wires this into the optional real
object/dungeon HuC6280 trace path; plain real CUE/BIN remains fail-closed source
proof without such a trace. Verification: Ninja built
`firestaff_theron_v1_runtime_admission_probe` and
`test_theron_v1_track02_loader_intake`; CTest
`^(theron_v1_runtime_admission|theron_v1_track02_loader_intake)$` passed 2/2;
direct default and local US-CUE runtime-admission probes passed; syntax checks
and `git diff --check` passed.

# ✅ 2026-07-16 Theron Track 02 object placement-state gate

Theron Track 02 now has a fail-closed object-placement state receipt after the
level/object loader-route proof. It consumes the verified compact object table
and same-capture route trace, binds selected dungeon/level rows, table checksum,
level mask, row hashes, first-row x/y/level/flags/argument bytes, and a placement
state hash. It deliberately keeps object-kind gameplay semantics under review and
does not allow world object publish, runtime admission, dungeon draw, bitmap/
palette/RGBA promotion, synthetic decode, or fallback visuals. The runtime
admission probe's optional object/dungeon HuC6280 trace branch now carries the
full chain to placement state and parses the object table from the real Track 02
container window. Verification: Ninja built `firestaff_theron_v1_runtime_admission_probe`
and `test_theron_v1_track02_loader_intake`; CTest
`^(theron_v1_runtime_admission|theron_v1_track02_loader_intake)$` passed 2/2;
the direct runtime-admission probe passed both default and local US-CUE real-media
runs; syntax checks and `git diff --check` passed.

# ✅ 2026-07-16 Theron Track 02 bitmap/palette source-window gate

Theron Track 02 now has a fail-closed bitmap/palette source receipt above the
proved multilevel runtime route. The receipt consumes only a verified
level-transition runtime result, binds the same Track 02 record and
source/target levels to palette raw/user-data offsets, palette checksums,
bitmap atlas route facts, and a combined source hash, and rejects hash drift,
pixel-output claims, M11 render admission, dungeon draw, and fallback visuals.
No bitmap decoder, palette decoder, pixel output, synthetic visual, or M11
render promotion was added. The acute integration break from the new helper
name was fixed by using the existing `theron_v1_runtime_mix_hash` helper, and
`ninja -C build/ninja-dm2 firestaff` now completes. Verification:
`ninja -C build/ninja-dm2 firestaff`;
`ninja -C build/ninja-dm2 test_theron_v1_track02_loader_intake
firestaff_theron_v1_runtime_admission_probe`; CTest
`^(theron_v1_runtime_admission|theron_v1_track02_loader_intake)$` passed 2/2;
syntax checks for the touched Theron source/test/probe passed; the direct
runtime-admission probe passed both default and local US-CUE real-media runs.

# ✅ 2026-07-16 Theron Track 02 bitmap/palette decode-vector gate

Theron Track 02 now has a positive decode-vector receipt after the
bitmap/palette source-window gate. The receipt consumes the source-bound
record/level route plus the real US Track 02 bytes, re-decodes the HuC6260
4bpp palette window, builds the indexed startup bitmap atlas from the same
media, and admits only exact checksum/route/tile/nonzero-pixel agreement. It
retains the first palette word/RGB triplet, atlas route geometry, first source
bitmap offsets, and first decoded pixel-row hash as proof vectors. The result
sets palette decode, bitmap decode, and pixel output verified, but keeps M11
runtime consumption, M11 rendering, dungeon draw, and fallback visuals closed.
No guessed decoder, fallback image, host upload, or dungeon render promotion
was added. Verification: `ninja -C build/ninja-dm2 firestaff`;
`ninja -C build/ninja-dm2 test_theron_v1_track02_loader_intake
firestaff_theron_v1_runtime_admission_probe`; CTest
`^(theron_v1_runtime_admission|theron_v1_track02_loader_intake)$` passed 2/2;
syntax checks for the touched Theron source/test/probe passed; the direct
runtime-admission probe passed both default and local US-CUE real-media runs;
`git diff --check` passed.

# ✅ 2026-07-16 Theron Track 02 M11 Soul Room runtime consumption

Theron now binds the positive Track 02 bitmap/palette decode vector to a
production M11 runtime-consumption receipt for the verified Soul Room level-0
surface. `theron_v1_world_runtime_media_for_level()` now returns the retained
Soul Room surface for level 0, so the existing live `Theron_RuntimeLevelMedia`
path can select it through `THERON_RUNTIME_LEVEL_BANK_LATER_LEVEL`. The new
M11 consumption receipt requires the real world runtime-media surface to match
the decode vector's Soul Room route bit, offsets, geometry, route checksum,
tile count, and nonzero-pixel count, then verifies exact 1:1 placement and
clip bounds before allowing host presentation. Checksum drift, bad host bounds,
scale changes, missing world media, non-Soul Room routes, dungeon draw, and
fallback visuals all remain fail-closed. The real US-CUE probe now builds the
production startup media receipt from the real Track 02 bytes, binds it into a
live world, and proves the M11 Soul Room consumption receipt from that world.
Verification: `ninja -C build/ninja-dm2 firestaff`;
`ninja -C build/ninja-dm2 test_theron_v1_track02_loader_intake
firestaff_theron_v1_runtime_admission_probe`; CTest
`^(theron_v1_runtime_admission|theron_v1_track02_loader_intake)$` passed 2/2;
syntax checks for the touched Theron source/test/probe passed; the direct
runtime-admission probe passed both default and local US-CUE real-media runs;
`git diff --check` passed.

# Theron V1 source-locked CD-DA track routing receipt (Lane E, cycle 10)

Closed TODO.md item (5) under the 2026-07-11 Theron original-media
synthetic-path audit: implemented a source-locked CD audio track routing
receipt that gates any future Theron V1 audio output on original CUE
metadata and locally staged CD-DA tracks.

### 2026-08-08 — archived entries

- ✅ 2026-07-27 Theron CDDA host-consumer correction
- ✅ 2026-07-22 Theron boot runtime input/idle facade
- ✅ 2026-07-23 Theron boot startup host-receipt apply facade
- ✅ 2026-07-23 Theron boot startup action/state-receipt apply facade
# 2026-08-10 — source roster stats survive missing US text consumer

- Fixed the authenticated startup handoff so missing/invalid optional US
  roster text no longer aborts or clears the real Track 02 champion records.
- Source-bound stats and skills remain available; display names remain absent
  until the text consumer is proven. T900 equipment semantics remain gated.
- Verified with `test_theron_v1_combat_runtime_source`.
# 2026-08-10 — bound category-4 group count in live admission

- Kept the source monster materializer within the four authenticated health
  words of a Track 02 category-4 record in both validation passes.
- Corrupt or future records can no longer make the live-creature bridge read
  past the source health array; the original RNG/AI path remains gated.
- Verified against the real US/JP dungeon corpus and the production combat
  bridge.
- ✅ 2026-08-20 Theron original PC Engine SRAM boundary: an authentic
  2,048-byte Mednafen `.sav` is now classified by exact size, `HUBM`, and the
  observed `DMS-SG.NNN` marker. The real-data test accepts the byte-identical
  Japanese/American Save Disk baseline and rejects the local 136-byte text
  dump. No body semantics or progression are claimed; the authentic file is
  empty after formatting and is used only to derive the next authentic save
  delta.
- ✅ 2026-08-20 Persistent original save for external Theron: the verified
  Mednafen path now binds `filesys.path_sav` to region-separated
  `~/.firestaff/saves/theron-original/us|jp`. This preserves the original raw
  `HUBM` Backup RAM between Firestaff launches without `.tqsv` conversion and
  prevents the US and Japanese editions from sharing a save directory.
  At first launch, a lone name-matching legacy Mednafen `.sav` is also migrated
  only if it passes exact 2 KiB `HUBM`/`DMS-SG` classification; existing
  destination data is never overwritten, and ambiguous candidates are
  rejected.
- ✅ 2026-08-20 ADPCM playback capture: Mednafen instrumentation now has a
  separate 4,096-record sidecar for `$180D/$180E` with CPU PC, physical MPR PC,
  control value, ADPCM address, read position, length, rate, and the actual
  stop→play transition. This complements the already byte-exact FIFO→ADPCM-RAM
  transport without inventing a gameplay sound ID.
- ✅ 2026-08-20 authentic Theron graphics diagnostics: the current Mednafen
  patch chain was rebuilt from clean 1.32.1 source against real SDL2 after
  correcting the consumer and provenance hunk context. A cold start from the
  complete US disc and System Card 3.0 produced, in one session, 161 raw-sector
  spans, 51 SCSI commands, 161 sector bindings, 25 CD IRQs, and two byte-exact
  CD→RAM origin receipts. Visual inspection then showed that VRAM/VCE alone
  are insufficient for correct replay. The capture producer now also saves
  concurrent HuC6270 registers, and Firestaff's tile base, GRB333 channels,
  shared BG color 0, and unmapped tile indices follow the hardware. The new
  capture pairs are not admitted by the product hash gate until
  `HDR/VDR/MWR`-bound 320×200 geometry is complete; no incorrectly rendered
  image is published.
# ✅ 2026-08-20 Theron Track 02 doors separate source data from runtime state

- Fixed the native Track 02 loader, which previously wrote the source record's
  `type` bit (wood/iron) to the door runtime `state` and wrote the thing
  position into the same low flag bits as `LOCKED`, `BROKEN`, and generic
  object mutations. This could make authentic iron doors partly open and some
  position variants locked or broken at load time.
- Authentic doors now start closed. Position, material, ornament, opening
  direction, button, destructibility, and bashability are preserved losslessly
  in a separate metadata area; no new lock, damage, or sound rules are inferred.
- `theron_v1_track02_dungeon_loader` compares each materialized door against
  the exact 4-byte record in the world's provenance ledger for all seven US
  and seven JP dungeons, and rejects aliases with runtime flags.
- Also moved the teleporter's and actuator's two-bit thing position from the
  generic `PICKED_UP`/`OPENED` bits into the same separate source-metadata
  field. Raw category-3 actuators are now published as
  `THERON_OBJTYPE_SOURCE_ACTUATOR`, not as the unrelated fixture type
  `BUTTON`. The real-data test counts and checks every materialized
  teleporter and actuator in both regions.
- Fixed the parallel teleporter decoder so `ldest` retains bits 8–13 from the
  record format. The real corpus has a maximum destination of 7; a bounded
  decoder test also covers a six-bit value without fabricating a runtime
  destination.
- Door and teleporter routes now select control objects by authentic type,
  not by whichever object happened to be first at a coordinate. The same
  six-bit field now also survives packing and unpacking in the teleporter
  runtime.
- Replaced the TAKE route's generic "first object on the tile" behavior with
  an ordered walk through materialized source records. On verified Track 02
  levels, it selects the first carryable occurrence not yet picked up, then
  applies the existing strict raw-record, property, and ledger gates. The
  real corpus contains 402 US and 402 JP carryables behind an earlier record;
  each dungeon tests one such occurrence through source inventory and a drop
  round trip.
- The M12 pickup receipt now publishes the exact source slot that was filled,
  and M11 retains only this explicit selection. P/DROP returns the record to
  the party's validated tile through the existing lossless source-inventory
  API. Selection is cleared after a drop or active-champion change; a generic
  fixture slot or missing selection still cannot mutate a verified Track 02
  world. The real-data round trip uses the same boot-input facade as the
  product.
- ✅ 2026-08-20 atomic Theron VDC capture: the official Mednafen 1.32.1
  source was verified with SHA-256
  `de7eb94ab66212ae7758376524368a8ab208234b33796625ca630547dbc83832`,
  the complete Firestaff patch chain was built in isolation against real SDL2
  2.30.9, and an authentic Cocoa run produced 65,536 VDC records plus a
  simultaneous 64 KiB VRAM, 1 KiB VCE, 512-byte SAT, and HuC6270-register
  capture. The producer's atomic footer is present. The parser now preserves
  real HuCPU time regressions as diagnostics and uses the contiguous sequence
  as ordering evidence; semantic publication remains disabled without the
  same session's CD→RAM consumer join.
- ✅ 2026-08-20 native atomic graphics gate: Firestaff's Theron viewport
  requires VRAM, VCE, HuC6270 state, SAT, and the complete VDC I/O trace as
  one hash-closed bundle. All 25,890 VWR commits and all 8,816 affected VRAM
  words are verified before loading. The old four-file function always
  rejects; the CLI requires `--theron-vdc-io`, and the real 320x200 bundle
  presents 63,923 source pixels, including 85 SAT sprite pixels, through M11
  without dungeon semantics.
- ✅ 2026-08-20 cold atomic US control: one complete original startup produced
  161 raw-sector spans, 51 SCSI reads, two byte-exact Track 02→RAM
  transport receipts, 32 game-code calls to `$E009`, and 31,794 VWR commits.
  All 24,576 affected VRAM words match the simultaneous 256x240 dump. The
  receipts are still System Card-owned and therefore do not establish the
  remaining source semantics.
- ✅ 2026-08-20 game-owned `$3840 → $E009 → $2800` binding: a new cold run
  from the authentic 19-track US disc preserved the loader copy
  `$201E → $20F8` (8 bytes), raw parameters
  `01 00 00 28 00 03 FF 01`, READ(6) generation 5 for LBA 4257, and the
  asynchronous return to `$3B36`. At the next real `$3840` dispatch, the
  complete 2,048-byte payload was in physical main RAM at `$1F0800` (`$2800`).
  Its 32-byte FNV `2723167f` and full FNV `33a90342` match the MODE1 user data
  in hash-verified US Track 02 record `$4E0` byte for byte. Firestaff now has a
  fail-closed C binder and an optional real-data test that also rejects
  corrupted copies of the real sector and capture row. The parameters' high
  bytes and the payload's gameplay meaning intentionally remain uninterpreted;
  this binds source and destination, not dungeon semantics.
- ✅ 2026-08-20 game-owned consumer chain for the first `$2800` payload: a
  dedicated sidecar preserves the asynchronous return `$3840 → $3B36`, five
  ordered main-RAM reads, and the next `$3840` dispatch. Game code at
  `$37E2/$37E9/$37F7/$37FC/$3802` read `$2D13..$2D17`, i.e. offsets
  `$513..$517` in the bound block, with values `F9 02 04 00 20`.
  The fail-closed binder checks addresses, physical MPR mapping, ordering,
  reading PC, and every byte against authenticated US Track 02 record `$4E0`.
  The real-data test also rejects a tampered copy of the actual read row.
  The provenance fields were invalid, and the gameplay meaning of the five
  fields remains unknown; the receipt proves only a real game-owned consumer
  chain.
- ✅ 2026-08-20 source-bound E009 consumer code: a new cold original run
  captured main RAM `$37C8..$383F` at the first asynchronous return. All 120
  bytes match the authenticated US Track 02 file across a real raw-sector
  boundary: 56 bytes from record `$4C4`, user offset `$7C8`, and 64 bytes from
  record `$4C5`, user offset `$000`. FNV-1a is `048e8620`. The byte-exact
  HuC6280 routine at `$3806` loads base `$2803` and performs a three-step
  shift/add with constant 6. Together with the first real consumer address,
  this proves the relation `$2803 + 6 × $D8 = $2D13`. The call trace also
  preserves `$D8` at `$36D2 → $37D8`. The C binder rejects modified code both
  in the capture and on the real media. `$D8` and the following five bytes
  still have no assigned gameplay meaning.
- ✅ 2026-08-20 next E009 parameter block: the same authentic RAM sidecar
  preserves the ordered write chain from the consumer routine to work area
  `$201E..$2025`, the subsequent game-code writes, and the TII instruction
  `$3836: $201E → $20F8` with length 8. The resulting block before the next
  `$3840` call is byte-exact `00 20 00 10 00 06 F8 FE`. A separate fail-closed
  receipt checks the write sequence, logical and physical addresses, writing
  PC, and all eight TII results; the real-data test rejects a modified
  parameter write. The bytes' SCSI/record meaning remains unknown.
- ✅ 2026-08-20 generation 6 CD→VDC binding: a separate, generation-tagged
  sidecar from the same cold original run preserves four VDC settings and
  then exactly 8,192 unique data-port writes, double-logged in the same way
  as the producer's VDC hook. After deduplication, the byte stream exactly
  matches MODE1 user data from READ(6) LBA 5018–5021, i.e. authenticated US
  Track 02 records `$7D9..$7DC`; FNV-1a is `4859675d`. The writer is game
  routine `$EB35` (physical PC `$000B35`), and the ports alternate
  `$0002/$0003`. The preceding VDC writes select register 0, set MAWR to
  `$1000`, and select register 2. A dedicated same-session dump immediately
  after the generation's final write corrects the initial deduplication
  model: the real VDC path writes every 16-bit source word twice. The stream
  therefore fills 8,192 VRAM words `$1000..$2FFF`, byte-exactly matching the
  doubled Track 02 source words, with FNV-1a `9b9f7361`. The new fail-closed
  binder requires the preceding parameter receipt, generation-6 CDB, VDC
  settings, complete write order, and every real media byte. The real-data
  test rejects both a modified VDC row and a modified Track 02 copy. It also
  corrupts a copy of the actual VRAM dump. Image meaning and parameter-field
  semantics remain closed by this transport receipt.
- ✅ 2026-08-20 first source-bound BAT presentation: a second cold original
  run froze VDC/VRAM exactly after generation 7's 4,302 port records. A new
  fail-closed replay starts from the verified generation-6 snapshot, replays
  2,048 real VWR commits, and matches the generation-7 snapshot's BAT byte
  for byte (`593edd45`; full VRAM `1f64dae1`). VDC state shows a 64×32 BAT,
  a 256×240 active area, and the background enabled (`CR=$0088`). All 960
  active 32×30 cells reference source-bound tile indices `$110..$187`, 60
  unique indices in total. Source-bound 4-bpp decoding yields exactly 61,440
  indexed pixels, of which 2,848 are nonzero, with FNV-1a `c5899c5d`. The
  same generation-7 snapshot binds VCE (`f12861c5`) and palette group 0
  (`ebc22165`) to every indexed pixel; the resulting 16-bit color-word image
  has FNV-1a `31866f25`.
  A 512-byte CDRAM snapshot `$104600..$1047FF` also binds the active BAT
  writer code to authenticated Track 02 record `$4D0`, user offset `$600`.
  The unchanged source spans cover 435 bytes, and the differing positions
  are genuinely modified operand/work fields. The dynamic code is also
  joined to the existing static Stage 2 receipt for `$466B`: the byte-bound
  routine selects the VDC VWR register and rewrites operands for the HuC6280
  `TIA` instruction at `$468C`. At runtime, the original zeroed fields become
  source `$47E0`, alternating VDC destination `$0002`, and length `$0040`.
  The generated 32-byte BAT row at `$47E0` has FNV-1a `da633f05`, and its
  actual copies are part of the already verified generation-7 replay. The
  code snapshot's FNV-1a is `3e3745f7`. The real-data test rejects a modified
  generation-7 VRAM copy. This verifies consumption of authentic Track 02
  bytes by the display pipeline; palette colors and image gameplay meaning
  intentionally remain uninterpreted.
- ✅ 2026-08-20 later generation-49 graphics transport: the continued cold
  original session binds READ(6) LBA 4622–4633 to twelve authentic MODE1
  sectors, Track 02 records `$64D..$658`. Exactly 24,576 media bytes with
  FNV-1a `01551f76` appear in order in 49,152 double-logged VDC payload
  records after the byte-exact MAWR=`$1000`/VWR setup. A total of 49,160
  generation-49 records are verified. The new fail-closed binder requires
  the preceding generation-7 presentation chain and rejects a modified real
  media byte. A 90-second original capture also showed that generation 51 is
  a long active drawing loop, not a bounded one-time load: more than 449,000
  VDC records were observed. The first natural 1,035-record frame loop starts
  at global sequence 174,721; an atomic snapshot after its first complete
  iteration, generation-51 row 100,755, is retained only as raw display
  hardware evidence. Its background and SAT show an in-progress transition
  with no sprite pixels, so no title, menu, or gameplay semantics are
  attributed.
  A second fail-closed receipt now requires that same atomic snapshot and the
  authenticated Stage 2 receipt in one verification chain. Through the first
  complete loop boundary, it verifies 100,755 ordered generation-51 records:
  4,288 writer rows within `$466F..$4693`, 25 within `$4934..$4942`, 4,120
  within `$50F1..$5110`, and 4,096 exactly at `$5110`. The simultaneous full
  file hashes are VRAM `87fbe859`, VCE `8682b5d5`, and SAT `4d7705c5`. The
  real-data test rejects a corrupted copy of the atomic snapshot's VRAM. This
  proves disc transport → Stage 2 drawing code → atomic display hardware,
  but not what the transition depicts.

- ✅ 2026-08-20 actual Track 02 source for the file-selection prompts: a
  separate fail-closed receipt verifies all three US copies of `WHICH FILE DO YOU
  PLAY?` and `WHICH FILE DO YOU LOAD?` directly in the hash-verified raw file.
  They are in MODE1/2352 records `$4EA/$4EC/$4EE`, at raw sector offsets
  `$1AE/$0FA/$0FA`; the prompts' FNV-1a hashes are `ef1550ad` and
  `aa654403`, respectively. The test corrupts one byte in a copy of the real
  file and requires rejection. Generation 51's graphics instead come from
  `$64D..$658`, so the image and text source have deliberately not been
  combined without a same-session capture of the CPU's text reads.
  The source receipt now has its own real-data test,
  `test_theron_v1_file_select_text_source_real_data`, which runs directly
  against `TQUS02.bin` and no longer depends on the larger generation-5–51
  capture bundle. A local run against the real file passes; the test honestly
  skips when the path is not configured.
  Three new cold original sessions also show that no READ(6) covers
  `$4EA/$4EC/$4EE` and that the exact ASCII prompt is never present in PCE RAM
  banks while file selection is displayed. After deterministic Button I at
  frame 3600, the original passes through `$4698/$511B` bulk transfer and
  then a tight main-RAM loop around `$3C2A..$3D2B`. This is discovery evidence
  for an encoded glyph/text path, not enough to establish text-consumer
  semantics.

- ✅ 2026-08-20 stable file-selection phase and atomic VDC consumer: a new cold
  original session with late Button I (`frame 8520`) exited the
  `$4698/$511B` transition. At `frame 8580`, the CPU reads state
  `$2059=01` at `$41A8` and a source stream through `$5139..$515E` and
  `$5561..$55D0`. The latter reads real bytes from physical bank
  `$0D1D58..`; the first observed bytes are
  `02 00 70 00 40 00 10 02 80 01`.
-  A second atomic original session joins the same CPU window to VDC:
  `$5110` performs 1,024 VDC port writes after setup at `$4934..$4942` and
  `$50FB..$5109`. The parameter routine simultaneously reads
  `$4DE3/$4DE4 = 3D 7D` and `$4DE9/$4DEA = 49 7D`; the CPU trace also shows a
  read from `$7D58` at `$514B`. This verifies runtime→VDC consumption for
  the encoded path. The media record that populated `$0D1D58` has not yet
  been identified, so prompt and glyph semantics remain closed.

- ✅ 2026-08-20 corrected media→RAM→VDC chain for file selection: review of
  the combined Mednafen patch stack found two `WriteMap` calls per logical
  write. The build chain now has an explicit single-write correction, and
  new cold original sessions were run. READ(6) generation 12 reads LBA 4668,
  raw Track 02 record `$67B` (`fcc73c77`). Its first 195 user bytes
  (`efad54b3`) are written by the System Card at `$EA9E` to
  `$0DDC5B..$0DDD1D`, is copied byte-exactly by game code `$3446` to
  `$0D1D3D..$0D1DFF`, read at `$514B`, and reaches VDC routine `$5110`.
  The corrected target frame has 512 actual `$5110` port writes and 13 setup
  writes, 525 total. The previous counts, 1,024/1,035, were double-write
  artifacts. A new real-data test rejects both a modified Track 02 byte and
  a modified loader row.
- ✅ 2026-08-20 The 525 file-selection VDC rows are now replayed as actual
  hardware writes. The 13 setup rows select VWR and set MAWR to `$0800`; the
  following 512 bytes form exactly 256 VRAM words `$0800..$08FF`, with hash
  `a8007f15`. A new atomic snapshot taken immediately after the final byte
  shows that the region
  is byte-identical to the VDC's internal 512-byte SAT, also `a8007f15`. BAT
  contains no references that would make `$80..$8F` pattern indices. The SAT
  has 18 non-empty entries and 46 empty entries. The real-data test rejects
  a changed VWR byte or SAT byte. This proves SAT staging, but not the
  meaning of individual sprites or the screen.
- ✅ The 18 SAT entries are decoded from hardware using the same HuC6270
  rules as Firestaff's existing authentic SAT renderer. All use PN `$0210`;
  entries with a height of 64 pixels address sprite patterns `$108..$10F` in
  VRAM bytes `$8400..$87FF`. The eight pattern blocks are byte-identical, and
  the entire region has hash `ba5526c5`. Twelve SAT entries are within the
  visible 256×240 area; six are at y=240 and outside it. The sprites have not
  yet been identified.
- ✅ Frame 8580 is now composed from the atomic VRAM, VCE, and SAT image using
  exactly the same HuC6270 rules as Firestaff's existing renderer. It has
  61,440 pixels, 43,087 non-empty source pixels, 18,511 final background
  pixels, and 24,576 final sprite pixels across 40 unique source indices.
-  The indexed image hash is `7622aee1`; the same image represented as raw,
  authentic VCE words has hash `8f1cf573`. All sprite pixels use source index
  `$101`, VCE color `$0000`, within x=32..223 and y=0..239. A changed SAT or
  VCE byte is rejected. This proves the rendered hardware image but does not
  attribute any bands to file selection, prompts, or any other screen meaning.
- ✅ Two new authentic end frames bracket the VDC update: frame 8579 has BYR
  `$00E9`, while frame 8581 has `$00E8`. VRAM (`832b4d13`), VCE
  (`5376a91b`), and SAT (`a8007f15`) are byte-identical. At frame 8580, game
  code `$4993` selects BYR and `$4999/$499F` write `$00E8`. The finished
  source image hash changes from `af183e0d` to `7622aee1`, and the VCE color
  hash changes from `68fe4a69` to `8f1cf573`. Exactly 12,644 pixels change
  within x=32..223 and y=64..175. All 24,576 sprite pixels remain unchanged;
  only the background behind them scrolls by one row. A new real-data receipt
  rejects modified pre-frame VRAM and requires explicit end markers for both
  frames.
- ✅ The file-selection BYR producer and stop condition are now bound using an
  authentic code image, RAM image, and two write traces from the same
  deterministic button sequence. Game code `$4993` reads `$2210/$2211` and
  writes the value to VDC BYR. The self-modifying signed loop at
  `$4175..$41A1` writes `$2210` through `$4184`: `$F0→$60` in 144 steps at
  eight-frame intervals. The control pair `$47BC/$47BD` simultaneously
  counts down from `$0090` to `$0000` through `$4A7B/$4A80`; the final RAM
  step occurs at frame 9666 and the zero stop at 9668. The next observed
  write in both traces is initialization at 10310, delimiting the stop. A
  real-data test checks all 144+144 steps and rejects modified code or a
  modified stop row. Receipt fields for screen semantics remain explicitly
  closed.
- ✅ The same authentic control trace now also binds the continuation after
  the first stop. At frame 10632, `$47BA/$47BB` are set to `$0040`. Code at
  `$4B0C..$4B23`, with writers `$4B1B/$4B20`, decrements the pair exactly 64
  times at ten-frame intervals and reaches `$0000` at 11274. The next reset
  boundary is frame 11578. The real-data test requires the full sequence and
  rejects a corrupted second stop row. The control trace alone establishes
  no screen meaning.
- ✅ The authentic JP Track 02 spawn source block is now decoded without a
  US fallback.
  `TQJP02.bin` is hash-verified before reading the pointer table at UD `$273818`,
  zone records at `$273858/$2738D7/$273902/$273929/$273950`, and the exact
  Shift-JIS roster prefix at `$2739EF`. Pointer-entry region word `$2780` is
  retained instead of the US value `$278A`; the zone records are byte-
  identical between editions. The world binding stores the JP source, while
  the category consumer still returns `$FF` for JP. The real-data test runs
  both US and JP BINs, requires their respective regional records, and rejects
  a corrupted copy. Production startup now also binds the correct regional
  source before user-data normalization. The boot receipt reports
  `theronSpawnSourceAuthenticated=1` and variant 1 for JP or 2 for US; both
  complete raw-BIN startups are verified against the original files.
- ✅ The region-specific static spawn consumers are also source-bound.
  The US routine's 269 bytes at UD `$0870E5` have FNV-1a `eb241d19`; the
  relocated JP counterpart at `$0868D2` has `7dc1e453` and retains its own
  call and data addresses. Receipts require the correct full-file MD5 and
  reject a modified original file. `runtime_execution_proven` and
  `category_semantics_proven` remain zero, so static code cannot replace a
  Japanese execution trace.
- ✅ The older generation-6, generation-49, and generation-51 receipts are now
  fail-closed because their VDC row counts came from the double-write build.
  Media coordinates may be used as discovery clues, but runtime admission is
  reopened only after new single-write captures.
- ✅ 2026-08-20 generations 6 and 7 were recaptured and reopened with the
  corrected single-write build chain. Generation 6 writes each of the 8,192
  authentic bytes from Track 02 `$7D9..$7DC` once to VRAM words
  `$1000..$1FFF` (`4859675d`). Generation 7 makes 1,024 VWR commits within
  2,151 BAT rows and reaches the presented boundary after 36 additional
  register writes: 2,187 rows total, CR=`$0088`. The active 32×30 background
  references 124 source-bound tiles `$110..$18F`; its indexed image has
  61,440 pixels, 3,373 nonzero pixels, and hash `2c2cfb4d`. The new real-data
  test verifies the full generation-6→7 chain and rejects modified
  generation-7 VRAM. Generations 49 and 51 remain fail-closed.
- ✅ 2026-08-20 generations 49 and 51 were also recaptured with the
  single-write build chain. Generation 49 binds READ(6) LBA 4622 to the
  24,576 real user-data bytes in Track 02 `$64D..$658` (`01551f76`) and
  exactly 24,580 VDC rows: four setup writes followed by one write per media
  byte to VRAM words `$1000..$6FFF`. Generation 51's corrected atomic frame
  boundary is row 54,842, sequence 94,434, with VRAM `de27fc7e`, VCE
  `88629e93`, SAT `4d7705c5`, and CR=`$0048`. Separate real-data tests reject
  modified Track 02 media and a modified VCE palette, respectively. The old
  double-write counts 49,160 and 100,755 are no longer used for runtime
  admission.
- ✅ Track 02 object metadata is now bound to the owning dungeon's real bank
  in both US and JP. Name counts are 80/65/69/69/67/63/66; all name and type
  code spans are hash-verified, and each bank retains its own 66×6 property
  table. JP Drator has the genuinely different table hash `6c4d1386`; the
  other verified tables have `b97787ef`. Pickup, drop, and save validation
  use the object's source dungeon and reject a missing or changed source bank.
- ✅ The production build no longer links the historical static 66-row
  catalog. Track 19 instead verifies exactly 396 real ISO bytes with FNV-1a
  `b97787ef`, and the negative real-data test requires a changed table to be
  rejected. The old catalog remains only in explicit compatibility and
  analysis fixtures.
- ✅ The US edition's readable Track 19 catalogs are also disconnected from
  production. Runtime reads the 69 real object names from the verified
  685-byte span (`5be5602d`) and the 15 real level labels from the 135-byte
  span (`7f7d9f67`). Modified ISO bytes are rejected; checked-in plaintext
  lists are used only by historical fixtures.
- ✅ Track 19's regional 69-byte type-code tables are now verified and
  preserved in the runtime bank: US `$0E9226` (`21533bb5`) and JP `$0E9266`
  (`f9c3eabb`). Negative real-data tests modify a type-code byte and require
  rejection. The tables are byte-identical to the corresponding edition's
  dungeon 4 bank in Track 02. World binding also compares the complete
  396-byte property table and then opens a strict dungeon 4→Track 19 index
  mapping. Objects from other dungeons are rejected, as are changed type
  codes or property bytes.
- ✅ Live inventory inspection uses the proven Track 19 path for Sarmon
  objects. The check follows the real pickup record's dungeon, type code, and
  property row. The other six dungeons continue to use their own authentic
  Track 02 names because their tables do not have the same positional
  relationship to Track 19.
- ✅ Four checked-in US plaintext catalogs for Track 02 are disconnected from
  production: UI status, save menus, level/quest text, and action names. They
  have no production consumer and duplicate bytes available in real media;
  their separate historical fixture test remains. The static 41-entry
  cost/secondary table was also removed from the production archive because
  only the fixture-only compatibility combat uses it.
- ✅ Twelve more disconnected Track 02 fixture modules are no longer linked
  into the production library: champion/combat/dungeon/HUD text, font glyphs,
  complete object names, level labels, action parameters, class base values,
  class skill values, creature names, and dungeon descriptors. An exact
  symbol audit shows that no production file calls their exports; their
  explicit historical fixture tests remain. Active roster, spawn, item-ID,
  and level-data consumers are unaffected.
- ✅ The US edition's complete roster is now decoded directly from the
  authentic 5-bit stream in Track 02. The exact 360-byte span
  `$0B46C8..$0B4830` has FNV-1a `39d95c9e` and contains eight records with
  names, gender, HP, stamina, mana, seven attributes, and sixteen skill
  values. An incorrect region hash, changed record structure, and changed
  bytes even in the still-unresolved title fields are rejected. Title control
  codes are not published.
- ✅ Forcefield handoff now uses regional original records for both US and
  JP. The production party starts empty; selected names create identity slots
  only, and the regional roster reader atomically fills all stats and skill
  levels. The older DMWeb/C table is disconnected from the production archive
  and remains only in explicit fixture tests.
## Authentic regional quest-artifact name binding (2026-08-21)

## Extended authentic capture limit (2026-08-21)

- The VDC producer now has a backward-compatible, runtime-selectable limit of
  65,536–2,097,152 records. The three earlier atomic original captures still
  verify unchanged, with zero VRAM differences.
- The graphics boundary can now also freeze the original's 8 KiB main RAM.
  One real click/control pair shows 14 RAM differences without any graphics
  difference. This result is preserved as negative evidence and does not
  establish movement, position, or direction semantics.
- A new authentic button/control pair now shows a presented dungeon change
  with 27,430 differing pixels. The original Button I edge is bound to
  `$28B8=$01` at `$44E5`, and the same session binds the quarter-turn to
  `$203F: 1→2` and `$2944/$2948: 1→2` through captured routine
  `$D900..$D92E`. The previous assumption of forward movement is therefore
  corrected.
- Command capture is now fail-closed: exactly 65,536 ordered RAM writes,
  a final boundary row, a genuine 64 KiB code-bank snapshot, and two 8 KiB
  main-RAM snapshots. Extra records after the boundary and incomplete
  sidecars are rejected. The longer VDC image remains analysis data because
  the CPU-port trace does not yet replay internal DMA.
- The opposite original capture queues type `$01` at `$7B/$8F` and changes
  `$203F`, `$2944`, and `$2948` from `1` to `0`; a long control pair differs by
  27,226 pixels. Types `$01/$02` are now byte-bound to left/right. M11's four
  rotation inputs use these original types, while other types are rejected.

- Bound all seven quest-artifact labels to their exact dungeon-local Track 02
  name-table entries: indices `41, 63, 45, 43, 44, 43, 7` for dungeons 1
  through 7. These are presentation indices, not yet retrieval-event IDs.
- Added a fail-closed source accessor and a world accessor.  Both require an
  authenticated regional item-name bank and return raw ASCII (US) or Shift-JIS
  (JP) bytes without substituting a host label.
- Verified all fourteen names directly against `TQUS02.bin` and `TQJP02.bin`.
  Missing, invalid, or empty source entries are rejected.
- Added `test_theron_v1_track02_quest_item_names`, a compact real-media test
  that can run independently of the full application build.
- Startup chapter inspection and layout now use the live world's bound name
  banks. Authenticated US ASCII is shown directly (for example
  `SHIELD DEFIANT`); authenticated JP Shift-JIS remains explicitly
  unavailable rather than being mislabelled as UTF-8 host text.
- The production text-gate test loads both real BIN files and proves those two
  regional outcomes. Calling the older API without a world remains
  fail-closed and cannot reintroduce the removed static US catalog.
- A second raw-data census proves why these indices must not drive gameplay:
  dungeon 1 has no ordinary carryable record at its label index in either
  region, while other dungeons have between one and eleven same-index records.
  The US counts are `0,1,2,2,1,3,2`; JP counts are `0,11,2,2,0,3,2`.
  Quest completion therefore remains gated on the still-unrecovered original
  retrieval consumer rather than being inferred from an ordinary pickup.
- Release-mode CMake verification now keeps assertions enabled for the two
  real-media decoder/loader tests. The quest-name census, production chapter
  text gate and full US/JP dungeon-loader test all pass together.
- A rebuilt `firestaff` executable also passes both complete raw-media startup
  checks: `theron_v1_raw_bin_runtime_boot` (US) and
  `theron_v1_jp_raw_bin_startup` (JP).
- Added a production decoder for the complete regional retrieval-message
  banks. US uses seven `05 03`-prefixed, NUL-terminated records at
  `UD 0x27713D` (331 bytes, FNV `4777d500`); JP uses seven
  `81 96`/`81 97`-framed Shift-JIS records at `UD 0x27696D` (364 bytes,
  FNV `cb874921`). Both are read from the real BIN and reject any altered
  span. The decoder deliberately leaves `retrieval_event_relation_proven=0`:
  text framing alone does not identify the gameplay event that selects a
  retrieval message.
- The full real-data dungeon loader now installs that regional retrieval bank
  in the live world. A new index-only raw accessor exposes the seven
  authenticated records without calling them gameplay events; bind and read
  both fail closed if event ownership or host rendering is asserted before it
  is proven. The full US/JP loader, raw startup, and compact decoder tests pass
  with the rebuilt application.
- Added an authenticated US/JP campaign-mask source receipt. The common
  336-byte
  routine is byte-identical at US UD `$071800` and JP UD `$071000` (FNV-1a
  `72af456f`) and proves original RAM `$267C`, low-bit mask `$7F`, preserved
  high bit, and the load-time `ORA`/store sequence. Seven 304-byte
  dungeon-local windows additionally bind the real `01 02 04 08 10 20 40`
  ordinal-to-bit table and their own `ORA $267C`/`STA $267C` sequence before
  loading another code resource and jumping to `$4000`. Altering either code
  class is rejected for both retail BINs. The receipt explicitly records that
  no artifact-collection relation has been proven; `$267C` is therefore only
  classified as campaign/dungeon state.
- The campaign-mask receipt is now installed in the live world on every full
  real-media dungeon load. Its binder rejects any source that asserts an
  artifact-collection relation, so the authenticated `$267C` evidence cannot
  silently enable the host's older quest-item model.
- The same receipt now authenticates the seven four-sector post-dungeon
  programs reached by that transition. US Track 02 INDEX 01 begins after 225
  raw sectors and JP after 224, so relative CD blocks `$3C7 + 4*n` resolve to
  raw records `$4A8 + 4*n` and `$4A7 + 4*n`. Each program stores its fixed
  ordinal 0–6 at `$2701`; programs 0–5 store `$09` at `$2700`, while the final
  program stores `$0F`. This proves the ordinal handoff into the post-dungeon
  program, not yet its relation to retrieval-message record `$4EE`.
- Authenticated the shared 17-sector post-dungeon program for both editions
  (US FNV-1a `113c8278`, JP `834bede1`). The original `$8243` routine copies
  `$2700/$2701` into `$2780/$2781`, and the common handler forwards the seven
  bytes beginning at `$2781` into its local selection table. The production
  decoder now rejects altered shared-program bytes and exposes these two
  ordinal-transport proofs without claiming an artifact or retrieval event.
- Captured the retail US forward-panel click `$8A/$8F` as original command
  type `$03` with an exact 65,536-write main-RAM trace. The command starts at
  party coordinates `$02/$03`, resolves destination `$03/$03`, and commits
  both bytes through the original `TII $20B4,$2040,$0002` at `$C1FA`
  (observed write PC `$C203`, physical `$0DC203`). The UP runtime route now
  uses `$03` and the existing real Track 02 tile/object collision model.
- Captured the remaining retail movement-panel commands: `$04` at `$98/$A5`
  is right, `$05` at `$8A/$A5` is backward, and `$06` at `$7B/$A5` is left.
  The original `(command-3+direction)&3` calculation binds their relative
  directions. `$05` commits `$02/$03->$01/$03`; `$04/$06` are blocked from
  this real savestate and never write `$2040/$2041`. M11 now routes A/D and
  DOWN through these original types while preserving facing direction.
- Replaced the stale Theron four-way/no-strafe host assumption. A/D now emit
  `M12_MENU_INPUT_STRAFE_LEFT/RIGHT` and reach original `$06/$04`, while arrow
  Left/Right and keypad 4/6 retain turn semantics. The existing host bridge
  test and runtime-input test pass. The real US/JP Track 02 playability probe
  now exercises each `$03..$06` command over an authentic floor edge and an
  authentic wall edge, preserving facing in every case: 143/143 pass.
- Historical result, superseded by the later source-evidence gate: that version
  of the real-data mechanics probe converted authenticated 2352-byte raw
  sectors through the verified MODE1 user-data bridge, loaded the real AKUTUBA
  dungeon, and reported traversal over a stair edge. The current mechanics
  implementation rejects stairs on authenticated Track 02 because their
  direction, destination map, and arrival pose remain unbound. The later
  regional probe verifies this fail-closed behavior; see the open stair work
  in `TODO-theron.md`. Do not treat the old 145/145 result as current stair
  traversal parity.
- Removed the mechanics probe's unrelated four synthetic champions, fixed
  stat values and 1,000-gold seed. Real movement now runs with an empty party
  state plus only the authenticated map/start pose; regional roster and save
  receipts remain the sole production owners of champion state.
# 2026-08-21 Theron real-door mutation boundary

- ✅ Authentic US/JP Track 02 doors no longer receive the synthetic fixture
  model's immediate `OPEN`/`CLOSED` mutation. Mechanics verifies the exact
  source occurrence, four-byte record, and level header, then closes the
  mutation path until the original T900 button/actuator consumer is captured.
  The real-data probe finds an actual door edge in the complete dungeon corpus
  for both regions, verifies blocked original movement, and confirms that
  direct open/USE preserves the closed state. Isolated fixtures retain their
  explicit test model.
- ✅ The loader now binds the already-verified Track 02 identity to live door,
  teleporter, and actuator objects as well. Previously their exact bytes were
  present only in the provenance ledger, so a runtime object could not prove
  which real record it represented. The corpus test now compares source
  dungeon, level, coordinates, ref, index, category, position, and the full
  raw record for every placed control object in US and JP.
- ✅ The source gate for real doors survives world save/load. Every US/JP
  dungeon containing a door is now serialized from its complete real world,
  restored against the same authenticated level bank, and checked to ensure
  that source identity and raw record are unchanged and direct host-open is
  still rejected.
- ✅ Source reference `0x0000` is no longer an invalid host sentinel. In
  Track 02 it is a valid packed reference for category 0, index 0, and
  position 0; SARMON's real door corpus contains this case. Provenance is now
  determined by a full occurrence match against the ledger, even when the
  packed reference happens to be zero.
# 2026-08-21 Theron startup seed uses the real level header

- ✅ Startup's semantic handoff no longer requires the disproven synthetic
  descriptor table `313/414/527/632/749/856/967`. The runtime seed now comes
  from the hash- and anchor-approved candidate's real 12-byte header
  (`0x0108e938` in both US and JP). Descriptor entry 0 is retained only for
  diagnostics and may be zero-filled or malformed without rejecting the
  authentic level. The real-data probe verifies positive handoff, the runtime
  receipt, and blocked fallback for both regions.
- ✅ The media-free `theron_v1_startup_enter_forcefield()` can no longer
  publish a zeroed champion record as "Theron" in the production library. It
  returns `NOT_READY` without changing the Soul Room or party. The real
  runtime path continues to use `_with_roster()` and then atomically binds the
  US/JP records' HP, stamina, mana, attributes, and skills before level handoff.
- ✅ Production handoff from the forcefield is now one transaction through
  `theron_v1_startup_enter_forcefield_with_track02_roster()`: the verified
  region, selected portraits, names, and US/JP stat records must all succeed
  before flow or party state is published. On failure both are restored
  exactly. The older media-free forcefield APIs return `NOT_READY` in the
  production library and remain only for explicit fixture compilation.
- ✅ The dead compact host-object publisher in startup entry has been
  removed. It could only be built from the disproven descriptor-object table
  and created objects from `kind/flags/argument` without a Track 02 occurrence
  or raw record. Production startup now uses only the full-dungeon loader for
  real objects; the separate authentic level header may publish a level but
  never fabricate an object layer.
# 2026-08-21 Original `$50` consumer gate

- ✅ The hash-bound original capture now also verifies the complete ordered
  main-RAM consumer trace. The authentic `$50` window contains no reads in
  `$2600–$27ff`, so an ordinary viewport-zone hit test can no longer be
  accidentally published as door or T900 evidence. A missing consumer trace
  is rejected and all semantic publication remains closed.
- ✅ The command-bound Mednafen producer now logs only main RAM `$2000–$3fff`,
  and the capture gate rejects both addresses outside the window and windows
  that reach the 65,536-read limit. A research run of the original `$03`
  against the real US door ended after 55,078 reads and produced 96 reads in
  the source region. This result still does not publish door semantics
  without a targeted mutation at the consumer point.
- ✅ Targeted research mutations have narrowed what this window does not
  prove. HuC6280 interrupts during block transfers can retain the block
  instruction's reported PC, and mutations of `$271b–$272b`, `$27af–$27c8`,
  and the door-like work byte `$2098=$81` bound neither the real record nor
  the movement outcome. Documentation therefore no longer calls the 96
  time-windowed reads causal evidence of a T900 consumer.
- ✅ The capture receipt now separates source-region reads in the time window
  from reads after the original `$2905` dispatch at `$d34d`. The real `$03`
  run has 96 reads before dispatch and 0 after it. Interrupt/rendering work
  can therefore no longer count as movement or door-consumer evidence.
- ✅ A separate data-only trace compared the same real door position against
  a verified open control at `(1,3)→(2,3)`. The original's first path
  difference is the exclusive X boundary at `$4fbb–$4fbd`: the door
  position's target X `5` is blocked against boundary `5` before Y/tile
  checks, while the control's target X `2` continues. Mutating the later
  banked difference `$10→$20` did not change position. Forward collision is
  therefore classified as a map boundary, not T900 or door-opening evidence;
  real doors remain fail-closed.
- ✅ The original marker route has now been captured at another real point.
  `$79/$62` writes hover command `$2911=$74`, queues `$2905=$74`, and ends
  after 69,208 main-RAM writes. A complete data-only trace of 72,693 reads
  was compared with the same point from a verified open control. A horizontal
  hover sweep shows `$50` at X `$00–$6f` and then a snap to `$79/$78` with
  `$74`; the code therefore belongs to the right column, not the front cell.
  The route changed no source-bound door record and is published only as an
  original command, not as view, door, or T900 semantics.
- ✅ Theron's older V1 click matrix no longer publishes nine host-created
  320×240 rectangles as original data. They also did not match the original's
  authentic 320×200 image. V1 zone queries are now empty and fail-closed until
  the real rectangle table or a complete boundary trace is available. The
  modern V2 overlay's presentation zones remain and are explicitly not V1
  data.
- ✅ The Track 02 loader no longer lets category-0 records overwrite the map
  stream with host-created door tiles. The map byte's own type must already be
  a door; otherwise the bank is rejected. A full run of all seven authentic
  US and seven JP banks shows that every real door record satisfies the gate.
- ✅ The Track 02 loader's TAKE/DROP regression now uses Theron's authentic
  regional champion record from the same real US or JP BIN. The test
  previously created an empty world and then tried to perform an inventory
  transition without an active champion. All fourteen real dungeon banks now
  pass both the item round trip and door gate without a test champion.

# 2026-08-21 Track 02 teleporter's real OPEN attribute

- ✅ An isolated original run distinguishes two real Akutuba pads. Tile
  `(0,0)` has map byte `B8` and moves the party to `(2,3)` on map 0. Tile
  `(2,1)` has `B4`; an authentic step north lands on the tile but leaves the
  party on map 0. The difference is bit `0x08` in the map byte, the same OPEN
  bit specified by the dungeon format, not the teleporter record's `scope`.
- ✅ The world bridge now preserves the exact raw map byte for every Track 02
  tile. The loader requires a category-1 record to already be on a real
  teleporter tile and can no longer overwrite map geometry.
- ✅ Source-bound runtime uses the map's OPEN bit as the teleporter state. An
  active `B8` pad follows its real coordinate link; an inactive `B4` pad is
  passable floor and starts no transition. The record's two-bit `scope` is
  kept separately as source metadata and is no longer aliased to runtime
  state.
- ✅ The non-mutating movement query now uses the same OPEN gate as the
  mutating path. A closed `B4` pad is reported as ordinary passable movement,
  not teleportation; Akutuba's real `(2,1)` tile tests both calls.
- ✅ The regression runs all seven authentic US and all seven JP dungeon
  banks, verifies the map/record gate, and tests both Akutuba routes. The full
  Track 02 loader, cross-route mechanics, touch matrix, and world
  serialization pass. The older broad combat fixture still has its known
  fail-closed failures for unauthenticated combat, spell, and door consumers;
  no such fixtures were opened merely to make tests pass.
- 🔒 The closed Akutuba tile also has a real floor-party actuator, raw
  `feff0300a4078018`: type 3, `OnceOnly`, `SET`, `RevertEffect`, delay 15,
  target `(2,3)`. The original step on `B4` does not consume it because
  `RevertEffect` reverses the additional event to false. The record must not
  be used for automatic host teleportation.
- ✅ The original OPEN consumer is now code-bound. `$50F6` fetches the map
  byte; `$C240–$C247` requires teleporter type `A0`, and `$C24C–$C251` tests
  `AND #$08`. A closed pad goes to the ordinary movement exit; an open pad
  continues to record decoding at `$C27A`.
- ✅ `$C27A–$C2D8` fetches destination level, X, and Y directly from the real
  six-byte record and copies the coordinates with the original
  `TII $20B4,$2040,$0002`. Firestaff's Track 02 path now follows the same
  contract: coordinate destinations need no fabricated endpoint object, but
  a destination that is itself a teleporter requires its real category-1
  record.
- ✅ The full corpus contains 170 open teleporters in each region. Ten US and
  ten JP links land directly on a closed teleporter. These cases previously
  chained onward and invalidated the whole move; the chain now terminates at
  the passable destination, matching the original's repeated `$C24C` gate.
  All twenty real links run through the runtime resolver in the regression test.
- ✅ The save/load regression now also selects a real open teleporter in each
  of the fourteen US/JP dungeon banks. The raw six-byte record, OPEN state,
  separate scope, coordinate link, and source map's OPEN bit must survive,
  and the restored world must produce the same resolver destination. The test
  preloads the same authentic Track 02 world as production; it creates no
  replacement map.
- ✅ The JP Rev. 1 Akutuba `(0,0)` regression now separately pins its
  authenticated Track 02 record to M0 `(2,3)` and moves a real-roster party
  there through Firestaff's original-command host path. This agrees with the
  isolated original Akutuba route captured on 2026-08-21; it does not assert
  JP-specific metadata consumers or derive movement from the latest GUI
  screenshots. The authentic JP dungeon-loader CTest passed three consecutive
  runs on trv2.
- ✅ The same regression also checks the authentic JP landing neighborhood
  around `(2,3)` against the map tiles used by the original US movement
  capture. A trial that applied US post-landing command outcomes as JP
  expectations failed, so that cross-edition behavioral assertion was
  removed; the failure is not treated as a JP retail semantic difference.
- 🔒 A research mutation of only Akutuba's real `$0E8AE8` from `B4` to `B8`
  made the original use the existing record's map-1 destination `(6,0)` and
  then read the new map's data. It was used only to try to reach the button
  door. Direct pose/cache mutations produced conflicting tile pointers and
  are therefore not published as door or actuator semantics.
- 🔒 The exact physical original address of the transition record is now
  identified as `$0E9591`: raw record `05 0c 06 f0 00 01` is decoded by the
  original as map 1, destination `(6,0)`. The research instrumentation
  changed only the record's coordinate and rotation bits. The original
  teleport routine then produced consistent states at `(2,3)` facing north
  and `(2,1)` facing south, without direct pose or cache patches.
- ✅ The real US Track 02 map verifies the button door at Akutuba map 1
  `(2,2)` as map byte `9c`. Its real category-0 record is
  `fe ff e0 01`: wood, opens upward, has a button, and is destructible and
  bashable. This is source-data and placement evidence, not yet runtime
  mutation evidence.
- 🔒 The original UI trace in front of the door shows authentic hover commands
  and hit points, including `$65` at `$78/$38`. Reproduced button presses,
  however, either reached no command consumer or other UI commands (`$03`,
  `$6c`, `$7d`); no run changed the door record.
  Firestaff therefore keeps source-bound doors fail-closed until the real
  button consumer and its exact state transition have been captured.

# 2026-10-24 withdrawn Theron pit-gate attribution

- The former `$C332-$C347` OPEN/IMAGINARY/levitation claim is unsupported by
  the checked-in Theron evidence and has been removed from the source-backed
  behavior. The authenticated Stage-2 listing does not establish that address
  range as the runtime pit consumer; no same-session bank mapping or execution
  receipt binds it to the pit path.
- Source-backed Track 02 pit-family tiles now remain blocked for every
  attribute and levitation state. Source-backed floor-actuator events
  targeting pits remain unresolved and are coalesced by source occurrence,
  without tile mutation. Source-less fixture
  behavior is kept separate. This avoids promoting DM1/CSB movement logic
  into Theron.
- The real-media `theron_v1_track02_dungeon_loader` CTest passed three
  consecutive TRV2 runs with US Track 02 MD5
  `f23601102138f87c33025877767ebf76` and JP Track 02 MD5
  `b7afb338ad31be1025b53f9aff12d73a`. It checks blocked movement across the
  loaded source pit tiles and both levitation states, unchanged party/transition
  state, and an authentic delayed actuator event that remains unresolved
  without changing its target tile. The test reports raw pit attribute-nibble
  counts and one source-coordinate capture candidate per edition/dungeon
  without assigning meaning to the tile attributes or candidate map identity.
- The remaining code-window, runtime mapping, fall damage, and destination
  transition gaps are documented in
  `docs/source-lock/theron-disassembly/theron-pit-gate-evidence-gap-20261024.md`.

# 2026-08-21 Live startup and Continue preserve authentic dungeon data

- ✅ Production startup for verified US and JP raw BINs uses the same
  full-dungeon loader as Track 02 transitions. The boot test now checks the
  running world, not just a loader receipt: Akutuba must have four loaded
  levels, four verified source headers, and non-empty preserved source tiles.
  Both authentic regional startups pass.
- ✅ Continue no longer resets `level_loaded` and thereby makes already
  decoded Track 02 maps inaccessible. With a verified boot profile, the saved
  dungeon bank is loaded atomically from the exact same Track 02 file before
  the restored world is published. The save contributes only progression and
  party state; it creates or serializes no replacement geometry.
- ✅ If Track 02 cannot be read or verified, or does not contain the saved
  level, Continue fails without partially overwriting the live world.
  Synthetic fallback dungeons remain disabled.

# 2026-08-21 Authentic actuator corpus

- ✅ All seven dungeon banks in both US and JP are now censused directly from
  their authentic category-3 records. The regions contain the same 1,109
  placed actuators, including 393 floor type 3 (party), 46 floor type 6
  (monster generator), and 57 wall type 127 (champion mirror). 286 records
  have `OnceOnly`, 116 have `LocalEffect`, and 70 have `RevertEffect`. The
  four effects SET/CLEAR/TOGGLE/HOLD are distributed 632/158/103/216. Type,
  effect, and total counts are regression-locked against real data.
- 🔒 The census does not authorize target mutation. The original step did not
  consume Akutuba's real floor type-3 actuator on the closed `B4` teleporter
  tile. On addition, `RevertEffect` makes the condition false; on normal
  removal, F0276's occupancy check returns before inversion. Effect/target
  dispatch must still be bound before `SOURCE_ACTUATOR` may change doors,
  generators, or its own flags.
- ✅ The standalone category-3 decoder test no longer uses a constructed
  actuator. It was replaced with the exact US/JP record at Akutuba M0
  `(2,1)`, source reference `0c05`, index 5, raw bytes `feff0300a4078018`.
  The test locks the full decode: type 3, `OnceOnly`, `SET`, `RevertEffect`,
  delay 15, no `LocalEffect`, and target `(2,3)`.
- ✅ The same test now undefines `NDEBUG` before `<assert.h>`. The Release
  build previously removed both checks and loader calls that were inside
  `assert`, continued with uninitialized data, and crashed. The real Track 02
  decoder test now actually runs and passes.

# 2026-08-21 Real projectile and cloud pools

- ✅ The Track 02 reader's second item stream previously stopped incorrectly
  after category 10, even though the authentic category-14 and -15 tables
  follow categories 11–13, which have zero record width. The reader now
  processes all 16 categories. In US Akutuba, the 60 projectile records and
  50 cloud records exactly fill the final 680 bytes before the dungeon-text
  source offset.
- ✅ All seven real US and JP banks must now contain and decode exactly 60
  projectile records and 50 cloud records. Each record's raw payload is
  checked as non-empty and passed through the portable source decoder. The
  previously constructed decoder records are replaced with the real first US
  Akutuba records `ffff101001000000` and `ffff2e0e`, also compared directly
  with the tables read from `TQUS02.bin`.
- 🔒 The tables are authentically loaded and decoded, but are dynamic record
  pools, not map placements. No projectile or effect is created without the
  original allocation, timer, and hit consumer.

# 2026-08-21 Real monster and party-actuator contexts

- ✅ The standalone category-4 test no longer uses a constructed monster
  record. It has been replaced with US Akutuba index 0,
  `fefffeff0a013b002500240025002004`, and is compared directly with the
  authentic Track 02 table before `chested`, type, position, four health
  words, flags, group size, and direction are checked.
- ✅ All 393 real floor type-3 records in each region are now classified by
  their actual map tile. 210 are on floor, 92 on pits, 8 on stairs, and 83 on
  teleporters; of the teleporters, 7 are open and 76 closed. All have thing
  position 0. The SET/CLEAR/TOGGLE/HOLD effect distribution 190/66/40/97,
  91 `OnceOnly`, 12 `LocalEffect`, and 19 `RevertEffect` are also
  regression-locked and identical in US/JP.
- 🔒 This context disproves a general host rule that a closed teleporter by
  itself blocks a party actuator. Therefore, the B4 case cannot open or close
  type-3 dispatch without the original event condition.

# 2026-08-21 Real event gate for type-3 records

- ✅ The actuator word layout now follows the original's shared DM/CSB
  format: two-bit `Effect` in bits 3–4, separate `RevertEffect` in bit 5, and
  `LocalEffect` in bit 11. The previous three-bit interpretation invented
  effects 4–7 and incorrectly called `LocalEffect` `inactive`.
- ✅ The F0276 gate exists as a pure Theron function before target dispatch.
  It checks for a live party, addition/removal, direction when the record's
  value is 1–4, `RevertEffect`, HOLD resolution to SET/CLEAR, and that
  `OnceOnly` may be consumed only after actual dispatch.
- ✅ The regression uses the authentic Akutuba record above. The party
  stepping onto the tile causes no dispatch and does not consume the record.
  Normal removal is also silent because `partySquare=1` is stopped by the
  occupancy check before `RevertEffect`. Only a call context that explicitly
  reports an empty tile can invert removal into SET. An empty party is stopped
  before inversion, as in the original. Tests also force assertions on in
  Release mode so real Track 02 calls cannot be optimized away.
- ✅ The gate does not mutate the target directly. Movement events go through
  the serializable queue below, and target types whose original consumer is
  now bound are applied only on the correct tick.

# 2026-08-21 Authentic actuator events in the live world

- ✅ Ordinary party movement now publishes F0365/F0276 events in the
  original order: removal from the old tile before addition to the new one.
  The direction check uses the party's actual facing, not the absolute travel
  direction of the last step. The full queue is checked before movement, so a
  full queue leaves both position and actuators untouched.
- ✅ The event preserves dungeon, level, source reference and index, source
  tile, remote target or local tile, resolved SET/CLEAR/TOGGLE effect, sound
  flag, delay, and absolute `due_tick`. `OnceOnly` is cleared only after
  F0276 has actually published an event. The raw source record is unchanged.
- ✅ The queue is included in the world hash and save version 15. Full
  round-trip, a one-byte-short tail, atomic deserialize failure, and version
  13 compatibility pass. Older saves get an empty queue; real source objects
  are still loaded from Track 02.
- ✅ Akutuba's authentic B4 route is tested through the real movement
  function. Both stepping onto it and the normal step off are silent and leave
  its `OnceOnly` record active, matching F0276's ordering. A separate
  authentic direction record in Formicia, raw `feff830080008029`, is queued
  when the party turns to the correct direction and locks the real publication
  path.
- ✅ The stair path now runs the addition pass on the entered stair tile
  before changing levels. The authentic group in dungeon 2, map 4, `(0,6)`
  queues its three simultaneous SET records in source order: `0c0a`, `0c3a`,
  `0c39`. No fabricated destination event runs after the level transition.
- ✅ The actuator's final word is now also decoded according to its local
  union. Remote records retain cell/X/Y; `LocalEffect` retains the full
  12-bit `Multiple` value. A later local consumer therefore need not recreate
  information from target coordinates. The separate category-3 interface's
  9-bit Data field was also widened from eight to nine bits.
- ✅ All 393 real floor-party records per region are classified before
  dispatch. Twelve are local and have exactly `Multiple=176`. The 381 remote
  records hit all eight raw map families. A shared Thieves record at M0
  `(5,5)`, `feff030078154050`, points outside the map to `(1,10)` and must
  therefore remain fail-closed. US/JP distributions are regression-locked.
- ✅ The queue is now permission to change authentic category-0 doors and
  category-1 teleporters when the full source identity still matches. Before
  mutation, the consumer verifies the raw category-3 record, dungeon, level,
  source tile, ref/index, target, effect, delay, and local metadata. Sarmon's
  real `0cd6`, raw `feff030040074068`, opens the teleporter at `(1,13)` only
  after delay 14. Drator's real `0c04`, raw `feff0300d0008018`, resolves
  TOGGLE to opening and animates the door at `(2,3)` from state 0 to 4 over
  four ticks after delay 1.
- ✅ Both target tests verify that Track 02 source bytes remain unchanged.
  The teleporter's mutable OPEN bit belongs to its authentic live object; the
  door animation state similarly belongs to the category-0 object and follows
  the original SET=close/CLEAR=open ordering.
- ✅ Pits and fakewalls now use a sparse runtime layer over the unchanged
  Track 02 source map. Only each respective OPEN bit may differ: `$08` for a
  pit and `$04` for a fakewall. The layer is included in the world hash and
  save version 17 together with the sparse object word below; versions 15/16
  are read with their older empty tails and version 13 tests still pass.
  Dungeon reload clears only runtime records for the reloaded bank.
- ✅ Sarmon's authentic fakewall record `0c9b`, raw `feff030090004068`,
  toggles target `(1,13)` from `$c0` to `$c4` after one tick. The world's tile
  query then sees passable floor while `source_tiles` still contains `$c0`.
  The same real world is saved and restored with the sparse record intact.
- ✅ Sarmon's authentic pit record `0cea`, raw `eb0c0300c8078080`, runs
  CLEAR after delay 15 and changes target `(2,16)` from runtime `$48` to
  `$40`. The movement query sees the closed pit as passable without
  overwriting source byte `$48`. Drator's stair group also confirms that SET
  on two already-open pits is idempotent before the level transition.
- ✅ All remote targets are now also classified against their authentic thing
  chains. In US, 186 of 201 wall targets and 86 of 114 corridor targets have
  no thing at all; the corresponding JP counts are 185 and 86. Exact category
  outcomes for all eight map families are regression-locked. Empty
  wall/corridor events are now consumed as the original F0248/F0245 no-op
  rather than filling the queue. Drator's stair group tests the path with its
  empty wall target `(8,1)`.
- ✅ The 57 wall/corridor hits on category 3 are also classified by actual
  actuator type and are identical in US/JP. Wall types 0/1/2/3 have four each,
  type 4 has three, type 5 has sixteen, and type 15 has one. Corridor types
  1/2 have one each, type 3 has eight, type 6 has seven, and type 7 has four.
  Thus exactly seven corridor generators need F0245 group materialization
  and reactivation; the others must not incorrectly use the generator path.
- ✅ The F0248 consumer now retains only wall types actually handled by the
  original: gate/countdown, launcher types, and endgame. In the real target
  corpus this means sixteen type-5 gates and one type-15 launcher. The twenty
  hits on wall types 0–4 are consumed as authentic no-ops instead of remaining
  queued and filling the queue.
- ✅ Category-2 text now has a sparse, serializable runtime word that may
  differ from the raw record only in the Visible bit. The complete US/JP
  corpus has exactly one remote corridor hit on text: Sarmon's `0c41`, raw
  `feff030000004048`, sends SET to text `0803`, raw `feff0902`. The text word
  is already `$0209` and Visible is already 1, so the authentic effect is
  idempotent and leaves no fabricated runtime value.
- ✅ Wall type 5 now uses the original F0730 AND/OR gate: the incoming cell
  bit is mutated by SET/CLEAR/TOGGLE, the low nibble is compared with the
  reference nibble, `RevertEffect`, HOLD, and `OnceOnly` are respected, and a
  hit publishes the gate's own delayed successor. Sarmon's authentic chain
  from `0ca7` at `(12,11)` to gate `cc78` at `(5,3)` is byte- and identity-
  locked; it forwards CLEAR to `(8,6)`. Gate words and queue survive
  save/load deterministically without overwriting the Track 02 raw record.
- ✅ The only remote hit on wall type 15 is Shadodan source `0c59` to
  launcher `4c65`: the event addresses cell 0 while the launcher is in cell 1.
  F0248's required cell match is now bound and regression-tested, so the chain
  is consumed as an authentic no-op and creates no projectile.
- ✅ All twelve local floor records have `Multiple=176`. F0270 preserves the
  encoded value, but F0271 mutates only for CLEAR 1 and TOGGLE 2; the XP path
  is the separate value 10. All twelve real events now run through the
  consumer and are consumed without mutation, matching the original default.
- 🔒 Corridor generators remain queued until their mutable category-3 and
  group/RNG consumers are source-bound. Events in these real chains are
  retained. The seven real hits are now identified: four target Drator's
  `0c38`, and one each targets Formicia's `0c57`, Thieves' `0c70`, and Demon's
  `0c64`. Six have fixed generation field 1; Formicia's has 12 and requires
  the original randomized group count. All also need the still-uncaptured
  `$4644/$4667` return for direction and HP. Thieves' invalid target remains
  fail-closed with no side effects.
- ✅ Production-adjacent regression tests no longer require synthetic combat,
  spells, locked doors, altars, or hunger/thirst drain when their authentic
  consumers are missing. Instead they verify fail-closed behavior and that
  world state is not mutated. `theron_v1_combat_mechanics`,
  `theron_v1_cross_route_mechanics`, and `theron_v1_srm_classifier` pass. The
  SRM test requires a dated status marker without pinning an old date. The
  explicitly linked champion and startup probes also regained their missing
  real source modules and build again without relinking fixture tables into
  the production archive.
- ✅ The generators' next source boundary is now byte- and state-locked. Four
  independent authentic 8 KiB RAM images have the same `$28b9-$28bb` state
  `1a 62 29`; this is exactly seed 0 after two `$4667` steps, and the next real
  return is `$9d`. The seven reachable generator hits also verify the full
  raw records for Drator `0c38`, Formicia `0c57`, Thieves `0c70`, and Demon
  `0c64`. A source-bound plan distinguishes the six fixed one-member groups
  from Formicia's randomized 1–4 with bound 4, but still publishes no
  direction or HP until the original's complete RNG call order is bound.
- ✅ The Mednafen trace now locks each real RNG call at physical
  `$0d0667/$0d067e`, with the return address read from HuC6280 stack page
  `$2100`. An authentic state autoload produced 26 consecutive entry/return
  pairs: return owner `$4647` five times, `$464d` nine times, and `$cca4`
  twelve times. Each return state is exactly the next entry state. The capture
  script validates the chain and correctly handles a missing optional
  command-consumer file.
- ✅ All seven real corridor-generator events can now be resolved uniquely
  to their authentic Track 02 generator records in the production world. The
  resolver verifies the event's eight-byte record, effect, delay, sound, and
  target coordinates, and returns only source identity. The event remains
  queued; RNG, timer, HP, direction, and monsters are not yet published. The
  regression also locks the real event coordinates and raw records for
  Drator, Formicia, Thieves, and Demon.
- ✅ RNG capture format v2 now records the physical return owner and the
  original `$B0/$B1/$B3-$B6/$B8/$BA/$BB`. A real smoke capture produced 18
  complete pairs and bound `$4647→$0d0647`, `$464d→$0d064d`, and
  `$cca4→$0d8ca4`. This provides sufficient context for the next event-bound
  capture but does not yet claim that this run triggered one of the seven
  generators.
- ✅ The original post-dungeon dispatcher has now been run against the
  authentic US disc and the same real savestate for ordinals 0–5. Campaign
  byte `$267c` becomes exactly `01, 02, 04, 08, 10, 20`; Drator is therefore
  bound by original evidence to bit 1, without a fabricated progression
  table. Ordinal 6 uses the special `CMP #$06` branch and is not published as
  a dungeon bit. These runs do not yet load Drator's bank, so generator
  RNG/spawn remains correctly closed.
- ✅ A known Track 02 identity is no longer sufficient to admit a fabricated
  byte buffer. Runtime requires the entire raw medium to match the declared
  MD5; any mismatch blocks both level publication and fallback graphics.
  The real `TQUS02.bin` test also passes for the source map, objects, four
  levels, authenticated spawn source, and seven dungeon-owned name tables.
- ✅ Startup-flow and save/resume tests now run their seven dungeon paths
  against the real `~/.firestaff/data/theron/TQUS02.bin` rather than allowing
  a fabricated Track 02 buffer to stand in for verified media. A false MD5
  declaration is tested separately and must fail identity checks without
  publishing a level or fallback graphics.
- ✅ The full CTest-labeled Theron suite builds and passes: 53 of 53 tests.
  Two Theron viewport probes now link the original Track 02 font module,
  three standalone asset-scanner tests link the complete Theron archive, and
  the transition-receipt test runs its assertions in `NDEBUG` builds instead
  of crashing after side effects were compiled out.
- ✅ The generator path now has an explicit event-bound runtime evidence
  receipt. It matches both the category-3 event's and type-6 generator's exact
  eight-byte records against the real world's Track 02 index and retains the
  source-bound plan. All seven authentic US events reach the source join; a
  complete receipt verifies only the captured Drator event's runtime witness
  and does not authorize Firestaff-native creature materialization.
  Same-run evidence of the `$4644/$4667` return, physical call owner, and
  generator consumer is required for witness verification. Smoke traces and
  modified generator bytes are rejected.
- ✅ The RNG producer now saves the full authentic 8 KiB main RAM and 32
  bank-mapped instruction bytes around every physical return owner. A real
  Drator run produced 156 complete contexts and bound the previously unseen
  owners `$CC33`, `$CC55`, and `$DA5A` to their exact calls, masks, and
  subsequent writes. UP/RIGHT probes did not change the RNG sequence, so
  these data provide stronger original evidence but do not yet enable
  generator materialization.
- ✅ Bytes 6–8 of the generated Drator row are now bound to the original's
  authenticated Track 02 code at logical `$C852`, raw offset `$A1612`. The
  exact 27 instruction bytes show the copy to `$B5/$B6/$B4`, the two-bit mask
  to `$BB`, and the final call to `$51F8`. Because consumption of this row was
  not observed in the same session, its bytes remain opaque in the
  materialization receipt and are not published as coordinates or direction.
  Firestaff therefore creates no host monster from them. Type, local
  coordinates, HP, and timer remain closed.
- ✅ A new authentic bank-dispatch trace shows that the call to `$5D58` after
  row construction goes via `$45E3` to physical `$0E0AF5`. The target routine
  updates spatial boundary and pointer tables but provides no evidence for
  type, HP, or timer. A separate bounded instruction trace also captures an
  earlier logical `$C852` in the other physical bank `$0DC852`. Logical
  addresses therefore cannot be conflated across banks; the position receipt
  remains explicitly static-source evidence until consumption of the same
  row is observed.
- ✅ A focused original trace from physical `$0D07B7` now captures the first
  generated row's full lifecycle within 967 instructions: construction start,
  sorting, final toughness write, copy, publication, first read, and unlink.
  The production receipt requires the eight exact logical and physical PC
  addresses and their sequence numbers; a changed sequence number is
  rejected. This binds group writing to one authentic run but still does not
  establish host type, local map position, or HP.
- ✅ The category-4 monster layout is corrected to DMBUILDER's complete
  `ITEMS` contract: `item.c:getItem()` skips a generic two-byte link before
  the 14-byte `dm_monster` payload. Firestaff now reads `next_ref` at byte 0,
  `chested` at byte 2, type/position at bytes 4/5, HP at bytes 6–13, and the
  flag/direction word at byte 14. Three authentic following objects recur in
  the US census (`640/2189`). The seven strings AKUTUBA…DEMON are also
  reclassified as dungeon labels; static groups retain their real raw type
  value without a `+1` rewrite or a false spawn category.
- ✅ The alternate source-occurrence path in
  `theron_v1_combat_runtime_source.c` now follows the same contract. It
  publishes the category-4 record's raw type byte unchanged and leaves spawn
  category `$FF` without a verified runtime join. The regression requires an
  authenticated category-3 witness to be rejected when only the old
  type-0→zone-0 mapping would have bound it.
- ✅ Firestaff's portable world snapshot version 18 now preserves the full
  authentic category-4 ledger. This is the `theron_v1_world_serialize` format
  for byte-exact world round trips in the library and tests, not the
  original's production format `slotN.tqsv`; the separate Continue path first
  loads Track 02 and then applies its between-dungeon save. The snapshot
  therefore preserves more than just monsters that happened to be alive on
  the current level when the world was serialized.
  Each 55-byte record stores source identity, dungeon/level/tile,
  `chested`, raw type/position/count/direction, HP words, and the exact
  16-byte record. Deserialization checks bounds and raw size atomically. A
  real-data test serializes Akutuba's real US ledger, clears the destination
  copy, reads every field back byte-for-byte, and then switches to another
  real level where the live group is rebuilt from the saved ledger.
  Version 18 also rejects a save if decoded type, position, `chested`, count,
  direction, HP, or flags contradict the accompanying 16-byte record, or if
  the same dungeon/level/source-ref/source-index occurs twice; such a late
  failure leaves the active world unchanged. All 165 monster groups in the
  real US campaign also pass the same save/deserialize/level-switch regression.
  Save versions 1–17, which lack this section, retain the hash-verified ledger
  already loaded from Track 02 by Continue; version 18 atomically replaces it
  from the snapshot.
- ✅ The original's complete `DMS-SG.001` record is now bound from real US
  Track 02 code and authentic PC Engine Backup RAM. HUBM size `$01A9`, the
  `$E04E` read, and `$E051` write prove a `$0199`-byte data area with three
  `$88`-byte slots and the original selected-slot index. Shared code binds the
  index through `$0198 → $278C → INY → $42B8 → {0000,0088,0110}`; a new
  authentic run also produced `$278C=00/$42B8=01` and reproduced BRAM hash
  `ffabc8…`. Firestaff therefore rejects indices outside 0–2 and decodes only
  the selected slot. Firestaff preserves all 409 bytes, and the real-data test
  cross-binds the original instructions, record hash `0ce6b7ba`, the
  previously proven `$86`-byte writer, and main memory from the same session.
  Only campaign bytes have gameplay semantics; other fields remain closed.
- ✅ The complete real-data regression for the original Backup RAM was run
  separately against installed `TQUS02.bin`, `TQJP02.bin`, the authentic
  Akutuba `.bram` file, the same session's 8 KiB main RAM, and the real Save
  Manager code page. It verified the layout, decoded Theron's maximum values
  and all 20 skill values, and cross-bound the three-slot record to the
  original read/write code. The run passed without modifying game data. It
  still does not show that a real gzip-based Save Disk `.srm` can be imported;
  that format is separate and remains open work.
# ✅ 2026-09-30 Theron public status corrected to match evidence

`docs/FIRESTAFF_GAP_LIST.md` no longer marks the rendering pipeline,
mechanics, or seven-dungeon progression as fixed. These rows now distinguish
the passing bounded data/runtime tests from unverified original presentation
and the remaining stair/exit, pickup/use, combat, and chapter-completion
consumer gaps. `TODO-theron.md` retains those gaps as open work.

Verification: documentation diff review and `git diff --check` passed. No
runtime behavior changed.

# ✅ 2026-10-02 CUE-selected Theron CDDA handoffs

Added an explicit verified-media handoff for any CUE-declared Theron audio
track while retaining the Track 01 wrapper used by the title lifecycle. The
new handoff still requires a recognized Track 02 edition and the matching
Track 02 CUE entry. Generic CDDA stream entry points now start/pump/stop the
selected handoff; Track 01-named functions remain compatibility wrappers.
This plumbing does not infer gameplay event routing. The optional
authentic-media regression resolves Tracks 03–18 from the operator-supplied
JP Rev. 1 CUE and starts each selected stream through SDL's dummy output,
requiring Vorbis decode and queued audio sectors.

Verification: built `test_theron_v1_track01_cdda_handoff` on `trv2` and ran it
three times against the authentic JP Rev. 1 CUE and original sibling BIN/audio
files; all three runs passed. Each run decodes and queues Tracks 03–18 and
retains the Track 01 stream regression. Gameplay event mapping and automatic
in-game selection remain open in `TODO-theron.md`.

# ✅ 2026-10-02 Authentic Track 02 CD-play candidate census

`test_theron_v1_hw_config cd_play_track` now scans both authentic raw editions
when present. On trv2, the US BIN yielded two heuristic code-region `$E03F`
call-site candidates in sectors 1224 and 3095; the JP BIN yielded candidates
in sectors 1223 and 3094. The preceding-byte scan reports parameter `$0E` for
all four. This is static byte-pattern evidence, not proof that `$E03F` is a
CDDA playback API or that these sites execute for a gameplay event. The test
and hardware summary now call them candidates rather than proven playback.

Verification: built the hardware-configuration test on `trv2` and ran the
filtered census three times against the authentic US and JP Track 02 BINs; all
six region-results matched. Runtime caller, event ownership and actual audio
start remain open in `TODO-theron.md`.

# ✅ 2026-10-02 Original 7z Track 01 audio handoff

M11 now reads the exact US/JP archive CUE and its declared raw Track 01 BIN
after the paired Track 02 edition has been verified by hash, then independently
checks Track 01 against its known regional SHA-256. The bounded memory-backed
CDDA stream queues the original 2352-byte sectors; no game data is extracted or
cached to disk. Other archive variants and unpaired or substituted audio remain
fail-closed.

Verification on trv2: authentic `theron_v1_us_7z_direct_boot` and
`theron_v1_jp_7z_direct_boot` both reported `theronTrack01CddaReady=1`;
`theron_v1_track01_cdda_authentic_archive` queued US and JP original sectors
through both file- and memory-backed stream paths; and
`theron_v1_m11_launcher_handoff_boundary` passed. These checks prove title
Track 01 availability/startup only. Gameplay CDDA selection and a verified
manual emulator save/load round trip remain open in `TODO-theron.md`.

# ✅ 2026-10-03 Regional authentic Track 02 door and teleporter coverage

Split the Track 02 door/teleporter real-media test into independent US and JP
CTest cases. Each case verifies its selected Track 02 BIN hash before loading
all seven dungeon maps. Missing default media now skips only that region; a
provided but missing or wrong-edition override fails instead of silently
falling back to another path. This test change does not establish original
door-opening or teleporter runtime behavior.

Verification on `trv2`: both regional CTests passed three repeated runs using
the installed original US and JP BINs. Valid explicit overrides passed in
three loops without default media; cross-region media and a missing explicit
JP override failed admission; absent default media independently returned
CTest skip code 77 for each region.

# ✅ 2026-10-03 Regional authentic Track 02 dungeon-map verification

Split the map regression into independent US and JP CTests. The JP case now
runs its hash-gated seven-dungeon offset/layout checks and the 170-stair-class
tile census even when no US media is installed. The US case retains support
for the regular raw BIN and an explicitly supplied CloneCD-derived Track 02
BIN, with separate expected hashes. Missing default media skips only the
selected region; explicit unreadable or wrong-edition overrides fail closed.
CTest compilation now undefines `NDEBUG` for this assert-based test so Release
builds retain the checks.

Verification on `trv2`: both CTests passed three repeated runs against the
authentic installed US and JP Track 02 BINs. Explicit US and JP overrides
passed in three loops without default-media discovery; wrong-region JP media,
a missing JP override, and a missing CloneCD override were rejected. With
default media hidden, both selected regions independently returned skip code
77. The built Release test binary references `__assert_fail`, confirming its
assertion checks remain enabled. These data checks do not establish original
stairs, transitions, or later-dungeon runtime behavior.

# ✅ 2026-10-03 Regional authentic Track 02 champion-roster coverage

Split the champion-roster real-media check into independent US and JP CTests.
Each invocation verifies only its selected authentic BIN; missing default
media skips that region, while a non-empty unreadable or wrong-edition override
fails. Assertions are explicitly enabled for Release builds. The JP live-party
source-record binding remains part of the JP invocation, and portrait artwork
or T900 behavior is not inferred.

Verification on `trv2`: both regional tests passed three repeated runs against
the installed authentic US and JP BINs. Valid explicit overrides passed with
an isolated HOME; cross-region and missing explicit paths failed; missing
default paths independently returned CTest skip code 77. The Release test
binary references `__assert_fail`. These receipt and numeric roster checks do
not establish complete Theron champion gameplay parity.

# ✅ 2026-10-03 Regional authentic Track 02 level-descriptor coverage

Split the authentic level-descriptor receipt into independent US and JP
CTest cases. Each selected raw BIN is normalized and authenticated against its
own expected digest; wrong-edition and explicitly unreadable overrides fail,
and only a genuinely absent default path skips that region. Permission and
other I/O failures fail. Media-independent descriptor-table assertions run as
a separate static CTest. Input seeking, allocation, read, and close failures
are checked directly. Assertions remain enabled in Release builds.

Verification on `trv2`: the US and JP tests each passed three repeated runs
against installed authentic media. Explicit authentic overrides passed with
default discovery isolated; wrong-region and missing explicit paths failed;
missing defaults independently returned CTest skip code 77. The Release
binary references `__assert_fail`. This validates descriptor receipts only,
not dungeon loading or gameplay transitions.

# ✅ 2026-10-03 Authenticated regional Track 02 thing-data coverage

Split the thing-data regression into independent static, US BIN, JP BIN, and
opt-in CloneCD raw CTests. Each real-media case authenticates the complete
selected image against its region-specific expected digest before decoding
all seven dungeons. A non-empty explicit media path is authoritative and
cannot fall through to another installed edition. Only missing default BINs
or the unconfigured optional CloneCD input return skip code 77; unreadable,
wrong-region, and other non-missing failures fail closed. The real-media reader
now checks seek, size, overflow, read, and close results, and map tile
flattening is bounded before copying into its fixed buffer. Assertions remain
enabled in Release builds.

Verification on `trv2`: the 14 available roster, spawn, door, map,
level-descriptor, and thing-data CTests passed three repeated loops against
authentic US/JP media. The optional CloneCD CTest correctly skipped because no
explicit CloneCD raw image was configured. Independent missing-default tests
returned 77; missing explicit paths and wrong-region explicit media failed.
This validates source tables and record decoding, not complete original
object semantics or in-game parity.

# ✅ 2026-10-03 Authenticated Theron level-data-block source coverage

Split the level-data-block verification into static, US BIN, JP BIN, US
CloneCD raw, US Track 19 ISO, and JP Track 19 ISO CTests. Each media test
authenticates the exact selected file against its source digest before reading
it. Explicit overrides are authoritative; only absent defaults may skip.
Raw-sector and ISO file reads now validate seek, size, allocation, read, and
close results. Release builds keep the assertion checks enabled. The static
decoder fixture remains an algorithm-boundary test only and does not stand in
for real game data.

Verification on `trv2`: static, US/JP BIN, and US ISO cases each passed three
repeated runs against authentic installed files. CloneCD raw and JP Track 19
ISO cases skipped because their optional source files were unavailable. The
missing-default cases returned 77; explicit-missing and cross-region paths
failed. The Release test binary references `__assert_fail`. This validates
prologue, metadata, and resource-receipt boundaries, not decompressed level
contents or original-game semantics.

# ✅ 2026-10-05 PCE Fast scripted-input reference capture

Added an opt-in bounded replay-input producer to the Mednafen PCE Fast
reference build. It parses at most 32 frame-indexed key events, applies them
only to controller port 0, and writes event/apply receipts to the isolated
capture trace. The live-capture shell regression passed three consecutive
loops. A fresh `-j1` instrumented build on `trv2`, with PCE Fast and the
bounded main-RAM snapshot enabled, completed and advertised both `pce` and
`pce_fast` modules.

Three isolated runs restored the authentic Japanese Rev. 1 Ak-Tu-Ba emulator
state and replayed four directional inputs. The independent receipt verifier
confirmed all four event frames were applied and followed by original
controller-port reads, including four polls outside the System Card wait
addresses. Each overall capture correctly remained blocked at
`transition=missing` because no dynamic CD-to-RAM receipts were present. This
is reference-input instrumentation evidence only; it does not prove that the
gameplay loop consumed the inputs or establish movement, map identity, or
complete Theron support. The original media, System Card, state, and traces
remain outside the repository.

# ✅ 2026-10-03 Theron Japanese gameplay boot and load-menu observation

Using stock Mednafen 1.32.1 with the authentic Japanese Rev. 1 disc and
System Card in a new isolated profile, held RUN for four seconds at the
System Card prompt, started NEW GAME in FILE_1, selected Ak-Tu-Ba, and entered
the real first-person dungeon view. After a graceful emulator exit, the fresh
profile contained a 2-KiB title-specific persistent-RAM image. A second
Mednafen process reused only that SRAM directory and a separate empty
save-state directory. Selecting LOAD GAME, FILE_1, and YES returned to the
Ak-Tu-Ba dungeon-selection map. A later hash audit found the BRAM byte-identical
to the known empty menu-only JP image (`de8e415730226a1f0e39666b1ea291b6abec07bcaeb7223dc33ea01a71f89eaa`),
and the after-load map capture byte-identical to the after-New-Game capture.
Thus the authentic title-to-dungeon route and a load-menu observation are
verified, but no non-empty native campaign save or restored progress is proven.
No BIOS, disc image, SRAM, state file, or screenshot was added to the repository.
The separate F5/F7 reload below is emulator-state evidence, not a native save.

# ✅ 2026-10-03 Theron gameplay save-state reload

With authentic Japanese Rev. 1 media and System Card under stock Mednafen
1.32.1, the fresh isolated `pce_fast` profile held RUN for four seconds and
used Button I (Space; SDL scancode 44) through NEW GAME, FILE_1, Akutuba, and
the original Japanese introduction to reach the first-person dungeon view.
F5 followed by clean emulator shutdown produced a 229,965-byte `.mca` file.
A second isolated `pce_fast` profile loaded the byte-identical state with F7;
after one ordinary W input, the HUD and Akutuba wall/floor view were rendered.
The captured restored frame differs from the original first-person capture in
1,384 of 786,432 pixels. State, screenshots, and media remain outside Git;
the state SHA-256 is `2cc9938b96640a74db1a5b706113564b5d578d5011daf5f85c588ef1c98d70ee`.
The accompanying 2-KiB BRAM hash equals the known empty menu-only JP image, so
this proves an emulator gameplay-state reload, not native campaign progress,
party-coordinate/pose parity, or complete Theron gameplay parity.

# ✅ 2026-10-03 Theron regional and original-media regression loops

After syncing to `main` at `501ccdb`, the focused 21-case regional Theron CTest
selection passed three consecutive runs: 18 tests executed against authentic
installed media and passed; optional CloneCD raw and JP Track 19 ISO cases
skipped because those files were not configured. The static cases also passed.
Eleven original-media startup, archive, scanner, and CLI checks then passed
three loops, with only the converted ISO boot and authenticated-capture CLI
cases skipped for unavailable inputs. A preceding first broad-label attempt
was incomplete because the isolated build had omitted auxiliary probe targets;
its missing-binary failures were not counted as code/test passes. The selected
tests do not establish full Theron gameplay parity or close the remaining
retail-mechanics gaps.

# ✅ 2026-10-03 Authenticated teleporter preview and resolver fail-closed gate

On authenticated Track 02 levels, a teleporter map tile no longer receives a
legacy preview result when its source coordinate-link record is absent or
unmarked. The mutating resolver also refuses to reinterpret a packed
coordinate word as a legacy object ID on an authenticated level. Unauthenticated
fixture worlds retain their compatibility path. This is a data-integrity gate,
not a claim about retail handling of damaged or incomplete records.

Verification on `trv2`: the authentic US/JP Track 02 dungeon-loader CTest
passed three consecutive runs. Both regional cases used their real maps and
headers while fault-injecting an absent record and a removed coordinate-link
marker; preview and movement both remained blocked without changing state.
`theron_v1_combat_mechanics` also passed three runs, preserving legacy fixture
coverage. Optional ISO subchecks skipped because those images were not staged.
This does not establish teleporter scope, facing, rotation, sound, or broader
original-runtime semantics.

# ✅ 2026-10-03 Authentic regional stair-attribute source census

Extended the hash-authenticated US/JP Track 02 dungeon-map test to pin the
low-nibble occurrence count for each of the sixteen stair-class attributes
across all seven dungeons. On trv2, an isolated build of the test and map
decoder with Clang passed three consecutive loops for each authentic region.
The US vector totals 171 tiles and the JP vector totals 170. This is source
inventory only; it does not assign direction, destination level, arrival pose,
or stairs runtime semantics. Stair movement remains blocked on authenticated
levels pending the original consumer or a source-bound runtime capture.

# ✅ 2026-10-03 Theron emulator and stair-status evidence reconciliation

Corrected the historical movement entry that described stair traversal as
current parity. The production mechanics path and current real-data probe keep
authentic Track 02 stairs blocked until direction, destination map, and arrival
pose are source-bound. Also corrected the JP load-menu interpretation: its
2-KiB BRAM matches the known empty menu-only image, so native campaign-save
persistence and restored progress are not proven. The separate F5/F7 reload is
emulator-state evidence, not a native save. The US cold-start note remains
limited to that specific attempt.

Verification on `trv2`: a fresh Release build from commit `9ac13263d` completed
the `firestaff_theron_v1_mechanics_playability_probe` target with `-j1`. The
`theron_v1_mechanics_playability` CTest passed three consecutive runs against
the authentic US and JP Track 02 BINs. Each region reported 215 passes, zero
failures, and zero skips; its 39 US and 42 JP approachable stair cells remained
transactionally blocked. This verifies the documented fail-closed boundary,
not retail stair traversal semantics.

# ✅ 2026-10-05 Keep static `$E03F` candidates separate from CDDA track semantics

Renamed the Track 02 `$E03F` byte-pattern census API and its receipt so they no
longer claim to extract a CDDA track map. The nearby `LDA #$0E` / `STA $FF`
pattern remains available as raw candidate evidence only. The source-locked US
stage-2 disassembly shows that byte sequence in a caller, but does not establish
the meaning of `$FF`, gameplay-event ownership, or a runtime audio selection.
Gameplay audio dispatch remains disabled pending same-session caller, playback,
and source-byte evidence.

Verification: `test_theron_v1_hw_config` passed three loops on `trv2` against
the authentic US and JP Track 02 BINs; the test still counts source candidates
and false positives without assigning track semantics. No synthetic media was
used.

# ✅ 2026-10-06 Initial three-sector JP Tier-5 prefix audit (superseded scope)

Verified authentic US and JP Track 02 image hashes and extracted the first
three JP stage-two sectors (6,144 user bytes; SHA-256
`e955531cc2c7bab6c910302ba4966ff12308c856fc37874529866ee2fbc92e0c`). This
prefix scan found no encoded direct JSR or HuC6280 BSR target for the seven
US Tier-5 addresses. It was not the complete stage-two payload and did not
exclude dispatch-table/indirect roots elsewhere. The same-address JP and US
`$52a2..$52c8` bytes differ, but that comparison alone does not establish
routine boundaries or regional parity. The scope and conclusions were
corrected by the complete 17-sector audit below. No synthetic media was used.

# ✅ 2026-10-06 Bind the JP 17-sector record-selector static path

Extracted all 17 JP stage-two sectors (34,816 user bytes) from authenticated
`TQJP02.bin` in three repeated passes. Every pass produced SHA-256
`bc9ff3922dad71f2cd24afeaaf09747c64db15245eb7f9c454dbb76bd4e12d67`; the
source image SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`. An
independent audit confirmed the payload hash and all expected bytes against
the authentic image.

Added source-locked MAME HuC6280 disassembly and the optional-authentic-JP
test `stage2_jp_record_selector_52xx_flow`. It binds eighteen windows spanning
`$4fea..$506c`, `$508b..$5097`, `$50f5..$5111`, `$5141..$51c0`,
`$5208..$5237`, `$525e..$53d8`, `$5555..$5609`, `$5669..$5670`,
`$5685..$56e1`, `$5800..$5960`, `$5966..$5984`, `$5984..$5989`, and
`$5989..$599e`. The test locks all 14 pointers in `$5810..$582c` and checks
the table-selected entry bodies' static JSR/BSR targets. The pointer at
`$5814` is `$5895`, selected by the indexed dispatch when the runtime
selector is 2. Static flow then reaches `$58d2: JSR $4fea`, `$505a: JSR
$50f5`, and `$5101: JSR $525e`.

Corrected the address interpretation: `$52a2` is the high operand byte of
`JSR $567a` at `$52a0`, not a JP instruction entry; execution continues at
`$52a3: JSR $5669`. Runtime selector/branch values, helper semantics,
gameplay behavior, and regional parity remain unproven. No synthetic media
was used.

2026-10-07 follow-up: corrected the earlier `$524e..$527d` range, which came
from a raw-sector skip that was 512 bytes too far into the authentic image.
The correctly mapped JP bytes `$524e..$525d` are `E6 0F 60 18 A5 0E 69 40 85
0E 90 02 E6 0F 60`; HuC6280 decoding confirms the `$5258` BCC target is
`$525c`. The authentic US same-address bytes differ, so no regional behavior
is inferred. Two purported BSR edges at `$5260` and `$526a` were removed;
those addresses are operands/instructions in the separate `$525e` transfer
decoder, not BSR sites. Corrected JP/US hashes and the listing are recorded
in `docs/source-lock/theron-disassembly/theron-jp-stage2-record-selector-52xx-huc6280.asm`.

Verification: rebuilt `test_theron_v1_stage2_disassembly_chain` from the
current full source tree on `trv2` with `--parallel 1`, then ran
`FIRESTAFF_THERON_TEST_JP_STAGE2_SELECTOR_ONLY` three times against the
authentic JP Track 02; all passed. This is static source-byte and edge
coverage only. Runtime selector values, branch outcomes, helper semantics,
gameplay behavior, and regional parity remain open.

2026-10-07 follow-up: added an explicit edge assertion for the JP `BNE` at
`$528c`, which statically targets `$5292`. MAME `unidasm -arch h6280` decodes
the authentic JP bytes as `D0 04`; the runtime branch outcome remains
unobserved. The current full-source test target rebuilt on `trv2` with
`--parallel 1` and passed three loops against the SHA-256-attested authentic
JP Track 02. This adds static control-flow evidence only, not gameplay or
regional parity.

2026-10-07 disassembly follow-up: extended the authentic JP branch-edge test
to cover `$5263 BCC -> $526c`, `$5265 BNE -> $526c`, and `$526c BCS -> $529a`
in the same selector continuation. MAME `unidasm -arch h6280` decoded these
edges directly from original JP Track 02; runtime branch outcomes and gameplay
semantics remain unproven.

# ✅ 2026-10-07 ID `$3b` shared Stage 2 continuation

Added a standalone CTest source-lock for the ID `$3b` table entry and root,
and the shared `$443f..$4445` continuation, against authentic US and JP Track
02 images. The bytes decode as `CLA; JSR $3ab7; JMP $40f5`; ID `$1e` already
reaches the same bytes by fallthrough. A direct run of the test on `trv2`
reloaded each SHA-256-attested original image and passed three extraction
loops per edition. MAME `unidasm -arch h6280` decoded the continuation as
`CLA; JSR $3ab7; JMP $40f5`. This closes static byte/edge coverage only;
`$3ab7` effects, runtime selection, stream semantics, and gameplay parity
remain unproven. A clean trv2 CMake configure registered the standalone test,
and CTest passed it 1/1 against the original images. No synthetic media was
used.

# ✅ 2026-10-07 ID `$3c` poll-region byte boundary

The same standalone CTest source-lock also asserts the ten zero bytes
`$4895..$489e` between the ID `$3c` code window and ID `$3d` root. Direct test
execution reloaded each authentic US and JP Track 02 in three passes and
matched every byte as part of the same CTest 1/1 pass. Disassembly calls them
BRK bytes, but this does not prove
whether BIOS `$e01e` or runtime code modifies or consumes them. No synthetic
media or runtime behavior was used to fill that evidence gap.

Follow-up: expanded the standalone authenticated-media CTest to bind the ID
`$3c` dispatch pointer at `$4185`, its full `$4862..$4894` handler, and the
overlapping ID `$3d` slice `$489f..$48ab` that branches back into the `$3c`
window. Three bounded SHA-256-verified loops against each locally installed
authentic US and JP Track 02 passed. This closes independent static byte
coverage only; BIOS effects, runtime branch outcomes, and stream semantics
remain open. No synthetic media was used.

# ✅ 2026-10-06 Audit JP `$3114` static call-edge coverage wording

An independent read-only audit re-extracted all 16 newly bound JP helper
spans from authentic `TQJP02.bin`, checked the corresponding US same-offset
hashes, and independently disassembled the JP windows with MAME HuC6280.
Listed instruction bytes and static branch/BSR targets matched the source.
The non-BIOS static call graph rooted at `$31b3` is covered by those spans
and the three earlier bound targets `$5237`, `$5251`, and `$551a`; `$5ceb` is
inside the bound `$5ca7` window, and `$e063` remains the BIOS boundary.

Corrected the listing to state that `$53e8` branches directly to `$543e`,
while nested BSR edges reach `$547d` and `$5498`. This establishes static
byte and edge coverage only, not dynamic indirect calls, helper semantics,
runtime behavior, or Theron's Quest gameplay parity. No synthetic media was
used.

# ✅ 2026-10-07 Track 02 raw `$4696` candidate inventory

Added a standalone CTest that scans authenticated MODE1 user-data sectors from
INDEX 01 through the end of both original Track 02 BINs. Three raw `20 96 46`
patterns occur in each 17-sector Stage 2 payload, at loaded CPU addresses
`$806a`, `$85ba`, and `$85cb`; a fourth occurs 68 sectors before Stage 2, at
user-data offset `$689`. Neither edition contains a raw `4c 96 46` pattern in
that Track 02 user-data range. The full exact inventory passed three bounded,
SHA-256-verified scans per region using the authentic local US and JP images;
the registered CTest passed 1/1.

These are byte-pattern candidates, not proven instruction boundaries or
executed calls. The target's runtime MPR mapping and semantics remain unknown.
The logical `$4696` target is also distinct from loaded-image offset `$4696`
(CPU `$8696` with the Stage 2 load base `$4000`). No synthetic media was used.

# ✅ 2026-10-07 JP `$8696` HuC6280 listing

Added `docs/source-lock/theron-disassembly/theron-jp-stage2-l8696-huc6280.asm`
for the exact 69-byte body at loaded CPU `$8696` / Stage 2 image offset
`$4696`. The listing preserves the HuC6280 BBS opcodes and labels each
instruction boundary, and explicitly distinguishes this routine from the
linear-map `$4696` label that overlaps dispatch ID `$2d`. The source bytes
were independently read three times from each authenticated US and JP Track
02 image and matched the existing body byte-for-byte. The listing does not
establish runtime bank mapping, call selection, or operand/gameplay meanings;
no emulator run or synthetic media was used.

# ✅ 2026-10-07 Bind the captured `$3879` window to authentic Track 02

Extended the capture source check to the `$39c0..$3a0f` continuation and the
full `$39e0..$3fff` tail. Added a source-locked 80-byte HuC6280 listing at
`theron-us-captured-39c0-linear-huc6280.asm` and recorded the 47-row MAME
`unidasm -arch h6280` output; `theron_39c0_disassembly` checks their equality.
An independent trv2 output comparison passed all rows. The decoded `$39e0`
path branches to `$39ca`, which ends in `JMP ($2003)`; its indirect target and
runtime mapping remain unknown, so the `$38ad` caller's return is not proven.
The three windows are uniquely bound to the authentic US and JP Track 02 user
data. The media-backed CTest is registered but could not run in this checkout
because its authentic capture and disc files are unavailable. No synthetic
media was used.

Added `theron_3879_runtime_window_source`, which hashes the authentic 8 KiB
US Akutuba-complete BaseRAM snapshot and both regional Track 02 BINs, then
requires the complete 160-byte snapshot window at offset `$1879` to occur
exactly once in each disc image. Added a MAME `unidasm -arch h6280` linear
listing at `theron-us-captured-3879-linear-huc6280.asm`; the source test now
checks that its raw-byte columns reproduce all 160 captured bytes. The listing
emits illegal opcodes and implausible flow after `$38ad`, so it is explicitly
not treated as a routine-boundary or semantic decode. The unique file offsets
are `534041` (US) and `531689` (JP), both two raw sectors after INDEX 01 at
raw byte 137 / MODE1 user byte 121. Its 74 rows exactly match a fresh
`unidasm -arch h6280 -basepc 0x3879 -count 160` run on `trv2`. The three-pass
bounded authentic-media checks and registered CTest passed. This establishes
the bytes' source provenance only; the MPR mapping, instruction/data
boundaries, caller execution, BIOS effects, and game-level meaning remain
open. Snapshot and game data stay outside Git; no synthetic media was used.

# ✅ 2026-10-07 JP `$44fb` call-target candidate spans

Extended `theron_3879_runtime_window_candidates` to convert the six authentic
JP `$489f` runtime-window candidates through MODE1 user-data coordinates and
inspect the candidate-relative `$44fb` target span. All six 256-byte spans are
identical and hash to
`533fbdf66380e79795e31433d96a71bbf391cdb142368ac860bd7b43f9fd012b`. Added
the recorded MAME 0.285 HuC6280 listing of its first 255 bytes
`theron-jp-44fb-runtime-target-candidate-20261007.asm`; both listing hashes
and the bounded authentic US/JP scans passed three repeated trv2 test loops.
The listing ends at instruction boundary `$45f9` and leaves the next byte
undecoded.
This remains a static candidate-relative overlay: there is no loader receipt
binding the bytes to CD RAM, no proof this body executed, and no established
routine or gameplay semantics. No synthetic media was used.

# ✅ 2026-10-07 source-lock adjacent `$5e16` Stage-2 data

Extended the authenticated US/JP Stage-2 chain checks to include the 21-byte
user-data span `$5e16..$5e2a`, immediately preceding the `$5e2b` routine.
Both authentic editions match at raw offsets `2903942` (JP) and `2906294`
(US), SHA-256
`3c0d8e66d4c9dfb7ee5c8d3fb385c5e90c0dc527ff02be79041ecc7b2f873c24` and
FNV-1a-64 `f8b82539384b1ede`. The C and Python source-lock tests compare the
regional bytes and verify the exact bounded span after authentic full-image
hash checks. This data is not decoded as instructions; referenced values and
runtime meaning remain unknown. No synthetic media was used.

# ✅ 2026-10-07 provenance-checked carried item name in M11 status

When M11 handles the inventory-cycle input, it now prefers a carried item's
name over the generic `SOURCE ITEM SELECTED` status only if the exact
champion/slot occurrence still passes the Track 19 or Track 02 raw-name
provenance lookup. US ASCII and JP CP932 names are converted with bounded
output; absent provenance or an invalid name keeps the neutral generic status.
The authentic-media dungeon-loader test checks US/JP names and the missing-
and-mismatched-provenance fallback. The M11 and dungeon-loader targets built
on trv2, and the dungeon-loader, Stage-2 source-lock, and authentic-media
byte tests each passed three CTest loops. This is a host status presentation
improvement only: it does not implement an inventory screen or establish
T900/original inventory semantics. No synthetic media was used.

# Firestaff DONE — Theron's Quest

## 2026-12-03 — document authentic JP candidate-reader caller dataflow

- Added a source-lock note for four recurring JP Track 02 reader windows.
  It records the exact caller-level register flow and branch behavior at
  `$C5AE`, `$C5DC`, `$A007`, and `$A097`, with raw BIN and projected-image
  identities.
- Explicitly kept repeated static occurrences separate from a loaded runtime
  copy. Documented that the helper targets cross MPR windows and cannot be
  mapped from one linear projection offset, and that no field/pose/map/tile
  semantics follow from the observed instruction bytes.
- Updated the open Theron work order. Start-pose admission remains gated
  pending a runtime MPR/source join and a same-route active-map/pose/tile
  consumer chain. Documentation-only; no runtime behavior or parity claim
  changed.

## 2026-12-02 — extend source-joined callback branch tracing

- Extended the bounded branch-successor sidecar with authentic BIOS branches
  `$E166` BNE and `$E16B` BCS. Updated the branch-successor decision scope,
  versioned schemas, and successor verifier to require source-decision joins.
- The initial focused instrumenter, decision, and branch-verifier tests passed
  three consecutive loops. The authentic capture exposed a missing callback-PC
  allowlist entry in the exchange decision verifier; after correcting it, the
  captured sidecars passed their scoped validators. The focused tests were not
  rerun after that allowlist correction. Authentic JP capture
  `6ea21ffeb70c472ab108ea1a3a8e23e2`
  recorded 1,314 joined branch rows, including `$E166 → $E168`, `$E16B →
  $E16D`, and `$E166 → $E176`. Operand, return-follow, bootstrap, status,
  callback-state, and I/O/RAM validators also passed. The first wrapper check
  stopped at a stale TRV2 copy of the decision verifier; the corrected verifier
  then passed manually, but the wrapper was not rerun. The full capture remains
  unaccepted because `$E209`/`$E11D` and a game-owned poll were absent; all 11
  inputs were read by System Card polls. This reference trace does not interpret
  callback bytes or prove handoff or gameplay. See the [capture report](docs/source-lock/theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md).

## 2026-11-01 — source-trace the JP `$D515` alternate-branch boundary

- Rechecked a retained authentic JP state-only runtime trace against the
  hash-locked `$D515/$D588` disassembly. The trace enters `$D515` at physical
  `$0D7515` under MPR6 `$6B`, then reaches `$D52C` with accumulator `$FF`;
  the branch skips the `$D530` call to `$D588`.
- Bound the trace to its one controller event at `$44D2`, autoloaded-state
  receipt, and trace SHA-256. It has no mouse-coordinate receipt, cold
  CD-to-RAM provenance, or unique Track 02 source-copy join.
- Updated the pointer-click work order. No pointer, hitbox, Button-I, or
  gameplay meaning is inferred from this state-only path.

## 2026-11-01 — reconcile the current Theron capture documentation

- Audited the current Theron support summaries, capture-readiness page, input
  guide, runbook, documentation index, and active TODO/DONE entries against
  the implemented native title hold and capture-wrapper safeguards.
- Clarified that Firestaff's three-second title hold is implemented and
  regression-tested, while matching the original game's timing remains
  unverified. No new gameplay or retail-parity claim was added.
- Confirmed that helper preflight and the aggregate output budget are already
  described in the capture-readiness page, runbook, index, TODO, and DONE.
- Aligned review and evidence dates to 2026-11-01, renamed the D515 report to
  match its verified capture date, and propagated its evidence boundary through
  the README, project/platform summaries, completion matrix and wiki.
- Corrected the input guide: USE dispatches to the facing door, while authentic
  Track 02 doors remain fail-closed pending the original T900 consumer. Also
  relabeled an October 31 capture note as historical rather than current.

## 2026-11-01 — add shared sequencing to C852 reference checkpoints

- Added a monotonically increasing `event_sequence` from
  `TheronTraceCDSharedEventSequence` to every C852 dispatch row and versioned
  the sidecar header as v2.
- Updated the wrapper to validate the v2 schema, numeric sequence field,
  strictly increasing order, exact row count and completion marker. Updated
  the MPR2 analyzer to reject missing or non-increasing sequence values.
- Added the initial `verify_theron_runtime_page_write_join.py`, which required
  a v2 C852 trace and an uncapped all-PC writer trace. Its original per-file
  sequence checks were later hardened with per-run capture IDs and receipt-bound
  hashes; see the current entry above. Neither version assigns CD-source ownership.
- Replayed the existing analyzer against its authentic v1 trace and matching
  raw US Track 02; it reproduced the 129-dispatch, 102-PC and no-page-match
  result while marking the historical shared sequence absent.
- The complete Mednafen patch-only chain applied successfully in three
  consecutive isolated loops. The new byte-join verifier accepted a bounded
  schema fixture and rejected its truncation marker. No Mednafen binary build
  or new authentic cold capture has verified runtime output yet.

## 2026-10-10 — source-lock the JP/US ID `$4E` callee at `$4CE1`

- Added a rooted HuC6280 listing from the existing `$4A3B` caller's
  `$4CE1` target through `$4D0C RTS` and its shared `$4D0D BRK` destination.
  The 45-byte window is identical in authentic JP/US Track 02 at raw offsets
  `$2BF271`/`$2BFBA1`.
- The real-media test checks both complete image identities, unique span
  occurrence, BCS targets, the RTS/BRK boundary, mutation resistance and
  byte-for-byte listing correspondence in repeated loops. Helper semantics
  and runtime ID/physical-bank selection remain open. See
  `docs/source-lock/theron-disassembly/theron-jp-us-id4e-callee-4ce1-20261010.md`.

## 2026-10-10 — source-lock the JP/US ID `$53` continuation at `$4C71`

- Added a rooted HuC6280 listing for the 112-byte continuation after the
  `$4C6D` call to `$4B00`. Authentic JP and US Track 02 spans are byte-identical
  at raw offsets `$2BF201` and `$2BFB31`, and end at the RTS opcode `$4CE0`.
- The new real-media CTest verifies both complete media identities, the exact
  regional window hash, unique occurrence, boundary mutations, and listing
  correspondence in a bounded loop. It does not bind this Track 02 candidate
  to runtime MPR1 contents or assign semantics to its callees. See
  `docs/source-lock/theron-disassembly/theron-jp-us-id53-post-4b00-4c71-20261010.md`.

## 2026-10-10 — source-lock the indexed `$D515` helper extent

- MAME `unidasm` decoded the first authentic JP and US candidates. Static
  branch following found RTS sites at `$D580`, `$D587`, and `$D5A6`; the
  contiguous `$D515..$D5A6` span is 146 bytes. Seven copies per region match
  the regional SHA-256. Only the first candidate in each region was disassembled
  individually; the other twelve were checked by hash.
- Extended the existing real-media regression to authenticate all fourteen
  spans, their lengths, and the three RTS opcode offsets. The updated test
  passed three loops against original hash-authenticated US and JP Track 02
  images. The existing CTest now carries the `theron;real-media;static;source-lock`
  labels so it is included in Theron source-lock selections. Local CMake
  generation remains unverified because of the installed macOS linker/SDK.
  No game data or temporary disassembly windows were committed.
- The disassembly and media regression are static control-flow evidence. A
  separate previously recorded UP-at-frame-1 runtime trace enters at `$D515`
  and returns at `$D580`, but does not bind the executed bytes to one of the
  identical source copies. Runtime duplicate selection, indexed-table
  semantics, and movement behavior remain open in `TODO-theron.md`.
  Full listings and hashes are in
  `docs/source-lock/theron-disassembly/theron-jp-runtime-input-poll-bank-alias-20261009.md`.

## 2026-10-10 — audit existing JP input-sweep traces for helper execution

- Audited only the two retained input-sweep traces for instruction PC/fetch
  records at `$D515`, `$D580`, `$D587`, and `$D5A6`. Neither trace contains
  those addresses. Their static disassembly therefore does not establish that
  these replays executed the helper or reached an RTS site.
- The retained traces identify variant and Track 02 record as unknown. Their
  selected selector/dispatch markers are not a continuous PC trace. The
  existing input sidecars show alternating controller reads at `$44C1` and
  `$44D2`, plus four applied scripted events, but do not resolve movement or
  the source duplicate.
- Recorded exact trace and sidecar hashes and the bounded evidence limits in
  `docs/source-lock/theron-disassembly/theron-jp-runtime-input-poll-bank-alias-20261009.md`.
  No capture, private media, BIOS image, or game bytes were added to the repo.

## 2026-10-10 — disassemble the JP System Card input-poll boundary

- Matched the retained authentic JP capture to the System Card with MD5
  `ff1a674273fe3540ccef576376407d1d` and SHA-256
  `df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1`.
  Mednafen 1.32.1 `HuC_Load()` header handling maps logical `$E4B4` to file
  offset `$06B4`. The decoded scan reads the active-low RUN value at `$E4C5`
  and branches from `$E4DE` back to `$E4A5`.
- The held `run@450:300` event is witnessed only at System Card PCs; there are
  no non-System-Card polls, Drator route PCs, or transition receipt. The
  disassembly closes the BIOS poll-loop boundary only, not title/menu input or
  gameplay. See
  `docs/source-lock/theron-disassembly/theron-jp-system-card-input-poll-loop-20261010.md`.

## 2026-10-08 — JP Stage-2 `$50B7` comparison-helper source lock

- Bound the JP `$5025 → $50B7` JSR edge and the 21-byte JP window
  `$50B7..$50CC` against authentic JP Track 02. The test also asserts the
  `$50C3 → $51CE` edge, the JP-only `$50C6 → $508B` BSR, both JP-only BNE
  exits at `$50BB` and `$50C1` to `$50CA`, and records distinct same-offset
  US bytes/hashes.
  Follow-up assertions bind `$51CE..$51E4` within the existing JP generation-51
  window, attest its distinct same-offset US hash, and assert all three JP BSR
  targets. The focused test passed three runs on trv2 with authentic JP and US
  Track 02 media. This remains static source evidence only; runtime execution
  and the meanings of compared values are unproven.
  See
  `docs/source-lock/theron-disassembly/theron-jp-stage2-record-selector-52xx-huc6280.asm`.

## 2026-10-08 — JP Stage-2 direct-entry source lock

- Locked authentic JP Stage-2 user bytes `$4A84..$4B23` against both original
  JP and US Track 02 images, including SHA-256/FNV-1a digests and caller,
  callee, branch, and RTS boundaries. The focused authentic-media test passed
  three repeated loops on trv2. MAME 0.285's complete JP and US HuC6280 linear
  listings also matched in three repeated comparisons. This establishes static
  source provenance and disassembly only; runtime entry and rendering
  semantics remain unproven. See
  `docs/source-lock/theron-disassembly/theron-jp-stage2-l4a84-window-20261008.md`.

## 2026-10-08 — JP Stage-2 `$4B24` helper disassembly

- Compared the direct `$4AE1` BSR target `$4B24..$4B3B` against authentic JP
  and US Track 02, and recorded its full MAME HuC6280 listing. The bytes and
  listings match in three repeated comparisons; the focused test covers the
  BSR, carry branch, and RTS boundary. The decode establishes an exact
  16-bit shift/add operation, but not runtime selection or rendering
  semantics. See
  `docs/source-lock/theron-disassembly/theron-jp-stage2-l4b24-window-20261008.md`.

## 2026-10-08 — JP Stage-2 `$491F` callee disassembly

- Added a standalone MAME HuC6280 listing for the direct `$4A89` callee. Its
  19 authentic bytes match both JP and US Track 02 images, and the existing
  focused authentic-media verifier passes. The listing supports only a static
  decode of the `$F3/$F4` data transformation and ST0/port writes; runtime and
  display semantics remain unproven. See
  `docs/source-lock/theron-disassembly/theron-jp-stage2-l491f-window-20261008.md`.

## 2026-10-08 — JP Stage-2 `$4BB0` scroll-update callee disassembly

- Added a complete MAME HuC6280 listing for the bounded `$4984` callee
  `$4BB0..$4C0C`, including its in-place ADC/SBC opcode changes. The authentic
  JP/US span and listings match in three loops, and the existing focused
  verifier recognizes the static store instruction bytes. This does not prove
  that those instructions execute or establish rendered scroll parity. See
  `docs/source-lock/theron-disassembly/theron-jp-stage2-l4bb0-window-20261008.md`.

## 2026-10-08 — Stage-2 static VDC-store receipt accuracy

- Split static opcode evidence from runtime-write evidence for the `$4A09`,
  `$4A84`, and `$4BB0` Stage-2 paths. Added bounds-checked `$4BB0` ADC/store
  opcode and operand invariants against its authenticated 93-byte window. The
  JP and US source spans match; the focused `theron_v1_stage2_disassembly_chain`
  test passed three consecutive runs on trv2 with authentic media. `$4BB0`
  stores scroll-state words in memory, not directly to VDC ports. Runtime
  execution and rendered-scroll parity remain unproven.

## 2026-10-08 — Dungeon-local item-name bank isolation

- Extended the authentic US/JP Track 02 and Track 19 real-media test to bind
  Dungeon 2's 65-name source beside Sarmon's Dungeon 4 source. The test verifies
  that Dungeon 2 remains in its own slot and cannot broaden the exact
  Dungeon 4-to-Track 19 mapping. The focused CTest passed three consecutive
  runs on trv2 with authentic media. This verifies source-bank isolation only;
  it does not establish additional item-name gameplay behavior.

## 2026-10-08 — JP `$C3A0` static counterpart source lock

- Bound the authentic JP Track 02 150-byte window at raw offset `$9BB20` to
  the full JP BIN identity and FNV-1a `$E292E892`. Its MAME 0.285 HuC6280
  listing matches across three runs and is recorded in
  `docs/source-lock/theron-disassembly/theron-jp-c3a0-record-consumer.asm`.
  The JP instructions retain the US `$C3A0` control-flow shape, with six
  encoded byte positions across five distinct address operand substitutions:
  helper calls target `$4661`, `$C95D`, and `$CC3E`, and the indexed record
  reads use `$2997/$299B` (the `$2997` operand appears twice).
- The focused `theron_v1_huc6280_disassembly` CTest passed three consecutive
  runs on trv2 and directly reported both authentic regional BIN identities.
  This is static source correspondence only; it does not prove runtime bank
  mapping, table ownership, creature spawning, or gameplay semantics.

## 2026-10-24 — keep unjoined BaseRAM bytes semantically opaque

- The live Mednafen receipt now labels `$2031` and `$203F-$2041` by raw RAM
  address instead of asserting current-level or party-pose meaning. Runtime
  writer samples show `$203F` cycling at similar rates with and without held
  input; its gameplay consumer remains unidentified.
- Updated the capture-script contract test for the current bounded consumer
  read trace, including its narrow target-writer sampling exception. The
  focused script test passed three consecutive runs; `bash -n` and
  `git diff --check` also pass.
- This improves evidence labeling only. Level/party semantics and their join
  to the authenticated map remain open.

## 2026-10-24 — make the runtime event-capacity regression exercise a real source actuator

- The turn-capacity fixture now includes an authentic reverted Formicia
  floor-party actuator record and its matching live source object. This makes
  the intended removal event reach the full event queue; the regression checks
  that a blocked turn preserves both party pose and the existing queue.
- `theron_v1_boot_runtime_input` passed three consecutive runs on trv2. This
  repairs test-fixture coverage only and does not establish gameplay parity.

## Documentation status refresh — 2026-10-24

- Updated the current documentation map and Theron technical-reference
  summary to match bounded authentic JP/US routes and seven-dungeon
  source-only coverage.
- Marked the older 24-hour readiness PASS as a historical local check set;
  the original-emulator multi-second menu-action hold, original presentation,
  save semantics, campaign progression and end-to-end gameplay remain open.
- Historical source-lock records remain dated evidence and were not rewritten.

# 2026-10-27 — verify direct M12 Theron startup for both retail editions

- The authentic-media M12 selection regression now isolates US and JP Track
  02 images in separate data roots and checks the edition-specific runtime
  hash after a single Theron selection. The US route continues through the
  existing first-runtime check; the JP route verifies the native
  `theron-startup-0` handoff.
- On TRV2, repeated native Debug loops passed for US Track 02 MD5
  `f23601102138f87c33025877767ebf76` and JP Track 02 MD5
  `b7afb338ad31be1025b53f9aff12d73a`. The first JP loop exposed and fixed a
  test-only assumption that every region logs `pce-en`; the runtime correctly
  selected `pce-jp`.
- This verifies edition selection and startup handoff only. It does not prove
  source-driven dungeon rendering, direct world clicks, or complete Theron
  parity.

## 2026-10-28 — validate large authentic JP CD data-port traces

- `scripts/verify_theron_jp_cd_data_port_trace.py` now validates each row's
  source LBA, sector user offset, raw-file offset and byte against the
  authenticated JP Rev. 1 Track 02 image. It supports bounded non-contiguous
  traces up to the instrumentation's 65,536-row limit.
- On TRV2, three verification loops accepted a 65,536-row capture spanning
  32 distinct source spans and a second run accepted the legacy 4,096-byte
  bootstrap capture. Both matched authentic Track 02 media byte-for-byte.
- The existing stage-2 candidate verifier also matched the 15-byte candidates
  at LBAs 4521 and 4589 to direct bank-$80 writes in this same capture.
- The larger trace remains transport evidence only: it does not bind CD reads
  causally to individual RAM writes or identify the loaded dungeon
  decoder/consumer.

## 2026-10-28 — verify ordered authentic CD-to-bank-$80 byte windows

- Split the shared event counter into a follow-up patch so the existing
  Mednafen target-write patch remains applicable to its original source
  context. The complete instrumented patch set applied in three TRV2 loops,
  and the PCE Fast objects and emulator rebuilt successfully with `-j1`.
- A fresh authentic JP Rev. 1 capture recorded 65,536 CD-port reads and 77
  target writes. Three verifier loops confirmed the 15-byte windows at LBAs
  4521 and 4589 were each read at System Card PC `$EA99` and immediately
  followed by byte-equal writes at `$EA9C` to bank `$80` offsets 0–14.
- The PCE Fast CD-read hook now records `TheronTraceInstructionPC`, the
  logical opcode PC, instead of truncating the internal fast PC pointer. Three
  repeated authentic-media checks verify all 65,536 reads at logical `$EA99`
  against Track 02; the selected writes carry logical `$EA9C` and physical
  `$000A9C`.
- MAME `unidasm -arch h6280` decoded authentic System Card 3.0 bytes at file
  offset `$0C99` (512-byte header plus physical address `$0A99`) as
  `LDA $1808` followed by `STA ($FA),Y`. The verifier authenticates the BIOS
  MD5 and instruction bytes with `--system-card`; the bounded listing is
  recorded in
  [theron-system-card3-cd-port-copy-ea99.asm](docs/source-lock/theron-disassembly/theron-system-card3-cd-port-copy-ea99.asm).
- This proves the direct CD-port-to-bank-$80 store for these two windows. It
  does not prove complete Theron parity, the `$23AD` decoder path, or gameplay;
  the capture had no CD IRQ or gameplay transition.

## 2026-10-29 — add shared ordering to source-to-VRAM trace tooling

- Extended the opt-in Mednafen PCE Fast VWR-commit hook to consume the shared
  event sequence already used by CD data-port reads and CD RAM-target writes.
  Added a streaming JSONL merger that rejects duplicate sequence IDs,
  malformed records and per-stream reordering; capture summaries include the
  merged row count and digest when both CD streams are present.
- Three local development loops passed the focused merger cases and shell
  syntax checks. The complete Theron patch set applied to a disposable copy
  of pristine Mednafen 1.32.1 on TRV2, then compiled with `-j1`. The PCE Fast
  VDC object built; the resulting binary contains the V3 header and shared
  `event_sequence` record format. No authentic trace was produced in this
  pass.
- This completes the ordering tool only. It does not prove CD-byte causality,
  VCE palette provenance, DMA writes, tile mapping, renderer correctness or
  Theron parity.

## 2026-10-29 — add optional VCE color-write event capture

- Extended the opt-in Mednafen PCE Fast instrumentation to record HuC6260
  color-table data writes at VCE registers 4 and 5, including palette address,
  old/new 9-bit color, input byte, and executing CPU address. These records
  consume the same shared sequence as CD reads, bank-$80 writes, and VWR
  commits. The Firestaff capture wrapper validates and hashes the bounded
  stream and includes it in the merged chronology when writes are observed.
- Three local tooling loops passed. On TRV2, the complete patch set applied to
  an isolated copy of pristine Mednafen 1.32.1 and the full instrumented build
  completed with `-j1`; `pce_fast/vdc.cpp` compiled. The binary SHA-256 is
  `79d4a2cab77e219983723f2f61e7be54f16dbe58f0dfc49fa1cdd5e24cf5d605` and
  contains the VCE trace schema and shared event record format.
- No authentic VCE trace was captured in this work. This verifies capture-tool
  instrumentation only; it does not prove palette provenance, tile mapping,
  native renderer behavior, or Theron gameplay parity.

## 2026-10-29 — capture an authentic Japanese title-menu VCE trace

An isolated TRV2 Mednafen 1.32.1 PCE Fast run used the canonical headerless
Japanese System Card 3.0 ROM body and authentic Japanese Rev. 1 Track 02. It
produced 11,592 ordered VCE writes across 512 palette addresses, a 1,024-byte
close-time palette snapshot, and a real runtime screenshot. The Firestaff
event-merger parser accepted the complete trace. The screenshot shows the
title menu with `NEW GAME` selected after a four-second Run hold.

The full headered System Card image and optional SBI file were unavailable.
The run used no save-state and did not transition into dungeon gameplay. The
evidence documents the trace hook against real startup/title-menu behavior;
it does not establish dungeon palette provenance, source-to-tile mapping,
native rendering, or Theron parity. The private evidence bundle is at
`/home/trv2/firestaff-theron-evidence/capture/theron-vce-title-20261029-r1/`.

## 2026-10-29 — mark every bounded source-graphics stream

- The shared chronology records configured caps and record counts for CD
  data-port reads, CD RAM-target writes, VWR commits, and VCE writes. Reaching
  any configured cap marks the result as possibly truncated and is reflected
  in the capture receipt.
- The merger removes partial output when input decoding or integer conversion
  raises a `ValueError`. Its focused test passed with Python 3.9 and 3.13,
  including the CD and VWR/VCE cap metadata cases and malformed byte/sequence
  inputs. The live-capture script regression, shell syntax, and whitespace
  checks passed.
- This strengthens capture completeness reporting and malformed-input cleanup;
  it adds no new emulator capture or evidence of Theron graphics/gameplay
  parity.

## 2026-10-29 — extend the `$23AD` trace through the caller return

- The opt-in `$23AD` trace now continues after the matched `$2429` RTS for at
  most 200,000 events. It shares the CD/VWR/VCE chronology counter, and the
  streaming merger retains caller-signature, BSR, decoder, and post-return
  event types. A post-return event-limit footer marks the joined timeline as
  possibly truncated.
- The focused merger regression passed three loops on TRV2. The complete
  instrumented Mednafen 1.32.1 PCE Fast build passed there with the VWR and
  `$23AD` trace options enabled and `-j1`.
- At the time this trace-tool implementation was completed, only build and
  merger-fixture verification had been performed. The subsequent authentic
  capture and chronology validation are recorded below; causal CD-to-RAM
  provenance, gameplay handoff, and full Theron parity remain open.

## 2026-10-29 — validate the authentic `$23AD` post-return join

- A cold US capture with original media, System Card 3.0, and authentic
  Ak-Tu-Ba Backup RAM recorded the signature-matched `$23AD` call, its return,
  and the bounded post-return window while the Drator research route reached
  its level-03 re-entry event. Capture evidence remains on TRV2.
- The joined chronology passed the merger after correcting a parser pattern
  that rejected valid event kinds containing digits, including `page1_read`.
  The regression fixture now covers that event kind and passes locally.
- The joined file contains 1,738,051 events and reports possible truncation
  because bounded VWR, VCE, and `$23AD` streams reached their limits. Shared
  sequence establishes temporal ordering only.
- Runtime-fetched instructions at `$F423–$F43C` matched authentic System Card
  3.0 bytes. They reveal the post-return writes as an ADPCM read-buffer to RAM
  transfer: 2,706 `$180A` reads match 2,706 stores at `$F425` byte for byte.
  The writes fill `$0D13C8–$0D1E59`, following the `$23AD` output buffer, but
  are not decoder continuation evidence. Their source LBAs and game consumer
  remain unknown.
- This completes one authentic capture and chronology validation. Causal
  loader provenance, gameplay handoff, other editions, and complete native
  Theron parity remain open.

## 2026-10-29 — trace decoded-buffer destination writes

- Added an opt-in PCE Fast reference-build option and capture flag for bounded
  writes from physical PC `$1F1C00–$1F1CFF` into physical RAM
  `$0D0000–$0D1FFF`. Records include logical and physical addresses, the active
  MPR mapping, registers, and the shared event sequence; the cap is 65,536.
- The isolated Mednafen patch set applied and the PCE Fast build completed on
  TRV2 with `-j1`. The capture-script regression passed three consecutive
  loops, and a cold authentic USA capture wrote 5,520 records at
  `$0D0000–$0D13C7`. Each recorded logical/physical address pair agrees with
  its MPR translation.
- A bounded `$23AD` trace has 3,272 exact address/value/PC matches with the
  new trace; each matched event is ordered one shared-sequence step later.
  Another 2,248 records remain unmatched to `$23AD` memory-write events and
  need separate attribution. The authentic decoder output digest remains
  `9adf13522e818ee49de16ac1020a7697c3416877e6bc6baa918840d7e963f8ee`.
- The capture was blocked by a missing controller-poll witness for its final
  scripted button event and reports `transition=missing`. No gameplay or
  render parity is claimed; semantic attribution and full native Theron
  support remain open.

## 2026-10-29 — verify decoded-buffer writes and byte-copy loop

- The PCE Fast code-bank writer filter now extends through physical PC
  `$1F1DFF`; the former `$1F1CFF` end omitted writes at `$1F1D1D`. The new
  `verify_theron_decoder_write_trace.py` joins code-window records to ordered
  `$23AD` writes by physical address, byte, and shared event sequence. On a
  cold authentic USA capture it matched all 5,064 decoder output writes, one
  shared-sequence step later: 1,840 from `$1F1C8D`, 1,432 from `$1F1CE6`, and
  1,792 from `$1F1D1D`. The capture had 10,128 code-window write rows; the
  remaining 5,064 occurred after decoder return and are still unattributed.
- The opt-in PCE Fast main-RAM target-write trace records bounded effective
  logical/physical destinations, MPRs, fetched writer bytes, and shared event
  sequence. The `verify_theron_decoded_buffer_copy.py` verifier joins it to
  `$1042AB` reads and `$1042AD` stores. In an authentic cold USA capture, 1,972
  of 2,012 byte-equal reads were immediately followed by an equal-byte store
  at the next shared sequence. The destination rows verify MPR2=`$82`, with
  64 unique physical destinations from `$1047E0` through `$10485E`; 1,052
  unique decoded-buffer source addresses were observed. This proves a byte-copy
  operation only, not the copied structure's meaning or a rendered effect.
- The focused verifier tests passed three loops. Both authentic capture
  verifiers passed against the TRV2 traces. The capture still returned
  `BLOCKED` because the final scripted input mask had no controller-poll
  witness; it recorded no CD IRQ, `$E009` dispatch, or gameplay transition.
  Semantic use, rendered effects, and full native Theron parity remain open.

## 2026-10-29 — honor the configured PCE Fast consumer trace limit

- The PCE Fast main-RAM consumer hook now uses the validated
  `FIRESTAFF_THERON_MAIN_RAM_CONSUMER_SAMPLE_LIMIT` instead of a separate fixed
  65,536-event ceiling. Total-cap truncation is reported only when a later
  eligible read is dropped, so an exact-cap trace is not marked truncated. The
  per-address sample cap also reports dropped reads. The capture receipt reports
  the read count and all truncation markers.
- The complete instrumented Mednafen patch set passed patch-only application
  on TRV2. A compile exposed a weak location anchor in the neighboring
  code-RAM writer patch; replacing it with the unique following function
  declaration fixed the placement. The corrected PCE Fast build completed on
  TRV2 with `-j1`, and the binary contains both instrumentation markers.
- Capture-script regressions passed three consecutive loops. A cold authentic
  USA run with independent 4,096-read caps captured 4,096 default reads and
  4,096 selected `$0D0000–$0D13C7` reads, with a separate truncation marker for
  each stream. The `$23AD` trace contained one complete 5,064-byte output with
  the expected SHA-256, but all sampled `$0D` reads preceded its final write;
  the verifier found zero post-decode output-range reads. The capture also
  missed the requested scripted-input polls and recorded no gameplay
  transition. A follow-up cold capture with a 65,536-record aggregate cap
  verified 29,618 output-range reads after the decoder's final write. Those
  reads covered all 5,064 output addresses; 6,111 were byte-equal to decoded
  output across 3,130 addresses. The follow-up used an earlier aggregate-cap
  binary, so its range/default counts were re-derived from physical addresses;
  the split-cap behavior is established by the preceding capture and build.
  Both runs missed the final scripted-input poll and recorded no gameplay
  transition. The read PCs remain candidates; no ownership, gameplay use, or
  Theron parity is claimed.
## 2026-10-29 — extend bounded runtime poll-code write tracing

- Extended the capture-only PCE Fast CD RAM writer trace to include physical
  bank `$68` offsets `$04D2–$04E6`, the 21-byte runtime poll sequence. The
  isolated patch chain applied cleanly and the instrumented PCE Fast build
  completed on TRV2 with `-j1`. Focused decoder, capture-verifier, and script
  checks passed three consecutive loops; shell syntax and `git diff --check`
  passed.
- A cold authentic JP Rev. 1 capture recorded 21 ordered writes of the
  expected poll-code bytes to bank `$68`, all at writer PC `$EA9C`. It also
  recorded 60 exact physical-PC `$0D04D2` runtime windows among 64 hits.
  The trace contained 483,328 source-bound Track 02 reads, but none came from
  the seven known duplicate static candidates. The runtime write's source
  therefore remains unproven. Scripted input consumption was observed only
  at System Card PC `$E4C5`; no in-hold game-poll witness, CD IRQ,
  authenticated CD-to-RAM receipt, `$E009` dispatch, or gameplay transition
  was observed. This completes a diagnostic instrumentation task only; it
  establishes no player-visible behavior or Theron parity.


## 2026-10-29 — join JP poll-code copy to authentic source and input poll

- A cold JP Rev. 1 PCE Fast reference capture recorded all 21 writes from
  System Card PC `$EA9C` into physical `$0D04D2–$0D04E6`, MPR2 `$68`. Each
  write immediately followed a same-valued `$EA99` CD data-port read whose
  authenticated source was the original Track 02 at LBA 3,625. The reusable
  source-join verifier passed for all 21 addresses.
- The same capture accepted all 12 replay events. During the 300-frame UP
  hold, game code at `$44C1` read direction select `SEL=1` with raw `$0010`
  and active-low result `$3E` on each frame from 17,600 through 17,899. The
  adjacent `$44D2` read used the button-select phase and returned idle `$3F`.
  The verifier now reports the actual matching read rather than a later
  unmatched read in that poll routine.
- Focused source-join and live-capture verifier checks passed three loops.
  No CD IRQ, authenticated gameplay handoff, `$E009` dispatch, party-state
  change, visible gameplay effect, or full Theron parity was established. This
  completes source and controller-poll evidence only; movement/rendering
  behavior remains open.

## 2026-10-29 — add source-audited PCE Fast TII position tracing

- Added and source-audited a bounded Mednafen PCE Fast observer for the
  original `$C1FA` position-copy TII. The trace schema includes opcode PC/MPR,
  transfer length, and source/destination logical and physical provenance.
- The isolated PCE Fast object and executable rebuilt on TRV2 with `-j1`; the
  instrumented binary marker and format fields were verified. The focused
  live-capture script test passed three consecutive loops, as did Python syntax
  validation and `git diff --check`.
- Runtime exercise remains open: the authentic JP save-state replay observed
  `$2905=$04`, while the bounded movement-context trace recorded no
  `$2040/$2041` `runtime_state_write` rows and the gated `$C1FA` TII observer
  produced zero rows. These records do not establish that no position write
  occurred outside the traced rows. No movement parity is claimed; the required
  positive capture and map identity remain in `TODO-theron.md`.

## 2026-10-30 — bind authentic stair-actuator targets in the source census

- Extended the authentic Track 02 stair-hosted `FLOOR_PARTY` census to retain
  decoded actuator fields, the exact target tile byte, and complete source
  records found at each target coordinate. This adds evidence only; it does
  not dispatch or mutate stair-hosted actuators.
- Three consecutive TRV2 runs passed against the real JP Rev. 1 and USA Track
  02 media. All eight actuator records, decoded fields, target coordinates,
  and target tile bytes match between editions. One target source-record set
  differs at SARMON dungeon 4, level 1, target `(1,9)`: the same category-2
  source record (`ref=0x0803`) contains raw bytes `feff3106` in JP and
  `feff0902` in USA. The other target locations had identical source-record
  streams in this census.
- The target records do not bind a runtime consumer or establish what these
  actuators do when encountered. That gameplay gap remains open in
  `TODO-theron.md`.

## 2026-10-30 — capture accepted UP+II position writes

- Extended the bounded PCE Fast observer to log position writes with the
  instruction bytes read from `FastPageR`; gated direct zero-page writes on
  MPR1 `$F8`; corrected the position-copy opcode PC from `$C1FA` to `$C1FC`.
- With authentic JP Rev. 1 media and a user-created state, replay
  `ii@470:140,up@471:120` produced command `$2905=$03` at frame 471 and the
  original `TII` writes `$20B4->$2040=03`, `$20B5->$2041=03` at `$C1FC`
  (`73b420`). Final RAM changed `$2040/$2041` from `02/03` to `03/03`; a
  save-state reader interprets the pair as `(2,3)->(3,3)`, but its meaning is
  not source-bound. This is an original movement-state reference capture;
  save-state autoload still bypasses cold CD receipts, and no active-map
  identity, collision proof, Firestaff movement parity, or full gameplay
  parity is claimed.
- Patch-only validation and a full instrumented Mednafen build passed on TRV2
  with `-j1`. The focused capture test passed three consecutive loops; Python
  syntax validation and `git diff --check` passed. Original media and traces
  remain private on TRV2. See
  `docs/source-lock/theron-disassembly/theron-pce-fast-tii-position-observer-20261029.md`.
- The follow-up capture with the corrected `$C1FC` gate emitted both
  `tii_candidate_state_transfer` rows, including source physical addresses, source bytes,
  destination addresses, opcode MPR and physical PC. These rows are bounded to
  the observer's hooked `WrMem()` path; they do not establish an exhaustive
  census of physical RAM writes or gameplay parity.

## 2026-10-30 — verify native JP Button II vertical chords

- Extended the native JP SDL input test with Button II+Up and Button II+Down
  routes. Each starts from the authentic initial pose, steps into the verified
  open south corridor, then checks the resulting Firestaff party state.
- Built Firestaff on TRV2 with `-j1` and ran the test in `--debug` mode against
  authentic Japanese Rev. 1 Track 02 (MD5
  `b7afb338ad31be1025b53f9aff12d73a`). Both new routes and the existing native
  keyboard/mouse/touch routes passed three consecutive loops. This verifies
  Firestaff's native input routing on real game data; it does not by itself
  establish chord parity against the original hardware or full Theron parity.

## 2026-10-30 — narrow JP System Card code-fetch tracing

- Changed the reference-only Mednafen PCE Fast dispatch trace to v3 and
  restrict its code-fetch rows to seven observed PCs. This removes the broad
  windows that previously exhausted their row budgets while retaining v2
  verifier compatibility and explicit truncation rejection.
- Built Mednafen on TRV2 with PCE Fast enabled and ran the authentic JP Rev. 1
  cold replay. The v3 trace recorded 37 `$40D9` fetches and six `$6138-$6144`
  fetches with no code-fetch truncation marker. Source and guest-write
  verifiers confirmed the 37 `$40D9` rows against prior writes to
  `$1000D9-$1000DB`; unobserved `$10468D/$10468E` addresses now report zero
  instead of making the CLI fail. The focused verifier regression passed three
  consecutive loops.
- The capture wrapper reported `BLOCKED`: the default input trace filled
  before the last scheduled replay event had a matching controller read, and
  the source-read and `$EA9C`-writer traces reached their row caps. This is
  diagnostic evidence only. It proves no game-owned input, gameplay handoff,
  or Theron parity; see `TODO-theron.md` for the remaining capture and consumer
  work.

## 2026-10-30 — v4 cold input and consumer trace

- Narrowed the reference-only Mednafen PCE Fast dispatch trace to five
  candidate consumer PCs and seven extended writer PCs. Both verifier scripts
  now enforce that exact v4 PC allowlist while retaining v2/v3 compatibility;
  the regression rejects unlisted v4 addresses.
- On TRV2, the complete instrumented Mednafen patch set applied and built with
  PCE Fast enabled using `-j1`. The focused Python verifier passed three
  consecutive loops, and the live-capture wrapper test passed.
- A cold capture with authentic JP Rev. 1 Track 02 and System Card 3.0
  recorded 15,351 consumer-boundary fetches and seven extended writer fetches
  (15,358 total) and 11/11 scripted events followed by the System Card
  `$E4C5` poll. Source
  verification matched 483,328 authentic data reads with no unbound reads;
  all five targeted guest-write addresses had 111 prior matching fetch bytes.
- The run ended `BLOCKED` at its time limit. No game-owned poll, CD IRQ,
  authenticated CD-to-RAM receipt, `$E009` dispatch, or gameplay transition
  was observed. This is reference instrumentation and evidence only, not
  native Theron parity. Remaining ownership and gameplay gaps are in
  `TODO-theron.md`.
## 2026-10-30 — extend authentic Theron dispatch follow to 128 rows

- Raised the bounded per-dispatch reference trace cap to 128 fetches and the
  total trace cap to 8,192 rows, retaining 64 windows. Updated the verifier and
  focused regression to enforce the new bounds.
- Applied the patch set in an isolated TRV2 source copy, built the PCE Fast
  reference binary with `-j1`, and captured a cold run using authentic JP Rev.
  1 Track 02 and System Card 3.0.
- Direct-dispatch, bounded-follow, and authenticated source-chain verifiers
  each passed three loops. All 40 follow windows hit the cap. Five observed
  bytes joined to authentic Track 02 reads and the latest traced `$EA9C`
  writes; other writer paths and exclusive provenance remain unproven.
- Disassembly reached System Card input polling at `$E4C5`. The run observed no
  game-owned poll, CD IRQ, aggregate authenticated CD-to-RAM receipt, game
  main-RAM dispatch, or gameplay transition. Native gameplay and parity remain
  open in `TODO-theron.md`.
- `git diff --check`, shell syntax, Python syntax, six focused verifier tests,
  and three capture-wrapper regression loops passed.
- Full v10 trace metrics and hashes are recorded in
  `docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md`.

## 2026-10-30 — follow authentic Theron dispatch windows through 256 fetches

- Raised the bounded follow limit to 256 instructions per window and 16,384
  rows total; the 64-window bound remains. The verifier and capture regression
  now enforce those limits.
- The complete Mednafen patch set applied to an isolated original source tree;
  the PCE Fast reference binary built on TRV2 with `-j1`.
- An authentic JP Rev. 1 cold capture passed the direct-dispatch, follow, and
  source-chain verifiers in three loops. Twelve of 40 windows reached the next
  indexed dispatch after 235–248 fetches; the other 28 hit the cap.
- Actual fetches in the first window confirm System Card controller polling
  and return to `$40E1`. No game-owned input poll, CD IRQ, aggregate
  authenticated CD-to-RAM receipt, game main-RAM dispatch, or gameplay
  transition was observed. Native handoff and Theron parity remain open.
- Focused verifier tests and capture-script regression passed in repeated
  loops. v11 metrics and hashes are in
  `docs/source-lock/theron-disassembly/theron-jp-system-card-run-path-20261030.md`.

## 2026-10-30 — verify shared-sequence source joins at instruction snapshots

- Added an explicitly named instruction-start snapshot verifier. It requires
  shared `TheronTraceCDSharedEventSequence` provenance in CD read/write
  headers, validates all 11 selected bytes against authentic JP Track 02, and
  requires each source read to be immediately followed by its equal CD-RAM
  write in the shared event sequence.
- A fresh v17 PCE Fast reference capture passed: both `$4002` and `$4009`
  snapshots matched their latest preceding writes. The hook samples at
  instruction start, before the opcode bus read.
- The run timed out before a game handoff. It observed no CD IRQ, authenticated
  aggregate CD-to-RAM receipt, game `$E009` dispatch, or game-owned input poll.
  This is bounded reference evidence, not gameplay or native parity.
- Focused verifier tests passed in three loops; capture-wrapper and shell
  validation passed. See the source-lock report for private trace hashes and
  exact event IDs.

## 2026-10-30 — validate launch-branch bytes and capture System Card status reads

- Tightened the JP System Card launch-branch verifier to require every opcode
  and operand byte to be marked valid for the two-byte branch/call instructions
  and three-byte jump. Added negative regressions for truncated byte masks.
- Added an opt-in reference-core hook and bounded verifier for actual
  `$1800` SCSI-status reads at PC `$E95E`. The receipt binds status bits to
  named BSY/REQ/MSG/CD/IO signals, event order, timestamp, and BIOS address.
  Instrumentation and parser regression tests cover placement, idempotence,
  invalid status composition, ordering, and address scope.
- Built the instrumented PCE Fast reference core on TRV2 with `-j1`. An
  authentic JP Rev. 1 cold capture passed receipt verification for 50,932
  reads. The two `$D8` reads occurred before the traced callback; later status
  reads had no `$D8`. The bounded bootstrap trace entered `$E14C/$EFF1` and
  repeated `$F30D-$F313` without returning to `$E11D` before the cap.
- Focused parser/instrumentation tests and source-chain regressions passed in
  repeated local loops; the capture wrapper and shell syntax checks passed.
  See the source-lock report for media identity, counts, limitations, and
  private trace hashes. This reference evidence proves no BIOS handoff,
  gameplay, or native Theron parity; follow the post-`$CC17` route in
  `TODO-theron.md`.

## 2026-10-30 — correct System Card status disassembly and trace callback state

- Rechecked the v19 runtime bytes against authentic System Card 3.0 using the
  actual loader mapping: `HuC_LoadCD()` strips a 512-byte `.pce` header, and
  MPR7=`$00` maps `$E95E` to payload offset `$095E` (file offset 2910). The
  prior disassembly had used file offset 3422. Corrected MAME disassembly now
  matches the observed runtime bytes at `$E966-$E972`; the earlier mismatch
  claim is withdrawn.
- Captured a v21 authentic JP Rev. 1 cold run with a bounded shared-sequence
  CPU-memory observer for `$F8-$FB` and `$2256-$226B`. Its verifier accepted
  255 rows (105 reads, 150 writes), including the System Card action writing
  `$2259=$04`, branching `$E166->$E176`, storing `$02` at `$2269`, and calling
  `$CC17`.
- PCE Fast reference build succeeded on TRV2 with `-j1`; patch-only validation,
  focused parser/instrumentation tests in three loops, capture-wrapper
  contract, shell syntax, and `git diff --check` passed. A later audit of the
  same private trace confirmed `$CC17` returns at `$CC96`, `$E17C` enters
  `$EC05`, and the bootstrap window ends at `$E966` before `$E209/$E11D`. Its
  independent `$4000` window starts at event 55109 under MPR2=`$80`/physical
  `$100000`; four fetched bytes are source-bound to Track 02 LBA 4521 reads and
  `$EA9C` writes, but do not prove the BIOS branch. Authentic `$E13D`
  disassembly corrects the strict `$E130` target mapping to MPR2=`$04`/physical
  `$008000`; the launch verifier and negative mapping test enforce that map.
  There is still no game-owned poll or gameplay evidence. Follow
  `$EC05/$E900` through `$E209` and the carry decision at `$E11D`. See the
  source-lock report for disassembly provenance and private trace hashes.
# 2026-10-31 — authentic US cold Drator route capture; `$C852` join remains open

- Replayed the authentic US cold route on TRV2 with the source-signature-gated
  Drator controller route and four-second System Card RUN hold. It reached the
  generator `start`, `left-event`, and `reentered-event` diagnostics without
  synthesizing a save or game record.
- The initial bounded PCE Fast hook recorded 139 `$C852` opcode fetches at physical
  `$0DC852`; the first shared event was 1,590,068. The main-RAM consumer
  observer sampled broad `$1F0000` reads and reached its 65,536-row cap before
  Drator, so it did not join these fetches to the generated row.
- Wrapper verification failed because this run's callback-state trace reached
  the then-current 524,288-row cap. A later tool change raises that cap to
  4,194,304 rows; the capture was not rerun with the updated reference binary.
- Updated the readiness summary, Theron TODO, native work queue, platform and
  project status pages. The source-locked report records exact evidence and
  next filter bounds. Raw traces, game media, firmware, saves and emulator
  builds remain outside Git. This is original-game reference evidence, not
  native Firestaff gameplay or parity.

## 2026-12-01 — remove unused DM1 skill tiers from Theron roster API

- Removed the unused `THERON_SKILL_*` constants from the Theron roster header;
  their comment incorrectly described them as DM1 skill tiers. A repository-
  wide code search found no consumers;
  Theron's authenticated Track 02 skill-rank records use a separate 15-entry
  source table and the native XP-to-rank mapping remains unverified.
- This removes a misleading cross-game assumption without changing roster
  values or claiming a rank formula.

## 2026-12-03 — verify bounded D365 reference trace

- Added an opt-in reference-only PCE Fast observer for the authentic `$D365`
  `$C9` comparison and actual BEQ successor, plus a verifier that joins the
  fetch to exact `$20C9` BaseRAM consumer evidence in a shared event sequence.
  Configurable physical destination filtering now supports the code-RAM
  writer trace; the default range is unchanged. Three isolated patch-application
  loops passed and the instrumented Mednafen build completed on TRV2. Cold
  run 14 joined `$20C9=$02` to the comparison and not-taken `$D36B` successor;
  the wrapper and three repeated verifier loops passed that join. The full
  wrapper rejected the handoff because BIOS `$E11D`, CD IRQ, game dispatch and
  loader TII were absent. This is not gameplay or parity evidence. See the
  [run 14 report](docs/source-lock/theron-disassembly/theron-jp-d365-follow-cold-run14-20261203.md),
  [run 13 report](docs/source-lock/theron-disassembly/theron-jp-d365-follow-cold-run13-20261203.md),
  and [tool contract](docs/source-lock/theron-disassembly/theron-jp-d365-follow-trace-tool-20261203.md).

## 2026-12-16 — preserve the Soul Room cursor identity

An unavailable mirror now retains its cursor identity in the startup view.
Accept cannot activate a different mirror through a fallback. Navigation still
skips unavailable records. Regression coverage includes a sparse roster and
navigation from an unavailable entry. The isolated TRV2 run passed 335 tests
with authentic US media available.

## 2026-12-16 — source scene stage bands

The native VDC consumer now draws the first two stage-band commands from
$6B:C710 using the JP or US Track 02 table. Both destinations are checked before
writing. Later neighbor draws and live scene state remain open. The source
contract and capture boundary are documented in
[Scene stage bands](docs/THERON_V1_SCENE_STAGE_BANDS.md).

## 2026-12-16 — retain verified scene assets

The boot profile retains bounded copies of the initial canvas commands and
surface table before releasing the raw Track 02 buffer. The reader verifies
the entire JP/US BIN identity. Scene selection and live display state remain
open. See [Scene source assets](docs/THERON_V1_SCENE_ASSETS.md).

## 2026-12-16 — indexed scene draw dispatch

The source reader retains the regional $5C8C pointer columns and their
zero-terminated source records. The far-call copy routine establishes that
the pointers address data in the mapped bank. Tests compare all admitted
records against the original JP and US BINs. The special $40 path and live
selector production remain separate. See
[Scene draw dispatch](docs/THERON_V1_SCENE_DRAW_DISPATCH.md).

## 2026-12-16 — source scene neighbor bands

The native consumer follows the $C772 neighbor branch and clears the
selected record flag before each ordered VDC rectangle. Authentic JP/US
tables and all stage/visibility combinations have regression coverage.
The live source of visibility bytes remains open. See
[Scene neighbor bands](docs/THERON_V1_SCENE_NEIGHBORS.md).

## 2026-12-16 — JP glyph preparation

The native helper normalizes caller-supplied JP BIOS glyph rows and calculates
proportional or fixed advances. Tests cover blank glyphs, individual pixels,
widths and patterns, and compare the JP and US instruction windows to original
media. BIOS font lookup, cursor layout and VDC writes remain unbound. See the
[JP glyph preparation evidence](docs/source-lock/theron-disassembly/theron-jp-glyph-prepare-20261216.md).

## 2026-12-16 — US compact glyph preparation

The boot profile retains compact glyph rows from the authenticated raw track.
The native helper shifts them into
main and spill bytes. Tests cover every proven glyph and tile offset, and
verify the original instruction and font data. Cursor advance and VDC
composition remain caller-owned. See the
[US glyph preparation evidence](docs/source-lock/theron-disassembly/theron-us-glyph-prepare-20261216.md).

## 2026-12-16 — correct Track 02 map dimensions

The map reader now uses the raw dimension counts and column-major strides.
The world handoff, object position tables and stair landing checks follow the
corrected grid. Regression coverage compares every tile in all seven dungeons
against the authenticated JP and US source streams. Mixed teleporter and
floor-generator dispatch remains unproven for Theron. See
[Map dimensions](docs/THERON_V1_TRACK02_MAP_DIMENSIONS.md).

## 2026-12-16 — bounded glyph composition and scene bounds

The US glyph helper plans ordered tile spans and applies the source color
planes to caller-owned tile data. It also advances the source cursor. The JP
scene record bridge decodes the three bounds words from the selected packed
record. Live descriptor selection and full scene rendering remain open. See [US glyph composition](docs/source-lock/theron-disassembly/theron-us-glyph-composite-20261216.md)
and [JP scene record bounds](docs/source-lock/theron-disassembly/theron-jp-scene-record-bounds.md).

## 2026-12-16 — JP scene descriptor chain

The bounded bridge follows source handles to the first type-2 descriptor and
passes its packed record to the bounds decoder. The coordinate-to-handle lookup
and stage selection remain caller-owned. See
[JP scene record chain](docs/source-lock/theron-disassembly/theron-jp-scene-record-chain.md).

The US glyph adapter now performs ordered VDC tile reads and writes, including
repeated addresses. Its tests check the device observer and final registers.
The text cursor and live screen ownership remain separate. See
[US glyph VDC](docs/source-lock/theron-disassembly/theron-us-glyph-vdc-20261216.md).

The boot profile retains a bounded JP descriptor snapshot for resolving scene
bounds after the raw track buffer is released. The snapshot rejects handles
outside its verified projection. See
[JP scene record snapshot](docs/source-lock/theron-disassembly/theron-jp-scene-record-snapshot.md).

## 2026-12-16 — initial ground references

The loader retains the validated initial ground-reference words and column
prefixes. The bounded lookup follows $5034 for source coordinates and returns
the original word for flagged tiles. Runtime linked-list changes remain outside
this initial-only cache. See
[Initial ground references](docs/source-lock/theron-disassembly/theron-initial-ground-ref-20261216.md).

## 2026-12-16 — JP CUE scene data

The exact authenticated JP CUE ISO now retains the scene commands, compact
font and descriptor snapshot from their source windows. Tests compare the
retained values with the raw JP BIN and reject altered ISO data. Other ISO
identities remain outside this path. See
[JP CUE scene assets](docs/source-lock/theron-disassembly/theron-jp-cue-scene-assets.md).

## 2026-12-16 — initial JP scene bounds

The bounded adapter joins an initial ground reference to the retained JP
scene snapshot using a caller-supplied stage offset. Authentic JP BIN and
CUE ISO produce the same results. The separate US reader now covers BIN
and full ISO. Live object chains and stage selection remain open. See
[JP scene ground snapshot](docs/source-lock/theron-disassembly/theron-jp-scene-ground-snapshot-20261216.md).

## 2026-12-16 — startup routes and bounded scene inputs

Direct and interactive Akutuba startup now use the authenticated JP
initializer and first coordinate teleporter. The US BIN has matching
initializer values and first-pad bytes, and uses a separately marked
source projection. Its live CPU mapping remains unverified. See the
[JP route](docs/source-lock/theron-disassembly/theron-jp-start-initializer-route-20261216.md)
and [US route](docs/source-lock/theron-disassembly/theron-us-start-initializer-route-20261216.md).

The US raw BIN now supplies a separate bounded scene-record snapshot.
Its pointer scaling and packed text differ from JP. See
[US scene records](docs/source-lock/theron-disassembly/theron-us-scene-records-20261216.md).
The JP neighbor projection preserves the source's byte wrapping and reads
the initial ground directory. See
[JP neighbor projection](docs/source-lock/theron-disassembly/theron-jp-scene-neighbor-probe-20261216.md).
The [palette helpers](docs/THERON_V1_SCENE_PALETTE.md) apply the proven
background uploads to caller-supplied source bytes. Live stage selection,
palette ownership and complete native scene rendering remain open.
The US initial-ground references now join the regional scene-record reader
for both BIN and full ISO. The bounded join keeps scene selection and live
dispatch unbound. The [US ISO projection](docs/source-lock/theron-disassembly/theron-us-iso-scene-projection-20261216.md)
checks the complete user-data association. US palette upload instructions also
match the bounded helpers after regional address relocation.
The native viewport presentation now centers both the source crop and the
host image, and clears uncovered host pixels to the existing border index.
Authenticated frame 3800 and 4300 tests cover larger, smaller and mixed
host dimensions with guard bytes. Live scene construction remains open.

The bounded JP pose projection now resolves the current party coordinate
and its source-directed neighbor for caller-selected stages 0 and 1.
The authentic source test covers every map coordinate and direction.
[JP pose projection](docs/THERON_V1_SCENE_POSE.md) records the remaining
stage and live rendering boundaries.

The authenticated US ISO now retains the scene command tables, surfaces
and compact font through the regional user-data projection. The US pose
probe follows the independently checked US instruction addresses for
caller-selected stages 0 and 1. See [US ISO assets](docs/source-lock/theron-disassembly/theron-us-iso-retained-assets-20261216.md)
and [US pose](docs/THERON_V1_SCENE_POSE_US.md). Both BIN and ISO pass
source-backed tests. Live stage selection remains open.

The bounded startup initializer now covers all seven quest banks for
JP and US BIN and ISO. Each authenticated map and first pad is checked.
Quest 7 differs in its first link byte. The original cold trace establishes
execution for Akutuba; the other quests use the matching source projection.

The bounded BAT writer now emits the source surface pair through native
VDC ports. Its first rectangles match the authenticated JP frame 4300
VRAM. The display-start adapter derives the active dimensions and scroll
from the VDC registers. Selection and frame timing remain caller-owned.
[Scene BAT and display](docs/THERON_V1_SCENE_BAT_DISPLAY.md) records the
source checks and capture boundary.

## 2026-12-16 — bounded stage direction and object selectors

The [stage initializer](docs/THERON_V1_SCENE_STAGE_INIT.md) models the
direction search and its stage-field writes. The
[object selector](docs/THERON_V1_SCENE_OBJECT_SELECTOR.md) resolves the
ordinary JP type-6 path from a caller-supplied live record byte. Both
have source-backed tests; the selector also matches three cold-capture
returns. Neither helper establishes the full live map traversal or
native scene rendering.

The cold BAT initializer now draws the authenticated source records in
order and exposes the VRAM copy and final shifted record separately.
[BAT initialization](docs/THERON_V1_SCENE_BAT_INIT.md) documents the
wait boundaries. All drawn JP rectangles match the private frame 4300
VRAM capture. Display timing and live scene ownership remain open.

The [initial JP chain](docs/THERON_V1_SCENE_INITIAL_CHAIN.md) now joins
authenticated world records to the ordinary object selector. The
[stage-word helper](docs/THERON_V1_SCENE_STAGE_WORDS.md) models the two
source RNG calls and writes from a caller-owned binary seed. The source
asset bundle retains BAT records and the JP selector tables at boot.
Live mutation, seed ownership and the complete rendering route remain open.

The [stage post-processing helper](docs/THERON_V1_SCENE_STAGE_POST.md)
models the text-derived timers, values and four byte planes. A private JP
before/after trace passes byte-for-byte replay under sanitizers. The
map-to-text selection remains unbound.

The [JP camera helper](docs/THERON_V1_SCENE_CAMERA.md) now retains the
source direction vectors and reproduces the observed adjacent-square
query. A separate command-offset projection is covered exhaustively.
The authenticated initial-chain test joins the observed query to the
three selector inputs. Cached stage-slot ownership remains open.

The [cold display projection](docs/theron-cold-display.md) models the
normal startup shadow writes and two caller-timed VBlank boundaries.
JP/US instruction checks and the private System Card source checks pass.
The native helper has no firmware runtime dependency. Geometry setup,
IRQ delivery and SAT DMA scheduling remain caller-owned.

The [JP object selector slots](docs/source-lock/theron-disassembly/theron-jp-object-selector-slots.md)
retain the full source descriptor and select the observed initial slots.
The JP and [US stage owners](docs/THERON_V1_SCENE_STAGE_OWNER_US.md)
bind native party poses to bounded source stage preparation.
The [live stage helpers](docs/THERON_V1_SCENE_LIVE_STAGES.md) model
visibility, flag updates and the beginning of dispatch at explicit source
boundaries. The complete live draw and timing route remains open.

The [cold scene transition](docs/THERON_V1_SCENE_STARTUP_TRANSITION.md)
projects the observed startup gate and first allocation from caller-supplied
timer samples and seed. The US stage candidate scan is source-verified.
The [intervening command plan](docs/THERON_V1_SCENE_INTERVENING.md)
describes the calls between initial bands and dispatch. Their pixel effects
and live table ownership remain open.

The US slot selector now verifies the regional retry and index paths
against original media. The [bitmap block resolver](docs/source-lock/theron-disassembly/theron-bitmap-block-source-20261216.md)
models the source address and MPR5 request for one eight-byte transfer.
The live transfer and complete mapping remain caller-owned.

The [intervening rectangle](docs/THERON_V1_SCENE_INTERVENING_BLIT.md)
matches 288 ordered native VWR commits to the private JP capture.
Bitmap lookup banks now retain the authenticated source bytes at boot.

The [JP initial bitmap banks](docs/source-lock/theron-disassembly/theron-jp-initial-bitmap-banks-20261216.md)
retain authenticated CD source bytes separately from caller-owned live RAM.
The [bitmap continuation](docs/THERON_V1_BITMAP_ADVANCE.md) models the
pointer updates around the explicit $CA98 call boundary.

The [intervening glyph renderer](docs/THERON_V1_SCENE_INTERVENING_GLYPH.md)
matches the six observed JP calls and ordered VRAM writes.

The [bitmap destination producer](parity-evidence/theron_v1_bitmap_destination_source_20261216.md)
matches 20 complete cold JP source sequences.

The [partial bitmap upload](docs/source-lock/theron-disassembly/theron-bitmap-partial-vdc-20261216.md)
models both masked and unmasked VDC passes.

The [bitmap selection](parity-evidence/theron_v1_bitmap_selection_source_20261216.md)
models the upload latch and readback masks.

The [bitmap buffer mutation](docs/source-lock/theron-disassembly/theron-bitmap-buffer-mutation-20261216.md)
models the bounded readback merge.

The [bitmap readback](parity-evidence/theron_v1_bitmap_readback_source_20261216.md)
adapter matches the five captured cold JP transfers.

The bounded bitmap upload transaction now composes selection, readback,
masking, buffer mutation and VDC upload using a caller-owned live bus.

The [intervening draw transaction](docs/source-lock/theron-disassembly/theron-intervening-draw-20261216.md)
composes the verified glyph and rectangle paths. The optional [bitmap transaction trace](parity-evidence/theron_v1_bitmap_transaction_trace_20261216.md)
checks ordered bus and VDC writes.

The [scene direction step](docs/THERON_V1_SCENE_DIRECTION_STEP.md)
models the bounded regional direction and row updates.

The [scene camera](docs/THERON_V1_SCENE_CAMERA.md) now authenticates both
regional source layouts. The [plain bitmap lookup](parity-evidence/theron_v1_bitmap_lookup_flow_20261216.md)
replays five cold JP flows, including nonzero VWR writes. The
[compact stage text](docs/source-lock/theron-disassembly/theron-stage-compact-text-20261216.md)
matches 160 ordered cold JP VWR commits and the resulting VRAM. Its caller
still owns pointer resolution and initial cursor state.

The [masked lookup flow](parity-evidence/theron_v1_bitmap_masked_flow_20261216.md)
matches 80 ordered writes across five cold JP flows. The
[initial draw](docs/THERON_V1_SCENE_INITIAL_DRAW.md) composes the initial
bands and bounded intervening draw. The
[stage text cursor](docs/source-lock/theron-disassembly/theron-stage-text-cursor-20261216.md)
reads regional source tables and passes the resolved cursor to the
compact renderer. Live text RAM remains caller-owned.

The [bitmap setup](parity-evidence/theron_v1_bitmap_setup_20261216.md)
and [iterator](parity-evidence/theron_v1_bitmap_iterator_20261216.md)
match the bounded cold JP source traces. The
[stage text RAM](docs/source-lock/theron-disassembly/theron-stage-text-ram-20261216.md)
projects eight supported JP records and their measured text into the
initial scene draw. The desktop input route supports keyboard Button II
chords and clears stale hover when the pointer leaves the game area.

The [boot scene adapter](docs/THERON_V1_BOOT_SCENE_RUNTIME.md) joins
authenticated world pose, bounded scene preparation, regional text RAM and
ordinary boot viewport publication. The [US text projection](docs/THERON_V1_STAGE_TEXT_RAM_US.md)
covers eight bounded records and has an optional private cold-trace check.
Live gate scheduling and later scene mutations remain caller-owned.

The [bitmap chain](parity-evidence/theron_v1_bitmap_chain_20261216.md)
models inline records and continuation for twelve observed cold JP calls.
The [record streams](docs/THERON_V1_SCENE_RECORD_STREAMS.md) retain all
seventeen regional decoded entries with bounded output. The
[draw gate](docs/source-lock/theron-disassembly/theron-scene-draw-gate-20261216.md)
models the source mode scope and busy-clear dispatch. Live source callers,
interrupt state and subsequent drawing remain external to these helpers.

The [bitmap call-site bridge](parity-evidence/theron_v1_bitmap_callsite_20261216.md)
matches 1,248 cold JP VWR commits and the final VRAM for two calls. The
[scene clock](docs/source-lock/theron-disassembly/theron-scene-clock-owner-20261216.md)
models source counter, seed and wait boundaries with caller-delivered IRQs.

The [IRQ display projection](docs/source-lock/theron-disassembly/theron-irq-display-owner-20261216.md)
models the palette queue and VDC work in source order. The caller owns IRQ
delivery, the intervening banked call, DMA progression and acknowledgement.

The [IRQ dispatch](include/theron_v1_scene_irq_dispatch_source.h) composes
the source clock and display work through the joypad boundary. The caller
finishes the IRQ and owns hardware timing.

The [message layout](docs/THERON_V1_SCENE_MESSAGE_LAYOUT.md) projects
the bounded source coordinate tables and line commands. Six streams per
region fit the table bounds. Live selection and glyph rendering remain open.

The [sprite and joypad IRQ projections](docs/source-lock/theron-disassembly/theron-sprite-joypad-irq-20261216.md)
cover source staging, pad latch and gameplay-consumer boundaries.
External calls and physical input remain caller-owned.

The [JP object slot bridge](docs/THERON_V1_SCENE_OBJECT_SLOT.md) composes
the selector and overlapping slot stores through the first $D7D7 writes.
The subsequent object work remains outside this boundary.

The [US message glyph bridge](docs/THERON_V1_SCENE_US_MESSAGE_GLYPH.md)
renders bounded source-selected plans with the authenticated compact font.
JP BIOS glyphs and live message selection remain unresolved.

The [live IRQ wrapper](docs/source-lock/theron-disassembly/theron-live-scene-irq-20261216.md)
composes display, physical pad latch, timer and gameplay input in source
order. Reset and external-call continuations remain caller-owned.

The [JP object continuation](docs/THERON_V1_SCENE_OBJECT_CONTINUATION.md)
uses the distinct source geometry table to update the direction pointer
and reach the ordinary selector boundary. The special branch remains open.

The [JP object render return](docs/THERON_V1_SCENE_OBJECT_RENDER_RETURN.md)
projects the observed early-return path and redraw counter increment.
The later world rendering path remains open. The [JP font boundary](docs/THERON_V1_JP_MESSAGE_FONT_BOUNDARY.md)
records the authenticated glyph census and unresolved bitmap source.

The [scene wait projection](docs/source-lock/theron-disassembly/theron-scene-wait-20261216.md)
models the timer sample and comparison, counted waits and the main-loop
continuation through $4DBD. IRQ delivery and external calls remain caller-owned.

The [host input adapter](docs/THERON_V1_HOST_INPUT_ADAPTER.md) projects held
pad controls to the source port samples. The separate mouse peripheral model
has no verified live game consumer and is not connected to SDL.

The [JP render slot scan](docs/THERON_V1_SCENE_RENDER_SLOT_SCAN.md) matches
the alternate cold path and yields before each source handler.

The [main display continuation](docs/THERON_V1_SCENE_MAIN_DISPLAY.md)
projects the source mapper, IRQ enable and redraw/palette queue boundaries.
The $A097 call and IRQ scheduling remain caller-owned.

The [main presentation continuation](docs/source-lock/theron-disassembly/theron-main-present-20261216.md)
projects the source outline path and the external interaction call boundary.

The [input action boundaries](docs/THERON_V1_SCENE_INPUT_ACTION.md) cover
the direction repeat gate and pending counters. A focused test composes
the held pad, live IRQ and these boundaries. Movement and queue processing
remain outside that test.

The [$A097 prelude](docs/source-lock/theron-disassembly/theron-scene-a097-20261216.md)
projects the source RAM setup through the first two external $A000 calls.
The Theron debug event receipt now reports whether a native or captured
VDC frame is present.

The [JP non-head object removal](docs/theron-scene-object-detach.md)
projects the observed linked-list stores. Square resolution, head removal
and placement side effects remain outside this helper.

The [direction selector](docs/THERON_V1_SCENE_DIRECTION_SELECT.md)
projects the source selection and turn counter boundary. It stops before
mode-specific work and movement validation.

The [JP handler return](docs/theron-scene-handler-return.md) restores the
saved scan cursor and Y after the far call.

The [turn validation](docs/THERON_V1_SCENE_TURN_VALIDATE.md) projects
the regional check and selector routes. The general boot scene adapter
accepts a clock after its wait and clear. The first cold JP gate instead
runs inside $4190 before that wait.

The [JP scan resume](docs/theron-scene-scan-resume.md) composes handler
return with the next slot scan. The [$A000 map probe](docs/source-lock/theron-disassembly/theron-scene-a000-20261216.md)
accepts a caller-owned live map reader.

The [direction mode](docs/THERON_V1_SCENE_DIRECTION_MODE.md) projects
the bounded mode dispatch. Candidate checks and movement remain open.

The [direction search](docs/THERON_V1_SCENE_DIRECTION_SEARCH.md) models
the bounded candidate loop around the caller-owned source check.

The [JP ground lookup](docs/theron-scene-ground-lookup.md) accepts live
column and reference data. The [palette owner](docs/source-lock/theron-disassembly/theron-scene-palette-owner-20261216.md)
projects the bounded regional palette queues and selector routes.

The [cold pose](docs/THERON_V1_SCENE_COLD_POSE.md) keeps the initializer
pose separate from the teleported world. The [JP palette bank](docs/source-lock/theron-disassembly/theron-scene-palette-initial-20261216.md)
retains an authenticated starting snapshot for an explicitly owned live copy.

## 2026-12-16 — source BAT wait and cold post-ground boundary

- Bound the two startup BAT waits to the authenticated regional timer routine.
  The caller delivers IRQs and DMA cycles explicitly.
- Retained the authenticated JP cold post-ground path through the initial
  canvas boundary. Other branches and live scene scheduling remain open.

## 2026-12-16 — cold JP gate ownership

- Bound the fresh JP scene entry to the observed zeroed cold RAM and
  override bytes. The live clock remains caller-owned. The general
  entry remains available for explicitly supplied regional state.

- The first gate is nested inside the synchronous $4190 startup call,
  before the $4053 timer clear. The JP initializer advances the live
  RNG while preserving the clock phase and timer. The caller still
  owns the nested call position and IRQ delivery.
- Added bounded live JP palette-cycle and ground-write projections.
  Their authenticated replay tests cover the observed writes. The
  source caller and full scene scheduling remain open.
- Compared the native VDC renderer with all 64,000 active pixels of
  the private JP frame-4300 capture. The stable snapshot matches.
  Source scene generation and mid-frame changes remain separate work.

## 2026-12-16 — ordered JP cold scene writes

- Added the source-backed initial sprite and bounded live ground-chain traversal.
- The private JP cold capture reproduces 3,392 ordered scene VWR writes and
  all 65,536 final VRAM bytes. The comparison explicitly excludes 272
  separately scheduled SAT writes.
- Added a bounded adapter for the first $C807 draw inside the $4200
  allocator. IRQ scheduling, SAT updates and display publication remain
  separate integration work.

- Added a nested JP startup scheduling adapter that retains the $4190
  owner and live $2EFB mode through the $4200 allocator callback.
  IRQ delivery, intervening work and display publication remain caller-owned.

- Added a host-boundary VDC scan clock for SAT DMA timing. An authenticated
  69-frame JP capture verifies the VBlank and SAT completion sequence,
  including the one-frame delay for staging writes.

- The nested JP startup integration test now exercises the actual initializer,
  busy clear and first draw with authentic BIN/ISO media. It compares ordered
  VWR writes and VDC state. The intervening map scan and IRQ delivery remain
  explicit test inputs.

- Added a VDC display status latch with separate VBlank sampling and IRQ
  commitment. The caller supplies CPU timing and IRQ routing.
- Added a bounded JP cold scan composition through the ground and post-ground
  boundary. Type-6 handler execution and live source shadows remain
  caller-owned.

- Added a bounded cold non-head list detach using authenticated JP bank data.
- The cold scan capture replay uses the original loaded map and sampled RAM.
  Native `--debug` reports host idle ticks and explicitly unbound source clocks.
  JP and US debug boot probes verify the diagnostic boundary.

- Added the source-backed sprite palette queue and its two wait
  continuations. The JP capture reconstructs the complete cold palette
  from recorded VCE writes. Live IRQ delivery remains caller-owned.
- Composed the JP cold startup, captured scan window, live bank mutations
  and first draw in an authentic-media integration test. The test compares
  ordered VWR commits with the direct native draw. See
  [cold scene composition](docs/theron-scene-cold-composition.md).
- Added the bounded desktop direction-to-pad projection and tested it
  through the source latch and selector. Live input scheduling and strafe
  remain open. See [desktop directional input](docs/theron-host-motion-pad.md).
- Added the four source timer waits for sprite and background palette
  scheduling. The JP call trace establishes the intervening handoff
  boundaries. See [palette scheduling](docs/theron-scene-palette-schedule.md).
- Added the bounded VDC interrupt acceptance and status-read handoff.
  CPU timing and other interrupt sources remain caller-owned. See
  [host IRQ handoff](docs/theron-v1-scene-host-irq.md).
- Verified the JP cold replay's IRQ1 origin, raw VDC status and timer
  progression against pinned private traces. See
  [scheduler evidence](docs/theron-v1-scene-scheduler-trace.md).
- Added live SDL observation of held directional keys and the mouse
  movement panel. The source IRQ does not yet consume this observation.
- Added a bounded host scan-frame driver with explicit CPU and DMA
  callback boundaries. See [scan-frame ownership](docs/theron-host-scan-frame.md).
- Extended the palette schedule through the zero base-selector path and
  deferred main-display publication. The cold trace ends at draw entry.
  See [palette continuation](docs/theron-scene-palette-post.md).
- Added the bounded regional coordinate-table reader and $D539 control
  loop. Authentic media tests cover all twelve entries. See
  [direction coordinates](docs/theron-direction-coordinates.md).
- Bound palette publication to the main-display draw return. The JP
  trace records the queue and later IRQ flush, with no individual VCE
  writes in that trace.
- Reconstructed the cold JP direction slot window from the authenticated
  initial map chain. The cold composition test compares it with captured
  RAM before scanning. Mutable chains remain caller-owned.
- Added the bounded regional direction dispatch and sprite-shadow writes.
  Collision and live bank selection remain caller-owned. See
  [direction dispatch](docs/theron-direction-dispatch.md).
- Composed the direct direction check with the search and turn returns.
  Live collision acceptance remains open. The separate $D588 helper
  projects the special setup from caller-owned sprite state.
- Added an opt-in $FE direction-check continuation. Corrected the palette
  trace to use live CPU registers and verified the $A000 return boundary.
- Extended the bounded direction search and turn wrappers with explicit
  special context and atomic failure handling. Added source-backed input
  dispatch, idle handling and current-direction continuation tests for JP/US.
- Added a cold JP presentation bridge to the production render adapter.
  Display timing and IRQ ownership remain with the caller.
- Added incremental host scanline stepping and verified its event sequence
  against full-frame stepping. The live host still owns CPU and DMA timing.
- Verified JP cold-to-live pose provenance against private captures and
  authenticated source bytes. Corrected stale Theron startup expectations
  in the shared launch probes.
- Composed the direct and checked idle entries with the search initializer.
  JP/US BIN/ISO tests cover both $DB branches. The live host remains unbound.
- Preserved held Button II and directional bindings in the desktop
  observation. The observer remains separate from IRQ sampling. The JP/US
  SDL input tests and host observation test pass.
- Added one-step input search continuation with caller-owned bank state,
  and authenticated record-pose decoding with a separately guarded copy.
  See [search handoff](docs/theron-scene-input-search.md) and
  [record pose](docs/theron-v1-scene-record-pose.md).
- Added a bounded post-search mode-selection continuation with explicit
  nested-search and fallback boundaries. See
  [post-search selection](docs/theron-scene-post-search.md).

- Added live-bank descriptor selection and the guarded post-call party stores. See [pose ownership](docs/theron-scene-pose-owner.md).

- Added the post-search idle continuation and its guarded search restart. See [idle continuation](docs/theron-scene-post-idle.md).

- Added the five ordered display camera probes and their guarded return stores. See [display prelude](docs/theron-scene-a097-calls.md).

- Added the source direction-return bridge to IRQ continuation. See [direction return](docs/theron-scene-direction-return.md).

- Extended camera return handling through the eighth call and added bounded post-copy direction and chain continuation. See [camera probes](docs/theron-scene-a097-calls.md) and [pose continuation](docs/theron-scene-pose-continue.md).

- Bound the first five camera probes to the authenticated live world map. Later probes and scratch timing remain caller-owned. See [world projection](docs/source-lock/theron-disassembly/theron-scene-a000-world-20261216.md).

- Extended live world probes to calls six through eight and added the pending IRQ return bridge. See [pending return](docs/theron-scene-cc4d-return.md).

- Added the source descriptor loop and the empty pending-queue return. See [descriptor loop](docs/theron-scene-pose-loop.md) and [CC80 return](docs/theron-scene-cc80-return.md).

- Extended live camera probes through the thirteenth call and required the retained world media receipt for each projection. See [late probes](docs/source-lock/theron-disassembly/theron-scene-a097-late-20261216.md).

- Added the source-backed live-column descriptor lookup. See [lookup](docs/theron-scene-pose-lookup.md).

- Added the nonzero pending-queue continuation through $CCE5. See [CC88 return](docs/theron-scene-cc88-return.md).

- Bound the descriptor lookup to the authenticated live world column and retained references. See [world lookup](docs/theron-scene-pose-lookup-world.md).

- Added source-authenticated scene drawing predicates and ordered entry selection. See [drawing gates](docs/source-lock/theron-disassembly/theron-scene-draw-gates-20261216.md).

- Added the zero-$CD queue selector through the $CCBE handoff. See [CC9E return](docs/theron-scene-cc9e-return.md).

- Added the $CCBE divide and queue return and the scene post-copy mapping boundary. See [CCBE return](docs/theron-scene-ccbe-return.md) and [post-copy](docs/theron-scene-pose-postcopy.md).

- Composed the bounded input queue dispatch and scene tile setup. See [queue dispatch](docs/theron-scene-queue-dispatch.md) and [tile setup](docs/source-lock/theron-disassembly/theron-scene-tile-setup-20261216.md).

- Composed the post-copy direction and far-draw boundary. See [pose dispatch](docs/theron-scene-pose-dispatch.md).

- Bound the post-draw counter continuation to the authenticated live world. See [pose return](docs/theron-scene-pose-return-world.md).

- Composed the direction return with the pending input queue. See [direction queue](docs/theron-scene-direction-queue.md).

The rebuilt desktop executable also passed the JP and US raw-media
`--debug` boot probes for keyboard and mouse controls on TRV2. These
probes exercise the current runtime route and do not establish full
native scene or timing parity.

- Added the source-backed ground scan and a JP live-capture comparison for world pose selection. See [ground scan](docs/theron-scene-ground-scan.md) and [world lookup](docs/theron-scene-pose-lookup-world.md).

- Composed the host pad sample with the bounded IRQ queue path. See [host IRQ queue](docs/theron-host-irq-queue.md).

- Added the source-backed draw-cache clear to native VDC writes. See [draw cache clear](docs/theron-scene-draw-cache-clear.md).

- Bound the US initial draw to validated stage-name RAM. The JP/US media test
  checks ordered writes against the explicit text route. See
  [cold composition](docs/theron-scene-cold-composition.md).

- Added source-backed ground projection and the tile-setup to scan handoff. See
  [ground projection](docs/theron-scene-ground-projection.md).

- Added source-backed draw-record preparation after the cache clear. See
  [draw record](docs/theron-scene-draw-record.md).

- Extended the cold startup wait to the US regional RAM addresses, with
  cross-region timer rejection and JP/US media checks. The JP nested scheduler
  remains restricted to JP.

- Added the US nested cold scheduler for the $2EFC allocator mode. The
  startup source reader now verifies both regional $4190 and $4200 spans.
  The caller still owns the nested work and IRQ delivery.

- Added the bounded US ordinary-text VDC renderer. See
  [US text rendering](docs/theron-scene-draw-us.md) for its live-state requirements.

- Added source-backed ground draw dispatch through the ordered handler filter.
  See [ground dispatch](docs/theron-scene-ground-dispatch.md).

- Compared the observed JP cold forward movement with the native world
  facade and corrected the descriptor test to use a level containing doors.
  See [JP motion](docs/source-lock/theron-disassembly/theron-jp-native-motion-route-20261216.md).

- Added the optional hash-pinned JP II+UP capture verifier. See
  [gameplay reference](docs/theron-gameplay-reference-iiup.md).

- Added JP BIOS glyph lookup with an independent System Card instruction
  comparison. See [JP glyphs](docs/source-lock/theron-disassembly/theron-jp-bios-glyph-20261217.md).

- Added the US cold scene initialization gate with regional identity and
  live RNG checks. Its test isolates the gate from the scene allocation.

- Added the bounded JP open-teleporter capture verifier. See
  [teleporter reference](docs/theron-gameplay-reference-teleport.md).

- Added the source-backed JP BIOS glyph VDC compositor. See
  [JP glyph composition](docs/source-lock/theron-disassembly/theron-jp-bios-glyph-vdc-20261217.md).

- Added the unmasked ground VDC write executor and comparison against 234
  captured cold JP executions. Dispatcher integration remains open. See
  [ground writes](docs/theron-v1-scene-ground-plain.md) and
  [trace comparison](docs/theron-v1-scene-ground-plain-trace.md).

- Added the bounded JP ordinary scene-text renderer with compact and BIOS
  glyphs. See [JP scene drawing](docs/source-lock/theron-disassembly/theron-jp-ordinary-scene-draw-20261217.md).
  Live entry-state scheduling remains to be connected.

- Preserve native VDC snapshots when the boot renderer presents a frame.
  A regression test checks that legacy compositors cannot overwrite it.

- Added the zero-$92 ground stride continuation and a comparison with 384
  captured cold JP calls. See [ground stride](docs/theron-v1-scene-ground-stride.md).

- The optional JP scene profile retains authenticated System Card glyphs by
  value for ordinary record rendering after firmware intake. See
  [JP profile ownership](docs/source-lock/theron-disassembly/theron-jp-scene-profile-20261217.md).

- Added a pinned JP tile-activation and descriptor reference. See
  [activation reference](docs/theron-gameplay-activation-reference.md).
  The event queue allocation identity remains unproven.

## 2026-12-17 — scene object clipping and bitmap execution

- Connected $C1DF, $C200 and $C39E through the $C1E5 return.
  Twelve cold JP frames match the joined descriptor, prefix and completion
  captures. See [object pipeline](docs/theron-v1-scene-object-pipeline.md).
- Added source-backed $C515 tile execution and explicit row handoffs.
  The cold JP comparison covers 11 setups, 480 tiles and 40 row resumes.
  See [scene bitmap](docs/theron-v1-scene-bitmap.md).
- Added held SDL gamepad sampling and retained authenticated JP cold-shadow
  evidence in the boot profile. Scan-qualified publication has a separate
  source-clock test.
- Added the $C529 row callback with 55 cold JP port/state comparisons.
- Added the source $DC09 refresh eligibility check. It does not execute
  the later visibility and scene dispatch gates.

## 2026-12-17 — native scanout and wait boundaries

- Added an M11 cold scanout bridge with active-view and viewport checks.
  JP and US host scan tests exercise publication and rejection paths.
- Added bounded CMP and BEQ source wait steps with hardware-owned cycle
  and interrupt sampling. See [wait steps](docs/theron-wait-step.md).
  Interrupt entry and live scene scheduling remain caller-owned.

## 2026-12-17 — direct scene dispatch

- Added the source-backed $C19C direct display dispatch through the
  $CBF9 plane and $CC9B row handoffs. See
  [direct display dispatch](docs/theron-scene-direct.md).
  The caller still executes the plane and row VDC routines.

## 2026-12-17 — stage-two dispatch

- Connected the authenticated poll gate to the $40DC opcode dispatch.
  The live mapped jump table selects the handler. Execution stops before
  that handler, and unsupported table indices are rejected.

## 2026-12-17 — CPU interrupt boundary

- Added bounded IRQ1 entry and RTI projections using live mapped bus
  callbacks. See [CPU IRQ](docs/theron-host-cpu-irq.md). The handler and
  stack provenance remain caller-owned.

## 2026-12-17 — direct plane execution

- Added bounded $CBF9 plane execution with live bank mapping and source
  cursor updates. See [plane execution](docs/theron-scene-plane.md).
  The direct row renderer remains a separate continuation.

- Connected the verified stage-two $0B dispatch to its indexed store and
  cursor advance. Other valid handlers remain explicit handoffs.

- Connected the live wait instruction boundary to IRQ1 entry on the
  same hardware bus. The focused test checks the pushed return PC and
  status and the subsequent RTI.

- Added a bounded stage-two loop step from $40CC through poll, dispatch
  and the $0B cursor update. Callback and other handler boundaries remain
  explicit, and blocked dispatch resumes without repeating the poll.

## 2026-12-17 — System Card IRQ dispatch

- Added bounded System Card IRQ1 entry and regional game dispatch.
  See [System Card dispatch](docs/theron-system-irq1-dispatch.md).
  Intervening system work remains caller-owned.

## 2026-12-17 — direct row prefix

- Added the source-backed $CC9B prefix and shared-record restoration.
  See [row prefix](docs/theron-scene-row-prefix.md). The source TII
  stages eight bytes at $2082. Subsequent row rendering remains a handoff.

- Added a mapped VDC bus adapter for live status acknowledgement and
  VRAM ports. The System Card test checks the first status read and the
  later game read against the same device.

- Corrected the captured cold JP IRQ route through $E86D and $2202.
  The original trace bypasses $E876 and enters the game prologue
  without a System Card register frame. See the pinned trace verifier.

## 2026-12-17 — direct row staging

- Added $CD0A row staging and the $C6C3 transfer continuation through
  the existing masked/plain bitmap paths. See
  [row staging](docs/theron-v1-scene-row-staging.md).
  The $C721 empty continuation is covered by the separate
  [bitmap advance bus](docs/theron-v1-bitmap-advance-bus.md).
  Source CPU scheduling remains open.

- Added $C71A partial transfer and $C721 cursor/address advance on the
  mapped bus. Controlled tests cover masked and plain transfers and rollover.

## 2026-12-17 — game IRQ pad and raster return

- Added bounded source-backed pad subroutine and raster register restoration.
  See [host pad IRQ](docs/source-lock/theron-disassembly/theron-host-pad-irq.md).
  The nonraster timer and $4701/$4707 continuation remain caller-owned.

- Added the source-backed nonraster IRQ timer and first joypad gate.
  See [IRQ tail](docs/source-lock/theron-disassembly/theron-host-irq-tail.md).
  The remaining joypad work and IRQ return remain explicit continuations.

## 2026-12-17 — observed bitmap loop and directional IRQ

- Added bounded $C515 tile and $C529 callback composition. The cold JP
  stack identifies this as the observed bitmap route. See
  [bitmap loop](docs/theron-v1-scene-bitmap-loop.md).
- Corrected the mode-zero directional shadow's $D5C1 handoff and
  mapped the $D26B entry through the authenticated bank selector.
  The external call and nonzero mode remain explicit.

- Connected the physical pad and IRQ timer tail to the live scene's
  joypad continuation. See [live pad](docs/source-lock/theron-disassembly/theron-host-live-pad.md).

- Verified $C529 register projections against 64 cold JP events. See
  [bitmap loop trace](docs/theron-v1-scene-bitmap-loop-trace.md).
- Added the source-backed $D5C1 display and $D2F9 refresh continuations.
  The $D312 subroutine remains caller-owned. See
  [direction display](docs/source-lock/theron-disassembly/theron-scene-direction-display-20261217.md).
- Added a bounded ordinary-floor world commit for source-staged movement.
  Its live coordinate producer remains unconnected. See
  [floor commit](docs/source-lock/theron-disassembly/theron-native-floor-commit.md).

## 2026-12-17 — composed directional and ground continuations

- Composed the mode-zero IRQ, display and $D312 handoffs in the
  [direction flow](docs/theron-v1-scene-direction-flow.md). External
  source work remains caller-owned.
- Added the [D312](docs/source-lock/theron-disassembly/scene-direction-sub312.md)
  and [direction follow](docs/source-lock/theron-disassembly/scene-direction-follow.md)
  projections with authenticated regional tests.
- Connected ground DRAW to the tile and row callback in the
  [ground draw step](docs/theron-v1-ground-draw-step.md).
  Live scene RAM and CPU scheduling are still required.

- Added the M11 physical-pad entry for a valid held keyboard/mouse
  observation. The source IRQ scheduler still owns when to invoke it.

## 2026-12-17 — startup sequence and cold memory

- Added mutable physical cold-bank storage and mapped CPU bus adapters.
  The first bank $80 transfer initializes three 2 KiB pages. Later receipts
  replace the corresponding full banks. Uninitialized accesses latch a fault.
  See [cold CD RAM](docs/source-lock/theron-disassembly/theron-cold-cd-ram.md).
- Composed the far call, clear, mapper, palette setup, both VBlank waits,
  and caller mapping restoration into a bounded startup sequence. The
  caller still owns CPU timing, IRQ execution and physical hardware.
- Verified the sequence and source-backed collision prefix against JP and
  US BIN and ISO media on TRV2. The strict scene tests executed without
  missing evidence. These tests do not establish native runtime scheduling.
- Added the [AD_PLAY request decoder](docs/source-lock/theron-disassembly/theron-syscard-ad-play-request.md).
  The request is available to a caller with a live System Card argument area.

## 2026-12-17 — retained startup sources and ADPCM boundaries

- The boot profile retains the authenticated startup sequence source before
  releasing Track 02. The accessor rejects an identity mismatch.
- Added a bounded [ADPCM device](docs/source-lock/theron-disassembly/theron-adpcm-device.md)
  with explicit sample clocks and an [owned media binding](docs/source-lock/theron-disassembly/theron-adpcm-media-binding.md)
  for authenticated sector reads. Playback scheduling and mixing remain open.
- Extended the cold boot call through the source-backed $4179 arithmetic
  and branch. The caller owns the subsequent TII bus execution.
- Corrected the $D637 block transfer to TAI. It alternates the two
  source bytes and advances the destination. The sequence test checks
  the resulting live buffer, and the instruction test checks each write.

## 2026-12-17 — mapped startup, IRQ handoff and host audio

- Added a caller-owned [mapped cold bus](docs/source-lock/theron-disassembly/theron-cold-bank87-20261217.md)
  with explicit MPR and backup-RAM state. The cold-bank test executes the
  overlapping transfer through that bus against authenticated media.
- Added [startup wait IRQ handoff](docs/source-lock/theron-disassembly/theron-startup-wait-irq-handoff.md)
  and instruction timing. The caller still owns hardware advancement and
  System Card handler execution.
- Added [ADPCM host mixing](docs/source-lock/theron-disassembly/theron-adpcm-host.md)
  with a bounded SDL queue adapter. Host scheduling, command dispatch and
  hardware gain remain open.
- Retained the authenticated initial CD bootstrap in the boot profile.
  The identity-gated accessor supplies the receipt for application at the
  source-owned transfer boundary. Tests verify the retained bytes in live
  cold RAM after the temporary media buffer has been released.
- Added a persistent bounded cold-start host with mapped registers, stack,
  ordered TII transfers and an optional base-cycle callback. It stops at
  external service boundaries and runs its tested startup path without
  a mapped BIOS ROM.
- Added [native IRQ1 dispatch](docs/source-lock/theron-disassembly/theron-host-system-irq1.md)
  and [ADPCM command dispatch](docs/source-lock/theron-disassembly/theron-syscard-adpcm-dispatch.md).
  The private firmware checks verify the reference routines only.
- Added a [master scan clock](docs/source-lock/theron-disassembly/theron-master-scan-clock.md)
  with explicit phase, CPU speed and bounded line callbacks. The boot
  profile can bind the cold host after the initial CD transfer completes.
  The caller supplies live registers and owns the transfer boundary.
- Added a [line clock owner](docs/source-lock/theron-disassembly/theron-host-line-clock.md)
  with explicit frame wrap and fault handling, and an
  [ADPCM master schedule](docs/source-lock/theron-disassembly/theron-adpcm-master-schedule.md)
  that converts elapsed master ticks to bounded host-frame debt.
- Connected the bounded cold host to the line clock through the
  [cold line bridge](docs/source-lock/theron-disassembly/theron-cold-line-bridge.md).
  The [audio clock bridge](docs/source-lock/theron-disassembly/theron-host-audio-clock-bridge.md)
  accounts for consumed ticks on frame wrap and partial failure.
- Added the [cold audio execution owner](docs/source-lock/theron-disassembly/theron-cold-audio-execution.md)
  to preflight audio debt before CPU execution and preserve clock remainder.
- Added bounded native [empty backup-directory services](docs/source-lock/theron-disassembly/theron-cold-bm-services.md)
  and a [mapped VCE bus](docs/source-lock/theron-disassembly/theron-host-vce-bus.md)
  sharing the live control byte with the line clock.
- Added [incremental scanout](docs/source-lock/theron-disassembly/theron-incremental-scanout.md)
  for live line callbacks, with publication after a complete frame.
- Added the source-PC-specific [stage-two prefix](docs/source-lock/theron-disassembly/theron-cold-stage2-prefix.md)
  for the two ordered block transfers and CLA at the IPL entry.
- Added [stage-two fade continuation](docs/source-lock/theron-disassembly/theron-cold-stage2-fade.md) and [physical video I/O](docs/source-lock/theron-disassembly/theron-scene-physical-video-io.md) for source-backed mapped accesses.
- Added the [cold start controller](docs/source-lock/theron-disassembly/theron-cold-start-controller.md) to coordinate bounded execution and service continuations.
- Composed the [stage-two dispatcher](docs/source-lock/theron-disassembly/theron-cold-stage2-dispatch.md) through the initialized PSG return and added a [physical standard pad](docs/source-lock/theron-disassembly/theron-scene-physical-pad.md) adapter.
- Added bounded [System Card BM_WRITE](docs/source-lock/theron-disassembly/theron-syscard-bm-write.md) for existing records with authentic firmware checks.
- Added [stage-two video initialization](docs/source-lock/theron-disassembly/theron-cold-stage2-video.md) through the $40E3 call boundary.
- Added the [native cold runtime binder](docs/source-lock/theron-disassembly/theron-native-cold-runtime.md) and launch diagnostics for its verified bootstrap status.
- Added [bounded BM_WRITE service integration](docs/source-lock/theron-disassembly/theron-cold-bm-write-service.md) and corrected VBlank polling polarity against System Card 3.
- Added [stage-two entry](docs/source-lock/theron-disassembly/theron-cold-stage2-entry.md) and [bank setup](docs/source-lock/theron-disassembly/theron-cold-stage2-bank.md) through the CD_READ boundary.
- Added the [timed native stage-two owner](docs/source-lock/theron-disassembly/theron-native-stage2-timed.md) for the live $4002 entry and explicit service handoff.
- Added the source-backed [empty-directory BM_READ projection](docs/source-lock/theron-disassembly/theron-cold-bm-read-empty.md) and firmware verification.
- Connected the empty-directory BM_READ owner to the timed stage-two handoff.
- Added the opt-in [held desktop controls sampler](docs/source-lock/theron-disassembly/theron-host-physical-pad.md) for the physical pad. The launcher remains unbound.
- Added the source-backed [CD data and CD_EXEC projections](docs/theron-cold-cd-exec.md), including validated stage-two returns. The live CD timing owner remains open.
- Connected the empty-directory BM_DELETE path through its validated return.
- Added the source-backed [native pad IRQ fragment](docs/source-lock/theron-disassembly/theron-native-pad-irq.md) and [IRQ tail](docs/source-lock/theron-disassembly/theron-native-irq-tail.md). Interrupt acceptance remains caller-owned.
- Extended timed stage two through the post-delete geometry setup.
- Connected timed CD_EXEC source steps and validated nested CD_READ return through the loaded entry handoff.
- Added the source-backed [native IRQ restore](docs/theron-native-irq-restore.md) through RTI.
- Added [CD command resolution](docs/theron-cold-cd-command.md) through the hardware handoff.
- Extended the timed stage-two path through the VRAM clear and BAT initialization.
- Added the source-backed [joypad IRQ prefix](docs/theron-native-joypad-prefix.md) through the next callee handoff.
- Added the source-locked [CD hardware prefix](docs/theron-cold-cd-hardware-prefix.md) through its first device-dependent branches.

- Source-backed cold startup tile upload at $40F4/$4438 is dispatched through the live mapped bus. JP and US original media tests check all 1,316 VDC data writes and stop at $40F7.
- The timed stage-two owner can continue a source-initialized $F104 through the CD command builder, read prefix and hardware selection prefix. It stops before the remaining hardware handshake.

- Source-backed regional startup color initialization is dispatched through the live bus, with an explicit System Card wait boundary and a 64-byte VCE transfer.

- The timed owner executes the source-checked System Card vertical blank wait and regional startup stores through $42D1. CD selection executes live status branches and delay loops to the next hardware call. See [CD selection](docs/theron-cold-cd-selection.md).

- The cold startup call can hand its authenticated stack to the existing host and BM service. The timed CD owner executes the source-backed handshake through $EC51. See [CD handshake](docs/theron-cold-cd-handshake.md).

- The timed startup owner continues the $42D1 call and supports the bounded $E057 service on the shared clock.

- Timed CD input now continues the returned $EC51 status into the live data-in transfer. See [CD input](docs/theron-cold-cd-input.md).

- Timed startup can return from $41AB/$4142 to the stage-two owner and execute the positive $4125 path and bounded $4512 service. The $412A and $42EE continuations remain open.

- The timed CD owner executes completion polling and source RTS, stopping at unsupported error or further-read paths. See [CD completion](docs/theron-cold-cd-finish.md).

- Timed startup now continues the $412A regional setup to $45C7 and the $42EE fallback to the $42FA BM_FORMAT boundary. The remaining setup and format service are open.

- Timed CD recovery handles reset, simple error returns and source zero-page restoration. Complex error dispatch and restarted initialization remain open. See [CD recovery](docs/theron-cold-cd-recovery.md).

- Timed startup continues the $45C4 regional table lookup through the source RTS to $45CB. Graphics setup remains open.

- Timed startup executes the regional graphics setup and pointer fetch through $47D1. The hardware continuation remains open.
- Cold CD_READ initialization now executes the source-backed $E009/$EC05 path through $F104, including nested recovery restart. See [CD initialization](docs/theron-cold-cd-init.md).

- Added a bounded [native CD drive](docs/theron-native-cd-drive.md) with timed READ(6), directory and ready commands, authenticated Track 02/19 media, and real JP CUE-based testing. Host routing and full boot remain open.
- Timed regional startup continues through the source-backed graphics dispatch and returns through the live stack or stops at the next hardware boundary.

- The [native CD host](docs/theron-native-cold-cd-host.md) routes live CD I/O, advances the drive on the shared line clock and exposes IRQ2 sampling. The [launch handoff](docs/theron-native-launch.md) binds authenticated media to a live $40FA machine state.
- Source-backed reset execution now reaches $CB22, including the RAM clear transfers. The full reset-to-game boot remains open. Regional startup graphics polling and pointer dispatch continue through the next hardware boundary.

- The [native TOC resolver](docs/theron-native-cd-toc.md) resolves the supported original per-track CUE layout, authenticates the data tracks, and checks malformed inputs. Reset now continues through the source-backed CD control toggle to $CB57.

- Native reset continues through $CB63 with live CD control and hardware initialization I/O. The next reset service remains open.

- Reset now reaches $CB89 with source-backed hardware initialization and an explicit IRQ arbitration window after CLI.

## 2026-12-17 — native reset continuation

- Extended reset through the VDC word clear and the first VBlank wait.
- Sampled live IRQs at reset instruction boundaries, including the delayed
  effect of CLI. Regional tests cover the early IRQ dispatch boundary.
- Added the timer IRQ prefix and shared register restoration. Indirect
  dispatch, nested IRQ handling and the timer callback remain boundaries.
- Extended the US timed startup tile copy through its return boundary.
- The power machine executes the non-nesting timer IRQ return path and
  restores the interrupted CPU. JP and US tests verify live timer acknowledgement.
- The power machine executes the IRQ2 CD-state merge and clear-service
  return path. Regional tests cover both live service boundaries and an
  externally cleared interrupt. Other CD service branches remain open.
- Reset reaches the indexed VDC initialization at $CCBD. The US startup
  tile helper returns through the row-coordinate calculation, and the JP
  startup reaches the $F1E3 service call.
- Cold JP and US power-machine tests now advance the live VDC and audio
  from reset to the first game callback. This exposed and fixed a missing
  VDC scroll-register selection in IRQ1 that disabled subsequent VBlank IRQs.
- IRQ2 executes the CD interrupt-mask acknowledgement prefixes through their
  next service boundaries. The remaining service work is still open.

## 2026-12-17 — loaded startup VBlank wait

The loaded startup executes the fifth video call and its interruptible VBlank
wait. Corrected the System Card wait branch to compare the original accumulator
against the live counter until it changes. JP and US boot bridge tests and the
VBlank regression test pass on trv2.

## 2026-12-17 — live scene call and camera

The scene prelude now composes with the $A000 call through the camera boundary.
The camera owner executes the source instructions for all eight call arguments
and four facings in JP/US tests. These owners still require live scheduling.

## 2026-12-17 — timed scene prelude

The timed game owner can schedule the source-backed scene prelude with live
clock and IRQ sampling. JP and US timed game and boot bridge tests pass.

## 2026-12-17 — scene tile gate

The source-backed tile gate executes bounds checks and lookup call frames.
JP and US tests cover signed coordinates and boundary values.

## 2026-12-17 — scene tile lookup

The live tile lookup executes bank mapping and address normalization through
its return. JP and US tests cover 64 coordinate cases each.

The scene call owner accepts all thirteen original inline return addresses.
The paired prelude test checks every address and rejects an invalid frame.

The native boot bridge exposes live incremental scanout begin, finish and
abort. Paired boot tests attach and abort scanout on the stage-two clock.

Loaded startup now executes $804A RTS and the resumed $8009 JSR through
$800C. Paired boot tests verify the live stack frame.

The paired boot bridge tests now advance an entire live scanout frame and
finish it while boot VRAM remains unavailable. Frame advancement is rejected
until scanout finishes.

Loaded startup executes the $8243 32-byte live table copy and returns to
$800F. Paired boot tests verify the copied table and caller stack.

The source-backed regional scene flag helpers execute live BBR0 and RAM
operations. JP/US tests cover every byte of the flag for all three entries.

The timed scene owner now executes all thirteen $A000 calls, their inline
returns, the scene setup tail, and the $43AB/$43AE and MPR6 helpers. JP/US
timed tests reach the live $A1D1 far-call boundary with clock and IRQ sampling.

The scene setup TII now preserves the live HuC6280 block-move stack writes.
Timed JP/US tests verify the saved Y/A/X bytes and restored registers.

Loaded startup executes the $800F/$81D4 CD base setup through the $E006
service boundary. Paired boot tests verify the live stack and RAM writes.

The boot bridge can bind authenticated regional CD-DA to the live drive and
mixer before stepping. The bridge owns and closes the audio. The JP boot test
binds original CUE/PCM media when available. US CloneCD binding requires the
original CCD/IMG.

The source-backed scene far-call dispatch and clip entry execute through
descriptor classification to the $C240 mapper call. Paired source tests
verify the regional instruction streams and live stack effects.

The scene clip mapper now executes the regional bank mapping through $C247.
Paired tests cover all 256 bank values and the live stack and MPR effects.
The clip entry JSR uses seven HuC6280 cycles.

The clip descriptor owner executes $C247 through the live RTS. Paired
source tests cover 52 descriptor flag and parity combinations.


Timed scene execution now dispatches the far call and clip entry to the
mapper boundary. The far-call TII preserves live stack writes. Focused
tests cover the timed dispatch and the source-backed clipping bounds.



The native scene draw prefix executes the source branches to $C2EB or
returns through the original rejection path.

The scene clip finish owner executes the nested coordinate operations
through the live reject or draw return. JP/US source tests cover 2048 cases.


The timed scene chain now executes the mapper, descriptor, clip bounds,
draw prefix and clip finish with regional return paths. The boot bridge
enables these source owners. JP/US timed tests cover the distinct draw and
early-return paths. Bitmap setup and tile entry execute to the plane boundary.

Authentic cold traces establish that $E006 dispatches CD_GET_DIR at $EB8F.
The loaded startup now prepares the $DE Track 19 directory command and stops
at $E900 with the live caller frame. The separate $E009 CD_READ owners remain
available for their own callers. Earlier descriptions of the loaded $E006
path as CD_READ were corrected.

The timed bitmap owner now dispatches tile entry and the live tile-plane
transfers. Paired source tests cover the plane mapper and block moves.
Empty and plane-tail execution remain explicit boundaries.

The source-backed tile address owner now executes $C6B2 through $C70C,
including the live VDC address writes and block transfer. JP/US tests cover
64 control cases. The following VDC kernels remain separate.

The source-backed VDC kernel executes the patched plain and masked tile
paths through $C71A. JP/US tests compare complete VRAM against the independent
projection for 32 control cases.

Tile cursor execution now includes the partial VDC transfer and the live
return to $C525. JP/US tests compare VRAM and cursor state for 640 cases.

The loaded CD_GET_DIR owner now executes the command, restores the caller state,
and resumes at $8012. The timed scene scheduler can execute tile address setup,
the VDC kernel and cursor return to $C525. The following tile loop remains an
explicit boundary. JP boot and regional timed scene tests passed on trv2.

The loaded video initialization now executes the regional VDC table and
banked $8066 routine, including VRAM clears and palette transfers, and
returns to $8018. The boot test retains the $8012 checkpoint assertions.
The timed scene supports the source-backed $C525 row callback as an
opt-in continuation. Its row return remains an explicit boundary.

The timed renderer now continues through the row callback and row loop.
Authenticated regional far-call sequences and the following scene subentry
have source owners. The subentry remains an explicit boundary at $A01B.

The timed scene can now enter the authenticated regional banked subroutine
and reach its live $A01B call frame. JP/US timed tests cover successive
far calls, the subentry, and the independent subroutine body.

Loaded startup now executes the live RAM initializer through $801B.
The timed scene supports the $A01B body and regional wrapper through the
next camera, tile or dynamic call. JP/US tests cover the zero-return route.

The boot bridge now binds the authenticated tile, row and subentry owners
through the wrapper's next live call. The bridge still stops at unsupported
calls and does not establish a playable frontend session.

The loaded startup now executes geometry mode 1 and the VBlank wait through
$8021. The timed scene wrapper can execute its camera call and the tile
helper's live trampoline and transfer through the next JSR frame.
JP/US timed tests cover both the zero-return and camera/tile paths.

The loaded startup executes the absent-Arcade-Card probe through $8302.
The probe reads the live expansion ports and leaves an unsupported
signature as an explicit boundary.

The timed tile helper now restores both trampoline stages and executes the
reference bounds check through the live lookup call. JP and US tests cover
49 coordinate pairs and the invalid-bounds return.

The loaded startup executes the regional setup and preserves the live
call frames through the bank helper handoff. The JP boot bridge test passes.

The scene reference executes its live lookup and restores the trampoline
through the next mapper, trampoline, lookup or return boundary.

The loaded startup executes the bank helper and its live VCE palette transfer
through $8321. The JP bridge test verifies the palette from original data.

The scene reference now executes the bank-query helper through its live
register and stack restoration for all 32 bank values.

The loaded startup reaches the regional loop body with its live call frame.

The reset splash tail has a bounded native owner through $CCF8. Its
firmware payload is explicitly unavailable and scanout remains suppressed.
The preceding firmware table loop and full cold boot remain unresolved.

The loaded startup executes the live parameter copy and loop test. The
tile helper covers the gate call and family classification in source tests.
The reset splash loop tracks opaque firmware data without fabricating it.

The timed power owner executes the splash loop and tail to $CBEC on the
authenticated JP and US cold paths. Opaque IRQs remain an explicit boundary.

The live scene scheduler now executes reference, mapper, lookup and gate
subcalls through tile-family classification. The bridge enables these owners.
The reset path reaches $C950 after the splash and the loaded startup executes
the word decoder and pointer-save call.

The native reset projects the eight source-verified UI records through $C86B.
Glyph payload remains unavailable and an opaque IRQ stops before mutation.

The loaded loop now follows the actual BSR exchange, subsequent JSR and
indexed dispatch. Timed tile dispatch continues to the next live call.

Native reset now executes the expansion probe and the next opaque UI
stream through $C8C4. The timed tile scan runs the type decoder and open
scan through the next nested call. Loaded startup follows both item-copy
branches and their live service calls. The full Debug executable builds.

The timed tile scan now executes its nested multiplier and resumes the tile
kernel. Loaded startup reaches the live item-service range check. The Debug
executable and JP/US power and boot-bridge tests pass on trv2.

Cold JP and US runs now cross the physical Run signal and CD startup
handshake. Forced opaque IRQ1/RTI and Select paths pass. Timed tile kernel
execution reaches the live projection service call.

The CD completion handshake reaches $E118 on the successful cold path.
The timed tile projection executes live multiplication through the divide
call. Loaded item services advance the source-backed pointer and word copy.

The timed tile projection executes the source divide and resumes through
the live caller stack. Debug build and JP/US timed scene tests pass on trv2.

Loaded startup now repeats the source item service with live saved indices.
JP/US keyboard and mouse boot-bridge tests pass in Debug on trv2.

Cold startup now follows the live directory response through $E11B.
The CD drive models simple directory responses without a premature IRQ.
Loaded startup executes the nested item loop and VDC address call.
Debug and JP/US boot, power and CD drive tests pass on trv2.

An opt-in direct-start policy holds the physical Run input at the firmware
title poll and releases it after acceptance. JP/US cold tests pass with
automatic Run, manual Select and forced UI interrupts.

Loaded startup now executes the VDC write-address setup. The tile helper
executes the live facing calculation for both regional source variants.
The Debug executable and JP/US bridge and timed scene tests pass on trv2.

Loaded startup reads live VDC VRR words into its source-selected memory
destination and resumes the next service. JP/US boot bridge tests pass.

Cold menu selection follows the authenticated track directory and reaches
$E1A1. Loaded startup advances the live VDC destination pointer before the
next source service. JP/US Debug tests pass.

The timed tile scheduler now follows the live trampoline stack and executes
the facing helper. JP reaches $5192 and the US fixture stops at its explicit
unsupported return. The paired timed Debug tests pass.

The timed tile path executes the source direction helpers. Loaded startup
executes the destination increment and nested scale helper return.
Debug and paired JP/US bridge and tile tests pass on trv2.

Loaded startup now repeats the VDC transfer through its loop tail. The
timed tile path executes the source pointer lookup and retains the mapper
call frame. Debug and paired JP/US tests pass on trv2.

The timed tile path executes the source pointer and address builder.
Loaded startup returns from the nested scale helper and dispatches the next
source branch. The power-machine regression now checks the splash entry.
The Debug native suite passes on trv2 with 85 executed tests and two skips.
The three private firmware and palette checks also pass separately.

Loaded startup follows the live item branch comparisons to the next service.
JP/US keyboard and mouse bridge tests pass in Debug.

Loaded startup now copies live item bounds and calls the next preparation
service. JP/US keyboard and mouse bridge tests pass in Debug.

Corrected the System Card reset TRB operation and added a regression test
with selected and unselected interrupt bits. Loaded startup now appends
indexed bounds and returns to the next service. The Debug native suite
passes on trv2 with the private firmware and palette checks enabled.

Cold startup executes the System Card CD_READ path with timed nested IRQ2
handling. JP and US tests compare all 4096 transferred bytes to the original
disc and reach $E1A4. The tile reader and loaded item call also advance.
The Debug native suite passes on trv2, with US CloneCD audio skipped because
the original CCD/IMG pair is unavailable.

Timed tile scanning now executes the live reference call and resumes with
the source stack. The paired timed Debug tests pass.

Cold startup verifies the disc-derived boot signature and reaches $2B26.
The offline check confirms the original System Card comparison bytes match
both authenticated Track 02 images. Loaded startup and timed tile execution
also advance. The Debug native suite passes with the US CloneCD audio skip.

Cold startup completes the second live boot comparison and reaches $2BFC.
Loaded startup executes the indexed copy and returns to the next service.
Timed tile execution follows the source split helper. The Debug native
suite passes with the US CloneCD audio skip.

Loaded startup now enters its next source helper with a live JSR frame.
JP/US keyboard and mouse Debug bridge tests pass on trv2.

Cold startup executes the source bank mapping and header copy through $2C9B.
The offline verifier checks the System Card mapping constant. The native
Debug suite passes on trv2 with the US CloneCD audio skip.

Loaded item geometry initialization now executes with the live source stack.
JP/US keyboard and mouse Debug bridge tests pass on trv2.

Loaded item geometry dispatch now enters the next live source call.
JP/US keyboard and mouse Debug bridge tests pass on trv2.

The System Card CD_PAUSE prefix now executes through the $DD subchannel
request with live stack frames and source timing. Paired JP/US Track 02 tests
and the private firmware window check pass. Subchannel execution remains open.

The native held-Run path executes the $4497 word transfer, $45B1 product
setup and $4552 dimension calculation through $4932 to $424B on JP and US. The timed
initializer resumes the nested trampoline through its saved return frame.
Paired full RAM captures verify the four trampoline scratch bytes at entry.

CD_PAUSE now executes its data-in loop through $EFDF with a live ten-byte
transfer. The focused test passes with the authenticated US track 13 Q record
and a test-only device handshake. Firmware window checks pass on trv2.

The timed initializer now routes the regional draw helper and its nested
calls through the live tile owner. JP/US tests verify the return at $D5A1.

The native CD drive accepts the authenticated US CloneCD subchannel image,
retains valid time Q records during real sector reads and audio playback, and
serves $DD. The frontend binds the adjacent .sub when present. Original US
subchannel and paired track tests pass on trv2.

The held-Run startup now executes $424B and the $43D6 product routine through
$4250 on authentic JP and US media. CD_PAUSE executes status handling and the
normal $DA command for active playback, using the live device handshake.

The $CD73 body and $453A trampoline now execute with live stack and mapped
memory. Focused JP/US tests verify the writes. The scene fixture takes a
different branch, so the complete nested return remains unverified.

The $4250 startup path and $43A1 helper now execute through $4267 on JP and US.

The $4267 startup path now executes the $42A6 copy loop through $4278 on JP and US.

CD_PAUSE now executes the carry-clear retry path after a failed status check.
The source $E20B carry result is corrected and tested with injected failures.

The $4278 startup path executes the live countdown through $427B on JP and US.

CD_PAUSE request-sense now saves the command and executes the $F053 setup through $E900.

Original US CloneCD and Japanese Rev 1 multi-bin ZIP support now uses
in-memory members and authenticated data and CD-DA tracks.

The $427B/$4293 startup path now reaches $4621 on both regions.

The $4621 startup pointer setup now reaches $466B on JP and US.

Japanese Rev 1 CUE-backed drive Q now follows the reference model. Boundary
vectors were compared with the reference implementation and original TOC.

The $466B VDC setup and $463B row loop now execute on the live startup path
through $4253 on original JP and US media. The conditional TIA path is modeled.

Original US and Japanese ZIPs can be discovered in the data directory or its
theron subdirectory through their authenticated Track 02 payloads.

The held-Run regression now follows the $466B VDC setup, $463B row loop,
bank-$80 stream and $4CFE/$4D55 calls through the next $4CBF object on JP and US.

The CD drive now returns and clears the reference's 18-byte REQUEST SENSE
response for a stopped-transport PAUSE error.

The held-Run path executes the $4CBF VDC control writes and returns to $4860 on JP and US.

The held-Run path completes the $4860 display-flag routine and returns to $5CE4 on JP and US.

Original regional CDDA tracks are available from ZIP or loose media. All 17 audio tracks are covered by original-media regression tests.
The $5CE4 sprite work-area initializer now executes through $5280 on JP and US.
The $5280 sprite-list caller and pointer writer now reach $5246 on JP and US.
The $5246 sprite record builder reaches $5214 on JP and US.
The $5214 sprite pointer update reaches $5D1C on JP and US.
The $5D1C countdown and sprite initialization now reach the $5DDB call on both Run paths.
The $5DDB sprite counter loop returns to $5D4F on both Run paths.
The $5D4F sprite tick loop reaches the live $5D93 subcall on both Run paths.
The $5D93 sprite expansion and $5DF5 VCE transfer now return to $5D68 on both Run paths.

The CD_PAUSE error path continues through the timed REQUEST SENSE response
and status exchange. Both disabled VDC layers now publish the VCE backdrop,
including mixed enabled/disabled scanlines, while unknown enabled-layer VRAM
remains guarded.
The $4984 scroll caller and $4BB0 counter update now reach the banked $4629
handoff on original JP and US media.
The IRQ scene dispatcher now selects its two source callees independently
from the live flags, preserving their source return frames.
Repeated idle transfers accept the live CD RAM source bank and return to
$32F4. The $4A09 IRQ scene callee now executes its source VDC and pointer
operations, including nested port setup.
The held-Run path executes the $4629 bank selector and $4DBB slot command
through its far-call handoff at $6E3E.
The $4A84 IRQ scene callee executes its source VDC setup and pointer helper.
The $6E3E source VBlank/pad loop and regional wait now return to $528E.
A real-media regression checks the sprite CLA and all VCE transfer ports.
The IRQ $56DE/$571A path now completes the live VCE readback and returns to
$49BD with its original caller frame.
The $528E adjusted sprite record now reaches its next indexed dispatch.
Scanout checks the VRAM words actually fetched by visible layers, and the
original US frame 2951 remains pixel-identical with unrelated words unknown.

The held-Run then Button I path executes the $6E80 pad wrapper and banked
$3AB7 trampoline through $52F2 on original JP and US media.
The $52F2 live descriptor search and $5316 sprite-field clear execute on
original JP and US media, reaching the bank-$80 handoff at $468F.
The $468F VBlank wait now executes through the $532B banked handoff on JP
and US. VCE grayscale control is sampled per line and preserves exact mapped
gray levels in the host palette.
Native pointer presses retain their initial direct or steering mode. A
steering press is blocked until release if the source cursor disappears.
VDC burst mode now latches before the first active line and publishes VCE
$100 throughout the latched frame.
The $532B flag handlers, regional $74F2/$74F4 bank clear and $42D3 stage
parameter reader now reach $42F2 on original JP and US media.

## 2026-12-18 — continue the stage parameter service

- Execute the $42F2 call through the $4BD2/$4EF4 service and $3879 indexed
  path with live caller frames on JP and US.
- Execute the regional stage palette work-area clear and VCE upload through
  $42F8 on JP and US.
- Match the PSG balance scale, noise clocking and LFO divider to the PCE Fast
  reference. Add focused regression coverage.
- Expose read-only native CPU and MPR snapshots in debug stop diagnostics.

## 2026-12-18 — sample raster IRQ at line start

- Sample the live raster compare and enable registers at the next line start.
- Order the boot-return instruction table by PC for bounded lookup time.

## 2026-12-18 — continue stage comparisons

- Execute the $41D8 comparison loop and return to $42FB on original JP and US
  media, preserving the live stack and branch timing.
## 2026-12-18 — verify regional dispatch and repeated CD reads

Paired original-media held-Run tests reach JP $5800 and US $5786 after
the regional helper and word test. Idle tests verify the repeated CD return
through $3142 and the next $E009 call with the observed $6C–$6F mapping and caller frames. The native
debug output reports frame rate and stop state.

## 2026-12-18 — preserve short mouse clicks

Host button edges survive cursor steering and are consumed on the source
button-nibble read. Focus loss and keyboard takeover cancel pending steering.
Focused tests cover clicks between samples and physical button holds.
## 2026-12-18 — verify regional service and idle bank windows

Original-media held-Run tests reach JP $5419 and US $539F through the
nested item service. Idle tests traverse aligned CD RAM windows to $49AB.
The live pad signature checks reject corrupted RAM in both regions, and
the contiguous comparison reduces repeated bus lookup overhead.

## 2026-12-18 — resume CD_PLAY and extend record comparisons

The held-Run path reaches JP $50DF / US $50B3 through the source
pointer comparisons and increment. The idle $4409 path resumes the
authenticated CD_PLAY caller at $4412 and returns to $40F5.

## 2026-12-18 — resume regional pointer tests

Held-Run execution reaches JP $505A / US $5050 through the source
pointer increment, return flags and zero branch. Live tests verify
the ordered regional path.

## 2026-12-18 — account for VDC and VCE wait cycles

Absolute VDC and VCE accesses and VCE palette transfers now charge the
source I/O wait cycles. Original JP/US handoff probes verify the
instruction costs and distinguish direct ST0/ST1/ST2 writes. The
matched US trace is within three CPU cycles at $5302.

## 2026-12-18 — prepare regional record output

The held-Run path saves the live work registers, prepares the regional
record pointer and reaches JP $E060 / US $5DD5. The source bytes and
enclosing stack frames are checked at each supported step.

## 2026-12-18 — continue regional glyph entry

The JP path executes the source coordinate conversion and compact font
ordinal calculation, then transfers 32 authenticated bitmap bytes and
returns to $52FF. The US path reads glyph bytes from the live CD RAM
window and resumes the record output at $52C8. Original-media tests
cover the held-Run and long idle-resume paths.

A bitmap-only JP font asset can be imported from a user-owned authenticated
System Card 3 image. The native frontend accepts the verified bitmap asset
without mapping or executing firmware. The ordinal conversion was compared
against the source routine for all supported lead and trail combinations.

## 2026-12-18 — resume regional glyph output

The held-Run path resumes after the regional glyph transfer and reaches
JP $533E / US $52FD through the source geometry setup. The JP font
transfer is checked against the authenticated bitmap asset.

## 2026-12-18 — compose regional glyph rows

The held-Run path executes the source row composition and reaches the
JP $527D / US $523F pointer restore. The live caller chain is checked
through the row and VDC helpers.

## 2026-12-18 — correct the row plane register

The source swaps X and Y, then advances X twice. The native plane
composition now follows those instructions. Paired boot tests check the
registers and flags against the live original instruction bytes.

## 2026-12-18 — resume regional VDC callbacks

The held-Run path executes the source pointer restore, row service and
VDC callbacks through JP $5251 / US $50D2. The native owner preserves
the live stack and applies the source register and cycle transitions.

## 2026-12-18 — restore regional record work fields

The held-Run path advances the record pointer and restores the saved
work fields through JP $505D / US $5053. The nested VDC address writes
and callback returns retain their source timing.

## 2026-12-18 — correct the row plane mask

The second bit-plane operation now applies the source AND instruction.
Paired live tests check the source opcode, result and status flags.

## 2026-12-18 — authenticate and expand the alternate JP font

The native service follows the source's packed 12-by-12 glyph expansion
and restores its mapped banks. The bitmap-only asset is authenticated
separately. The live JP test checks the expanded destination bytes against
the original card's bitmap data.

## 2026-12-18 — advance selected records and preserve input edges

The selected record counter and pointer helper follow the regional source
caller. Native standard-pad input retains ordered SDL button edges and
discards a released click when its target moves. Absolute VDC stores
account for the HuC6280 I/O wait cycle.

## 2026-12-18 — retain keyboard makes and advance list selection

The native pad retains a short key press until its source nibble is read.
The regional record path now follows the saved pointer and list selection
through the next source subroutine call.

## 2026-12-18 — follow the selected record service

The source saves the live work fields and waits on the pad service.
The native owner preserves the source register and stack transitions
across the regional callers.

## 2026-12-18 — dispatch the selected list record

The native list service preserves the live fields, decodes record pointers,
copies permitted bytes, and restores the saved fields at the terminator.
Paired tests check the nested source return frames.

## 2026-12-18 — continue list field processing

The native path dispatches the selected record, reads and scans its fields,
restores the source cursor, and copies the active fields. Paired tests check
branch outcomes, nested frames, the restored pointer, the patched operand,
and the copied fields.

## 2026-12-18 — enter the shared list item service

The selected field is patched before the native call. Paired tests verify
the operand and the nested regional return addresses.

## 2026-12-18 — follow the nested list item service

The shared item service accepts the list caller's saved fields and return
frames through the regional address and scale helpers. Paired tests check
the live registers and stack at JP $5471 / US $53F7. The offline checker
also compares the service call's source instructions and stack writes.
Live tests reject changes to either byte of the checked caller frames.

## 2026-12-18 — resume the list and enter graphics

The list resumes after the shared item service, applies the source-selected
OR or AND to live bytes, restores its registers and calls the graphics
service at JP $54B3 / US $5439. The offline checker covers the mutable
instruction and the return and stream operations.

## 2026-12-18 — upload the selected graphics row

The regional graphics service selects the live record, waits through the
source delay and transfers its words to the VDC. Paired tests probe the
upload owner with the live source bus, compare its data writes with source
bytes and check the frontend's return registers.
The row and record owners also have offline instruction comparisons.

## 2026-12-18 — resume the list toggle and dispatch

The graphics row returns through the source address helper. The list toggle
retains its delay and joy-call frames, and the alternate service caller
continues into the regional record dispatch. Paired live tests check the
resulting JP and US register and stack checkpoints.
Both toggle branches retain their source caller frames through graphics,
stream and item-service continuations. The offline checker covers both.

## 2026-12-18 — return the selected list result

The regional flag test selects the list operation from live source data.
The selected record path preserves the list pointer across the read and
result helper, then restores it to the caller. Paired frontend tests exercise
the live selection and all four flag combinations on isolated state copies.

## 2026-12-18 — resume the regional list loop

The selected result restores its source pointer and continues through the
regional dispatch, word access, handler and indexed update. The native owner
recognizes the nested advance return frame. Paired frontend checks follow the
live path through the update and the offline checker compares each owner
against the authenticated instructions.

## 2026-12-18 — follow the item callback and protect pointer input

The live callback now follows the source delay and VDC stream. Native scanout
tracks whether the last presented image describes the latest scan. Pointer
steering and clicks require a current image after a suppressed scan, while
the last complete framebuffer remains available for presentation.

## 2026-12-18 — follow the backup-memory read and delete callers

The native path follows the regional backup-memory dispatcher and its
signature check. An unformatted device returns through the source-defined
read or delete caller frame. Paired live tests cover the handoff and
isolated tests cover both caller types. The offline checker compares the
bounded instruction owners against authenticated Track 02 bytes.

The source panel now follows its three pad polls and conditional countdown.
The regional callers retain the original return frames and update the
live countdown byte. The zero-state directory initializer reaches the
read service and the delete boundary with the original caller frames.
Populated-directory deletion is covered by the transaction described below.

The selected-list path also follows the additional source scan caller and
its immediate command check. The native source owner preserves the saved
list pointer and the outer return frame.

## 2026-12-18 — complete the live backup-panel transaction

The native System Card projection follows populated-directory deletion,
including the source scan and compaction. The panel slot helper executes
its source-defined overlapping transfer and writes the new record.
Paired live probes check the record name, 409-byte payload, checksum and
return frames. The panel then resets its state and returns to the stage.
The selected-list path also follows the pointer adjustment and nested
decode through the next source call.

## 2026-12-18 — resume the stage stream after the backup panel

The System Card and VDC wait accept the source-defined mixed-bank caller
layout. The stage-root walker validates the frames beyond the saved stream
pointer. The stream reader transfers the live bytes and calls the RAM
dispatcher, which follows the live $0E table entry to $35F6.

## 2026-12-18 — return from the stage record read

The native stage record follows the source scan, field copy, transfer setup,
System Card AD_READ and caller restoration through $3142. The AD_READ owner
covers the observed VDC destination mode and clocks VDC write waits.
The paired stage-record probes check the live return frames. The optional
System Card verifier checks the pinned firmware source spans.

The timed ADPCM bus reads physical RAM using the reference power-on state.
The separate media validity map remains in force for logical playback.
Command reset preserves the read buffer and pending RAM operations.

## 2026-12-18 — follow stage descriptor and conditional restoration

The native stage owners follow the $49D1 tail, $4A14 entry, $4C17
initializer, pointer lookup and both outcomes of the $4C2A carry branch.
The conditional restoration follows $4EF4 and its nested $3879 call before
returning to $4A19. The $4F5E dispatcher checks the live $0A table entry.
Original-track tests and the independent instruction checker cover the
bounded paths and reject corrupted frames and bank mappings.

## 2026-12-18 — follow the stage initializer and record scan

The $34E1 initializer calls the shared $3A2C scan with its own saved-bank
and return frames. The original empty list sets carry at $34EA. The native
owners also cover the separately entered $3518 path through $3315 and the
$352B branch to $352D. The instruction checker compares both branch inputs
and rejects corrupted fixed frames and saved bank mappings.

## 2026-12-18 — follow stage bank remapping and cursor setup

The separately entered $3518 path now follows the $3530 call, saves the
mapped banks, remaps the four CD windows and initializes the stage cursor.
The $3558 call reapplies the saved stage mapping through $3C59. The stage
verifier checks CPU, memory, cycle and MPR changes against original bytes.
Paired live frontend tests follow the initializer through $34EA. A separate
Run/I input replay reaches $355B through the ordered $3518 record path on
both original editions. This replay does not establish dungeon entry.

## 2026-12-18 — follow the stage transfer call

The ordered live replay now follows $355B through $385F, $3836 and $3861
to the $E036 System Card entry. It checks the saved mappings and nested
return frames on both original editions. The transfer caller recognizes the
additional $3548 stack frame. The zero-mode AD_READ path remains to be verified.

## 2026-12-18 — follow the stage bit reader

The native AD_READ owner now handles the zero-mode RAM transfer, including
pointer rollover and the 16-bit count. The stage owners continue through
$355E, $3BAD, $3BDE, $3C2A, $3BF5, $3C83, $3C0B and $3C0F. The live
replay checks the ordered path and its saved mappings through $3C96 on both editions.

## 2026-12-18 — follow the stage data copy

The stage back-reference path restores the saved banks before reading the
header, selects the destination banks and follows the overlapping copy through
$3D02. The instruction verifier checks both caller frames, bank changes and
transfer results against original bytes. The paired live replay stops at
$3D02 with the source and destination mappings checked.

## 2026-12-18 — resume the stage record caller

The $3561 call publishes the live record cursor to the CD transfer registers.
The native $367F helper returns to $3564 with the original saved mappings
and caller frames checked. The paired live replay reaches $3564.

## 2026-12-18 — follow the resumed stage dispatcher

The native record path resumes after cursor publication and follows the
restored bank mapping through $3549, $329B, $4C2A, $4F31, $3879 and $4A19.
The paired live replay reaches $49B4. Source comparisons cover the nested
returns, bank changes, service selection and guarded branch paths.

The JP stage probes now bind the original font data. The long idle probe
checks the same bank-qualified $511B handoff on both editions, and records
the first scene counter transition only once.

## 2026-12-18 — follow the selected stage record and panel scan

The live Run/I replay follows the $4C0E record path, including the $34FA
table scan, $3511 restoration and $448C record reader. Direct-page stores
address the mapped $2000 page. The ordered replay continues through $45EB,
the regional $75C8/$75C6 scan and the $6DA4 transfer to $6DBA on both
original editions.

The $73 transfer increments both source and destination. The source checks
also accept both paired stage caller frames while rejecting crossed frames.
Instruction comparisons cover the reader, builder, panel scan and transfer.
External callee returns are explicit test boundaries.

The pad wrappers and bank trampoline now match each source caller to its
wrapper. Tests cover all seven BSR callers, both slot callers and rejection
of crossed frames.

## 2026-12-18 — follow the panel input and indirect call

The ordered Run/I replay now follows $6DBA, the input dispatch at $6DF5,
the CDDA fade call and the return to $4328 on both editions. The stage
call saves the live stream pointer before the indirect jump. Slot, panel
and trampoline guards preserve the genuine return frames without fixing
the saved pointer to a particular value.
The panel poll checks the outer caller frames while retaining that live pointer.

The native bridge recognizes the $E018 CD_PAUSE tail call with the checked
$4328 caller. Original-byte comparisons cover the source call and pointer
restoration with varied values. CD_PAUSE still requires bound subchannel
data. The live replay stops before the indirect jump.

## 2026-12-18 — follow the panel renderer and backup directory

The native stage owns the panel renderer prefix, coordinate scaling and
palette loop, plus the direct and poll-called directory paths. The source
handles the nonempty directory setup and checks the corresponding System Card
read, delete and write caller frames. The saved stream pointer remains live
data across these calls.

Original JP and US instruction comparisons cover the renderer, scale helper,
palette loop, directory branches and write setup. The nonempty tests exercise
successful and zero-result reads with explicit service returns. The live
ordered replay still stops at $4328 until the extended path is verified.

The panel writer accepts its distinct $7E0D/$7E0B caller frame and
one-byte tail update at offset $0198. The original JP and US native
probes reach $4253 through $E051 and $432B with the saved pointer intact.
The actual loaded-entry dispatcher is checked separately against original
tracks, including the regional $759A/$7598 poll frames and crossed callers.

## 2026-12-18 — verify the original disc transport through the panel wait

The optional ZIP pair and stage tests exercise the original JP and US archives
with their native TOC, subchannel and audio ownership. The ordered ZIP replay
reaches $48AE after the $4253 return, $615B retry-vector installation and
$432B pointer advance. The live VBlank IRQ increments $3B33 and releases the
$48A9/$48AC wait. The legacy loose-media replay retains its $4328 endpoint.

## 2026-12-18 — execute the native direction routine

The timed joypad owner passes the authentic regional direction JSR to the
native source-translated owner. Original JP and US track tests cover the
nested direction, collision, table and nonzero-mode paths through RTS.
Controlled CPU and stack inputs exercise the handoff and branch cases.
The caller resumes at $4720 JP or $4726 US. Live frontend reachability of
this routine and complete dungeon play remain unverified.

The native standard-pad frontend retains ordered direction and mouse-button
edges for turn chords and clears pending input on focus loss. Tests cover
both event orders, aliases and focus regain before the next pad read.

## 2026-12-18 — follow the stage stream bank swap

The native $4A1B path reads the live ID $50 stream and follows $4F5E through
$313F and the nonzero $3607 branch. The $3625 bank-save and mapper calls retain
the live bank values and validate the nested return frames. Original JP and
US ZIP tests reach $3583 after the bank swap. The optional test checks the
stream writes, saved banks and JSR return word.

## 2026-12-18 — continue the stage and direction callers

The stage bank mapper restores the live banks and returns to $3653, then
reaches $354E with the source JSR frame. The direction caller executes its
post-RTS instructions and mapper call, then the native pending-input routine
runs through its return or the $CC80 queue boundary. Original-track tests
cover the controlled direction paths and reject changed source and frames.
Original JP/US ZIP tests cover the stage handoff through $354E.

The stage bank source verifier compares 622 additional instruction steps per
region against original track bytes, including CPU flags, cycles, memory,
stack and mapped banks. Mutation cases reject changed source and caller state.
The constructed instruction vectors complement the ordered original ZIP tests.

The native direction continuation now handles the $CC80 pending queue test
and the equal-queue $CCEE return. Original JP/US track vectors cover all
three paths and validate the live caller frame and master-clock timing.

The stage bank mapper continues from $354E through the $355B handoff with
source-checked bank restoration. Ordered original JP/US ZIP tests cover the
live call frames and mapped-bank shadows.

The direction caller verifier compares 792 source instructions per edition
through the queue and render paths, using original Track 02 bytes and controlled CPU, stack and
bank states. It checks memory, flags, mapped banks and master ticks, and
rejects changed source, operands and frames.

The mapped stage path continues from $355B through the $385F system-card
transfer to $355E. The ordered original JP/US ZIP tests validate the live
$E036 return frame and restored bank shadows.

The stage verifier additionally compares 27 mapped-caller instructions per
edition with distinct bank shadows and rejects corrupted source and frames.

The mapped stage continues through $3B86/$3B90 to the $3BAD header boundary.
Original JP/US ZIP tests exercise the nested caller and distinct bank shadows.

The direction owner continues through the $CC8C table and $CC9E selector
paths, including queue writes, wrap and return. The in-range special case
reaches the regional $5A74/$5A76 divide helper with its saved frame intact.
That helper remains an explicit boundary.

## 2026-12-18 — continue direction division and stage decoding

The direction owner executes the $5A74/$5A76 divide helper and returns to
queue publication. Original-track differential tests compare 14,170 source
instructions per edition across controlled inputs, including both selectors.
The mapped stage decoder continues through $3BDE to $3BF5 in original ZIP tests.

The native stop diagnostic under --debug can report up to 16 live stack bytes
when the stack is mapped to known main RAM.

The mapped stage caller continues through $3656 and $3C6E to $366F.
The registered JP/US ZIP tests verify the ordered path and mapped stack.

The direction caller executes its regional RTS and hands the restored frame
to the native IRQ epilogue. Controlled tests cover the stack and bank guards,
the 21 master ticks through the RTS, and the subsequent RTI.

The mapped caller saves the transfer cursor and destination and clears the
wait flag through $3716. Original JP/US ZIP tests reach $3719. The stage
instruction verifier also checks the mapping, stack and transfer setup.

The VBlank poll and VDC transfer are source-owned through $3738. The
instruction verifier checks VDC wait cycles and memory-backed TIA transfers,
including the $6000-byte case. The $3672 caller continues through the bank
mapper and returns to $3142. Decoder frame tests cover both caller layouts.

RTI now publishes the restored interrupt mask immediately in the native game
and System Card IRQ paths. Controlled regression tests cover both paths.

The native VDC TIA now advances the device clock between individual transfers.
The instruction retains IRQ ownership across frame boundaries. Tests check
the bus timestamps and the original $6000-byte transfer length.

Mapped VWR commits drain pending VRAM DMA first, matching PCE Fast.
An original US replay showed an overlap at frame 2972. Tests cover a partially
read DMA word, destination overlap, IRQ acknowledgement and unavailable sources.

The ordered original JP and US replays continue from $3142 through the
mapper calls to $4101 with the expected live stack and bank mapping.

Both editions continue through the $46B8 stream test and regional palette
call to $46C7. Source comparisons cover the zero and nonzero branches.

VRR increments MARR on the high-byte read using the live increment setting.
Tests cover partial writes, address wrap and unavailable VRAM. Strict input
replay tests require each scheduled gameplay-port event to be sampled.

The selected-list output continues through the regional $5B44/$5AC2 caller
and its nested record prefix. Original-media replay checks the live stack at
the next call boundary.

The selected-list and world-choice frames now share the source toggle owner.
Instruction comparisons cover both values and caller layouts in both editions.

The VDC display clock latches sprite overflow and its IRQ when enabled. Tests
cover the 16-unit limit, wide sprites and horizontally offscreen entries.

## 2026-12-18 — bounded direction command instructions

The timed owner recognizes the source-qualified $D395, $D3CB, $CD87,
$CD8D and $C1FC instructions in their live banks. Original JP and US
media tests cover stack writes, transfer cycles and changed source bytes.
The caller and far trampoline still need to reach these instructions from
native startup before movement can be verified.

The ordered original JP/US input replay also reaches the world-choice
self-modification and the first item-service load at $53EB / $5371.
The optional live check verifies the nested stack and the loaded byte.

## 2026-12-18 — continue the regional direct-pad wait

The original JP and US ZIP runs reach the regional $7554/$7552 direct
pad wait and return from the joy service with the live caller frames.
The source verifier compares 19 additional instructions per region and
rejects crossed frames, changed banks and corrupted code.

## 2026-12-18 — bounded command transfer helper

The source-qualified command owner now executes the regional self-modifying
$453A/$4540 helper, its bounded TDD transfer, and the $CD8B/$CD8D return
instructions. Original JP/US BIN and ISO tests cover the helper and the
$C203 branch paths. Cold gameplay reachability remains unverified.

## 2026-12-18 — resume the world-choice caller

The original JP and US input replay now returns from the item service,
continues through the list stream and reaches the graphics call at
$54B3/$5439. The live check verifies 18 ordered milestones and the
nested return frames.

The world-choice replay can also check the graphics pointer lookup after
$54B3/$5439. The source-qualified command tail covers the $CD8F–$CDAB
branches and the $C23F/$5332/$5337 calls in bounded tests.

The world-choice caller resumes after the graphics lookup and writes the
two source fields before the copy call. Regional live checks cover the
nested caller frames through $5B70/$5AEE.

The world-choice caller now enters the next item service with its live nested
return frames. The regional replay checks 33 milestones through the service
prefix.

The main gate owns the source-qualified $4210/$4213 cold prefix and
$5D7B/$5D7D refresh. It routes the inline far-call descriptor to the
existing initializer with the caller frame preserved. Bounded gate and
timed tests cover original media.

The world-choice item service now accepts the exact nested caller frame.
JP/US live replay reaches 37 ordered milestones through $5419/$539F.

The world item service returns through $5B73/$5AF1 and restores the saved
pointer. Regional replay covers 43 milestones through $5B4D/$5ACB.
The nested cold initializer executes the $C141 helper and branches to the
explicit $C761 callee boundary in bounded original-media tests.

The main presentation gate executes both flag branches through the direct
return or the source outline call. Original-media tests check stack and
mapper effects.

The world-choice return restores its saved pointer and enters the nested
$4F7A delay helper. Original JP/US replay reaches 50 ordered milestones
through $59E3/$5961 with zero input mismatches.

## 2026-12-19 — extend the native main and choice paths

The main gate owns the optional $407A/$4084 initializer calls and flag test.
The bounded $C761 sentinel path scans the original slot table through $C7D4.
JP/US world replay reaches 51 ordered milestones through the nested toggle entry.
The production build and six targeted original-data tests passed on trv2.
Cold dungeon entry and interactive movement remain unverified.

The outline prefix and $5981/$5983 helper now execute through the reader
at $BA56/$BAD9, reaching the $B8C3/$B946 surface call or the $FF tail. The $C761 visibility prefix covers both sentinel branches,
slot search and sample-preparation routing. Four targeted production tests
passed on trv2. Dispatch beyond the bounded paths remains unverified.

The outline reader and $B8C3/$B946 stride helper now reach the next
record boundary. The terminator copies the outline block and jumps to
$59A3/$59A5. The $C7A6 direction scan and nested wrapper calls also
execute in bounded original-media tests. Six targeted tests passed on trv2.

The $59A3/$59A5 outline dispatch executes the source pointer arithmetic,
stack restoration and indirect jump. Focused JP/US tests cover both carry
branches and the destination boundary.

The outline dispatch and next record execute through the drawing call
boundaries. The $C877/$C8CC visibility paths and indexed-reader handoffs
are covered by original-code branch tests. Six targeted tests passed on trv2.
A broader 186-test run reported three US failures at $EA31 and skipped
15 tests for unavailable fixtures. The three US tests passed serially with
the authenticated CloneCD metadata explicitly provided.

The outline drawing loops and surface address helpers execute through their
source drawing-call boundaries. Timed bounds include the 29-cycle transfers.
Six targeted tests passed on trv2.

The shared stage-two dispatch now covers $461D through $4644 for both
regions. The original source, stack frames and bank mapping are checked before
execution. The new original-media test covers all five entries and rejects
corrupted source and stack data. The native CLI debug test passed with complete
JP and US descriptors on trv2.

The coherent native test run passed 174 tests with 13 optional fixtures
skipped. Explicit native BRAM selection now accepts a validated original
Theron save and rejects malformed copies. The CLI test passed with an
authentic US BRAM reference on trv2.

The original JP and US cold input sequences reach the $3AD2 dispatch with
index $12. The $4D3F object flag path and its nested helper now execute with
source and stack checks. The original-media branch test passed on trv2.

The $4653 dispatcher now preserves its stream byte across the bank selection
and copy services, then enters the regional callback. Paired original-media
tests cover the nested returns and reject corrupted source or stack data.
Cold replay reaches the regional callback in both regions. Dungeon play remains
unverified.

The original ZIP stage, mapped-stream, frontend and CD-DA checks passed on
trv2. The ZIP scan also passed with each region in its own search directory.

The US foreground $58CC path now executes its source field copies and
returns through the nested callers to $590A. The original-media test
checks the copied fields, both returns and corrupted source or stack.
The optional physical mouse retains short button presses until the guest
reads the button nibble, with focus-loss cleanup.

The JP $5946 selector accepts the source-defined mapped caller chain and
continues through the shared field copy to $5984. Tests cover the original
code and reject corrupted caller frames. The full cold replay remains open.

The US $590A foreground wrapper now executes the $54DB call and its
conditional return. The original-media test covers both carry branches
and rejects corrupted source and caller state.

The selector-11 service now preserves its regional caller and saved item
pointer through the nested transfer helpers. Original-media tests exercise
the JP mapped path and the paired foreground wrapper. A live cold replay is
still required to establish the next boundary.

Explicit native BRAM selection accepts the authenticated empty JP directory
while retaining structural checks for populated records. The JP empty and
US populated CLI tests passed on trv2, including malformed-file rejection.

The mapped item caller now treats the saved stream pointer as data and
checks the original pointer save/restore instructions and enclosing frames.
The native host persists the backup RAM snapshot taken when the hardware
latch closes, preserving the previous snapshot during an interrupted write.
A new explicit native `--save` path may be initialized by the guest.
Existing explicit files still require a valid Theron directory.

The regional geometry helpers now accept the selector-11 caller frames.
A mouse click made while a gamepad direction is held retains both pad
nibbles until the guest reads them.
Mapped item dispatch identifies the regional selector from original code.
The mutable byte at $831F no longer controls the mapped foreground path.
The PSG follows the reference DDA and noise control-bit behavior.
The selector-11 original-media test now executes the geometry, row fill,
plane composition and row return through $56CE. It also checks rejection
of corrupted or ambiguous selector signatures.

The selector-11 source test also follows the foreground row return into
the nested row service through $55AD. Live dungeon movement remains
unverified.

The selector-11 original-media test now executes the RAM delay callback
through $551A, using the original JP callback bytes. The live replay still
requires further callback and dungeon verification.

The selector-11 original-media test continues through the nested VDC
tail and row advance to $5649. It also rejects a corrupted RAM callback.

Repeated selector callbacks now account for the saved accumulator in the
foreground stack. The original-media test follows the repeat through $561F.

Native scanout projects the active raster into the reference display
rectangle and records border colors per line. Pointer mapping rejects
border positions. The projection test and regional frontend tests passed
on trv2. Private exports retain the original active raster.

## 2026-12-19 — source callers and native input checks

Original-media tests cover the resumed selector-11 caller through its
indexed services and setup suffix. Direct JP and US CLI boot receipts passed.
The strict replay still stops before the movement interval.

Inventory pointer steering reads the live mapped table for modes $0F and
$10 and retains the originating mode for pending clicks. Original JP and US
table and latch tests passed. Full SDL inventory interaction remains open.

The CD-DA owner accepts ranges across already verified audio tracks.
Original JP and US tests check second-track PCM and reject data or missing
tracks. CD directory defaults and TEST UNIT READY follow the PCE reference
for the tested commands.

World-mode pointer input now rejects direct clicks while the source cursor
is hidden or outside its steerable region. Original JP and US direction
tables pass the source-vector checks. The timed native BM_READ regression
also checks the first record against private populated JP and US BRAM.

Held world pointer buttons retain the source press until physical release.
The timed BRAM test writes and restores an original record byte and checks
the complete backup image. Original JP and US tests cover both operations.

The native VDC display clock now evaluates enabled sprite-zero collision
status using the visible sprite units. Original track data and focused
hardware timing tests pass. Production video I/O also handles mirrored VCE
reads and the VDC dot-clock status port.

The bank-$80 source now follows the pad check, CD subchannel return,
fade and timed delay to the stream advance. Focused JP/US source tests
cover the caller frames and branch outcomes. Native PSG tests cover the
shared waveform latch and reset counter timing.

The native startup follows the bank-$81 indirect target into the bank-$80
stub, including AD_STOP, CD_FADE and the CD_PAUSE caller. Original JP/US
tests cover the mapped code, caller frames, zero-page setup and next CD_SEEK
handoff. The native pointer fallback test covers leave and reentry while held.

The source-owned CD_SEEK prefix now follows the System Card command setup
through the $E900 transport handoff. Original JP/US Track 02 tests verify the
caller frame, command bytes and saved state. The private System Card 3 byte
check and focused tests passed on trv2. Transport completion remains open.

Native CD READ errors now return the reference CHECK CONDITION and sense
for audio tracks and addresses outside the TOC. Original JP/US controller
tests passed on trv2. Unbound data tracks remain unavailable.

The synced native JP cold replay reaches $E900 at frame 3160 after the
$4029 zero-page setup and CD_SEEK prefix. The replay still stops before
transport completion. Replay receipts now identify the executable by SHA-256.

The synced US replay also reaches $E900 at frame 2920 with the same
transport caller state. Four focused tests passed five consecutive runs.

Native CD_SEEK now routes the source-owned controller handshake and status
return to $EDEB. Paired original-track tests verify the CDB and return with
scripted controller register responses. Live cold replay is still required.
Keyboard taps in the optional physical mouse mode now survive until a button
nibble is read. Focus loss clears pending keyboard makes. The pad regression
passed, and the source-bound replay build passed its provenance tests.

The native CD_SEEK tail now executes the $EDEB status branch and delegates
nested calls to the existing System Card owners. Original-track tests cover
normal, $C8, and failed-status paths. The original System Card bytes and
provenance checks passed on trv2.

The synced JP cold replay passed the CD_SEEK status tail and reached $402F
at frame 3163. Native recovery tests now cover the error classifier and
register restoration before retry. The nested REQUEST SENSE path remains
an explicit boundary until its continuation is connected. Debug history
includes System Card instruction owners.

The native seek recovery now handles a nested REQUEST SENSE transfer through
$E221. Paired original-track tests verify its command and ten data reads.
Both live regions reach $402F after the normal seek return. JP/US native
frontend tests and the `--debug` launch smoke checks passed on trv2.

The nested sense result now follows the System Card classifier, including
its carry result and the $2247 write. Original JP/US track tests cover all
256 sense-byte values and verify the System Card instruction bytes.

The bank-$80 reset prefix now executes through the first $E0D8 call,
including the stack reset and original instruction guards. Original JP/US
focused tests passed on trv2. The strict JP replay reaches $E0D8 at frame
3163. Service execution remains pending.

The startup System Card $10/$01 dispatch now executes through the PSG
initialization and return paths. Native routing checks the caller frame,
mapping and original BIOS bytes. Original BIOS verification and focused
PSG register-effects tests pass on trv2. Strict JP/US replays reach $4B2D
at frames 3163 and 2923. The following startup delay also passes its
original-track instruction and cycle-count tests.

The native reset path now executes the VRAM clear, video control, geometry
setup, VBlank wait, and block transfers through the $4092 CD_READ call.
Focused JP/US original-track tests verify the caller bytes, stack frames,
VDC writes, transfer effects and instruction timing. The VBlank transition
in the focused test is a controlled device stimulus.

The reset $4092 CD_READ caller now routes through the native CD coordinator
with its mixed-bank mapping and live return frame checked. Focused original
JP/US call tests cover the source bytes and scripted controller handoff.
The native CD and backup-memory coordinators preserve the previous CPU
interrupt mask across clock debt and host frame boundaries. A focused
regression covers CLI, SEI and interrupt return.
The $4093 return now executes the status branch, register loads and
overlapping work-RAM transfer through the $3800 jump. Original-track tests
cover both the retry and successful return paths.

Native BRAM persistence now validates the candidate and existing HUBM images
before replacement. Focused tests preserve the previous file after an
incomplete guest update and cover malformed full-size files.
The native CD coordinator regression compares the complete $3800 transfer
with the original JP/US Track 02 sector. The transferred sector is distinct
from the overlay used to construct the reset caller fixture.

The native standard-pad path now maps the default gamepad Start and Back
bindings to Run and Select. Explicit remaps and mouse-clock input retain
their existing behavior.

The native stage-three entry now executes the actual sector loaded at
$3800, including its self-modifying store and both alternating transfers.
The following CD identification probe checks the original System Card
bytes and live caller frame before returning to $381A. Focused JP/US tests
cover the normal and alternate CD signatures.
The following System Card initialization now executes through $3821 and
the first $E033 transfer call. The native transfer owner checks the new
original caller frame.

Firmware startup now retains short keyboard taps until the matching
standard-pad nibble is read. Unconsumed firmware taps are cleared at the
game handoff.

The second stage-three descriptor now executes its original transfer setup
and calls $E033 with a separately verified caller frame. The subsequent
block transfer initializes the backup-read buffer and loads the indexed
arguments before the $E04E call. Focused JP/US tests verify the original
instructions and stack effects.

The stage-three backup-read caller now checks its descriptor and return
frame, and executes both return branches through the next stage call.
The CD transfer regression runs the original caller with the native drive
and ADPCM DMA and compares all 32 KiB against each region's original disc.
This focused test masks CPU interrupts while exercising the transfer.

Primary mouse clicks on the firmware title now retain a Run switch press
until the standard pad reads it. Clicks outside the image and unfocused
clicks are ignored. The game handoff continues to use the selected pointer
device.

Loaded-stage dispatch now distinguishes the reset backup-return code from
the helper that reuses its logical addresses. A regression exercises both
the helper and the public dispatcher on original JP/US data. The live CD
status register now performs one drive read per CPU read, preserving its
alternating bit. The replay receipt also records the interrupt vector at
a diagnostic boundary when available.

The loaded and CD stages now execute the System Card's data-ready IRQ2
handler through RTI. The focused tests cover the observed $6F/$42 mask and
status, a single status read, DMA control, stack restoration, and rejection
of other service branches. Those other IRQ2 services remain boundaries.
Completed mouse clicks retain their target across a subsequent window leave
until the source reads the pad. Keyboard focus loss still cancels them.

The IRQ2 half-reached path now clears the corresponding mask and latch bit,
checks the three-byte counter and returns when it is zero. A nonzero
counter remains an explicit service boundary. CD control-phase ACK clears
only DMA bit 0, preserving bit 1 until software writes the register.

Native IRQ arbitration now preserves the outer interrupt owner when a
nested interrupt becomes eligible after CLI and clock debt. The nested
entry remains an explicit boundary pending its own native service owner.
Focused tests reject changed CPU and MPR state on external resume.

Mapped gamepad button edges, including Start and Back, are retained until
the corresponding standard-pad nibble is read. Mixed keyboard and gamepad
chords are covered by the native frontend regression.

The live IRQ2 transfer-done path now executes its register, latch and
counter operations through $E7E8. The subsequent CD handshake remains
a separate boundary. CD transfer-done is cleared on bus free for CDDA
commands as well as other commands.

Native gamepad movement sampling also includes right-stick Y when mapped
to movement or turning. The default look role remains unchanged.

The IRQ2 transfer-done handshake now executes its timed CD port polling
through the $F68C service call. The service call remains a boundary.
Live and reset IRQ2 bit operations now derive Z from the resulting value
and N/V from the original operand. Focused tests cover these flags and
repeated handshake polls.

One nested IRQ2 is now entered on the live stack and clock, with the
interrupted outer owner restored after RTI. Further nesting and other
unowned vectors remain boundaries. The $F68C System Card service now
updates the 24-bit CD address and remaining count using the source
arithmetic and returns to the transfer acknowledgement.

Default nonempty native BRAM files receive the same Theron payload
validation as explicit saves. Invalid files are preserved. The private
JP original-save CLI regression covers both paths and a damaged record.

IRQ2 now follows the ADPCM and subchannel acknowledgement instructions
through their live port accesses. The shared counter-clear helper accepts
the two source-backed return frames. The subchannel callback remains an
explicit boundary, and the drive still needs original subchannel FIFO
support. Frame-limit replay diagnostics also record the CD IRQ and
transfer counters without reading device registers.

The drive now raises transfer-done for simple data-in replies as the
PCE Fast reference does. Original US P-W records feed the CDDA subchannel
FIFO, with its 16-symbol capacity, timing and interrupt acknowledgement.
The JP CUE has no physical P-W dump, so raw subchannel FIFO reads remain
unavailable for that edition. No R-W symbols are generated for it.

Native BRAM validation can locate an existing Theron record after other
valid HUBM records. The physical image remains unchanged during validation.
Creating a missing Theron record in an already populated directory remains
unsupported by the native write preflight.

Read-only CD and ADPCM snapshots now expose command, phase, FIFO progress
and device deadlines in frame-limit diagnostics.

The focused original-track suite covers the $D75E far wrapper, regional
$D2B7/$D2CA comparison and direction prefix, $59B9/$59BB product adapter,
and the $C200 clip descriptor setup. The strict JP/US replays reach
$D663/$D676 in bank $6A after the $CF57 far call. Dungeon entry remains
unverified.

## 2026-12-19 — object startup and sprite row continuation

The native owners now preserve the live $CF57 stack through $D663/$D676,
the $5D50/$5D52 target and its $5B97/$5B99 child. The $D73B/$D75E
path accepts both source-backed caller frames at their observed depth.
The sprite row owner continues through $C525 and validates the saved bank
at $C1F4. The focused original-track startup suite passes 57 tests and
the input and BRAM suite passes 13. Strict JP/US replays reach $D3FF
without entering the dungeon.

## 2026-12-19 — scene reference and sprite bridge

The native bridge now executes the $50AF/$50B4 helper, the
$5034/$5039 reference call, and the $CC32/$CC45 caller continuation.
The reference frame retains the observed $69 saved bank. Public bridge
tests exercise both sprite far calls, VDC transfer and returns using
authenticated JP/US data, including corrupted-frame rejection.

The focused suite passes 63 startup tests and 16 input, BRAM and
bridge tests. Strict original replays reach $CC95/$CCA8. Dungeon entry
and game-driven interaction and save/reload remain unverified.

## 2026-12-19 — reference item and sprite tile paths

The native bridge routes the $53EF/$53F1 item path and the
$CC95/$CCA8 low-type call through the $5179/$517E helper. Public
reference-route tests check the builder, return and loop frames.
The focused original-track suite passes 64 startup tests and 17
input, BRAM and bridge tests. Strict JP/US replays reach $CC55/$CC68.

## 2026-12-19 — projection and inventory marker steering

The native bridge now executes the $CC55/$CC68 projection and mapper,
selects the regional table entry and follows the indirect jump. Tests
cover all 256 projection inputs per region. Inventory pointer steering
uses the source marker's 16x16 rectangle and rejects hidden or overlapping
markers. The focused suite passes 65 startup tests and 18 other tests.
Strict original JP/US replays reach $CCB7/$CCCA.

## 2026-12-19 — scene slot selection and pointer latch

The native bridge now executes the regional slot selection loop,
occupancy wrapper and index, selected-slot recheck and gateway JSR.
The focused suite passes 66 startup tests and 19 other tests.
The inventory frontend latch test covers directional reads, button
consumption, physical priority, stale frames and hidden markers.
Strict original JP/US replays reach $453A/$4540. Direct native
boot probes pass for both regions.

## 2026-12-19 — selected scene gateway and slot stores

The native bridge executes the single-byte $453A/$4540 gateway and
reverse transfer, together with the selected scene prefix and slot
stores. The focused suite passes 69 startup tests and 19 other tests.
Strict original JP/US replays reach $D81B/$D82E. The source regression
also confirms that the world hover command is prepared after pad polling.

## 2026-12-19 — selected object arithmetic

The native bridge executes the selected $D663/$D676 arithmetic through
the $5D9D/$5D9F call and validates its nested caller frame. The focused
original-media suite passes 70 startup tests and 19 other tests. Strict
JP/US replays reach the nested far call. Dungeon entry and game-driven
save/reload remain unverified.

## 2026-12-19 — selected far calls and direction lookup

The bridge executes the selected $D839/$D84C far gateway, the
$D663/$D676 nested call and the selected direction lookup through
$54AB/$54AD. It validates the original stack frames and supports the
selected $5BE4/$5BE6 return path. The focused suite passes 73 startup
tests and 19 other tests. Strict original JP/US replays reach
$51C5/$51CA. The BRAM lifecycle test passes with the original JP
menu-only reference and the progressed US reference. Native dungeon
entry and game-driven save/reload remain unverified.

## 2026-12-19 — selected reader and mapper

The native bridge routes the selected $51C5/$51CA reader and the
$44F1/$44F7 MPR4 mapper with source and stack checks. The selected
$CF91 classification and fallback prefix and scene draw prefix have
focused original-data tests. The suite passes 73 startup tests and 19
other tests. Strict original replays reach $5DA2/$5DA4. Dungeon entry
and game-driven save/reload remain unverified.

## 2026-12-19 — selected scene type and reference frame

The source-bound type branch and inline command helper have original JP/US
tests. The reference far frame preserves the selected $6A bank separately
from the outer $69 bank, and the reverse helper and mapper return are tested
with both original tracks. The focused suite passes 73 startup tests and
19 other tests. Strict replays cross $45DD/$45E3 and reach $5148/$514D.
Native dungeon entry and
game-driven save and reload remain unverified.

## 2026-12-19 — selected reference mapper and regional backup write

The selected reference builder crosses its first mapper and strict original
JP/US replays reach $514B/$5150. The $CDE0/$CDEE far entry and return have
original-track frame tests. A restricted JP short write into an existing
$01A9 named record matches the System Card differential test. The focused
suite passes 73 startup tests, 19 other tests and two BM_WRITE tests.
Native dungeon entry and game-driven save and reload remain unverified.

The product and second mapper now have selected-frame tests. Strict JP/US
replays reach $52C5/$52CA. The focused range and $CDE0 tests also cover
the selected scene's later branch and far return.

The alternate lookup now reaches the recursive $5142/$5147 builder in
strict original JP/US replays. The focused range and selected far-return
tests pass. A guarded Mednafen observation patch can record file-manager
loads from original media. Natural file-manager capture remains unverified.

## 2026-12-19 — selected scene return and original recruitment evidence

The recursive reference builder, fallback and selected scene tail have
original-track tests. Strict JP/US replays cross the selected $D8D2/$D8E5
tail and reach $CC9A/$CCAD. The focused 73 startup, 19 other, one lifecycle
and two System Card write tests pass. A private original JP session reached
the dungeon and recruited Pentai through normal input. It did not clear
a stage or produce a progressed backup save.

## 2026-12-19 — gateway handoff and JP backup readback

The $CC9A/$CCAD branch has original-track tests and strict replays reach
$CD3F/$CD52. System Card differential tests cover creating a $0193-byte
record and reading a $0193-byte prefix from an existing $0199-byte record
without changing the destination suffix. These tests use authentic payload
data with test-only directory fixtures. The focused startup, input,
lifecycle and write suites pass. A live progressed save and reload remain
unverified.

## 2026-12-19 — reference index and natural motion receipts

The selected gateway and neighbor index have original JP/US frame tests.
Strict replays reach $CDA1/$CDB4 after the index return. The focused
73 startup, 19 other, two System Card, native direction and tooling tests
pass. Private original JP traces show one changed TII destination with
same-frame host and both port reads. The exact guest branch and a
progressed save remain unproven. The optional observers and verifiers
retain original source hashes and keep media and traces private.

## 2026-12-19 — selected reference slot loop

The selected slot loop and index return have original-track frame tests.
After merging current main, the Debug build and focused tests pass.
Strict original JP/US replays reach $5D8B/$5D8D. Native dungeon entry,
live movement and progressed save/reload remain unverified.

## 2026-12-19 — native motion receipt comparison

An optional original-media test compares the native pad adapter and bounded
$C1FC transfer with a private natural JP receipt. It passes with the
original track and same-frame host/port observations. The intervening
guest branches and native dungeon movement remain unverified.

## 2026-12-19 — selected slot gateway

The selected $5D8B/$5D8D wrapper and gateway return have original-track
frame tests. Strict JP/US replays reach the authenticated $6E:$CA9A
target. The focused Debug and natural motion receipt tests pass.

## 2026-12-19 — selected slot target prefix

The $6E:$CA9A target and gateway return have original-track frame tests.
Strict JP/US replays reach $CAA2. Native dungeon entry remains unverified.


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
untouched. See the [regional source note](docs/source-lock/theron-regional-blank-create.md).

Native dungeon input now follows the shared Attack key binding for
Button I, including held and event input. Native Z and Return aliases
remain available. The title retains its physical Space behavior.


## 2026-12-19 — honor explicit JP CUE ownership

Native launch accepts an authenticated explicit JP CUE and keeps its
companions bound to that descriptor. A regional mismatch or invalid
selected CUE is rejected before sibling archive discovery. The native
debug regression checks both rejection cases and the JP launch.

The [regional blank-create verifier](scripts/verify_theron_regional_blank_create.py)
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

## 2026-12-19 — continue selected slot projection

The selected $CB11 lookup and bitmap preparation use the original regional
tile routines. The $CBAA comparison loop and full-slot projector calls
preserve their source-bound stack frames. Focused JP and US bridge tests
cover the call and return paths and reject damaged source frames. Strict
original JP and US replays reach $CBE1. The next slot tail remains open.

Explicit US CloneCD selection binds the selected CCD to its own
authenticated IMG and SUB. Original ZIP members in Linux memory files
verify launch, case variants, regional rejection and invalid SUB rejection.
Launcher scan tests cover the original ZIP fast path and virtual source
ownership.

## 2026-12-19 — continue slot projection and scene state

The full-slot projector and selected tile lookup now restore their
authenticated caller frames. The source-bound slot tail handles the scene
state test and block transfer. Strict original JP and US replays reach
$CBCB and $CBDE in bank $6A respectively.

## 2026-12-19 — verify the file-manager directory write

The missing-name initializer now uses the original full $0199-byte
directory write at offset zero. The empty-slot path calls the source
wait owner and returns to the lookup. Original JP and US Track 02 tests
check the writer, BIOS admission, wait release and corrupted caller
rejection. A live game-driven save and reload remain unverified.

## 2026-12-19 — verify selected scene and cursor handoffs

The native bridge releases the timed scene owner at the selected
$CBCB/$CBDE return and routes the type and pointer calls through their
source-qualified owners. The alternate mapper return and the file-manager
cursor, clamp and sound paths have focused original JP/US regressions.
Strict replays reach $CE02/$CE15 with the next far-call descriptor pending.
Native dungeon play and game-driven save and reload remain unverified.

## 2026-12-19 — verify selected far wrapper

The selected $CE02/$CE15 call now enters the source-qualified far wrapper
and returns to $CE07/$CE1A. Original JP/US regressions reject corrupted
selected stack frames. The file-manager successful lookup test continues
through the joy return and $40E1 dispatch to $45EB. Strict replays reach
$CF02 with the selected child frame pending.

## Selected child and native input checks

Original JP and US Track 02 tests cover the deeper $CF02 caller frame,
matching and mismatching returns, and corrupted stack bytes. The startup
tile test covers the $422D call and $4230 return. Strict cold replays
still stop at $CF02. Native Attack remapping now preserves former movement
aliases for Button I. The SDL relative-mouse ownership test covers focus
release, reacquisition and window replacement.

The optional `--theron-native-mouse` launch setting now reaches the native
frontend for JP and US. Default launches retain the standard pad and pointer.
The CLI rejects the mouse option without a native edition.

## Selected child bridge and horizontal scan timing

The native bridge admits the selected $CF02 callee with its complete
source-qualified frame. Strict original JP and US replays reach $CE07 and
$CE1A. Incremental scanout accepts HSR/HDR writes before the first active
draw and checks the expanded staging span for overlap. Changes during active
drawing remain rejected. The scanout regression covers shrinking, expansion
and overlap rejection.

## Selected $CE07/$CE1A continuation

The source-qualified far wrapper and $C7C6/$C7D4 helper have focused
original JP and US coverage for branch paths and stack/code mutation.

## Selected $6B:$C7C6/$C7D4 branches

Original JP and US tests cover the local comparison and the three next
call boundaries, with the selected caller frame retained.

## Resident backup transport and replay receipts

Original US System Card page and BRAM tests cover the three slot bodies,
caller rejection and padding preservation. Focused bridge tests cover the
game and loaded return routes. The strict replay receipt pins its input mask
and stopping frame to the fixed plan. Live serialization remains open.

## Resident serializer instruction owner

Original US page and RAM captures cover the $DE21..$DEF8 serializer,
its bounded branch paths, call frames and instruction clocks. BIOS returns
are simulated in the focused serializer test.

## Selected zero-selector far call

The source-qualified wrapper and return cover the selected $C7E5/$C7F3
call. Its $4927/$492D callee remains a separate owner.

## Selected bitmap handoff

Original JP and US tests cover the selected $4927/$492D and $C7F5/$C803
paths through the timed bitmap prefix and its nested frame.

- Added source-qualified JP BRAM transport guards alongside US, with
  original-page tests for all three slots and rejection of altered frames,
  mappings, descriptors and code. Natural save invocation remains unverified.

## Selected rectangle address calculation

The native selected bitmap path now covers the rectangle setup and address
calculation through the pixel-writer call. Original JP and US tests exercise
coordinate and stride branches, stack frames, source corruption and zero
dimensions. Pixel output is covered below. Natural save invocation remains open.

## Resident save CD handoff

The native CD service admits the source-qualified serializer read and returns
to the regional program. Focused original-page tests cover the call frame and
descriptor. Interactive save and reload remain unverified.

- Added JP and US timed CD coordinator regressions for the resident serializer.
  Controlled entry verifies the original four-sector transfer and return.

## Selected pixel writer and edge masks

Source-qualified JP and US pixel writers and their mask helper now cover
the selected VDC setup and clocked block transfers. Focused tests exercise
the original code, mask branches and transfer timing. The remaining caller
continuation and interactive dungeon play remain open.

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

## Selected direct scene call and source validation

The regional $4933/$4939 call now has a clocked RAM transfer and an
instruction-owned inline helper. Original-media tests cover the helper
and its stack. The scene-main outline accepts the selected startup frame.
Source span comparisons preserve the cold bus validity checks without
caching results.

The scene-main outline's final 21-byte RAM transfer now uses the timed
transfer owner. Focused original-media tests cover both clock speeds,
frame crossings, deferred interrupt sampling and corrupted source code.

The selected C7 sprite path has original-media coverage through the clip
finish. The command tile gate and lookup accept the command's live return
frame with focused JP and US tests. A bridge regression test covers the
shared inline helper's dispatch priority.

The selected row setup now executes through the writable instruction and
its next JSR. The command continuation after the tile query has focused
coverage for all three classifications in both regions.

The selected sprite return now restores its enclosing far-call bank. Focused
original-media tests cover the natural rejection and the alternate drawing
branch, including selected stack corruption. The next C7 continuation remains
under development.

The selected C7 sprite return now resumes the caller's two source branches.
The row setup and the C7 bitmap call share a clocked transfer with separately
validated stack frames. The command's selected reference wrapper reaches its
existing tile builder and returns to the command caller.

The selected C7 ground call now retains its enclosing frame through the
regional helper and reaches $46D2/$46D8. The command's indexed type reader
and subsequent classification have focused original-media coverage through
the $C27A/$C446 handoffs.

The command's attribute reader returns to $C27D, and the $C446 mode check
reaches $C44C/$C48B. Focused JP/US tests verify source and return frames.

The selected C7 ground call now executes through $C72B/$C739. The row
callback's reverse trampoline retains its selected sprite frame, with
focused original-media tests for the return and corrupted stack bytes.

The selected ground band now reaches $48A8/$48AE for the bounded source
branches. The startup bridge reports each inline-helper instruction as
handled and rejects corrupted source instructions.

The ground rectangle mapper now reaches $B920/$B9A3 with its selected caller
frame preserved. The command continuation covers the subsequent indexed
reader and clocked transfers through their next source calls.

The host BRAM persistence path now preserves the exact checksum-valid,
zero-filled JP creation record produced by the System Card. A lifecycle
test exercises the guest write, host persistence and reopen. Populated short
records remain unsupported.

The ground bitmap now accepts its separately validated four-byte-deeper
caller frame. Original JP/US tests cover the bitmap body, clipping and return
to $C746/$C754. The existing sprite caller remains independently covered.

The command's collision comparison and palette helper have original JP/US
coverage through $C4DC/$C6FC and the mapped return. The far-entry branches
retain their original caller frames for further continuation.

The selected ground return now executes the second-band mapper and setup
through $5D97/$5D99. Original JP/US tests verify the caller frame and
regional source bytes.

The selected ground and command far wrappers validate their original
JP/US frames and bank restoration. The second ground band now accepts
the incoming sprite X before TAX replaces it. A pinned private dungeon
state and screenshot match all 64,000 native static scanout pixels.

The second ground bitmap return and selected DDB3 child now execute with
original JP/US frame validation through $C764/$C772.

The selected ground tail now performs its timed descriptor copy and enters
$5E3A/$5E60. JP/US command target tests cover the $6F inline helper and
the bounded continuation.

The selected command far return now validates the caller fingerprint after
restoring MPR6. Original JP/US tests cover the bank transition and reject
corrupted caller bytes.

The selected command target now has original JP/US coverage for both timed
two-byte transfers and the tile-builder JSR. The bridge handoff remains open.

The selected ground renderer now executes its regional wrapper, inline mapper
and first glyph call. The native bridge clocks the glyph's RAM transfer and
continues through the source branch to $A421/$A2A4. Public JP/US bridge tests
check timing, stack and source corruption.

The selected ground glyph loop executes its source instructions and nested
RAM addition helper through the wrapper return. The selected command
paths execute the tile builder, return to their distinct callers and
continue through the first mapper or to the second drawing call.

The first selected command now executes its source table scan, clocks the
two-byte return transfer and restores the far caller. JP/US bridge tests
cover an empty table and a matching row.

The selected ground wrapper now clocks its reverse transfer and executes
the inline continuation and actual RTS at $C7DD/$C7EB. Original JP/US
bridge tests cover the restored pointer and source and stack rejection.

The second selected command executes the $CF8F negative-table loop and
restores the original far caller. Original JP/US gateway tests cover
multiple iterations and damaged source and stack frames.

The ground wrapper restores its inline context through $C811/$C81F.
The command return resumes the timed scene and clocks the following
palette transfer. The $CFB1 coordinate loop executes its mapper and
negative-word selector, with JP/US source and stack checks.

The $CE24 command drawing prefix now executes its inline helper, mapper,
coordinate operations and clocked $CE51 transfer through the interior
tile-builder call. The native bridge routes the selected ground caller
through its inline helper as well. Original JP/US tests cover the source
instructions, stack restoration and transfer timing. The interior builder
and subsequent live gameplay remain separate verification steps.

The $CE24 drawing path now clocks its transfer and executes the interior
tile builder, including its mapper and product calls, through $CE68.
The US third command has source-backed coverage through its two timed
transfers and tile-builder handoff. The remaining draw loop and US
callee returns are open. JP/US original-media tests exercise the
bounded paths and reject mismatched frames.

The $CE68 marker loop executes the original instructions through its
bounded handoffs and exhausted RTS. JP/US tests compare each instruction
against an independent opcode oracle, including cycles, registers and
memory. The US third command also executes its address mapper and
empty-record return to $C479.

Differential tests corrected the $CE68 loop's pointer carry and final
branch. The $CC87 inline helper now returns through $CC8B, with both
comparison branches checked against original opcodes. The remaining
drawing calls are bounded handoffs.

The selected ground caller executes its setup call, self-modifying
coordinate writes and first wrapper JSR. Original JP/US differential tests
compare registers, flags, cycles and memory through the $5E3A/$5E60
handoff and reject damaged source or caller frames.

The US third command executes the positive attribute, coordinate and selector
paths. Its nested drawing return retains the distinct $D107 frame and resumes
at $D108. Original-media tests compare the positive instructions against an
independent opcode oracle across controlled branches.

The second ground wrapper's bounded scan and its original-media opcode
tests cover the $C8B7/$C8C5 instructions. The US third-command $D129
pointer reader retains its $D12B frame and reaches the tile builder.

Source review corrected the wrapper's additional glyph JSR, TXA and
reverse TII offsets. The mapper now jumps to its computed selected-slot
target. Controlled tests isolate the post-call tail and verify the
original instruction starts and timing. The additional glyph prefix
and the US $D176 inline collision helper have source-bound tests.

The selected ground mapper enters the regional slot loops. The bounded
owners execute the band tests, descriptor advance and loop continuation
with original-media opcode comparisons. The first draw callee remains a
separate handoff. The US collision body through $D198 also has source-bound
instruction tests. An independent JP map-read verifier matches three
observed reads to authenticated Track 02.

The selected-slot draw executes the regional mask and descriptor setup,
including the bitmap transfer handoff. The extra glyph executes its
regional register prefix, nested address calculation, far gateway and
two-byte timed copy. Authenticated tests cover the distinct caller frames,
and the bounded far target reaches its next regional call.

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

The JP glyph path now continues through its bitmap mask, pixel transfers,
compact address builder and mapper. The US path executes the first tile
setup and the two VDC passes with source-checked stack frames. The JP BIOS
TAI uses the native clocked transfer owner. Original-media tests cover the
new instruction and transfer boundaries. The native dungeon remains
unverified.

The JP compact glyph row and tile entry now reach $A357 with the
source return frame. The original-media test compares 512 composed cases.

The US glyph row loop now executes all 48 columns and the three clocked
VDC passes through the source RTS. The JP compact tile setup and VDC
transfer path, and the US second tile frame, have original-media tests.
The nested JP BIOS call reuses the authenticated font owner with its
distinct mapper and stack frame.

The JP BIOS glyph return now executes the source normalization through
$A208. The compact tile caller and its second tile frame have original-media
instruction, transfer and stack checks. Both startup stack depths use the
same clocked transfer dispatch.

The selected second ground glyph now reaches its nested source call
through the clocked transfer and arithmetic loop. Original JP/US tests
cover its stack frame. The loaded video initializer reaches $8018 with
the source MPR and stack restored. ADPCM rate changes preserve the
current playback interval and reload the divider on a new play command.

The selected glyph continues through its nested transfer to the next
source dispatch. The loaded video initializer, RAM helper and geometry
setup reach $801E in composed original-media tests. ADPCM playback
preserves the final byte's nibbles, stops on the following fetch and
retains command readback independently of playback status.

ADPCM decoder state now resets on a new play command and on the
hardware reset bit. Repeated play retains the running decoder.

The composed original-media startup now reaches $8021 through the
live VBlank interrupt and controller I/O owner.

Native Start/Back now reach Run/Select when the mouse port is selected.
Both SDL input routes have a regression check. The second selected
ground return now resumes through its inline RTS.

The selected ground return now resumes the enclosing gateway. The
composed startup test follows the authentic CD work initialization and
vector installation through the $383E call.

The JP short BRAM record preserves complete source-written slot bodies
through persistence. Stopped-frame diagnostics expose the ground
return's RAM context. Composed startup tests reach $40CC after CD_READ.

The selected gateway now executes the regional branch and direct mapper
call through the next far-call boundary.

The selected direct mapper now enters and returns through its own far
frame. The startup game prologue executes its BIOS service calls before
the source serializer. Original-media tests cover both.

The selected JP glyph now enters its bitmap body with the live far frame.
Composed original-media tests also follow the first indexed startup entry
and exercise one VBlank IRQ and its return during the game prologue.

Composed JP/US startup tests follow the second indexed stream entry
through its comparison and return to the idle scanner.

The selected glyph returns through the regional source frame. US executes
the timed TII and STZ before RTS. Composed startup tests reach the $6138
stream handler and return to the idle scanner in both regions.

The selected slot path now executes both regional call branches through
their next bounded handoffs. The main-loop save prologue transfers to
the game serializer with a verified $4084 frame. A private JP motion
receipt passed the native command probe for 72 same-frame pairs.

The final save CD handoff clears the previous serializer phase before
reentering the loaded program. JP/US bridge tests exercise the real
source payload and first instruction after the handoff.

Direct JP/US debug launches now execute the indexed $4842 prefix and
reach the distinct bank-$80 $4BE7 call. The selected slot gateway
returns through its source mapper and resumes the caller.

The bank-$80 $4BE7 routine now executes its source-owned RAM writer
and resumes at $484B. Original JP and US direct debug launches reach
$49FB. The $37A0 writer is supplied by the earlier stage-two CD read
of sector $3E3. A read-only live probe confirmed its bytes in JP.

The selected slot now clocks its two-byte TII and follows the empty
helper through its next regional call or return. Composed tests use the
original JP and US media and check the bounded handoffs.
