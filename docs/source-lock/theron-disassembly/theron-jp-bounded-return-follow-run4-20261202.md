# Theron JP bounded return-follow capture — run 4 — 2026-12-02

## Result

The fourth isolated cold PCE Fast run used the authentic Japanese retail CUE
and passed the new raw-BIN/ISO projection gate. It produced a source-mapped
System Card return-follow chain to `$4000`, but the complete capture was
rejected. The broad decision trace reached its 8,192-row cap, the v6 target
trace reached its 8,192-row cap, no `$E209`/`$E11D` handoff was verified, and
the scripted-input verifier still rejected the frame-2,760 event. This is
reference-instrumentation evidence only; it proves neither gameplay nor T900
semantics.

## Authentic-media binding

- Raw JP Track 02 MD5: `b7afb338ad31be1025b53f9aff12d73a`.
- MODE1/2048 ISO Track 02 MD5: `62a39bbf43415c9739c41c2481080a49`.
- The ISO has 3,221 user-data sectors. Every 2,048-byte ISO sector matched the
  payload at byte offset 16 of raw Track 02 sectors 224 through 3,444. The raw
  image contains 3,445 2,352-byte sectors.
- Mednafen played the authentic MODE1/2048 CUE. The wrapper verified the
  canonical raw/ISO identity pair, then used the raw BIN for the return-follow
  source-byte join. No game media or trace logs were copied into Git.

## Verified and rejected trace facts

- The v2 return-follow sidecar has 45 source-mapped instruction rows. It joins
  `$EC05 → $2CCA → $2CD1 → $4000` and its indirect target matches the
  same-run bootstrap-follow receipt. The sidecar ends at `$4000`; it contains
  no `$E209` or `$E11D` receipt.
- The v2 decision sidecar has 8,192 rows and ends with
  `decision_truncated cap=8192`. The v6 bootstrap-follow sidecar reaches its
  8,192 target-row cap at `$FCC2` and records `target_follow_truncated`.
- The branch-successor sidecar has 1,311 rows: 1,237 successors from `$E1C4`
  to `$E1C6` and 74 from `$E1EA` to `$E1EC`. It has no `$E11D` successor.
  Because the paired decision sidecar is capped, this capture does not pass
  the source-joined branch verifier.
- The 22-event scripted input plan was emitted. The independent consumer gate
  still rejects the frame-2,760 event because it cannot confirm the scheduled
  mask before the next event. Later controller reads do not repair that
  missing event receipt.
- Main-RAM reads/writes and System Card activity are not attributed to T900,
  dungeon items, or inventory by this capture.

## Evidence location and next step

Private logs remain on TRV2 under
`/home/trv2/firestaff-theron-evidence/capture/theron-t900-consumer-trace-20261202/run4/`.
The run used the isolated build/cache under
`/home/trv2/.cache/firestaff-t900-consumer-trace-20261202/`.

The wrapper now supports a separately bounded `branch-successor` decision
scope, retaining `$E11D`, `$E1C4`, and `$E1EA` while excluding hot BIOS polling
PCs. That new scope has not been exercised in an authentic run. The next
capture must verify that scope and preserve the independent complete-input
gate; do not describe the result as launch or gameplay unless the `$E209`/
`$E11D` handoff and input-consumption checks both pass.
