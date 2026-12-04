# JP state-only CDDA command probe — run 17 — 2026-12-04

## Capture basis

Run 17 autoloaded the previously documented first-person Akutuba Mednafen
state, created from authentic JP media. Its SHA-256 is
`fd72f3410d9a8a922156c0e323d72912b80077f811027fdbd9001df90a30b6c6`. The
normal Firestaff state inspector rejects this empty-preview state; capture
receipt validation only confirms that Mednafen loaded the exact file. This is
state-only diagnostic evidence and bypasses cold boot and loader provenance.

The bounded 45-second replay scheduled
`up@30:30,right@90:30,down@150:30,left@210:30,i@270:30,ii@330:30,run@390:30`.
The consumption verifier passed all seven events: each was applied, followed
by a controller read and a scripted-mask read. All seven event reads were
outside the System Card poll path; the receipt reports zero System Card polls
and seven observed game/non-System-Card polls. The input trace recorded 1,338
transactions below its 262,144 limit.

## CDDA and execution result

The instrumented Mednafen binary contained the
`FIRESTAFF_THERON_CDDA_COMMAND_TRACE` observer. The transition receipt records
`cdda_commands=0`, `cd_irq_callbacks=0`, no raw-sector spans, and
`transition=missing`. These seven controls did not expose a CDDA command. The
state-only capture did not attempt a cold game handoff. This bounded negative
result does not establish that the game never issues CDDA commands, nor does
it identify a track-to-scene mapping. Main-RAM consumer tracing recorded
5,063 reads but was truncated, so its counts are not global absence claims.
The replay is not evidence of native Firestaff input, rendered gameplay, or
complete Theron parity.

## Archived evidence and next step

The selected input, consumption, transition, stdout, and trace files are
archived on TRV2 at
`/home/trv2/.cache/firestaff-theron-cdda-state-20261204/verified-jp-state-only-cdda-probe-run17.tar.gz`.
The archive passed `gzip -t`; SHA-256:
`deff93bae8ef428d4a01bd1813ce3907b7237652afb2a549d57b066d4c9b5008`.
The input-consumption verifier reported `PASS`; the capture wrapper explicitly
limits that result to state-only traces and makes no cold-start or CD-handoff
claim.

To implement additional Theron music, first capture an authentic gameplay
transition that actually issues a CDDA command and bind its command range to
the matching CUE track. Do not infer track selection from this silent replay
or from the fact that the authentic CUE contains 17 audio tracks.
