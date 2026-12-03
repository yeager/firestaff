# Theron JP skill-display memory trace (probe 18, 2026-12-03)

## Result

Probe 18 replays the authentic Japanese Akutuba F5 save state in an isolated
Mednafen 1.32.1 PCE Fast build. It requests a frame-350 VDC snapshot and a
bounded instruction window beginning at scripted frame 340, while the
main-RAM consumer observer gives physical range `$1F0E1C-$1F0E7A` its own
quota. The same-run frame receipt aligns rendered frame 350 with input frame
350. All five scripted events were applied and followed by controller reads;
these are controller-poll observations, not proof of input-caused gameplay.

The targeted consumer stream recorded 6,777 reads and did not truncate. The
broader consumer stream did truncate at its independent per-offset limit for
`$00B4`; this does not truncate the separately bounded target range. The
frame-340 instruction trace and direct RAM-read sidecar join two helper passes:

| Instruction fetch | Direct read in the same event sequence | Read value | Event sequences |
| --- | --- | ---: | --- |
| `$D588`, bytes `AD 7A 2E` | `$2E7A` / `$1F0E7A` | `$45` | fetch 14440 → read 14441; fetch 14532 → read 14533 |
| `$D59F`, bytes `AC 1C 2E` | `$2E1C` / `$1F0E1C` | `$00` | fetch 14454 → read 14455; fetch 14546 → read 14547 |

The instruction window also records `$D534` (`STA $C8`) fetched with A=`$06`
at event sequences 14460 and 14552. This capture has no independent `$C8`
write receipt, so it does not prove that the store reached memory. The two
observed reads do not identify their field meanings, associate them with XP,
or establish an XP-to-rank formula. The rank candidate sidecar remains
header-only without complete `$66A7`/`$6EBA` windows.

## Evidence boundary

This is a save-state reference capture. It does not record a cold System Card
handoff (`transition=missing`), does not request same-run Track 02 source
binding, and does not establish which repeated retail code copy populated the
mapped execution window. Frame/surface and instruction/read correlation do
not establish native Firestaff parity. Keep `$2E7A`, `$2E1C`, `$C8`, and `$06`
semantically unidentified pending authentic XP-field and consumer joins.

The capture used this input plan:

```text
select@60:1,left@100:60,up@200:60,down@280:20,i@340:180
```

The new bounded verifier checked the frame alignment, capture identity,
target-range completeness, two instruction-to-read joins at each address,
and the five input poll receipts. It passed three consecutive loops:

```text
scripts/verify_theron_skill_display_memory_trace.py
```

The raw capture artifacts are retained outside Git on the external disk:

```text
/Volumes/Extern-disk/.codex-scratch/theron-skill-rank-frame-window-20261203/probe18/
```

Capture ID: `5fe5ae3480ce43259469096e101186ba`.

| Artifact | SHA-256 |
| --- | --- |
| `probe18.frame-window` | `2918a8f537a5e27e91f66a74fd8a998e0b41e54cb5e8ac3a0fa7137ea27d51c6` |
| `probe18.trace.main-ram-consumer` | `2bbe88b25e5007d649038a9552980fb545e7f7429ea978e6983f87eff145c08b` |
| `probe18.trace.pce-fast.frame-350.receipt` | `cc641b206a3a4656f9a80eaf9722ff23037be44158c3b96f09aaf6e6aa313e6d` |
| `probe18.trace.pce-fast.frame-350.surface` | `2be8b7f8a2dc44b3984feebcc69b739ef9b0b9c93f0d48e4badffe4be1f533cf` |
| `probe18.trace.scripted-input-consumption` | `92216eceb2c30e7dc84773a470f99ac6eb7866fb6aa67fab771efc455d33c763` |
| `probe18.trace.skill-rank` | `88335338b625cd96eb2931f5dfefc2dd2c1d45bd4224838701c23f7a7008bc9f` |
| `probe18.trace.transition` | `192fb4fe0c232fced64349a6f406c7c602d8232060f47f3f321fa9479d6056b7` |

Next, retain authentic XP bytes and locate their reader/writer contract, then
join the displayed labels to those fields and the helper's caller/return path.
Bind the executing code to a same-run Track 02 occurrence before deriving
native class levels. See the [skill-display probe 17 report](theron-jp-skill-display-state-probe-20261203.md#follow-up-same-run-frame-and-instruction-window-probe-17),
[rank trace tool contract](theron-skill-rank-runtime-trace-tool-20261201.md),
and [static evaluator candidates](theron-skill-level-evaluator-static-candidates-20261201.md).
