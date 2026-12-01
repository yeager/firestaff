# Theron JP System Card decision-trace cold capture (2026-12-01)

## Scope and result

A bounded cold-start reference run exercised the schema-v2 System Card
decision trace against authentic Japanese Rev. 1 media and the authentic
headered System Card 3.0. It loaded no save state and used the PCE Fast core
from the isolated Mednafen 1.32.1 build. The media identities were JP
Track 02 raw BIN MD5 b7afb338ad31be1025b53f9aff12d73a and headered System
Card 3.0 MD5 ff1a674273fe3540ccef576376407d1d. The run reused the scripted
input schedule from the earlier JP boot-exchange replay and ended at its
180-second bound. This was an instrumentation capture, not a game-playability
test. The retained capture bundle is in task-specific external TRV2 scratch
at /home/trv2/.codex-scratch/firestaff-theron-decision-v2-capture-20261201-76b2af9c/capture/.

The capture wrapper rejected the package because the decision trace reached
its configured 8,192-row cap and emitted a truncation marker. Other bounded
sidecars passed their checks:

- System Card status: 65,536 rows; $90: 65,419, $D0: 104, $C8: 11,
  $D8: 2.
- Callback state: 25,239 rows (87 reads, 25,152 writes).
- System Card I/O/RAM: 875,063 rows (457,707 reads, 417,356 writes); 15 of
  32 required addresses were observed.
- System Card decision: 8,192 rows, then capped and rejected.

The decision trace observed `$E206` once, after 1,237 visits each to
`$E1C0`/`$E1C2`/`$E1C4` and 74 visits each to `$E1E8`/`$E1EA`. It did not observe
`$E209` or the caller's `$E11D` handoff. The run therefore does not establish
the service routine's return, a System Card-to-game handoff, or gameplay.

## Trace-cap diagnosis

The decision sidecar retained 2,154 `$E900` rows and 2,153 `$E9C5` rows.
These are status/boot-poll sites already represented by dedicated status
tracing and account for more than half of the 8,192-row budget. The remaining
rows did not reach a complete return path before truncation. For the next
capture, keep the schema-v2 source checks for the decision PCs and remove
these duplicated hot poll PCs from the decision allowlist, or otherwise
increase the bounded budget with a measured disk limit. A decision trace must
end without a truncation marker before it can establish absence or presence
of the return path.

The complete capture bundle occupied approximately 603 MB in task-specific
external TRV2 scratch. Large sidecars included I/O/RAM (~290 MB) and
controller input (~223 MB); avoid extending this broad trace duration without
reducing its row volume.

## Evidence boundary

The capture used authentic game media and firmware but was rejected by the
wrapper's completeness gate. Keep it as diagnostic evidence only. Do not
promote its screenshots or infer that `$E206` returned to `$E209`; no such
instruction was observed. The earlier accepted per-sidecar checks and the
earlier 22-event replay are described separately in the
[boot-exchange replay report](theron-jp-boot-exchange-input-replay-20261201.md)
and the broader
[System Card exchange analysis](theron-jp-syscard-command-exchange-analysis-20261201.md).
Native Theron support status is unchanged.
