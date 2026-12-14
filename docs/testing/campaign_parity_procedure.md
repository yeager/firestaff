# Campaign playability and parity test procedure

Use this procedure for DM1, then CSB, then DM2. It describes the workflow used
for the DM1 campaign work, including its limitations; it does not declare the
other campaigns complete. Read [AGENTS.md](../../AGENTS.md) before running it.

An earlier assisted DOS PC34 DM1 snapshot reaches authenticated END from Hall
of Champions using the explicit full-ending profile. It uses retained public
runtime archives and HP/mana/stamina assists. This does not certify normal
resources, every current-main production file or physical presentation parity.
Authenticated DOS English 3.4 selected-menu NEWGAME now starts the native
467-slot backend. Its current continuous campaign remains under verification;
older compact/native snapshots and their prefixes are separate evidence. This
is not a claim that every edition uses that backend. CSB and DM2 have bounded
startup and runtime results, not verified complete campaigns.
Use [DONE-dm1](../../DONE-dm1.md), [DONE-csb](../../DONE-csb.md),
[DONE-dm2](../../DONE-dm2.md) and their matching TODO files for current results.
Savegame feature work and RAR handling are deferred.

## Reproduce the explicit assisted DM1 ending profile

Use the [full-ending instructions](../dm1/dm1_pc34_assisted_full_ending.md)
for the checked-in profile and runner. It clears inherited test modes, retains
raw output and hashes, bounds the run and reaps the owned child. The profile
reuses the campaign executable and its real endpoint assertions. Record
assistance explicitly; an assisted END result does not close normal-resource,
presentation or edition parity. Later CSB/DM2 profiles need their own verified
campaign executable, edition and endpoint flags before reusing this runner.

## Normal-resource diagnostic profile

`tests/profiles/dm1_pc34_normal_resources_probe.json` uses the same executable
and runner with `NORMAL_RESOURCES=1` and all four resource-assist flags absent.
Use it as `--profile` in the [runner command](../dm1/dm1_pc34_assisted_full_ending.md).
It retains the requested ending assertions and is not registered as a passing
CTest: the recorded run currently exits 1 on map3 when a blocked retreat meets
the controller's conservative attack-reserve rule. A missing later endpoint must remain failure. Do not interpret an
explicit profile, a bounded prefix or the runner's output label as proof of
a normal-resource campaign. Original media remains local.

## 1. Pin the edition and the claim

Record the source commit, dirty source hashes, platform/language/revision,
container identity and the admitted program, graphics and dungeon hashes.
A container hash alone does not establish which member the runtime consumed.
Use the production bounded reader and edition admission; keep archives in
memory without extracting or caching game data at runtime. Reject missing or
mismatched required data instead of borrowing another edition's assets.

Define a small claim first: for example, a real key opens its original lock,
a projectile retains its owner across an event insertion, or a continuous
input route reaches a stair. Specify the initial state, input, expected
transition and endpoint. Distinguish zero-based engine map indices from the
printed level numbers before translating a walkthrough.

Keep these evidence classes separate:

| Evidence | What it establishes |
| --- | --- |
| Source comparison | A contract in a named source revision and platform branch. |
| Constructed fixture | Behavior of the exercised component/runtime path under explicit input state. |
| Original-media controlled scenario | Authentic records/assets in a stated, possibly modified starting scenario. |
| Continuous campaign replay | Progress from the stated start through actual gameplay input and persistent history. |
| Original-program trace | Behavior of the identified original binary in the observed case. |
| Physical capture | Actual display/audio/input behavior on the identified device and configuration. |

A hash match, startup, a controlled scenario or a dummy-driver run does not
establish all of the later rows.

## 2. Establish independent reference evidence

For DM1/CSB, use ReDMCSB 2021 and record the selected MEDIA/platform branch,
file, function and line range. The local source location and HTTP archive are
listed in [AGENTS.md](../../AGENTS.md). Do not transfer DOS PC34 timing,
heap policy, capacity or object layout to an Atari/Amiga/FM Towns CSB edition
without its own evidence.

For DM2, pin the SKProject variant and file/function: SKULL.ASM, SKULLWIN,
SKWIN and SKWINSPX revisions are different references. A port's event ID or
UI geometry is not automatically the DOS contract. Use an authenticated
original-program trace to resolve disputed behavior; a source comment or
symbol name alone is insufficient. See the [DM2 testing entry point](../dm2/dm2_testing.md).

Use [DMWeb](http://dmweb.free.fr/) and
[Greatstone](http://greatstone.free.fr/dm/g_dm.html) over HTTP for maps,
formats, objects and gameplay references, together with the edition's manual
and walkthrough. The [project guide](../PROJECT_GUIDE.md#gameplay-references)
links the DM1 handbook and Ian Clark walkthrough. Keep downloaded reference
material in ignored local storage; cite it without publishing original assets.
Record source ambiguities, historical bugs and proposed corrections separately
in the [ReDMCSB report](../reference/REDMCSB_MISSING_SOURCE_PATCH_REPORT.md).
Do not silently replace unverified historical behavior with a preferred rule.
The [pcrecomp assessment](../reference/pcrecomp_dm1_assessment.md) records a
pinned, exercised synthetic DOS/MZ analysis path and the remaining boundary
to original-program evidence. Tool output is not a substitute for an
authenticated edition or an observed execution trace.

## 3. Build public source and discover the actual tests

Full builds, sanitizer builds, large selections and disassembly run on the
dedicated build host. Keep original media and BIOS local; never copy them to
the build host or an external service to satisfy a test. Public source and
compiled Firestaff executables can move between the build and media machines.
Local execution is limited to short original-media or interactive checks.

On the build host, from the public checkout:

```bash
parity_root="$PWD/.codex-scratch/campaign-parity"
build_dir="$parity_root/build"
mkdir -p "$parity_root/compiler-tmp"
export TMPDIR="$parity_root/compiler-tmp"
cmake -S . -B "$build_dir" -G Ninja \
  -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build "$build_dir" --target test_dm1_native_group_continuation_pc34_compat -j1
ctest --test-dir "$build_dir" \
  -R '^dm1_native_group_continuation_pc34_compat$' --output-on-failure -j1
```

Build named targets, not the unqualified thousands-target default. Use `-j1`
for builds and at most `-j2` for tests. Use a task directory or `/dev/shm`, never
`/tmp`. CMake may discover already-present private data; do not populate that
location by transferring original media. A missing conditional target is a
recorded coverage gap, not a reason to synthesize its missing corpus.

After transferring a changed snapshot into an existing build tree, verify
the destination source hashes and that the changed translation units really
recompile. Preserving a source timestamp can leave it older than an object
built from an earlier snapshot, especially when an edit happened while that
earlier build was running. A successful incremental build can then reuse stale
code. Give transferred changes fresh destination timestamps, invalidate their
affected objects, or use a clean build. Keep each build's source snapshot
stable and record its manifest; matching source files alone do not prove the
executable contains them.

Discover names, commands, labels and registered environment before execution:

```bash
rg -n 'add_test|add_executable|FIRESTAFF_.*ARCHIVE' CMakeLists.txt
ctest --test-dir "$build_dir" -N -R '^(csb_v1_|dm2_v1_)'
ctest --test-dir "$build_dir" --show-only=json-v1 \
  -R '^m11_dm1_pc34_natural_chaos_fuse_end_real$' \
  > "$parity_root/registration.json"
```

CTest names can differ from executable target names. Inspect the selected test
source as well as its registration: some media tests return 77 when missing,
while others print `SKIP` and return 0. Read the log even when CTest is green.

Run media tests where their registered environment points to the user's local
corpus. When relocating a built executable, use that executable directly with
the same reviewed test flags and explicit local archive paths; a remote build's
CTest environment can contain paths that do not exist on the media machine.
Preserve its registration JSON as private evidence. For example, the existing
DM2 admission check can run locally as:

```bash
FIRESTAFF_DM2_DOS_ARCHIVE="$HOME/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_DOS_EN.zip" \
  "$TEST_BIN"
```

Replace the archive filename with the authenticated supported archive actually
installed on the media machine. Here `TEST_BIN` must be the built
`test_dm2_v1_g1_direct_door_runtime_real_data` executable. This particular test
checks that the real File_header cannot enter the legacy G1 door path; it is
not a playable door or campaign test.

## 4. Prove the component before extending the route

Identify the source phase that owns each asserted change before choosing the
fixture. English PC34 Harm Non-Material has zero direct F0216/F0217 impact;
its later C25/F0191 owns damage. A direct-hit partial-death test instead needs
a source-proven physical impact with independent damage bounds. A wrong
phase expectation is a fixture error, not evidence for changing runtime damage.
Keep scalar facing, packed member directions, host rows and source slot IDs
distinct; use nonzero vectors and preserve real allocation history.

Before deriving numeric expectations, map each table column through the
original structure definition. For example, DM1 CREATURE_INFO BaseHealth and
Attack are adjacent, different fields. Calculate fixed boundary cases in a
standalone source model without calling the engine or searching seeds. If the
model is wrong, correct it from independent source evidence, preserve the old
failure and record exactly which expectations changed. See
`tools/generate_dm1_c38_source_order_vectors.py` for the bounded DM1 example;
its values are not CSB or DM2 defaults.

Write a focused regression from the reference contract. Exercise the real
producer and consumer, not a test callback returning the desired result.
Show the old implementation fails behaviorally, preserve that log, then run
the same case against the correction. A build failure or absent media is not
a behavioral RED result. Keep the fixture/source hashes with both runs. When a
new API cannot link against the old runtime, do not manufacture a mixed old/new
control. State the source-derived coverage separately, or compare an unchanged
API on two coherent runtimes.

For an edition that uses physical event slots, test sparse slots beyond active
count, deletion/reuse, exact free-list/heap history, source union fields,
priority, time and object-to-event ownership. Check raw, decoded and live state
plus physical floor/list ownership. Include rejection before mutation and
rollback or explicit terminal failure after a partial transition. Choose these
invariants from that edition's source; do not impose DM1 PC34's rules on DM2.

Respect phase ordering in the oracle. In the DM1 CAST path, synchronous F0412
birth precedes end-of-input F0261 dispatch. Older due projectiles may therefore
advance or retire during the same command. Verify the one new publication and
the older objects' actual dispatch/continuation/retirement receipts separately;
neither a global `Fireballs == 1` assertion nor an unchanged-old-state assertion
proves correct concurrent casting.

Run the smallest relevant tests, then expand coverage when shared paths change.
For memory/ownership changes, use a separate sanitizer build on the build host:

```bash
san_dir="$parity_root/asan"
cmake -S . -B "$san_dir" -G Ninja -DBUILD_TESTING=ON \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer' \
  -DCMAKE_CXX_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer' \
  -DCMAKE_EXE_LINKER_FLAGS='-fsanitize=address,undefined'
cmake --build "$san_dir" --target "$TEST_TARGET" -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  ctest --test-dir "$san_dir" -R "$EXACT_TEST_REGEX" --output-on-failure -j1
```

Set `TEST_TARGET` and the anchored regex from the discovered registration.
Do not describe a sanitized component as a sanitized full campaign.

## 5. Extend a continuous input replay

Start from the game's authenticated native start and record its actual party,
resources and inventory. Recruit, equip, cast, move, use items and operate
puzzles through production input/source owners. The route controller may read
state to plan, but must not install party positions, XP, inventory, enemy
progress or bypassed puzzle state. Planning projections belong in a separate
query state; any existing temporary diagnostic projection must be identified
and shown to restore all live state without an input or tick in between.

After every meaningful waypoint, record:

- map/index, position/facing, tick, RNG and event backend/profile;
- living champions, HP/maxHP, mana, stamina, food/water, relevant skills and cooldowns;
- key/item identity, original owner, pickup/storage/consumption and uniqueness;
- original NPC identity, health/count, actual movement, death and drops;
- the real door, sensor, lock, stair or transport mutation and its endpoint.

Track each lifetime separately when an object-pool record is reused.
Prove consumption or death immediately. A later check must distinguish that
retired lifetime from a real new allocation in the same record. Accept a new
lifetime only with observed free-before state, its actual source producer,
saved payload, matching raw/decoded state and a unique current physical owner.
Keep uniqueness checks and reject reuse without a recorded source producer.
The consumed DM1 Iron key reused for a Screamer Slice exercises this case;
CSB and DM2 need their own allocation and drop contracts.

Replan after actual movement and combat. An ignored command or a failed path
is not passage. Check source action timing, paid practice failure, mana and
movement gates. A route bot that waits next to an enemy or repeatedly misses
while retreating does not establish an engine balance defect. Diagnose the
first failed transition before interpreting the later missing endpoints.
Resolve a blocked destination from its actual square chain before using
proximity to choose a creature response. A live group farther from the party
can own the destination; absence of a nearby candidate does not identify a
different creature as the blocker. Verify unique physical ownership and
re-query after ordinary movement, combat or living disengagement.

Separate a planner's lack of a path from a rejected input, unexpected pose,
movement gate or native fault. Wait for the existing gate, re-query the live
route, preview one edge, then check the actual input, tick and pose before
replanning. Do not treat every failed multi-step walk as an NPC obstruction.

For inventory failures, record the full held object identity, selected
champion, genuinely free slots, open-container contents and actual close
transaction. A chest opener's full backpack does not prove that the party
cannot carry its key. Use the edition's real inventory UI to select another
carrier, preserving unique ownership, payload and committed container state.
If required equipment disappears during a route, authenticate its current
inventory, floor or creature-possession owner before changing combat logic.
Recover it through actual source drop, pickup and equipment transactions;
do not substitute an item, raise the attempt limit or pursue an unrelated
nearby creature. Recovery and the original objective share the same bounded
controller decisions, with any helper input bounds recorded separately.

Capture the first failure with bounded, read-only diagnostics: actual phase,
tick/RNG, backend/fault, physical event slots and relevant item/NPC/member
owners. Keep the original assertion and failure path. Do not repair state,
refresh a mutating hash or consume RNG while reporting it. Preserve decoded
original-media traces locally; publish the scoped result and receipt hashes.
A full-pool fixture must account for every genuine earlier producer. In DM1,
F0322's pending damage also produces F0320's C12 event before a later C38;
missing that owner tests the wrong failure phase. Verify that a fatal phase
retains earned effects and does not advance the game clock.

Keep assisted and unassisted runs separate. HP/mana/stamina test assists can
establish later route and ending behavior, but log every intervention and do
not call that normal resource balance. Log current and maximum values before
assistance when diagnosing readiness. A declared current-HP-to-existing-maximum
policy must also handle an over-maximum current value after the maximum changes;
preserve the maximum and reject dead champions before any refill.
For the DM1 campaign executable,
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` disables the current central refills
and guarded maximum-HP boosts. Audit reachable helpers and all other flags;
that flag alone is not proof that no other seed/cheat branch ran. Preserve the
complete effective flag set, including inherited variables and CTest overrides.

The existing DM1 endpoint is CTest
`m11_dm1_pc34_natural_chaos_fuse_end_real`, executable target
`test_m11_dm1_pc34_campaign_first_key_real`. Its registered environment selects
the long route and it is labelled `test-cheat`; invoking that executable with
only the archive variable does not reproduce the full registered campaign.
An unassisted run must use the reviewed route flags plus the normal-resource
policy and prove its own endpoint. Treat optional early-success branches as
partial results.

Verify the actual ending state and playback, not merely possession of the
last item or a nearby coordinate. Record frames, audio requests and interruption
state. SDL dummy drivers can verify exercised state/transport when actual
renderer/audio submission receipts are present; setting driver variables alone
does not prove initialization or playback. They do not verify physical display,
speakers, latency or human input. Capture the latter separately with authentic runtime
frames and device/configuration details; never use generated screenshots.

## 6. Apply the workflow to CSB and DM2

| Game | Existing entry points to inspect | Next campaign adaptation |
| --- | --- | --- |
| CSB | `csb_v1_real_media_hash_lock`, `csb_v1_atari_stx_native_cli_boot`, `csb_v1_atari_campaign_group_events_real`, `csb_v1_f0248_c006_countdown_runtime_pc34_compat` | Select one authenticated edition/start. Record whether a utility/native save or a controlled scenario supplies the party. Extend actual command-driven progress across puzzles, keys, NPCs and transports to that edition's real ending. |
| DM2 | `dm2_v1_skproject_core`, `dm2_v1_gdat_querydb_receipts`, `dm2_v1_g1_direct_door_runtime_real_data`, `dm2_v1_g1_direct_actuator_runtime_real_data`, `dm2_v1_fmtowns_native_cli_boot` | Pin the matching SKProject/runtime variant and authenticated File_header/GDAT path. Establish live command-panel, combat, inventory, shop/minion/map and transport owners before asserting a continuous campaign. |

These are discovery examples, not a combined completion gate. Build targets
from the CTest command, since CLI scripts generally require `firestaff` rather
than an identically named `test_*` target. CSB's Atari campaign-group test is
explicitly a controlled scenario: its media-backed group/party placement is
not an untouched campaign. Its `FIRESTAFF_CSB_ATARI_STX` and
`FIRESTAFF_CSB_ATARI_MINI` inputs must refer to the local user's authorized
files; the native-save fixture does not reopen deferred save feature work.

For CSB, keep platform-specific AI, RNG, projectile cadence, event ordering,
map transport and initial party ownership distinct from DM1. Check
[TODO-csb](../../TODO-csb.md) for missing authentic return/transport chains.
For DM2, keep DOS, Amiga, FM Towns and Macintosh input/data differences explicit.
For example, the current map-click work still has variant-specific event IDs
and missing production integration; a source helper or generic host map overlay
is not the actual DM2 UI. Follow [TODO-dm2](../../TODO-dm2.md) and
[DONE-dm2](../../DONE-dm2.md), not historical claims of a stub-only test suite.

### Per-game campaign acceptance sheet

Copy this checklist into the private evidence record for each edition. Mark
items PASS, FAIL, SKIP or NOT RUN, with a log reference; leave missing proof open.
Use separate sheets for assisted and normal-resource routes, and for different
platforms. The same checklist does not imply shared engine semantics.

- [ ] Authenticated edition and consumed data identities recorded; source and
  executable hashes match the frozen candidate.
- [ ] Production frontend admission, actual start, party provenance and event
  backend recorded. Component tests do not substitute for this path. Any imported
  fixture or controlled setup is identified rather than called a native start.
- [ ] Continuous production input reaches each required region; map numbering,
  branches, revisits and transport destinations are recorded in a route ledger.
- [ ] Required keys, items, locks and puzzles have real ownership and consumption
  receipts; no position, inventory, XP, enemy or puzzle-state injection occurs.
- [ ] Combat, spells, resource use, death and drops are exercised against actual
  owners; resource assists and other interventions are individually logged.
- [ ] Edition-specific systems are covered: CSB party/start and return/transport
  chains; DM2 command panel, shops, minions and map interactions where required
  by the chosen route. Unexercised optional systems remain separately open.
- [ ] The actual ending and its playback complete, with frame/audio receipts and
  interruption state. Every early-exit branch is excluded from a full-route PASS.
- [ ] Relevant component regressions, baseline comparison and required sanitizer
  checks pass; unchanged failures and missing-media skips are listed explicitly.
- [ ] Physical display/audio/input coverage is recorded separately from dummy
  drivers. Full platform parity is not inferred from a headless campaign PASS.
- [ ] Logs, effective flags, timeouts, first failure and cleanup receipts are
  preserved; public summaries contain no private media or connection details.

A route ledger can use one row per required transition:

```text
Waypoint | engine map / printed level | input | actual tick / pose / RNG
         | item / NPC / event owner | expected transition | observed receipt
         | resources / assists | PASS / FAIL / NOT REACHED | private log offset
```

A failed waypoint leaves dependent later waypoints NOT REACHED. Classify the
first failure as a controller problem, runtime mismatch, reference ambiguity,
missing data or environmental failure before changing gameplay. After a runtime
fix, rerun its focused regression and affected route segment, then rerun the
whole continuous route on the final candidate before renewing an ending claim.
Segment success alone does not preserve the old full-route certification.

## 7. Compare, publish and clean up

Retain a built control from the preceding source snapshot before relinking the
candidate. Run both with the same data, effective environment, stack/resource
limits, working-directory layout and SDL transport. Compare invariant IDs and
full output; report pass/fail/skip totals and every change. Unchanged failures
and missing-asset skips remain open, even when the comparison is byte-identical.

Update DONE with verified results, TODO with remaining gaps and release notes
with user-visible changes. Keep public evidence free of secrets, connection
details, game files and BIOS. Run Gitleaks with redacted output before commit
and push. The main agent publishes coherent verified batches; subagents do not
push. Check the preceding Actions run is terminal before another push and
inspect the new run afterward. A push is not permission to tag or release.

Track each started process by its live handle/PID. Poll a running process rather
than restarting it because observation timed out. Use bounded test timeouts,
terminate and reap your own hung processes, and leave other agents' processes
alone. After completion, preserve small logs/manifests and remove reproducible
binaries, temporary source checkouts and build directories that are no longer
in use. Confirm temporary links to the private corpus are gone without deleting
the corpus itself.

## Evidence record

Keep the detailed record in ignored task storage; publish a redacted summary.

```text
Claim / evidence class:
Game / platform / language / revision:
Source commit / branch / dirty source SHA-256 manifest:
Consumed program / graphics / dungeon identities and reference revision:
Reference function / branch / lines; map-number conversion:
Build target / compiler / options / test command / timeout / resource limit:
Effective environment and route flags (private paths redacted in public):
Start state / route waypoints / required endpoint:
Assists, seeds or controlled setup (each one, or audited absence):
First failure or actual endpoint; party resources / NPC / item / puzzle evidence:
PASS / FAIL / SKIP counts and changed invariant IDs:
RED control / GREEN candidate logs and binary hashes:
Renderer/audio transport / physical capture coverage:
Remaining gaps and limits of the claim:
Started processes reaped / temporary links removed / artifacts cleaned:
```

## Efficient progression checks

Use authorized, explicitly logged resource assists for map, puzzle and event
coverage when normal-resource combat is not the question under test. Keep
normal and assisted profiles distinct; retain every item, owner and puzzle
assertion. Fix engine behavior with the smallest source-backed component
check, then test a new route milestone. Batch equivalent sparse-slot and union
reader corrections after source review. Do not repeatedly replay unchanged
prefixes or optimize a combat controller when assists can isolate traversal.
Renew full-ending claims only with a continuous run of the final source cohort.


## Reusable creature records

Do not treat an observed creature pool index as a permanent encounter ID.
PC34 GROUP.C F0185:512-546 uses DUNGEON.C F0166:2115-2136 to allocate a
currently free C04 record. GROUP.C F0183:436-438 initializes ACTIVE home and
history. A later encounter can therefore occupy a record that belonged to a
retired creature earlier in the same continuous run.

Authenticate the original generator and current encounter identity before
acting: current type, ACTIVE home/history, raw/typed agreement and exactly
one live owner. Require a unique match; zero or multiple matches are a
reported failure, not permission to choose the nearest creature or skip the
assertion. Preserve ordinary approach, paid attack and complete retirement
checks. Keep any explicitly deferred unreachable optional encounter separate
from required route completion. Derive the equivalent allocator and lifetime
contract from each other engine's own source before applying this procedure.

The DM1 assisted regression now observes generated Skeleton21 after the
original Giggler21 retires. This is record reuse, not a second identity for a
still-living Giggler. Its verified result does not certify later encounters
or an ending.


## Cold fixture ownership

Declare each positive fixture's actual source owners before native admission.
For example, MOUSESET.C F0069 selects an arrow for empty hand plus no leader;
IO.C F0781:721-737 then leaves the icon-exit bound disarmed instead of
installing a normal hand/object screen region. A test expecting that normal
region must declare a living leader before F0196, not repair the leader after
the event or weaken the expected region. Keep the no-leader arrow path as a
separate negative control. Isolate a compound assertion's actual field values
before deciding whether its failure belongs to the engine or the fixture.

## Source input and timed routes

For each edition, establish the real input owner before exercising it. Keep
current mouse state separate from accepted DOWN history. A held Eye/Mouth
transaction ends through its actual source release; dismissing a host overlay
is not a replacement. Observe what the public release consumes synchronously,
then consume only the exact known remaining post. For DOS English 3.4, the
current Original/non-debug object tests require an empty FIFO before release:
Eye leaves no post, while an accepted desktop drop leaves one C254. Modern
may consume its only C254 synchronously. An inadmissible Modern placement can
legitimately return IGNORED on release; check that independently from the
helper's protocol result and retain unchanged hand/slot assertions.
Assert no GameTime/RNG change
and retain the final hand, chest-chain, panel and cursor pixel checks. Do not
copy these counts to CSB/DM2 without verifying their own consumers.

A normal inventory opening must establish both normal and visible panels.
Setting a legacy visible-panel flag alone does not establish source ownership.
Obtain a genuine carried ration before claiming paid-food continuation; a
constructed item or an empty champion kit cannot prove that claim.

Pin movement period, load, feet wounds and stamina before a timed teleporter
sequence. A route proved at period 3 is not proved at period 4: a legitimate
extra gated tick can change the destination phase without a native fault.
Prepare the party through ordinary equipment transfer or paid treatment,
assert the required period, and retain the original timing/pose/puzzle checks.
Do not increase a route budget or overwrite wounds to conceal this difference.

Record the actual SDL library and renderer separately for desktop tests. On a
host where X11 presentation stalls in the GLX swap path, the diagnostic
combination `SDL_VIDEODRIVER=x11 SDL_RENDER_DRIVER=software
SDL_FRAMEBUFFER_ACCELERATION=0` permits a real-window X11 software run.
It is not GPU coverage. Distinguish OS keyboard events, SDL-queued scripted
input and direct API fixture calls; none substitutes for the others.

CLI `key:` tokens represent complete presses. They must publish make and break
with the actual renderer window ID before another identical token can be a new
press. `click:x:y` coordinates are window coordinates, not source coordinates;
use a 320x200 window for the existing Hall route's 320x200 click tokens, or map
them to the chosen window. Retain `wait-source-ui-idle` and `wait-candidate`
checks against actual successful presentation. A mismatched test window is not
permission to remove these guards. Run the normal Original check without
`--debug` and label its SDL-queued transport separately from physical input.


### Loss-presentation component control

For DOS English 3.4, run `test_m11_dm1_source_loss_pc34_compat` first without
media, then root-locally with `--original-media` and
`FIRESTAFF_DM1_PC34_ARCHIVE` pointing to the authenticated archive. Missing media
(exit77) is a skip. The original control checks actual F0320 dispatch from a
constructed world, C006/C005 and original-font pixels, withheld Draw/present,
post-cut clock ownership, every 898 restart-window edge and its exact last/next
millisecond. A headless acknowledgement proves the protocol, not SDL display or
audio playback. Constructed restart permission does not prove a saved-game load.
Require separate original-combat, physical frontend/audio and admitted-save
runs before claiming those behaviors. Do not copy game media to a build host.


### Assisted resource and possession audit

Inspect the exact selected profile and compiled helper branches before claiming
resource or campaign coverage. The legacy full-campaign refill checks presence,
not positive HP: inspect ZERO_HP_BEFORE_ASSIST and death history as well as final
HP. HP/max-HP, mana and stamina support must remain explicit in the report.
Use the separate existing native normal-resource first-key and map2 profiles;
do not combine NORMAL with FULL or the assisted profile.

A C04 Slot reference and nonzero HP words do not establish an allocated,
living, reachable carrier. At the first required-item custody change, record
raw/typed Next, Slot, count and HP, actual global floor-chain owners, current
ACTIVE ownership and off-map cache state separately. Preserve full Thing cell
identity. Admit a recovery target only from coherent physical ownership;
retain genuine paid kill/drop/pickup and party-carry assertions. Never replace
those checks with a unique reference count alone.


### Original-monster loss control

Run `test_m11_dm1_source_loss_monster_real` locally with the authenticated
`FIRESTAFF_DM1_PC34_ARCHIVE` in a clean environment. Its optional CTest is
`m11_dm1_source_loss_monster_original_pc34`, timeout120/skip77. No game data
belongs on the build host or CI. The test starts the original native catalog,
recruits two actual champions and checks the original Mummy's physical/native
ownership. A one-time current-HP1 assist changes exactly two HP fields; it is
explicitly not normal-resource coverage. Require real attack and committed
fatal-damage receipts, one party-dead emission, unchanged Mummy HP, no dropped
receipts and no native fault. The existing512-phase bound is unchanged.

The post-loss check uses the real decoded SCREAM sink identity and original
C006/C005 pixels with headless presentation acknowledgement. It proves neither
audible completion, physical SDL nor save restart. Setup commands must advance
the established five real Idle calls before checking source UI readiness; a
partially open source door can block despite an empty input queue.


## Component-to-campaign gates for allocation changes

For DM1/CSB, distinguish a reclaimed source record, accepted no-birth and a
terminal failure before comparing a complete route. C14 reclamation deletes
its actual queued EVENT first; impact retirement deletes last. Exercise both
public paid callers and creature/wall producers, physical Slot side effects,
full EVENT capacity, invalid ownership and retained legacy behavior. A pure
selector passing does not prove that the runtime or UI callers are connected.
For DM2, derive the corresponding allocator/caller contracts from its own
pinned reference rather than copying these event IDs or pool limits.

Construct a cold fixture through the real pool/timeline initializer. Its
public clock, internal native clock and lifecycle time must agree before the
first input. Do not repair only a public nowTick field, overwrite a paid prefix,
change a seed or fit an expected value after a failure. Record whether a debug
breakpoint actually landed before or after the operation under inspection.

After a shared-runtime change, run the focused allocation/caller targets and
relevant retained input, sensor, impact and terminal controls against the same
new archives. Reproduce a local authenticated original-media prefix before
publishing. A previous ending on other archives is historical evidence; a new
full campaign and physical presentation remain separate gates. Keep source,
object, dependency and repeated archive identities with the test result.
