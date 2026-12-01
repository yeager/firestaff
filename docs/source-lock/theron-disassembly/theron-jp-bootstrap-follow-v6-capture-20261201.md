# Theron JP bootstrap-follow v6 capture (2026-12-01)

## Scope and inputs

This reference-only cold capture raised the PCE Fast target-follow bound to
8,192 rows so the authentic JP Track 02 bootstrap could be followed beyond
its earlier `$4040` trace boundary. It loaded no save state. Its replay plan
specified 21 controller events, beginning with `run@120:240` and continuing
with Button I holds through frame 6,120. The 240-second run timed out at frame
3,779 after recording only the first 13 scheduled-event rows, through frame
3,720. Scheduling an event does not prove that the guest consumed it.

The run used authentic Japanese Rev. 1 media: `TQJP02.bin` MD5
`b7afb338ad31be1025b53f9aff12d73a`, its matching `TQJP.cue`, and the
headered System Card 3.0 image MD5
`ff1a674273fe3540ccef576376407d1d`. The isolated Mednafen 1.32.1 PCE Fast
binary was built on TRV2 and has SHA-256
`b15a444f7ef08648a7228dc5b2c77e5eb619f243ad927d6bf9f7b8ea8268c2ff`.
The raw BIN, firmware, emulator, screenshots, and traces remain outside Git.

## Source-bound execution result

The v6 bootstrap-follow sidecar recorded its full 65,536-row bootstrap cap,
no branch-follow rows, and its full 8,192-row target-follow cap. The target
stream passed the next BIOS call at `$4046` (target row 2,109) and continued
into BIOS code through `$FCC2`, where the row cap was reached. It did not
record `$E209` or the BIOS `$E11D` carry-branch handoff.

Of the target-follow rows whose logical PC falls within `$4000-$40E3`, 2,081
instruction windows matched each valid fetched byte to the authenticated
JP Track 02 image at raw offset `0x2973a0 + (PC - $4000)`. The verifier also
checked the observed MPR2 mapping and physical address for every matched
row. The first `$42` bytes at that source offset hash to
`76062840b0a7bab3b41dba7c7c6a9d748403162d8f46af663b5986d422dabc16`.
Both the v6 trace-structure check in bounded mode and this source comparison
passed three consecutive loops.

The full capture wrapper rejected the run at its required launch check:
`verify_theron_jp_syscard_bootstrap_follow.py` reports that `$E11D` was not
observed. Before that gate, the wrapper reported passing status, callback,
I/O/RAM, and decision sidecars (65,536, 382, 441,624, and 3,955 rows,
respectively). The wrapper stopped before running its scripted-input
consumption verifier, so this run has no accepted guest-input receipt. Its
input trace contains 1,813,880 controller reads, but this incomplete replay
does not verify event consumption. This capture
establishes a longer source-matched bootstrap execution prefix, not completed
loader handoff, launch, gameplay, or Firestaff parity.

The v6 decision sidecar was re-checked against the checked-in source-byte
contract. It contains 1,237 rows each at `$E1C0`, `$E1C2`, and `$E1C4`, 74 rows
each at `$E1E8` and `$E1EA`, and no `$E209` row. These are instruction-PC
counts only; the captured `p` byte is not used to infer branch outcomes because
PCE Fast keeps N/Z in lazy internal flags until they are compressed.

## Retained trace identities

The capture directory on TRV2 is
`/home/trv2/.codex-scratch/firestaff-theron-bootstrap-v6-capture-20261202/capture-v6/`.
The bootstrap-follow sidecar SHA-256 is
`2199beb6387e89797f0ffd74b4ebab61728ccea4a7927cc7ee07f493b2d5c0bf`; the
main trace SHA-256 is
`4263aa30bb35e9c90872d8a73e45719670ff7a6712a212f2ed463dea7e114032`.
The source verifier is
[`verify_theron_jp_bootstrap_target_source.py`](../../../scripts/verify_theron_jp_bootstrap_target_source.py),
and the bounded follow verifier is
[`verify_theron_jp_syscard_bootstrap_follow.py`](../../../scripts/verify_theron_jp_syscard_bootstrap_follow.py).

## Next evidence gate

The 8,192-row target cap is now exercised through BIOS execution, so raising
that broad cap is not the next step. Add a narrower trace around the BIOS
return/decision leading to `$E209` and `$E11D`; preserve the full-launch gate
and separately obtain a complete guest-input consumption receipt. Do not
infer gameplay from the source-matched bootstrap rows.
