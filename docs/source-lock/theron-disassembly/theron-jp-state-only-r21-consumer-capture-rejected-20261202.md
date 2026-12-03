# PCE Fast state-only consumer capture r21 — rejected (2026-12-02)

## Capture scope

This PCE Fast reference run loaded an emulator-generated first-person state. The CUE path was JP-labelled, but the trace did not attest its media identity.
The run log reports that `TQJP.sbi` was unavailable. The top-level trace says
`variant=unknown` and `stage3_track02_record=unknown`; it therefore does not
attest an authentic cold media route. The emulator closed on SIGTERM and wrote
close-time hardware snapshots. This report treats the run as state-only
instrumentation evidence, not as a cold loader, accepted source capture,
gameplay-parity result, or native-runtime result.

## Checks that passed

- The A1A9 zero-page consumer verifier passed: 2,176 instruction rows and 17
  calls; the observed `$43AB` branches and `$07 → $279F → X` lookup path
  matched its scoped contract.
- The JP A1B7 BMT-write verifier passed: 340 writes across 17 complete
  20-byte transfers. All destination bytes were unchanged in this run; this
  records the helper's observed transfer result, not visual or map semantics.
- Scripted-input verification passed for `right@61` and `up@181`. Both events
  were applied and guest-read during 554 controller polls. Two polls occurred
  outside the System Card, including the game-side `$44C1` input path.

These are bounded state-replay observations. The checks do not source-bind
these instructions or input effects to a cold CD load, nor show a visible
movement result.

## Rejection evidence

The System Card decision verifier failed because its sidecar contained no
requested instruction-start rows. The trace package also contains no
`map_array_read`, map-reader instruction-context, or map-scratch-consumer
rows. The main-RAM consumer trace retained 3,405 reads before its per-offset
sample limit was reached; its SHA-256 is
`4ee4441a8ba7e9b80a1bc571012a7bcdfdd37cf86d27cbb1c66fc0677df69f1d`.
The authentic source CD-data, source-to-RAM loader-writer, and VDC-I/O trace
sidecars were absent.

Close-time files contained 65,536 VRAM bytes, 1,024 VCE bytes, a 204-byte VDC
state, and 512 SAT bytes. The VDC state marks `CloseGame-before-Cleanup` and
has `BXr=0`, `Byr=0`. There was no paired in-game screenshot or atomic VDC/VCE
frame receipt. These files cannot establish the source or meaning of graphics
bytes or a player-visible response.

The input trace SHA-256 is
`f3483536a263392c503b241c645c43815d1f8fd858433f16147f1333f97d8fbb`;
the A1A9 trace is
`bb33878e07b5a32d30da333cb3729aa76ce99b68eb24dc3b9619e088cf06697c`;
the A1B7 trace is
`19c7b6cf632228821a061c40555dc633123e5ae29bcd72b7d53ce20cf35303a8`.
The close-time VRAM, VCE, and VDC-state hashes are respectively
`c5024da6b655ce033e9c8505cdc718cfc9270b0a2f71a9d4b5bd57a4c7c3c514`,
`ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875`, and
`131ed20bbfc83d3ae2f2761023cdd5ff924f77d0006b1ce48d258f7a3ab7906c`.

## Remaining source and parity gates

This run does not establish a cold CD-to-RAM transfer, a complete System Card
game handoff, authenticated map-reader execution, active-map or party-pose
selection, a source-to-consumer code join, a VRAM/BAT update caused by input,
or a paired rendered frame. The trace did not attest media identity. Mednafen
logged an attempted `TQJP.sbi` open, but the local archive has no SBI and its
CUE does not reference one; whether an SBI is required for this route remains
unverified. The state autoload and unknown variant independently make this a
non-cold, unauthenticated route.

The next capture must start from a cold session with authenticated media
identity. Resolve the emulator SBI warning against the authentic CUE/archive
without fabricating subchannel data. Preserve the A1A9, A1B7, and guest-input
checks, but add CD data-port and loader-writer receipts, bounded map-reader
contexts, and VDC-I/O tied to an atomic frame and screenshot. Keep the existing
source, transition, completeness, and non-synthetic-data gates. Do not infer
tile or movement semantics from this state-only run.
