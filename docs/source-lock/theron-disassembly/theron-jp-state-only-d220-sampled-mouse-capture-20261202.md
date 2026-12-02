# Theron JP state-only sampled `$D220` mouse capture — 2026-12-02

## Scope and provenance

One 45-second PCE Fast replay used the existing emulator-generated state,
authentic JP Rev. 1 Track 02 CUE/raw BIN, and the canonical System Card 3.0.
The capture wrapper verified the raw-to-MODE1/2048 projection and state
autoload. This is state-only reference evidence; the receipt reports
`transition=missing`, zero CD data-port reads, zero authenticated CD-to-RAM
receipts, and no cold loader handoff.

The opt-in `THERON_CAPTURE_POINTER_TRACE_D220_ONLY=1` mode was enabled with
`THERON_CAPTURE_POINTER_C1DF_TRACE=1` on PCE Fast. Its mouse script supplied 41
updates: 20 neutral, 10 with `dx=+2`, 10 with `dx=-2`, and one left-button
update. The trace records all 41 `device_script` updates and 838 guest reads at
`$44C1`. It records zero `scripted_pce_input_events`; the device script and
guest poll are observations, not proof that a game action consumed the host
mouse deltas.

## Sampled trace and RAM observations

The pointer sidecar contains 2,472 rows: 1,236 `pointer_pc` and 1,236
`pointer_regs` rows, all at logical `$D220` / physical `$0D7220`. It has no
`trace_truncated` marker. The transition receipt records 2,472
`pointer_c1df_trace_rows`, four watched pointer-RAM writes, and the existing
state hash `90888568a0f5dda080751efa5ba352e0`.

The four watched writes have SHA-256
`4a357593028188c9f89fc60da93a99804d68409490c35493de125a8a86cff9c9`, matching
the prior state-only mouse captures: `$CCD8` writes `$50` to `$2905`, `$CCDD`
writes `$3C` to `$28FD`, `$CCE2` writes `$78` to `$2901`, and `$D39D` clears
`$2905`. The retained values therefore do not distinguish the controlled
deltas or button update from the earlier state-only observations. No pointer
coordinate, click target, or action meaning is assigned.

## Reproducibility receipts

| Artifact | SHA-256 |
| --- | --- |
| Pointer sidecar | `f6d655790c8b3bfc82b55ce17397ccc4cf7f7366b0a7e50681dc8fb825c0df76` |
| Transition receipt | `3c80e4c6ab86713d9e205ef407959ad3dae61dbeeb7612fe0365056376009d26` |
| Input trace | `3db9c0e68a0fb5c53cdffe717ea306498c451d00aea25801c97384671cd3a8d7` |
| Pointer-RAM write trace | `4a357593028188c9f89fc60da93a99804d68409490c35493de125a8a86cff9c9` |

Raw traces, generated state, original media, firmware, and the emulator binary
remain in the TRV2 task scratch area and are not tracked by Git.

## Limits and next step

This verifies the opt-in sampler in a retained, bounded state-only capture and
shows that it avoids the earlier 100,000-row sidecar limit while completing
the scripted device updates. It does not bind `$D220` to a unique loaded Track
02 occurrence, establish a cold boot, or show that the deltas changed the
observed pointer-RAM writes. Next, obtain a cold source-bound run or identify
and trace the mouse-device state consumer from the authentic disassembly, then
join controlled input to changed RAM and a game-owned consumer. Native mouse
parity, gameplay, rendering, and full Theron parity remain open. See the
[pointer-window tooling report](theron-jp-pointer-trace-window-extension-20261202.md),
[prior input report](theron-jp-state-only-pointer-input-follow-up-20261202.md),
and [capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
