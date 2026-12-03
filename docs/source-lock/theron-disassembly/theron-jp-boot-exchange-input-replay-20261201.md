# Theron JP boot-exchange input replay (2026-12-01)

## Scope and inputs

This reference-only diagnostic replay evaluated a larger controller-read
trace and source-scoped `boot-exchange` observer on authentic Japanese media.
It used the authentic JP Rev. 1 CUE and original headered System Card 3.0
image, without loading a save state. The clean upstream Mednafen 1.32.1 PCE
Fast build used source-anchored instrumentation. The authentic source
identities were `TQJP02.bin` MD5
`b7afb338ad31be1025b53f9aff12d73a` and headered System Card 3.0 MD5
`ff1a674273fe3540ccef576376407d1d`. The final reference binary SHA-256 was
`e6592e6c75e4164c1421bcf644cf6d2710a80799caa6df4bcbc2147208eeb44f`.

V4 scheduled all 22 controller events. Its input sidecar contains 1,058,336
`pce_input_read` rows through frame 11,624, below the 8,388,608-row limit.
The run reached its 600-second timeout and is an incomplete trace prefix. Its
capture files occupy approximately 591 MB in task-specific external TRV2
scratch. The wrapper rejected the package at the BIOS handoff and input
acceptance gates; the bounded trace verifiers reported the results below.

## Bounded trace results

- The System Card status trace passed with 65,536 rows and values `$90`:
  65,419, `$C8`: 11, `$D0`: 104, and `$D8`: 2.
- The callback-state trace passed with 25,239 rows (87 reads and 25,152
  writes).
- The I/O/RAM trace passed with 875,063 rows (457,707 reads and 417,356
  writes); 15 of its 32 required addresses were observed.
- The decision trace passed with 6,305 rows across six distinct PCs under the
  8,192-row limit.
- The separate bounded bootstrap-follow sidecar records the source-locked
  `$E166/$E168/$E16B` path. Its first `$E166` falls through to `$E168`; the
  `$E16B` carry branch falls through to `$E16D` (rows 561–564, event sequence
  11306–11309), then `$E172` returns to the loop. A later `$E166` takes
  `$E176` (rows 1128–1129); the observed path continues `$E179 → $CC17 →
  $E17C → $E1A1 → $EC05`. It does not reach `$E1A4`, `$E1C0`, `$E209`, or
  `$E11D` before returning to status polling. The branch outcomes are supported
  by consecutive next-PC observations; instruction-start P values are not
  used to infer lazy N/Z flags.
- The v5 bootstrap-follow verifier passed in bounded mode with
  `--allow-missing-launch`: 65,536 bootstrap rows and 128 `$4000` target
  rows. Both streams reached their configured caps. The branch-follow stream
  had no rows. The launch-required verifier therefore remained blocked because
  the authentic `$E11D` BIOS carry-branch handoff was not observed.
- The C852 runtime window passed schema and sequence validation with 129
  instructions and a complete end marker.

The skill-rank sidecar contains only its header. None of these bounded trace
checks demonstrates a game launch or gameplay.

## Controller-read result

The independent input-consumption verifier rejected the event scheduled at
frame 2,880: it found no controller-port read exposing that event's scripted
mask before the next event. All 22 scheduled events were emitted, but the
schedule count alone does not establish that every event was consumed.

The input sidecar recorded 8,439 reads at each of guest PCs `$44C1` and
`$44D2`, mapped to physical `$0D04C1` and `$0D04D2` under MPR2 `$68`, from
frame 3,186 through frame 11,624. At frame 3,186, the reads exposed scripted
mask `0001`; `$44D2` returned `$3E`. This is direct evidence of a scripted
mask at those guest input-read sites for that interval. It does not repair the
missing frame-2,880 read or prove consumption of all scheduled events, the
subsequent game-level input consumer, or gameplay. Later zero-mask polls
returned idle `$3F`.

## Interpretation and next work

The fresh patch-only application and clean TRV2 build succeeded. V4 resolves
the earlier decision-trace-cap rejection, and the C852 sidecar validates. The
65,536-row bootstrap stream now fills its larger cap without recording an
`$E11D` branch; increasing that broad cap again is not the next useful step.
Use source-targeted instrumentation around the BIOS return and the still
missing frame-2,880 guest read. Preserve the controller-read and
source-bound `$E11D` gates before claiming full event consumption, launch, or
gameplay. The build and bounded trace passes verify instrumentation and trace
structure, not game handoff or parity.

## Retained evidence

Raw traces, build output, and authentic media remain outside Git in
`/home/trv2/.codex-scratch/firestaff-theron-input-trace-loop-20261201/` and
`/home/trv2/firestaff-theron-evidence/`. The retained capture prefix is
`capture/jp-input-loop-full-v4.trace`. Game media, firmware, screenshots,
traces, and emulator binaries are not committed. Do not interpret 22/22
scheduled events as 22/22 guest consumptions. See
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md),
[System Card exchange analysis](theron-jp-syscard-command-exchange-analysis-20261201.md),
and [Theron TODO](../../../TODO-theron.md).
