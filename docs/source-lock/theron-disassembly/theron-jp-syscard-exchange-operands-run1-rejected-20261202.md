# Theron JP System Card exchange-operand capture run 1 (rejected)

**Status (2026-12-02): rejected diagnostic capture.** The authentic JP cold
run exercised the new `$E1C2`/`$E1E8` operand sidecar. The source-joined
decision and branch-successor checks passed, but the operand verifier rejected
the first non-zero-scan sample because the observer read the base pointer
without applying the instruction's Y index and compared against A before the
load instruction executed. The trace is retained privately on TRV2; no
transition receipt, handoff, or gameplay claim is made from this run.

## Capture identity

- Capture ID: `41d3e90207e84e37a8559d4731ea1aa2`.
- The run used the authentic JP `TQJP.cue`, raw `TQJP02.bin` source and its
  MODE1/2048 projection. Raw-bin MD5: `b7afb338ad31be1025b53f9aff12d73a`;
  ISO MD5: `62a39bbf43415c9739c41c2481080a49`. The capture wrapper verified the
  projection: 3,445 raw sectors to 3,221 ISO sectors, 224-byte raw-sector
  prefix and user-data offset 16.
- The cold replay ran for 240 seconds on the isolated PCE Fast build with the
  same 11-event scripted input plan as run 7.
- Private output directory:
  `/home/trv2/.cache/firestaff-syscard-exchange-operands-20261202/capture/run1/`.

## Trace result and rejection

The schema-v4 decision trace contained 2,622 source-checked rows. The paired
branch-successor sidecar contained 1,311 rows and passed its verifier; the
return-follow sidecar source-mapped 45 rows. The operand sidecar contained
1,237 `$E1C2` compare samples and 74 `$E1E8` scan samples. Its SHA-256 is
`8ad3197057a6123723578527e6ef2f050b9c3061c60994273c9c57d8d47ddc6e`.

The verifier failed at scan sample 1238. The source-checked instruction bytes
at `$E1E8` are `B2 EC`, `LDA ($EC),Y`; `$E1EA` is `BNE`. At that sample the
captured zero-page base was `$2CD6`, Y was `$FF`, and the pre-instruction A was
`$49`. The first observer version read the byte at the base address and
incorrectly required it to equal A. That is not the bus address for this
indexed load, and A is the register value before the load. The observed
successor cannot be interpreted from that invalid operand row.

The observer now records Y and reads the mapped byte at the 16-bit effective
address `pointer + Y`; the verifier checks that address mapping and uses the
loaded byte against the actual `$E1EA` successor without treating pre-load A
as the result. Focused instrumenter and verifier tests pass three consecutive
loops after this correction. A fresh isolated TRV2 rebuild and authentic
capture are required before these operand rows can be accepted.

Decision trace SHA-256:
`a3daab5801dcb9a8520f039466bae0d83bdd5c2411bfd5bf56efe29bf01ccc0c`.
Branch-successor trace SHA-256:
`174e640c765f301b22d0d3700e1b5d78aaca5e779f4bd1ac645ed0cc85235e56`.
Return-follow trace SHA-256:
`f98a62165f73c05a2f1374cc6515cbe1ddf59c5fa44e0b23edf0ef79931b65d2`.

The checks and instrumentation are emulator-reference tooling only. BIOS
control-flow evidence is not a game-owned poll, native runtime behavior, or
Theron gameplay parity. See the [trace-tool contract](../theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer)
and [current Theron task](../../../TODO-theron.md#2026-12-02--capture-operands-for-the-jp-system-card-response-branches).
