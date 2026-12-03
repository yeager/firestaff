# JP first-person save-state input traces (2026-12-02)

## Scope and provenance

An isolated Mednafen 1.32.1 PCE Fast session used the authentic Japanese Rev. 1
Track 02 CUE and a save state created during a first-person dungeon session.
The state was created with the emulator; it was not supplied as synthetic
game data. The state inspector rejects it because Mednafen records zero preview
width and height. The state and media remain private on TRV2. These are
save-state reference traces, not native Firestaff runs or cold-loader captures.

The two bounded replays were:

| Replay | Script | Input trace SHA-256 | Movement-context trace SHA-256 |
| --- | --- | --- | --- |
| r4 | `up@61:120` | `5332e413f93e1039d830ad0604dae8a9e5a612b54653bde37b2cbdf97bf1eb4e` | `797ba734d085329aefa9a4c302fc0b4f2d3270535bc384af7e8089512a414847` |
| r5 | `right@61:1,up@181:120` | `87ac47c31103debd320b14326edb55efa49382148264b5ee37fc775399453d9a` | `fbed3fb0b20185e788b1bfcf8b3eb06b36de9637c7218d37a365ce6dab1184e4` |

The exact input verifier passed for each replay. r4 applied and guest-read one
event; r5 applied and guest-read both events. The reads were observed at
`$44C1`, with witness sequences 121 and 361 respectively. The input sidecars
recorded 1,908 and 1,946 input reads. They contain no System Card polls; this
is consistent with save-state autoload, which bypasses the cold BIOS route.

## Map and movement observations

The movement-context sidecar reached its 4,096-row sample cap for
`map_index_reader_instruction_context` in both runs. r4 recorded 2,545
`map_array_read` and 2,545 matching `map_array_instruction_context` rows; r5
recorded 2,602 of each. Both recorded 4,096 `movement_data_read` rows and
runtime-state writes (3,802 in r4 and 3,884 in r5). Neither recorded a
`movement_command_write` or `movement_state_write` row. These capped traces
cannot establish the complete reader sequence or explain the state writes.

The trace demonstrates execution through the instrumented reader sites while
the scripted controller masks are consumed. It does not identify a selected
map, bind a tile read to the party pose, establish movement/collision
semantics, or join map reads to VDC/VCE/VRAM output. No native renderer change
is justified by these observations. The active-map-to-pose-to-tile-consumer
join and an atomic video-state comparison remain open.

Raw traces are retained outside Git at
`/Volumes/Extern-disk/.codex-scratch/theron-map-state-inspection-20261202/`.
No game media, save state, screenshots, or BIOS image are included in this
repository.

## Next source-bound step

Increase or split the reader-context capture so it does not cap before the
relevant input interval; preserve the active selector candidates and the
`$50E4/$50E7/$50E9` pointer-store context identified by JP disassembly. Join
those rows to a source-backed selector, current party pose, and a pose-bound
tile read, then capture VDC/VCE/VRAM state in the same replay. Keep the
inspector's preview-dimension rejection intact and keep the result classified
as state-only evidence until loader provenance is established.

## Expanded reader-context follow-up (three loops)

The diagnostic PCE Fast build expanded the source-matched instruction context
allowlist in `scripts/instrument_mednafen_theron_pce_fast_movement_context_trace.py`
to include `$50E4/$50E7/$50E9`. Three isolated runs (r7-1, r8, r9)
replayed `right@61:1,up@181:120` from the same authentic state. The scripted
input verifier passed in all three: two applied events, two guest-read masks
at `$44C1`, and no System Card polls. Each recorded exactly 4,096 index-reader
contexts, 1,728 map-array reads with matching instruction-context rows, 4,016
movement-data reads, zero movement-command writes, and zero movement-state
writes. Each trace therefore remains capped and state-only.

The expanded context gives a repeatable candidate output-to-read join. In the
first captured iterations at frame 55, `$50E4` calls `$4FA7`; the following
`$50E7` and `$50E9` rows expose X=`$22` and A=`$6B`, then the map-array reader
reads `$6B22`. In the next iteration the corresponding output is X=`$1B`,
A=`$6B`, followed by a read at `$6B1B`. Across each loop, 902 map-array rows
had a preceding `$50E7/$50E9` output within eight shared events; 682 of those
addresses matched the composed A:X value. All 682 matching addresses lie in
the source-authenticated Map 0 or Map 3 arrays; per run, the trace read 1,648
Map 0 bytes and 80 Map 3 bytes, with no Map 1 or Map 2 reads. The same counts
occurred in all three traces. This is evidence that the callee produces a
candidate map-array address in these rows. It does not identify which map is
active, bind the index to the party pose, explain the nonmatching rows, or
prove that this is the sole array-address producer.

| Loop | Input SHA-256 | Context SHA-256 |
| --- | --- | --- |
| r7-1 | `9f970f998cc7486d9e76060ea3d62f370d744aa9ae37dd076e318f6b517721d4` | `419dc5ed4674b66dbf194b13a3a464a027d32617597d7891f78600d9fdf40145` |
| r8 | `40026cce5f72a8f0da270a04e53434a5220207b84247ef937fd071bc0c398b58` | `2101fd971da3cd2d8ec7f6a5d96c3a998dafd8bd8b36f3e3e9dfe6f3cd33631c` |
| r9 | `405416a2a28c265163a94efe2bb76e0fd36654375cef1a1534db4a0a221d145c` | `f51784756fcce67d103d088dd08b043acf744180be72a89852a22a7054366fd0` |

The isolated diagnostic Mednafen binary SHA-256 is
`2e9fe05c845934fa10c551632ed5bbe6da764e24d2446ad1fb87a48765d994d3`.
These hashes and counts do not promote the save to accepted gameplay state;
its zero-sized preview remains an inspector rejection. The loop traces and
state remain outside Git.

## Start-frame focused follow-up (r10)

A fourth fresh state-only replay used the same two-event input plan and began
movement-context sampling at frame 175, before the scripted UP interval
(frames 181–301). Input verification passed: both events were applied and
guest-read at `$44C1`, with no System Card polls. The input trace recorded
1,064 reads. The focused context contained 953 map-array reads and matching
instruction contexts, 2,216 movement-data reads, and 1,416 runtime-state
writes; it still recorded no movement-command or movement-state writes. Its
4,096 index-reader context cap was reached later, around frame 527, after the
target input interval.

Within frames 175–301, 314 nearby output/read pairs were observed and 238
addresses matched the composed `$50E7/$50E9` A:X output. Across the focused
capture, 909 reads fell in Map 0 and 44 in Map 3; Maps 1 and 2 were not read.
This start-frame adjustment retains the same state-only and capped-trace
limitations. It does not establish movement semantics, active-map identity,
party-pose binding, or VDC/VCE/VRAM output.

| Replay | Input SHA-256 | Context SHA-256 |
| --- | --- | --- |
| r10 | `70e5d063a3f5827b6437a2606b83d4a715b797c3e533b29ab1aeafb1f2e05d5c` | `f73e1433f365822830c6897412eeb072c616b573d9e4bc9d294f0cc94c11ac47` |

## Per-PC context quota follow-up (r11–r13)

The context instrumenter now keeps a separate sample counter and truncation
marker for each observed reader/store PC. The prior shared 4,096-row counter
could spend its budget on the frequent `$50D2/$50D6` instructions before
retaining equivalent context for `$4FA7/$50E4/$50E7/$50E9`. The per-PC change
does not alter emulated CPU behavior or the configured per-PC maximum.

Three fresh state-only loops used the same authentic state and
`right@61:1,up@181:120` plan, with context sampling starting at frame 175. All
six reader/store PCs were retained at the same count in each run, with no
per-PC truncation marker: 1,013 rows each in r11, 1,011 in r12, and 1,005 in
r13. Scripted-input verification passed in all runs: both events were applied
and guest-read at `$44C1`, with zero System Card polls. No
movement-command or movement-state writes were recorded. The captures contain
1,405, 1,402, and 1,391 map-array reads respectively; all fell in the
source-authenticated Map 0 or Map 3 spans.

The bounded eight-event output/read join matched 1,013 of 1,339 nearby pairs
in r11, 1,011 of 1,337 in r12, and 1,005 of 1,327 in r13. Within frames
175–301, all three reproduced 238 exact matches among the same 314 nearby
pairs. This confirms repeatability of the observed candidate address
production and shows that per-PC quotas retain the lower-frequency sites. It
still does not identify the active map, bind reads to party pose, explain
nonmatching reads, or establish movement and rendering semantics.

| Loop | Input SHA-256 | Context SHA-256 |
| --- | --- | --- |
| r11 | `ac53851179a5a1bd54c8ab601519d75a0bc10b02daeb25a8bfc03a7344795cc8` | `84a1a1098a9e94386ee2e1b0e47f4cc430c7724ddf0e520131a80ae5368c6e90` |
| r12 | `bfe02a1a27dfd7f40d16353b19cb594f11bd425d72d56c4b6ed037ed5f12c921` | `680f4ef57421bdd52928bebce7ca834e52955102362408547e03be08a6c018ee` |
| r13 | `feb7735a30a7da40f0339e93635a7d05b4de1d30a79881e8dcd978fafa554dd9` | `b87b84cf0478329a4e9eb46c43194ab80dc83d7b2e6ca2b9316f5e3caed0ad54` |

The isolated per-PC diagnostic Mednafen binary SHA-256 is
`2f8a680d2eb6a43f4076e9a1419fa8d265a5decc7c41f2a41000feec5d4def01`.
Trace artifacts remain outside Git; the emulator-created save remains
rejected by the inspector's zero-preview-dimension check.

## Caller-filtered MPR3 helper follow-up (r17–r19)

The context instrumenter now also records the source-matched `$50EC` caller's
`$44E7` callee entry. It checks the pushed return address through the PCE Fast
stack mapping and retains only `$44E7` calls that return to `$50EF`. The
record includes Page1 `$00`, needed to calculate the MPR3 value written by the
callee's `ADC $00; TAM #$08` sequence.

Three fresh loops passed the two-event scripted-input verifier and retained
1,005 caller-verified `$44E7` calls each, without truncation. Every call had
A=`$0C` and Page1 `$00`=`$68`, producing `$74`. In every run, the next
map-array read occurred two shared trace events later with MPR3=`$74`; all
1,004 subsequent `$50D2` reader contexts retained in each trace also showed
MPR3=`$74`. All map-array reads in these captures fell in authentic Map 0 or
Map 3 spans. During frames 175–301, all three loops retained 238
caller-to-array-read joins among 314 bounded nearby pairs. This joins a
runtime bank mapping to later map-array reads, but does not choose among the
four arrays present in bank `$74` or bind an index to party pose. The
state-mapped `$44E7` disassembly and repeated source candidates are detailed
in the [MPR3 helper report](theron-jp-state-mapped-44e7-mpr3-helper-20261202.md).

More narrowly, all 1,005 captured `$50D2/$50D6/$4FA7/$50E4/$50E7/$50E9`
contexts in each loop retained Page1 `$2A/$2B`=`$6A99`. The `$4FA7` return
context had A=`$6B` and Y=`$0C`; its following `$44E7` call mapped MPR3 to
`$74`. Every such call's next array read targeted logical `$6Bxx` in Map 0:
per loop, those immediate reads were observed at `$4FD4` (290), `$50FE` (554),
or `$4FFC` (161). The remaining Map 3 reads (64 per loop) were all attributed
to the separate `$AE66` read site, not to that immediate `$44E7`-to-reader
join. Page1 `$2A/$2B` therefore identifies the locator-list base used by this
state-only path; its gameplay meaning and relationship to the active map are
not established.

| Loop | Input SHA-256 | Context SHA-256 |
| --- | --- | --- |
| r17 | `0b09e7a2e1cbcc93a6c4b3cb35c439689205c9c0db65b3f9fc74a02282290df0` | `b6eb4b8e2219f1a3be08aa98ba70e87b8d3f55b9664870b00c46a6ca76da383a` |
| r18 | `0b09e7a2e1cbcc93a6c4b3cb35c439689205c9c0db65b3f9fc74a02282290df0` | `b6eb4b8e2219f1a3be08aa98ba70e87b8d3f55b9664870b00c46a6ca76da383a` |
| r19 | `0b09e7a2e1cbcc93a6c4b3cb35c439689205c9c0db65b3f9fc74a02282290df0` | `b6eb4b8e2219f1a3be08aa98ba70e87b8d3f55b9664870b00c46a6ca76da383a` |

The isolated caller-filtered diagnostic Mednafen binary SHA-256 is
`49720d0fb803020e8430064b7ed5d747e081f4d7d0aeac545abc13be65eb9409`.
Trace artifacts remain outside Git.
## Map-reader caller/scratch observer follow-up (r20; package rejected)

A fresh PCE Fast replay used the same emulator-created first-person state,
authentic JP Track 02 media and `right@61:1,up@181:120`. The capture wrapper's
raw-BIN/MODE1-ISO projection preflight passed. The independent scripted-input
verifier passed both planned events: two events applied and guest-read, with
zero System Card polls and two non-System-Card poll witnesses. The save state
remains rejected by the Firestaff inspector because its preview dimensions are
zero; this is reference-only save-state evidence.

The new movement-context trace contains 653 source-range reads: 623 candidate
Map 0 and 30 Map 3, with no Map 1/Map 2 or unmatched addresses. All 30 Map 3
reads are `$AE66` accesses to `$6DFD` or `$6DFF` (15 each), corresponding to
candidate cells `(12,0)` and `(12,2)` in the authenticated source array. This
does not select the active map or bind either cell to pose/render semantics.

The bounded `$AEC0-$AEC2` stream contains 90 writes and 90 reads. Each byte has
30 writes from `$AE6D/$AE73/$AE79` and 30 reads from `$5999/$599D/$C208`,
respectively. All 90 reads match the latest preceding write for that byte.
Each pair has two intervening rows in this retained sidecar; after parsing the
instrumenter's decimal `%u` event sequence correctly, the event distance ranges
from 3 to 5. The earlier maximum of 1,642 was a base-conversion error at
decimal digit boundaries. `$5999/$599D` execute with
MPR2=`$68` at physical PCs `$0D1999/$0D199D`; `$C208` executes with MPR6=`$69`
at physical PC `$0D2208`. The [scratch analyzer](../../../scripts/analyze_theron_jp_map_reader_scratch.py)
reproduces the byte, address, and ordering join against the retained trace.
These observations do not establish consumer instruction semantics. The stack-mapped
`stack_return_candidate_pc` values at `$AE66` are `$0D08` and `$0D0A` (15 each);
no call instruction or caller is yet source-verified.

The full package was rejected because no indexed `$40E1` indirect-jump trace
row was produced; its follow sidecar contains only the header. Thus the input
verification and map/scratch sidecars are usable for their narrow joins, but
this is not a wrapper-accepted capture, cold-loader evidence, or gameplay
parity proof. The observed input/read and map/scratch traces are retained
outside Git. See the [caller/scratch observer report](theron-jp-map-reader-caller-scratch-observer-20261202.md).

| Artifact | SHA-256 |
| --- | --- |
| r20 movement-context trace | `3f61a17c9a3fa899c05bb4a7fdb95dfae60f980be995d7ef6a8b408da9f84310` |
| r20 input trace | `5b788d7e9a6fda56f839bdd25a7ce860206572cfd5b6ca5ac05040492e59f0e1` |
| r20 indirect-jump-follow sidecar (header only) | `bab7b706fb778e2ef46067a0cf825f814ef93c5bd9f4028a966e089f34398d25` |

The isolated Mednafen 1.32.1 PCE Fast binary SHA-256 was
`53862e32c3f245e9ec65c653e3a248c268914776ccfe2d0e4709f3b6ccc885a2`.

## Cross-edition static consumer-window comparison

I compared the 64-byte US standard-PCE windows reported at `$5999`, `$599D`,
and `$C208` in the [US source-map report](theron-us-map-reader-consumer-instruction-source-map-20261202.md)
against authenticated Japanese Rev. 1 Track 02 (MD5
`b7afb338ad31be1025b53f9aff12d73a`, SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`).
The `$5999` window occurs at raw BIN offsets `0x968c7`, `0xe00c7`,
`0x1298c7`, `0x1730c7`, `0x1bc8c7`, `0x2060c7`, and `0x24f8ca`; the
overlapping `$599D` window occurs at `0x968cb`, `0xe00cb`, `0x1298cb`,
`0x1730cb`, `0x1bc8cb`, `0x2060cb`, and `0x24f8ce`. The `$C208` US window
has no exact 64-byte match in JP Track 02.

This establishes repeated static cross-edition byte candidates for two
contexts, not live JP fetches or selection of one duplicate. The US runtime
trace artifacts are unavailable locally, and these US standard-PCE contexts
are not the JP PCE Fast r20 execution context. No source ownership, consumer
semantics, active map, pose, or render result follows. A future accepted cold
JP capture must identify the loaded source occurrence before these bytes can
be used as a runtime disassembly anchor.
