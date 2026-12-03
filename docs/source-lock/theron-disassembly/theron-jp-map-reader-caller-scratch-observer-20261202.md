# JP map-reader caller and scratch observer (2026-12-02)

## Authenticated address-to-source join

The address analyzer was run against Japanese Rev. 1 Track 02, authenticated
by MD5 `b7afb338ad31be1025b53f9aff12d73a` and SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.
It derives the four Akutuba arrays from the source dimensions and reports:

| Candidate | Dimensions | Logical span | Track 02 user-data projection |
| --- | ---: | --- | --- |
| Map 0 | 6 x 8 | `$6B03-$6B32` | `[0x9A303, 0x9A333)` |
| Map 1 | 19 x 13 | `$6B33-$6C29` | `[0x9A333, 0x9A42A)` |
| Map 2 | 19 x 17 | `$6C2A-$6D6C` | `[0x9A42A, 0x9A56D)` |
| Map 3 | 13 x 12 | `$6D6D-$6E08` | `[0x9A56D, 0x9A609)` |

Three retained r17-r19 state-only traces each contain 1,391 source-range reads:
1,327 candidate Map 0 reads, 64 Map 3 reads, zero Map 1/Map 2 reads, and zero
unmatched addresses. All 64 Map 3 rows in each trace are attributed to
`$AE66`; their effective addresses are `$6DFD` and `$6DFF`, 32 occurrences
each. Under the source array's column-major layout these correspond to
candidate Map 3 cells `(12, 0)` and `(12, 2)`. The three retained files have
the same SHA-256
`b6eb4b8e2219f1a3be08aa98ba70e87b8d3f55b9664870b00c46a6ca76da383a`;
their run labels and input receipts are recorded in the [combined trace
report](theron-jp-first-person-state-only-input-traces-20261202.md#caller-filtered-mpr3-helper-follow-up-r17r19).

This join classifies addresses against authenticated source arrays. It does
not identify the active map, party pose, collision cell, rendered tile, or
why the Map 0 and Map 3 paths both run. The emulator-created state also remains
outside the inspector's accepted state format; these rows are reference-only.

## Instrumentation extension

[`instrument_mednafen_theron_pce_fast_movement_context_trace.py`](../../../scripts/instrument_mednafen_theron_pce_fast_movement_context_trace.py)
now records the stack-mapped value at `$AE66` as
`stack_return_candidate_pc`. It uses `FastMap[MPR1]`, captures the stack
mapping in the existing MPR fields, and leaves `caller_return_pc` unset for
this site until a JSR callsite is verified. The already caller-filtered
`$44E7` path keeps its existing `$50EF` check.

The observer also records generic `RdMem`/`WrMem` accesses to logical
`$AEC0-$AEC2` as `map_reader_scratch_read` and `map_reader_scratch_write`,
including the logical and physical addresses, value, executing PC, MPRs, frame,
and shared event sequence. The combined read/write stream has its own bounded
2,048-row default quota, configurable with
`FIRESTAFF_THERON_PCE_FAST_MAP_READER_SCRATCH_SAMPLE_LIMIT` (accepted range
1-65,536). A truncation marker is emitted when the cap is reached.

## Build repair and verification

The initial full TRV2 build failed in `pce_fast/huc6280.cpp`: contextless hunks
in the indirect-jump-follow patch placed `TheronTraceIndirectJumpFollowArm`
inside `WrMem` and `TheronTraceIndirectJumpFollowFetch` inside the `ROL` macro.
That patch was replaced with the count-checked, idempotent
`instrument_mednafen_theron_pce_fast_indirect_jump_follow_trace.py` installer
and a standalone helper include. The installer places helper definitions at
the file-scope BMT macro boundary, arms only after a successful
`TheronTraceIndirectJump` trace row, and records the selected fetch in
`HuC6280_Fast::Run()` immediately before `b1 = RdAtPC()`. Three patch-only
loops passed; the full PCE Fast build then compiled, linked, and installed on
TRV2. The subsequent r20 state-only replay and its limits are recorded below.

## Fresh state-only capture (r20; full package rejected)

The rebuilt PCE Fast runner captured the same emulator-created first-person
state used by the earlier r17–r19 replays, with authentic Japanese Rev. 1
Track 02 and `right@61:1,up@181:120`. The wrapper's raw/ISO projection gate
passed. The scripted-input verifier independently passed both events: each
was applied and guest-read, producing two non-System-Card poll witnesses.
The Firestaff inspector still rejects this state because its preview
dimensions are zero, so the evidence remains reference-only.

The new movement-context trace contains 653 source-range reads: 623 Map 0 and
30 Map 3 candidates, with no Map 1/Map 2 or unmatched addresses. All 30 Map 3
reads are from `$AE66`: 15 at `$6DFD` and 15 at `$6DFF`, candidate cells
`(12,0)` and `(12,2)`. The observer recorded 90 writes and 90 reads across
`$AEC0-$AEC2`. Each byte was written 30 times at `$AE6D/$AE73/$AE79` and read
30 times at `$5999/$599D/$C208`, respectively. Every read matched the latest
preceding write to the same byte. The consumer PCs execute under different
MPR slots: `$5999/$599D` use MPR2=`$68` (physical PC `$0D1999/$0D199D`), while
`$C208` uses MPR6=`$69` (physical PC `$0D2208`). Each writer/reader pair has
two intervening rows in this retained sidecar. After correcting the analyzer
to parse the instrumenter's `%u` event sequence as decimal, writer-to-reader
distances range from 3 to 5 events. The previous maximum of 1,642 was a
base-conversion error at decimal digit boundaries and should be disregarded.
The bounded analyzer reproduces the byte/value, physical-address, and ordering
checks:

```sh
python3 scripts/analyze_theron_jp_map_reader_scratch.py "$R20_CONTEXT_TRACE"
```

It verified 90/90 reads against the latest preceding same-byte write and
reported the consumer PC/MPR mappings above. Three independent invocations
produced identical stdout (SHA-256
`a596c0b3c73bf55ba4af163d3e0f32ab3864c3d95d7d9e2382655a27bbf46ea5`). This
is a repeatable byte-flow join, not an assignment of gameplay meaning or
proof of a retail code path.

At `$AE66`, the raw stack-mapped return candidates are `$0D08` and `$0D0A`,
15 occurrences each. No corresponding callsite has yet been source-verified,
so neither is reported as the caller. The indexed `$40E1` dispatch trace was
empty and its follow sidecar contains only its header; the full wrapper
therefore rejected the package. The scoped input/map/scratch sidecars are
retained for analysis, but the result is not a wrapper-accepted capture, a
cold-loader join, or gameplay evidence.

| Artifact | SHA-256 |
| --- | --- |
| Movement-context trace | `3f61a17c9a3fa899c05bb4a7fdb95dfae60f980be995d7ef6a8b408da9f84310` |
| Input trace | `5b788d7e9a6fda56f839bdd25a7ce860206572cfd5b6ca5ac05040492e59f0e1` |
| Indirect-jump-follow sidecar (header only) | `bab7b706fb778e2ef46067a0cf825f814ef93c5bd9f4028a966e089f34398d25` |

The binary used for the replay has SHA-256
`53862e32c3f245e9ec65c653e3a248c268914776ccfe2d0e4709f3b6ccc885a2`.
The detailed event counts and evidence boundaries are also in the [combined
trace report](theron-jp-first-person-state-only-input-traces-20261202.md#map-reader-callerscratch-observer-follow-up-r20-package-rejected).

## Next evidence step

Source-map the r20 `$0D08/$0D0A` stack-value candidates and verify their
runtime mapping before attributing a caller. Source-map the `$5999/$599D/$C208`
scratch consumers and join the scratch values to the active-map selector, party
pose, and atomic VDC/VRAM state. Obtain an indexed `$40E1` dispatch if the
follow window is still needed; retain the wrapper rejection until its indexed
trace and all required gates pass. Keep this
state-only path separate from cold CD-to-RAM evidence and native application
behavior.
