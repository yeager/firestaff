# Theron JP T900 consumer trace: rejected cold capture — 2026-12-02

## Result

An isolated Mednafen 1.32.1 PCE Fast cold run used authentic Japanese Track 02
media and the scheduled 22-event boot-exchange input plan. The run lasted 300
seconds and reached frame 5,557. It is rejected as a gameplay/T900 evidence
package: the System Card decision trace hit its 8,192-row cap, the wrapper
wrote no accepted transition report, the BIOS `$E11D` handoff was absent, and
the input-consumption verifier did not observe the mask for the frame-2,880
event before the next event. This capture proves neither complete controller
consumption, game handoff, dungeon state, nor T900/item semantics.

## Authentic inputs and instrumentation

- JP Track 02 BIN MD5: `b7afb338ad31be1025b53f9aff12d73a`.
- Existing authentic JP ISO CUE used for this run: CUE SHA-256
  `0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77`;
  Track 02 ISO MD5 `62a39bbf43415c9739c41c2481080a49`.
- System Card MD5: `ff1a674273fe3540ccef576376407d1d`.
- The ISO projection contains 3,221 user-data sectors, matching the 2,048-byte
  payloads of raw BIN sectors beginning at raw sector 224. The raw BIN has
  3,445 sectors. The available CUE is MODE1/2048, so the wrapper's raw-Track-02
  branch-successor/return-follow route was not eligible; this run did not use
  those sidecars.
- The input plan emitted 22 scheduled events. The input trace recorded
  1,056,942 port reads, below its 8,388,608-row limit. Emission is not the
  same as guest consumption: the independent verifier rejected event frame
  2,880 because no port read exposed its mask before the next event.
- The PCE Fast main-RAM consumer trace recorded 61,677 rows overall; 40,189
  reads addressed logical `$2600-$27FF`. The target-write trace recorded
  29,091 writes in that logical range (physical `$1F0600-$1F07FF` with MPR1
  `$F8`). These accesses show that game code observes and modifies this
  region during the run, but do not identify its data structure or establish
  that it contains the T900 object, a map item, or an inventory record.
- The decision trace ended at its 8,192-row cap. The bootstrap-follow sidecar
  also reached its configured 8,192-row cap. No accepted `.transition` report
  was produced, and no `$E11D`, CD IRQ callback, raw-sector span, or game-owned
  `$E009` dispatch was observed in the capture summary.

## Private evidence location

The full logs and media remain outside Git on TRV2 at
`/home/trv2/firestaff-theron-evidence/capture/theron-t900-consumer-trace-20261202/run3/`.
The instrumented build is isolated under
`/home/trv2/.cache/firestaff-t900-consumer-trace-20261202/`. No game media or
large trace logs were copied into the repository.

## Next evidence step

Keep native implementation gated. Narrow the decision/bootstrap instrumentation
to the BIOS return path and preserve the independent complete-input verifier.
A follow-up should run only if its bounded trace can avoid both row caps and
retain enough rows to check the `$E209`/`$E11D` branch sequence. Do not infer
T900 meaning from address proximity or RAM activity; obtain source-matched
reads/writes and a same-run visible gameplay checkpoint first.
