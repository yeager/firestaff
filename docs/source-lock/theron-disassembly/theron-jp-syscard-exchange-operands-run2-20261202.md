# Theron JP System Card exchange-operand capture run 2

**Operand trace status: partially invalid. Full capture status: rejected.** This
authentic JP PCE Fast cold run exercised the corrected `$E1C2`/`$E1E8`
observer. The operand verifier accepted 1,311 rows, including 1,237
`$E1C2` comparisons and 74 `$E1E8` scans. The `$E1C2` comparison joins remain
scoped evidence. The 74 scan rows are invalid because the observer used
`pointer + Y`, while source opcode `B2 EC` is `LDA ($EC)` and reads at the
pointer itself. Their verifier acceptance does not validate those rows. The enclosing capture did
not establish a game handoff: `$E11D` and `$E209` were absent, there were no
CD IRQ callbacks or `$E009` dispatches, and only 10 of 11 scheduled input
events were emitted. The wrapper produced no transition receipt.

## Capture identity

- Capture ID: `8c934df9e4ac40c09b3ab05509228817`.
- The run used authentic JP `TQJP.cue`, raw `TQJP02.bin` and its MODE1/2048
  projection. Raw-bin MD5: `b7afb338ad31be1025b53f9aff12d73a`;
  ISO MD5: `62a39bbf43415c9739c41c2481080a49`. The wrapper verified the
  projection: 3,445 raw sectors to 3,221 ISO sectors, 224-byte raw-sector
  prefix and user-data offset 16.
- The isolated TRV2 Mednafen 1.32.1 PCE Fast rebuild completed successfully.
  The cold replay ran for the 240-second capture timeout with the run 7
  11-event plan.
- Private output directory:
  `/home/trv2/.cache/firestaff-syscard-exchange-operands-20261202/capture/run2/`.

## Verified operand evidence

The schema-v4 source-checked decision verifier passed 2,622 rows. The paired
branch-successor verifier passed 1,311 rows. The return-follow verifier
source-mapped 45 rows through `$EC05 → $2CCA → $2CD1 → $4000`; it still found
zero `$E209` and `$E11D` executions. The operand verifier reported PASS, but that result does not authenticate the
74 incorrectly addressed scan rows:

```text
PASS: System Card exchange operands operand_rows=1311 comparisons=1237 scanned_bytes=74 source_and_branch_joins=complete
```

At `$E1E8`, source opcode bytes `B2 EC` decode as `LDA ($EC)` on HuC6280;
the effective address is the zero-page pointer value, without Y indexing.
The recorded `$2CD6 + $FF = $2DD5` address therefore does not identify the
byte loaded by the instruction. The reported successor join cannot validate
the `$E1E8` scan byte. Correct the observer, verifier and fixtures, then
recapture before using scan rows as evidence.

The operand sidecar SHA-256 is
`47d24a7e3bfa31b2d520ff58cb90be70c86c249dfd652eb4863432e1c9bb74dd`.
Decision trace SHA-256:
`a3daab5801dcb9a8520f039466bae0d83bdd5c2411bfd5bf56efe29bf01ccc0c`.
Branch-successor trace SHA-256:
`78e0581954c4f8921ecf36a7f35f8b7e0b7acc0ef3ff1b79769486f716358d8e`.
Return-follow trace SHA-256:
`f98a62165f73c05a2f1374cc6515cbe1ddf59c5fa44e0b23edf0ef79931b65d2`.

## Rejection boundary

The BIOS-to-game launch gate found no `$E11D` branch. The transition receipt
records `cd_irq_callbacks=0`, `game_main_ram_e009_dispatches=0`,
`scripted_pce_input_events=10`, and `transition=missing`. The plan included an
eleventh event at frame 2,640, which was not emitted before timeout. The
operand rows remain valid source-bound reference evidence even though the
full cold-capture package failed its handoff and event-emission gates. No
game-owned input, launch, gameplay, device-protocol meaning, or native parity
is claimed.

See the [run 1 rejection](theron-jp-syscard-exchange-operands-run1-rejected-20261202.md),
[trace-tool contract](../theron-syscard-branch-successor-trace-tool-20261202.md#optional-exchange-operand-observer),
and [current Theron TODO](../../../TODO-theron.md#2026-12-02--capture-operands-for-the-jp-system-card-response-branches).
