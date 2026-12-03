# Theron JP bounded return-follow capture — run 7 — 2026-12-02

## Result

Run 7 replayed the authentic Japanese retail CUE for 240 seconds and reached
frame 3,101. The capture wrapper and its bounded verifiers rejected the full
package because no `$E209`/`$E11D` launch handoff or game-owned controller poll
was observed. The emulator timeout (exit 124) ended the bounded capture; it is
not a successful game transition.

The run improves the input-delivery evidence over run 5: all 11 planned events
were applied, and each event was followed by a System Card controller poll
that read its scripted mask. The receipt reports 11/11 System Card poll joins
and zero non-System-Card poll reads. Thus the scripted input reached the BIOS,
but there is no evidence that the game received any of it. The capture also
recorded zero CD IRQ callbacks and no game-main-RAM `$E009` dispatch or loader
TII transfer. No handoff, launch, gameplay, or T900/item semantics are
established.

## Verified evidence

- The authentic ISO projection passed verification against all 3,221 payload
  sectors from raw Track 02 sectors 224–3,444. The ISO MD5 is
  `62a39bbf43415c9739c41c2481080a49`; the raw Track 02 MD5 is
  `b7afb338ad31be1025b53f9aff12d73a`; the System Card MD5 is
  `ff1a674273fe3540ccef576376407d1d`.
- The narrow decision trace completed at 1,311 rows, and all 1,311
  branch-successor rows joined to decisions. The 45-row return-follow trace
  joined `$EC05 → $2CCA → $2CD1 → $4000` to a same-run bootstrap target.
- The scripted-input verifier accepted all 11 event/apply/controller-read
  joins. All 11 were System Card polls; `non_system_card_poll_reads=0`.
- The transition receipt records `cd_irq_callbacks=0`,
  `game_main_ram_e009_dispatches=0`, `main_ram_loader_tii_transfers=0`, and no
  `$E209`/`$E11D` handoff. Its dynamic transition receipts are absent.
- The branch-successor trace SHA-256 is
  `5c00778c3e46e8ce5dc689384b85106ec015589e8b9612a4fe9a723c406d3f3d`; the
  decision trace SHA-256 is
  `bfd7b8017a8949127e6077a8100a94d7691f2ba2f62ede2e3efa4ec880d12237`; the
  return-follow trace SHA-256 is
  `f1623fda9b18ce6de6d7eebdb55ba8812e7765dc9dd9837901333c8336cc70c6`.

The verifier results demonstrate source-bound BIOS control-flow and BIOS input
consumption only. They do not establish that the scripted controls caused a
game transition.

## Evidence location

The private capture remains on TRV2 under
`/home/trv2/firestaff-theron-evidence/capture/theron-t900-consumer-trace-20261202/run7/`.
Its capture ID is `6c3471029c5d473084ea457dad96c6c2`. Game media, BIOS files,
and trace logs remain outside Git.

## Next step

Continue disassembly-led investigation of the BIOS status/command exchange and
the input sequence required to reach a game-owned poll. Keep the authentic
media, input-consumption, source-join, and `$E209`/`$E11D` gates. Do not treat
BIOS-only input receipts as gameplay evidence.
