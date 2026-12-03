# Theron JP bounded return-follow capture — run 5 — 2026-12-02

## Result

Run 5 used the authentic Japanese retail CUE with the new
`branch-successor` decision scope. The 1,311-row decision stream completed
without truncation, and all 1,311 branch-successor rows joined to decisions
from this capture. The 45-row return-follow verifier also passed, joining
`$EC05 → $2CCA → $2CD1 → $4000` to a same-run bootstrap target.

The full capture was rejected. It observed neither `$E209` nor the BIOS
`$E11D` carry branch. The independent scripted-input verifier expected 21
events, emitted 18, and rejected the frame-2,400 event because no guest
controller read exposed its mask before the next event. This is diagnostic
reference evidence only; it proves neither launch, gameplay, nor T900/item
semantics.

## Verified evidence

- The wrapper verified the authentic MODE1/2048 ISO against all 3,221 payload
  sectors in raw Track 02 before using the raw BIN for source-byte joins.
- The decision stream contains 1,311 rows at `$E1C4` and `$E1EA`, with no row
  cap reached. The `$E11D` branch was not observed.
- The successor sidecar contains 1,311 rows: 1,237 `$E1C4 → $E1C6` and 74
  `$E1EA → $E1EC`. Its capture ID joins every row to the decision stream.
- Decision, successor-join, and return-follow verifiers passed three
  consecutive loops on TRV2. The return-follow result reports 45
  source-mapped rows and an indirect target of `$4000`; `$E209` and `$E11D`
  remain absent.
- The input trace declares 21 planned events. The consumer verifier reports
  18 emitted events and 1,013,248 port reads, then blocks at frame 2,400.
  Repeating that verifier three times reproduced the same rejection.

The full package therefore remains rejected. No gameplay or native-parity
claim follows from these reference traces.

## Evidence location

The private capture remains on TRV2 under
`/home/trv2/firestaff-theron-evidence/capture/theron-t900-consumer-trace-20261202/run5/`.
No game media or trace logs were copied into Git. The decision trace SHA-256
is `bfd7b8017a8949127e6077a8100a94d7691f2ba2f62ede2e3efa4ec880d12237`; the
branch-successor trace SHA-256 is
`902ad53a277e1f3829317fac7c411519c5f1aa3dd968baf8ec586e5264a3a010`.

## Next step

Investigate why the cold replay emits only 18 of 21 planned controller events
and why frame 2,400 is not exposed to a guest controller read. Keep the
`$E209`/`$E11D` handoff gate and full input-consumption verifier unchanged.
Neither passing sidecar verifier establishes that the game launched.
