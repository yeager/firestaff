# Native Theron replay verification

Build `test_theron_v1_native_zip_stage` with CMake and testing enabled.
The executable links a fingerprint of the Theron native C and header sources,
the replay test, and the relevant build files. The runner compares that
fingerprint with the checkout before opening media. Compiler flags and external
libraries are outside this fingerprint.

Set `FIRESTAFF_THERON_SYSCARD3_RAW` to the original System Card 3 file and
`FIRESTAFF_THERON_JP_ZIP` or `FIRESTAFF_THERON_US_ZIP` to the corresponding
original archive. Use a fresh private output directory because logs can contain
runtime state. For example, with `BUILD_DIR` and `REPLAY_DIR` set to the build
and private output paths, run

```sh
cmake --build "$BUILD_DIR" --target test_theron_v1_native_zip_stage
python3 scripts/verify_theron_native_replay.py \
  --executable "$BUILD_DIR/test_theron_v1_native_zip_stage" \
  --output-dir "$REPLAY_DIR" --case jp-control
```

Use `--trace-pose-chain` to include bounded pose-chain diagnostics in
the private logs. Ambient world-probe settings are isolated from the replay.

The available cases are `jp-control`, `jp-move`, and `us-replay`. Repeat
`--case` to select several, or omit it to run all cases. `--source-root` can
select a matching checkout when the runner is invoked elsewhere.

The summary records the executable hash, source fingerprint, stop state, and
recent source PCs. An early boundary is a failed replay even when the process
exits successfully. A passing movement receipt requires the expected source
state and input observations through the requested frame. Focused source tests
with scripted device responses do not establish end-to-end gameplay parity.

With trace diagnostics enabled, a replay also records a bounded sequence of
CD phase, interrupt, DMA and selected BIOS instruction transitions. The trace
can stop at its capacity during repeated interrupts. It is diagnostic evidence
and does not establish that the game reached a playable scene.

The diagnostic receipt also records the live VBlank counter, IRQ control and
status, and VDC control and interrupt state. Reading this snapshot does not
acknowledge the guest's VDC interrupt.

The native backup RAM path validates the complete HUBM directory and any
Theron record present. A valid directory containing other games can be opened.
The BIOS write path can append the Theron record when space permits, preserving
other records and writing the directory terminator. Invalid directories and
invalid Theron payloads are rejected without modifying the backing file.

The bounded HuC6280 startup lift covers the authenticated JP Track 02
instructions at $40FA–$411D. It rechecks the live mapped bytes before each
instruction and returns control to the existing cold owner for other code.
The generator accepts the original authenticated track and can reproduce the
checked-in C without a build-time media dependency. Its differential test
compares CPU state, RAM, bus writes and cycle counts against the cold owner.
The native backup RAM latch retains the last validated directory when a later
write fails validation. Slot reads reject truncated payloads before copying.

The US scene-dispatch verifier compares 122 mapped instruction samples
with the authenticated Track 02 image. The optional
`theron_us_scene_dispatch_source` test also replays the captured
$5039 and $5040 calls against the native reference owner. Supply
`FIRESTAFF_THERON_TRACK02_RAW` and
`FIRESTAFF_THERON_US_SCENE_DISPATCH_TRACE` to run it. The trace is
hash-checked before the native test receives it. This bounded receipt
does not establish the full live scene state or interactive movement.

The JP movement visibility body at $6D:$C9C5–$C9EE has a bounded
generated HuC6280 owner. Its custom emitter follows the per-function lift
and differential testing workflow of yeager/pcrecomp, whose existing lifters
target x86. The mapper call remains with the native mapper owner. The timed
caller retains clock and interrupt ownership. The optional
`theron_v1_lift_visibility` test checks regeneration from authenticated
Track 02 and compares instruction state, cycles and memory against the
native visibility owner. The generated C builds without game media.

The timed movement capture test checks the authenticated pre-TII snapshots
and exercises native timing. The index-owner test uses original JP code
with controlled CPU and RAM inputs to check instruction and stack behavior.
These tests do not establish that the cold-start game reaches movement.

The JP index-child lift covers $51C5–$51CE in the timed movement path.
The $7A instruction restores Y and updates N/Z while preserving A.
The native command and main-init owners use the same instruction semantics.
The optional `theron_v1_lift_index_child` test checks regeneration and
compares 256 CPU inputs with the corrected native owner. The actor's
direct $55DA builder call has a separate stack-frame regression.

## Main initialization and input

The [native main initialization](../THERON_V1_NATIVE_MAIN_INIT.md) owners
check the mapped source and caller state for each supported regional path.
The JP row cleanup and US main-gate tests exercise bounded source operations.
The regional title-click tests compare a short mouse make with the held Run
mapping before gameplay handoff. Inventory tests exercise the native raster
coordinates through both the frontend and SDL pointer paths.

These focused checks do not replace strict replay. A replay that stops before
the expected movement state remains a failed gameplay receipt.

The native PSG mixer uses the integer master tick at or before each host
sample. A register write on the following tick affects the next sample.
The regional native frontend CDDA tests include a fractional sample-boundary
regression alongside the authenticated handoff checks.

## Modern output

Theron Modern uses the native VDC/VCE raster with the host presentation
scaler. The launcher and in-game graphics panel offer 3840x2160 UHD and 4096x2160 DCI 4K,
1920x1200, 2560x1600, 2560x1080, 3440x1440, 3840x1600 and
32:9 output at 3840x1080. Theron Modern supports up to 4096 pixels
in width, 2160 pixels in height and 32:9. Oversized saved selections are normalized. Select 21:9 or 32:9 separately to
fit the image to an ultrawide viewport. The host scaler stretches the native
raster to the selected aspect. The game camera retains its original field
of view. The 3840x2160 output with 32:9 uses letterboxing. Pointer input is
mapped through the same viewport and clicks in the bars are rejected.
Modern fits the selected aspect even when global fixed scaling is enabled.
The SDL software regression checks authentic raster output at 4K and 32:9,
including pointer mapping and rejection of clicks in the letterbox bars.
The selector regression also exercises direct menu activation, the F10
presentation controls and inverse mapping on standard and HiDPI drawables.
Physical display and GPU driver behavior still require platform testing.

Modern can present the packed native raster directly at the selected target
resolution when the host canvas has no overlays. This preserves native
scanlines that would otherwise be lost in the intermediate 320x200 canvas.
Host overlays and non-packed rasters use the composited canvas path.
F10 shows FIT and integer scaling as locked in Theron Modern. Global
scale preferences are preserved for other games and presentation modes.
Pointer steering uses the displayed raster pixel before converting it to
standard-pad coordinates, including at the edges of the active image.

The JP scene renderer has bounded owners for rectangle projection, the
$CDFB block copy, the $CFC0 nibble expansion and the $CFF7 record
selection. It also covers the $D072 alternating transfers and the patched
jump operand. The timed regression uses the authenticated live scene prefix and
seeds the source return frame when the captured path takes the early clip
branch. It checks both block copies, all 256 expanded bytes and the $D021
zero and nonzero branches through $D61F. It verifies the 8- and 32-byte
transfers, the four bit-plane writes and the coordinate updates. A forced
loop exit additionally checks the palette expansion and 32 VDC reads and
writes. The nonzero multiply branch uses a controlled byte change.
A separate clip-return fixture preserves the source stack and follows the
$CE0B reset and $59B6
indirect dispatch through $AEC6 and the original $B2C9 return. The next
dispatch to $A215 is qualified against the JP subentry source. The projected
fixture does not establish that the full game reaches the projection
during play. A separate forced-exit case exercises the $45DD callback
and coordinate restoration, including the loop and return branches.

For bounded diagnostic observations of the input and coordinate chain, set
`FIRESTAFF_THERON_WORLD_TRACE_POSE_CHAIN=1` with the world probe enabled.
The trace records physical pad changes and mapped source sites $C22E,
$C295, $C297 and $C1FC, including the staged and active coordinates.
Observations occur at frontend step boundaries and may miss instructions
collapsed by a timed owner. Stack word presence is diagnostic context and
does not establish call ownership or movement.

## Regional scene continuation tests

The JP focused fixture checks the alternate bank at the $B69B target,
the far return mapping and the $A242 subentry route. The US fixture
checks the $C477 bounds reader, its $5147 builder handoff and rejection
of a corrupted outer return frame. The timed US fixture also checks the
nested $C4C0 call and the two-byte transfer from $20A8 to $2036.

These tests use authenticated regional code with controlled CPU and
memory state. They establish the bounded instruction paths and stack
checks. Complete cold-start replay and interactive dungeon movement
remain unverified.

The JP scene fixtures also cover the $B775 return path, the $DB42
projection and the $B02D scan. The row trampoline restores the
temporary bank before resuming the renderer. The US product fixture
checks the distinct $51BA/$C480 return frame at $59BB and rejects
corrupted return bytes.

The JP row fixtures cover the second row, plane transfers and mask loop.
The $B368 fixture covers the distinct descriptor call and its $ADB1 and
inline-clip return frames. The US $B0A8 fixture covers the descriptor
and renderer entry. The timed regression checks that a pending scene-call
boundary cannot preempt the qualified US owner.

The optional `theron_v1_native_zip_recursive_stream_us` test starts from
power-on with a populated original BRAM image supplied through
`FIRESTAFF_THERON_BRAM_RESTART_US`. It checks the recursive stream frame
and rejects corrupted copies. Supply the original US ZIP as for the other
native ZIP tests. The JP source tests use `FIRESTAFF_THERON_TRACK02_JP_RAW`
and verify the track hash before reading code. Missing media skips these
tests. These checks do not establish that Continue or dungeon movement
works end to end.

The JP $B368 render fixture also follows the first zero return and the
second nonzero $ADB1 call through the $CDF4 clip and $CE14 descriptor
to $CE17. It rejects a corrupted saved return byte. The US timed fixture
checks the $AEC0 mapper handoff with its full 39-cycle budget in the US
render phase. These fixtures use controlled state and do not establish
end-to-end gameplay.

The JP $B368 fixture continues through the $CE17 renderer, projection,
output and service paths, then checks the mapped $B392 return and $B028
handoff. Some RAM values are controlled by the fixture. The US renderer
has a separate regional continuation through the $CE17 projection and
divide handoffs. Its inline clip dispatcher saves the previous zero-page
pointer on the stack before entering $C200.

The JP $B431 branch fixture checks the $B025 operand and rejects corrupt
source and stack data. Its branch condition is supplied by the test.
The US $C200 regression checks the live regional descriptor frame.
The US renderer also has bounded owners for the $CE89 bounds, $C321
check, $CECE projection and $C364 output paths. The focused tests
exercise source-qualified transitions with controlled state.

The JP $B501 fixture covers the nonzero $47 branch and the $B525
lookup path when $4D is zero. Its row-transfer completion is supplied by
the fixture. The nonzero lookup and subsequent scan require separate
verification. The US fixtures distinguish the self-patched $B0A8 to
$B3EB descriptor from the original $B322 descriptor and check the
$A225 saved pointer against the authenticated $A223 caller. These
bounded checks do not establish a playable dungeon.

The JP timed scene path also recognizes the authenticated $AF88 copy
frame after the $B69B continuation. The US path checks the $B82C
inline callback and its saved return frame. These owners extend the
bounded scene execution. Strict regional replay still stops later in
the scene code and remains necessary for gameplay verification.

The JP bounded scene path now covers the authenticated $B7B4 far
descriptor for $6525/$15 and the $CC38 resolver continuation. Focused
tests exercise the far mapping and the source-qualified TII path. The US
path also covers the $407A wrapper return and the local $4089 counter
loop through its far-call boundaries. These tests use controlled runtime
state where necessary. Strict original-media replay remains required to
verify the complete scene and interactive dungeon.

When the renderer cannot allocate the requested texture, the indexed
presentation path can upload bounded tiles. Linear filtering first scales the
RGBA surface to the output rectangle. The SDL software tests compare the
result with the normal presentation path using the authenticated dungeon state.
Physical GPU sampling and performance remain unverified.

The JP row owner accepts the $44EE mapper return with dynamic saved
coordinates only when the observed bank and return frames match. The
focused regression rejects altered frames and adjacent unverified banks.
The US joypad owner can hand its no-direction POST to the authenticated
caller continuation with the live IRQ stack frame intact. The direction
regression checks idle and input-call paths and rejects a corrupt frame.
These bounded transitions do not establish full movement parity.

The JP $CD15 regression reads the live indirect operand from mapped
memory and rejects unowned hardware addresses. The US resumed $D342
call is qualified by its bank and saved frame before executing the
existing far trampoline. Its target body remains separately owned.

The US single-run strict replay retains coordinate-copy diagnostics. A
matching copy alone cannot establish that the requested directional input
caused movement. The single-run verifier rejects US movement receipts.
The paired test below separately requires both native control and move runs.

## Paired US cold reference

The optional US paired witness uses the same cold startup and II hold in both
runs. Only the move run adds UP at frame 3510 for 60 frames. Read-only PCE
Fast observations at frames 3505, 3519, 3550 and 3600 establish level 02,
facing 01 and a position change from 02,03 to 03,03 in the move run. The
control remains at 02,03. The move's $6E:$C1FC TII has SP $EB and mapping
FFF8687479706E00. Both selected pad reads agree with the host input.

The paired test checks pinned private trace hashes and original Track 02
bytes. Set FIRESTAFF_THERON_US_PAIR_DIR to the private directory containing
control and move pose.trace and motion.trace files, and
FIRESTAFF_THERON_TRACK02_US_RAW to the original raw track. To require the
live native pair, also set FIRESTAFF_THERON_US_ZIP to the original US ZIP
and THERON_US_PAIR_NATIVE_REPLAY to the absolute path of the built
test_theron_v1_native_zip_stage executable. Run
`ctest --test-dir build -R '^theron_v1_native_motion_receipt_us_pair$' --output-on-failure`.
The CTest target supplies the native motion adapter. The live test checks
source provenance before and after each replay and fails until both runs
reach the qualified result. Reference observations alone do not prove native
gameplay.

## Native restore gate

The source-qualified restore gate checks the original JP and US caller,
runtime bank mapping, and stacked return address. Its branch reads the
mapped work RAM byte and reports either the return or the start of the
copy path. The three bounded copy loops and RTS preserve the original register and
cycle outcomes. Their caller must exclude interrupts during each chunk.
The routines require the original mapped code and stacked caller. The
loaded-entry owner can dispatch the original bounds routine one instruction
at a time, with live clock advancement in the game-timed path. Its exact
outer stack frame is required. The live bounds test compares its
instruction-timed execution against the bounded copy owners at each
loop boundary, including RAM, registers and cycles, using original BRAM
input. This does not yet establish a cold
game-driven Continue or a resumed playable session. A cold game-driven Continue still
requires an enclosing native owner. The gate alone does not establish a successful
native restore. The focused real-media test covers all seven dungeon
copies in both regions.

## Loaded far handoff

The timed loaded-target path qualifies the paired outer return and wrapper
for the original regional variants. It executes the two post-bounds far
trampolines one instruction at a time and stops at the selected callee.
The focused test covers both calls for all seven dungeon copies in each region.
The loaded game path routes the $CF02 prefix and $CDE0 callee through
source-qualified owners and clocks the far return and caller prefix. The
relocated JP variant stops after its first authenticated call. Block transfers,
external waits, and the third far call remain unowned.

## Regional scene continuations

The JP mapper return accepts the observed $72 bank only for the authenticated
$2F40 frame, alongside the previously verified $69 mapping. The US scene
continuation owns the signed geometry helper and the clip path through $DD3F.
The next far call remains an explicit boundary. These focused tests use
original code and reject corrupted return frames.

## Loaded polling and far call

The loaded path clocks the $4526 polling helper and checks its paired
caller and outer frames. It continues through the regional $5D50/$5D52
and JP alternate $5D53 far-call paths to $6A:$D9FB/$DA0E.

The callee owns the nested helper, its saved frame, indirect read and
self-modifying TDD operands. The short TDD transfer validates the live
operands and clocks the transfer before restoring the registers and
returning to the caller. The following target and nested bit helper are
owned through the next far call or taken branch.

The next far trampoline reaches the regional $4E2C/$4E2F/$4E31 gateway.
Its prologue and mapper helper are clocked through the first unowned
instruction. Further targets remain separately bounded. Runtime source
checks are scoped to each executing US block, with full media
authentication retained at initialization. Original-media tests check
repeated polling, interrupt arbitration, exact cycle counts and invalid frames.

## Loaded gateway dispatch

The regional gateway clocks its source-qualified dispatch, both setup paths
and the mapped jump to $B920/$B9A3. The bounded transfer uses the original
source and regional destination, defers IRQ entry until the instruction
completes, and reaches the regional $5981/$5984/$5983 call. The bitmap body follows the authenticated descriptor through the
nonzero call at $B8C3/$B946. The source-derived zero branch has no
verified reachable original-media route. Focused tests use the authentic
nonzero path and reject corrupted frames and code.

The rectangle decoder now follows the authenticated regional table through
its return. The US scene path owns the signed two-extent clamp and the
subsequent geometry and mask updates through $DC15. The nested $5B8F
helper follows the original TXA, CLC, ADC, TAY and RTS boundaries. Its dispatch distinguishes the live
$6E scene bank from the $6D writer bank. Visibility tests exercise both
axes and reject corrupted code.

## Standard data discovery

The native CLI regression links the original regional ZIP into
`~/.firestaff/data/theron` under an isolated home directory. With no
explicit data path or region, the game must discover the archive and
enter the native session directly. This checks startup and clock
advancement, not a playable dungeon.

## US visibility difference helper

The US native scene owner now qualifies the $DC16 far call and the
bank-$6A:$D27E three-byte comparison helper. It checks the nested return
frame and restores the outer bank mapping at $DC1B. The focused test uses original media and controlled RAM states
to cover equal, borrow and upper-byte mismatch cases and rejects
corrupted context. The caller continuation is covered through $DC62.

The US continuation now owns $DC1B through $DC62, including the three
distinct returns from the original $5BA5 bit-mask helper. The next far call
at $DC63 is covered through its loop entry. Focused tests use original media and controlled RAM states to exercise
the branch paths and reject a corrupted nested return.

The JP row owner accepts the observed $CD48 continuation with the exact
$3100 pointer and bank mapping. The focused test checks the rotation and
rejects a corrupted pointer or bank using original media.

The US $DC63 far call now owns the $6A:$DBE8 indexed loop, including
the empty return and the saved index at $DA0E. The latter helper is covered through $DA1E. Tests use original media and controlled RAM
states for the loop branches.

The JP row continuation now retains the exact $3100 pointer through
$CD51 and the existing $CD6E transfer and $CD75 plane guards. Original
media tests exercise both branches with controlled row state. The loaded
native path also dispatches the authenticated third restore far call to
$CC77/$CC85. Its callee remains a separate ownership boundary.

The US $DA0E helper now qualifies its $4540 copy service and bounded loop
through the next $DA1E call boundary. Original-media tests exercise the
empty and nonempty paths with controlled RAM and validate the stack.
The JP $CD79 continuation test follows the selected transfers to the
existing tile entry using original media and controlled row state.

The loaded restore slot now checks its paired source frame and bank
mapping before reusing the timed slot owner. The canonical helper entry is
qualified. The shifted JP seventh-copy helper is covered through $456F.
Focused tests use original regional media and check mixed-frame rejection.

The US $DA1E call now qualifies the $5B99 predicate, its far and inline
frames and bank mapping. Controlled RAM tests with original media cover
both predicate outcomes and the $B9 bit branch through $DA29 or $DA6E.

The JP $CB9C return also accepts the observed exact $3100 pointer under
the qualified mapping. The focused test checks the captured frame and
rejects corrupted pointer and bank context.

The shifted JP seventh-copy helper now executes the qualified $453D
prefix through the $456F transfer boundary. Tests with original regional
media check the self-modified operands, stack and mapper. The transfer is now covered by the timed owner.

The US $DA29/$DA6E continuations now cover the source-derived bit tests,
jumps and index selection. Focused tests exercise 16 controlled branch
combinations using original media. The JP $44EE mapper callback accepts
the observed $3100 frame only with its qualified mapping.

The US $DAF1 continuation covers the flag branch, selected pre-call paths,
the $DBE2 return and the $DA8E call boundary. Focused tests use original
media with controlled branch states. The called owners remain separate.

The shifted JP restore transfer at $456F now runs with the original
source operands, stack and mapper checks. The timed test verifies the
41-cycle transfer and rejects corrupt context. The JP $C589 frame guard
also accepts the source-derived $3100 pointer under the exact mapping.

The JP $CBF9 plane guard now accepts the observed $3100 pointer with
the complete $CBD6 return frame. The focused original-media test rejects
corrupted pointer and bank context.

The native power owner now tracks mapped RAM writes from reset through
stage-two handoff. Regional cold tests verify the original reset clear
establishes $2926/$2E20 and that the same validity state survives handoff.
Unknown bytes remain unreadable.

The US $D974 owner now qualifies its one-byte inline copy and extent
checks. The $D6A1/$DB77 path validates the saved index and predicate
return through the next far-call or branch boundary. Focused tests
cover controlled branches and reject corrupted context.

The direct $4002 projection now accepts only a pristine power-owned
validity tracker before switching to its explicit projection tracker.
The cold reset and handoff retain their live tracker. US $D6AF qualifies
the seven-byte inline copy and empty extent loop through the next predicate.

The US $D70A/$D717 bounds paths now qualify their original helper and
branch instructions through $D75D/$D78C. Focused tests cover ten
controlled bounds cases. The JP $CCAC guard also supports the qualified
$3100 callback and rejects hardware mappings. These are source-derived
tests. The strict cold replay currently stops earlier at $42AB while
provenance of its mapped CD RAM read is investigated.

The US $D75D/$D78C source-qualified continuation covers the nested
$5BE6/$5BC8 query and its direct return, followed by the flag and
draw-follow branches. Separate calls at $53F1, $5436, $43C2 and $5CCE
remain boundaries. Focused JP/US tests use original media with controlled
branch context. This does not establish a cold gameplay path.

The JP $CC90 zero-descriptor branch now owns the nested $CBF9
callback, checks its $CC97 and $9BCB return frames and $3100
mapping, and returns to the existing $C721 cursor path. Focused
tests use original JP ROM with controlled branch context. This branch
has not been observed in a cold session.

The US $D75D nested pair query now uses the existing $5BE6/$5BC8
and $53F1/$5436 child owners under the original $D75F return and
inline or far frames. Focused JP/US original-media tests exercise
the bounded decode and reject corrupt stack context. Remaining
type-specific child paths and cold gameplay reachability are open.

The JP $CB9C–$CBE8 continuation follows the $CC90 callback and
checks the saved frame and original mapping. Its focused original-ROM
test covers both mapper pairs. Cold reachability is unverified.
The native cold power owner clears CD RAM using the PCE Fast
HuC_Power reference policy. This models initial hardware memory and
preserves subsequent writes through handoff. A matching original JP
trace reached $42AB with an unwritten $8B85 byte equal to zero.
Physical power-on RAM contents are not established by this reference.

The reference is Mednafen 1.32.1 (Debian package 1.32.1+dfsg-3),
`src/pce_fast/huc.cpp` lines 396-399, `HuC_Power`. The unmodified
source file has SHA-256
`555207ca004229d6ef9f902865501a4355de1bd84429cd41f4e84c2ce0d93b74`.
The original JP trace used for this comparison recorded no preceding
write to the observed CD RAM byte. Mednafen is used for offline
comparison only and is not a Firestaff runtime dependency.

The US $D7A8 continuation covers the original $43C2 helper, $44ED
mapping and self-modifying $D7D5–$D7D8 path. It stops at separately
owned $BACD/$5CCE calls. Focused JP/US tests check original media
and reject invalid stack context. Cold reachability remains open.

The US $D7DE call qualifies the original $5CCE prefix, mapper and
$D7DA caller, then resumes at $D7E1 after the child returns. Focused
JP/US original-media tests check the frame and reject corruption.
The child remains a separate ownership boundary. A separate legacy-CUE diagnostic stopped at $E018 on frame 1645
without a qualified subchannel. Original-ZIP replay uses the
authenticated TOC and reaches the later $44EE frontier at frame 3395.
Neither diagnostic establishes completed gameplay.

The original-ZIP US replay stops at $D98A on frame 3654 in the
previous candidate. The bounded owner now handles the $D98A/$D9A0
BSR calls and $D9D7–$D9EC helper with original caller-frame checks,
then hands off the $59BB child with resume address $D9EF. Focused
JP/US original-media tests reject corrupted return context. The
child and cold movement remain unverified.

The US $D98A/$D9A0 path now hands off to the source-qualified
$59BB–$5A44 product helper. Focused JP/US tests exercise both BSR
callers and reject corrupt stack frames. The $D9EF transfer remains
a separate boundary. This does not establish cold movement.

The cold save boot now qualifies the original nonzero BM_READ path
to $E054 and the SEC/RTS return to its wrapper. Focused JP/US tests
cover all seven entry variants and reject corrupt stack or descriptor
context. A further test executes the timed delete service on a private
copy of authentic US BRAM and checks the wrapper VDC sequence through
wrapper+11. The continuation beyond that point remains open.

The US $D9EF continuation executes the source-qualified TII and
post-copy instructions after the $59BB product helper, stopping at
the separate $5ABF call. Focused JP/US tests check the instruction
and caller context. Cold movement remains unverified.

The US paired move replay previously stopped at $D3C7 on frame 3510
while its control passed. The bounded owner now checks the actor
frame and distinguishes the nested and outer $D3AF returns. Focused
JP/US tests cover both flags and corrupt frames. The zero branch
lands at $CD87, which still needs its separate owner.

The JP $44EE variant now accepts the exact $32C0 row pointer and
$CD0E/$CD12 mapper caller observed in the original-ZIP replay.
Focused original-media tests exercise $44EE through $CD13 and reject
corrupt frames, mapper returns and stack pointers. The new variant
still needs separate qualification after $CD24.

The JP $44EE variant now owns the $CD47 PHA and qualified
$CD48/$CD4B/$CD4E bit tests with the original nested frame.
Focused original-media tests and sanitizer checks pass. The
private strict ZIP replay reaches $CC5F after this continuation.
Cold movement remains unverified.

The $CD47 continuation also qualifies the nested $CC5F call through
$CD51. Original opcode $46 is LSR, so the incoming carry does not enter
bit 7. Both row owners now shift correctly. The focused tests use the
observed $89 byte and incoming carry, and check the resulting $44.

The JP non-merge row continuation now qualifies the self-modified TII
operand at $CD68 through $CD6E. The source must match the mapped row
pointer and the saved caller frame. Focused corruption tests reject
altered pointers and stack bytes.

The US $D342 actor path now owns the $CD87 call to the inline copier.
The copy returns to $CD8B with the enclosing actor stack intact.
The remaining actor continuation still requires native coverage.

The US actor owner now executes the source-qualified $CD8B through
$CDAA instructions for the zero-$DA branch. The other branch and $CDAB
remain separate native continuations.

The JP row TII now validates its saved registers, source operand and
mapped row relation when resuming after the stack is overwritten.
The entry guard remains separate from the resume guard.

The JP plane owner now accepts the source-qualified $32C0 row after
the TII return and executes $CD75 through $CD7C. Focused tests reject
corrupted row pointers and saved bytes.

The US actor owner also clocks $CD94 through the $CD97 inline gateway
and exposes the separate $CDAB call with its $CDAE return. The target
bodies remain separate native continuations. The command owner now
implements $87 as SMB0, preserving the other bits and CPU flags.

The JP row return at $CB9C now accepts the exact paired $32C0
pointer and saved return frame. The focused test rejects altered
pointers and bank mappings.

The JP row callback and return now accept the paired $32C0 frame.
The cold initializer retains ownership of its nested $59BB product
call. Its $D9EF transfer clocks the 17-cycle setup and subsequent
byte phases, using the saved entry CPU for ownership checks.
A focused original-media test covers the complete transfer.

The JP mapper now accepts the exact paired $32C0 frame during its
second call. The focused test rejects altered pointers and bank mappings.

The US $DCDB gateway now executes the source-qualified product and
four-byte TII before handing off to $D73B. The $4D70 prefix owns the
mapper and coordinate setup through its $4501 call. Focused tests
cover the saved frames and transfer timing. The callee bodies remain open.

The cold initializer now qualifies the $5ABF divide call with its
two observed caller returns. Focused timed tests execute the source
instructions and reject altered stack and mapper context.

The JP row owner now validates the $32C0 mapper and $C589 callback
frames. The enclosing row owner checks the paired return before executing
its instructions, including after the TII changes the stack.

The cold initializer now owns the $D9A8–$D9CE extent and its
source-qualified $D9C8 call. Focused timed tests cover the original
comparison and saved return. The $D9CF far call remains open.

The US $D73B actor helper now covers the nested slot query and
rectangle division through its inline restore. The $4501 path owns
its mapper restoration through $CDAE. Focused source tests exercise
the returns. The external $D2CA and $BACD callees remain open.

The cold $D9CF far call now preserves the enclosing $DBE8 frame and
enters the source-qualified $4E31 mapper prefix. Focused timed tests
cover its stack and bank restoration setup. The body remains open.

The cold $4E31 target now executes its source-qualified comparisons
and branches through $4EA3. Focused timed tests cover the cold frame.
The target body remains separately owned.

The JP $3480 row also validates its mapper and cursor frames. The cold
US sprite path now reaches the $BACD transfer through the original
$4EA3 branch. Focused tests cover these source-qualified continuations.

The cold sprite path now accepts the source-qualified $5983 inline
frame after the $BACD transfer. Focused timed tests cover the return
and reject a corrupted saved address.

The $3480 JP row now qualifies the TII and plane frame using the
observed paired pointer and saved accumulator. Focused tests reject a
corrupted pointer. Native movement remains unverified.

The cold sprite path now validates the $BAD9 inline return and its
outer bank frame. Focused timed tests execute the source-qualified
continuation through $B946 and reject an altered return.

The cold sprite rectangle path now qualifies the $B946 continuation
through $BAF7 and the $BB42 handoff. The US actor path also owns the
nested $D2CA call and its return to $D763. Focused source tests cover
these frames. The remaining callees and full movement are open.

The cold sprite extent descriptor now owns the $BB4A return and
$B962 continuation with the original nested frame. The US actor path
qualifies the $BACD callee. Focused tests cover these frames.

The cold sprite extent now covers the $BB4B and $BB52 continuations
and the timed horizontal writer under its original nested frame.
Focused tests cover the handoff.

The JP $3480 row also enters the $CC9B callback with its saved pointer.
The row and mapper guards retain the original outer frame through
$CD0A. Focused tests cover the paired mapper calls and reject a damaged
frame. Full native movement remains unverified.

The US actor continuation now covers the $CDAE bounds and lookup paths
through $CCEF and $CE15, including the $5D7D call boundary. Focused
tests exercise the source-qualified branches and reject changed frames.

The US $CE15 classification and coordinate checks now retain the
source-qualified caller through the $CEE6 and $CEF2 prefixes. Focused
tests cover eight branch vectors and reject altered frames. The far
and shared rendering calls remain explicit boundaries.

The literal source audit also compares the JP row entry, mapper and
resolver instruction arrays against the authenticated Track 02 file.
Mutable operands and live stack ownership remain runtime checks.

The cold extent also owns the vertical segment and its nested row
returns through $BB09 and $BBE0. Focused source tests cover the segment
frames. The US $CCEF refresh path now reaches its $5D87 call boundary.

The cold extent now routes the $BC09 vertical writer through its timed
transfers. The JP $3640 cursor return retains its $CCF8 frame through
the mapper pair. The US $5D87 wrapper preserves the actor bank and
adjusted return. Focused tests cover these handoffs.

The coordinate increment also accepts the direct $BBFB call frame at
$B92C, with the original $BBFD return address. The nested caller retains
its separate stack checks.

The US actor initializer owns the two local type readers reached through
the $5D87 and $C141 nested frames. The native helper verifies the source
instructions, bank and stack before executing the readers. The following
$C0EC/$C1A3 continuation remains external to this owner.

The JP startup path routes the qualified $BB37 block transfer and
following TYA and JMP through the existing native owner. The US actor
initializer also executes the nested $C0EC type reader, returning to
$C1A3 or handing off $5346 for type 4. The $5346 body remains external.

The JP extent dispatch at $59A5 and the source-qualified $4EB9 entry
retain the enclosing far frame. The US source audit also compares the
local actor type reader at $5109 against the authenticated Track 02.
These checks do not establish native movement parity.

The JP $4F16 setup entry is routed through its existing native owner
only with the qualified extent frame and mapped banks. The focused test
checks the first store and rejects a corrupted return frame.

The JP $4F30 extent entry validates the mapped source and caller frame
before handing off to $48AE. Focused coverage checks that call and rejects
an incorrect stack pointer.

The JP $B9A3 path routes its qualified TII and inline continuation with
the nested extent frame intact. The US $5346 owner handles the local
index wrapper and projection through $44F7, then hands off $5147.
Focused tests reject incorrect frames and exercise mapped projection.

The JP $B9C1 taken branch routes the reverse block transfer and restores
the selected bitmap with the qualified extent frame. The US $5147 builder
now runs the source-qualified product and mapper path under the nested
actor frame. Focused JP/US tests check the handoffs and corrupted frames.

The extent bitmap owner takes precedence over the shared $B946 dispatch
when its exact frame is present. The regression invokes the main
initializer to check the routing decision.

The US post-builder path uses the existing source-qualified tile gate
and lookup for the nested $C23F/$50F6 caller. Focused tests cover both
branches through $50CC and reject a corrupted stack. The $5102/$5103
instructions load the indexed byte using Y.

The US nested actor path continues from $C242 through the qualified
$C332/$C3E3 and $C446 owners to $C4A3. The next $C4DC/$C6FC branch
remains external. The focused real-media test checks the scene frame
and rejects a corrupted return.

The JP $B9C9 extent row uses the source-qualified nested bitmap owner.
The focused test exercises the live extent frame and rejects a mismatched
caller. The $BA88 helper also rejects an incorrect stack depth even when
the return word is plausible.

The US $C6FC path resumes through the source-qualified $C14E owner.
Focused tests cover the captured branch and the alternate command path.
The $C562 palette call and $C4F6 branch remain external.

The JP $B9DC extent path routes the nested pixel writer using the
qualified caller frame. The regression checks dispatch precedence and
the timed transfer context.

The captured US return path restores the bank and scratch bytes through
$4628 to $5D8C. Focused tests reject a corrupted stack. Alternate
$C562 and $C4F6 paths still need separate ownership.

The US alternate $C562 palette path returns through $C565. The
$C4F6 branch hands off $C4F8 to the far-call owner. Focused tests
cover the handoff and corrupted frame rejection. Full nested $D0F8
execution remains unverified.

The JP $B9DE post-row path retains the qualified nested extent frame
through the coordinate helpers. Timed $BA3F transfer completion accepts
the extent's $69 bank and rejects an unrelated mapping.

The JP $4F40 return uses the qualified mapper owner and restores the
nested extent caller at $4EC8. The focused regression checks the source
RTS and caller frame.

The JP $4EC8 continuation checks the original BSR instructions and
nested extent frame before resuming the descriptor loop. The focused
test covers the qualified return.

The JP extent row also accepts the source-defined $4ED5 caller return
with the same mapped code and descriptor pointer checks. Focused
coverage checks the third nested frame.

The US $C4F8 far call checks the adjusted return and bank mapping, then
runs the existing inline $4540 service through $D0FC. Focused tests
reject a corrupted frame. The $D0FC continuation remains unowned.

The JP $4F0B block uses the mapped extent frame through its bounded
coordinate work. The US $D0FC continuation checks the inline service's
return frame and handles the source-defined branch to $D121 or $D119.
Both following US owners remain separate. Focused tests cover the
captured path and controlled branch conditions.

The JP mapper return at $4F0D is qualified by its $4EE1 caller and
source bytes. Focused coverage rejects an incorrect return.

The JP $B9A3 mapper continuation checks the $4F0D/$4EE1 caller
frame. The US $D119/$D121 path covers the source-defined comparison
and return. Focused tests check the nested frames and branch conditions.
The $5B34 self-modifying transfer has a bounded native owner for mapped
main RAM with source equal to destination plus one. The zero-length
full-address-space transfer remains unowned.

The JP $5983 helper resumes the source-qualified inline operation with
its nested mapper frame. Focused coverage checks the return and rejects
an incorrect stack.

The US $5B34 return restores the nested mapper and inline service
frames through $C501. Focused coverage exercises the bounded transfer
and rejects a zero-length transfer.

The JP $B9AF extent dispatch is owned by the native game initialization
path. The guard checks the live rectangle frame and source instructions.
The cold probe reaches $B9C9 with the authenticated mapping.

The US $D156 path runs the qualified inline transfer and branches through
$D17C. The next $D17E/$D1B7 owners remain separate. Focused tests
cover the source-defined zero and nonzero branches.

The JP extent path now covers the qualified $B9C9, $B9DC, $BA24 and
$B9DE transitions. The focused tests retain the live stack and source
instruction guards for each transition.

The US $D17E continuation covers the source-defined comparison and store
loop through the $D1B7 return to $C51F. Focused tests cover this path;
the subsequent native scene owner remains to be verified cold.

The JP $BA08 continuation qualifies the $59A5 dispatch using the preserved
outer return frame and source instruction. The US $C51F continuation covers
the nested $D156 call and restores the source-defined stack at $C55C.
Focused tests cover both paths. Cold progression remains a separate check.

The JP $4F13 path returns through $4F15 to $4EE2 with the qualified
outer frame. The US $C55C path covers the palette and geometry branches
through $C565. Focused tests cover the source-defined branches and
reject mismatched frames.

The JP direct fallthrough into $4EFF is distinguished from the nested
BSR path. The continuation uses the committed pointer after the stack
slot is overwritten. A cold probe reaches $B9C9. The US $C162 and $C586
bridges reach distinct source-owned far children at $C23E and $CA9A.

The JP extent row continuation distinguishes the $B93A and $B92C return
addresses and admits the qualified direct $BA08 path. A cold extent probe
reaches $462F. Separate timed row guards accept the source-resolved $3640
row at $CD6E and $CD75 with the original frame and instruction checks.
The US $CA9A and $C23E inline saves and $C242 transfer lead to their
respective next owners.

The US $C26C and $C271 continuations cover the source-defined query and
branch selection. The qualified $C28A path reaches the $50F6 tile gate
and returns to $C28D for the negative-X branch. Focused tests retain the
original helper and caller frames.

The JP $CB9C return also accepts the authenticated $3640 row. An isolated
strict replay reached this return after the $CD6E/$CD75 corrections.

The JP strict replay reaches $44EE after the $3640 row corrections.
The intermediate mapper frame accepts the observed return and bank mapping.
The US $50CC continuation covers the source-defined lookup and bypass paths
in focused tests.

The observed JP mapper and $C589 callback frames also admit the $3640
row with their original bank and return checks. Focused tests cover these
frames. The US $C28D continuation covers the tile branch and facing call
through the nested $5039 return frame.

The JP strict replay reaches $CBF9 after the mapper and callback corrections.
The focused plane lookup test covers the observed $D6CB/$3640 frame and
rejects a mismatched frame.

The focused JP mapped-frame test includes the observed $3800 row at $CD0A.
The US $5039 and $C2A9 continuations cover the source-defined projection
and branch outcomes. The nested $4FC7 callee remains a separate owner.

The strict JP replay on the preceding build reached $44EE with zero
movement. The focused mapper continuation covers the observed $3800
frame and both mapper returns, rejecting a corrupted frame.

The focused US $4FC7 owner covers the inline copy and predicate branches
through $4FD3. Its subsequent projection and sentinel branches remain
separate. Cold replay is required to establish native movement.

## Source-generated mapper instructions

The JP mapper routines at $44E7 and $44F1 are generated from the
hash-verified original Track 02 image by
`scripts/generate_theron_huc_mapper.py`. The native row owners retain
their source, mapping and caller-frame checks. The real-media test
reproduces the header and compares each instruction across all accumulator
values with an independent reference. This bounded lift does not establish
complete native gameplay.

## US square continuation

The bounded US square path follows the original nested caller frame,
including the three-byte square-specific restore. Focused tests cover
the set-bit row branch, empty tile, sentinel and return at $5043.
The full native replay remains the authority for gameplay parity.

## JP row and US startup frame validation

The JP transfer owner validates the observed row table progression from
$2BC0 through $39C0 in $01C0 increments. It also checks the saved frame,
bank mapping and resolved transfer source. This bounded range does not
establish ownership of every scene routine.

The US $50F6 gate also accepts the distinct direct startup frame when the
original caller, return addresses and saved bank match. The nested
$5D8C frame remains separately qualified. Strict cold replay is still
required to verify movement and game-driven save and reload.

The nested JP scanner retains the outer $CB9B return while the mapper
changes the inner return to $CC9F or $CCA3. Focused tests cover both
mapper calls and the $C589 return with the $39C0 row.

The US $D9CF far call consumes its inline descriptor and resumes at
$D9D4. The $4599 slot copy uses one byte and returns to $DAFC.
Focused original-media tests cover the adjusted return and copy length.

The JP $CBF9 callback retains the $39C0 row and qualified mapper frame.
The US $DAFC and $DBC6 continuations use their original bank-$6A
instructions. Focused tests cover these paths and their return frames.

## Generated JP plane code

The bounded $CBF9 plane body is generated from the authenticated JP
Track 02 ISO. The checked-in header is reproducible with
`scripts/generate_theron_huc_plane.py`. The native owner retains source,
frame, mapping and interrupt checks, and owns mapper and RTS exits.
The real-media differential test compares the generated instructions
with the reference owner. This covers the JP plane body only.

The bounded JP $C758 VDC compositor is also generated from the
authenticated Track 02 ISO. Differential tests compare CPU state, cycles,
RAM and ordered port accesses with the reference owner. Shadow-port tests
check access ordering and do not establish physical VDC parity.
