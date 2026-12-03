# Theron JP `$D365` comparison follow (cold run 13)

## Scope and authentic inputs

This cold PCE Fast replay used Japanese Rev. 1 Track 02 and System Card v3.0;
no save state was loaded. The wrapper's raw/ISO projection verifier passed.

| Input | Identity |
| --- | --- |
| Track 02 raw BIN | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| Track 02 MODE1/2048 projection | MD5 `62a39bbf43415c9739c41c2481080a49` |
| System Card v3.0 | MD5 `ff1a674273fe3540ccef576376407d1d` |
| Instrumented Mednafen binary | SHA-256 `ee909b9c99ef2cc8187c88ac9d548442c4c1ab260324d65573e7b67c0d3ff2af` |

The capture is stored outside Git on TRV2 at
`/home/trv2/firestaff-theron-evidence/capture/theron-jp-active-map-cold-20261201/run13-d365-follow-20261203/`.
It replayed the same 24-event cold plan as frame-consumer run 11.

## D365 instruction and operand join

The runtime window at logical PC `$D365` matched
`A5 C9 C9 FF F0 51 C9 00` at physical PC `$0D7365`, shared event `4486776`.
The next event read logical `$20C9` at physical BaseRAM `$1F00C9`, returning
`$02`. At `$D367`, the source-matched `CMP #$FF` step retained A=`$02`; at
`$D369`, the source-matched `BEQ $D3BC` step had lazy `ZNFlags=$00000003`.
The observed immediate successor was `$D36B` at event `4486780`, so the
branch fell through as expected for `$02 != $FF`.

The D365 verifier joined the `$20C9` operand row at event `4486777` to the
instruction-follow record and passed three repeated verification loops. The
latest System Card decision verifier also passed the captured decision trace
(4,884 rows, 18 distinct PCs). The cold input verifier passed all 24 events:
each was followed by a controller read and scripted-mask read (19 System Card
polls and five non-System Card polls). Polling does not prove input causality.

## Wrapper boundary and evidence limits

The capture wrapper stopped with exit 1 because the isolated TRV2 tooling copy
had an older System Card decision verifier that rejected the current trace
header. The current repository verifier accepts that same trace. The wrapper
therefore did not write a transition receipt; this capture does not establish
the retail handoff, active-map or pose semantics, gameplay response, or native
Firestaff parity. Keep the comparison observer as reference-only tooling.
Run 11 found seven byte-identical copies of the D365 window in the authentic
JP BIN, so the runtime source-copy identity remains unresolved.

The code-RAM write trace was filtered to physical range `0d7000-0d8000`; its
sidecar contains only the header, so this run provides no observed writer
provenance for the executing copy.

## Trace identities

| Trace | SHA-256 |
| --- | --- |
| D365 follow | `0367e9e76c7a273c56fa87d2a648486b89ba45e62fdfb4fb810d5001c903c256` |
| Main-RAM consumer | `827f50a206a9ffdeb9af6f555240411d657ea1a9c664d5e2c77ee467e8017da8` |
| Scripted input | `73e4874951b2e6d78786f1b00b1460014af88fc31d53ac2166b2969bd3df7605` |
| Code-RAM writes (`0d7000-0d8000`) | `e32a6f5fb023a98bb8d73da82c3d9d9999605783061e2e4c90dac3938638c389` |

See the [D365 observer contract](theron-jp-d365-follow-trace-tool-20261203.md),
[run 11 source-copy boundary](theron-jp-pce-fast-frame3800-consumer-run11-20261203.md),
and [capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
