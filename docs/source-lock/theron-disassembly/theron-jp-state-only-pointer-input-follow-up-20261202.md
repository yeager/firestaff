# Theron JP state-only pointer and input follow-up — 2026-12-02

## Scope

This note records three repeated mouse-input replays and one Button I replay
from an emulator-generated save state against the authentic Japanese Rev. 1
Track 02 BIN. They are state-only observations. The state has no accepted cold
load provenance, and these runs do not establish native Firestaff behavior.

## Mouse replays

Three bounded PCE Fast replays used relative mouse deltas of `+2`, `0`, and
`-2`, followed by a left-button event. The capture wrapper accepted each as a
save-state reference trace. Each input script applied 31 updates, ending with
`buttons=01`; mouse-device reads were recorded at guest `$44C1` polls. The
pointer sidecars reached their 20,000-event cap, so their later events are
truncated.

All three runs produced the same four watched pointer-RAM writes:

| Guest PC | Write |
| --- | --- |
| `$CCD8` | `$2905 = $50` |
| `$CCDD` | `$28FD = $3C` |
| `$CCE2` | `$2901 = $78` |
| `$D39D` | `$2905 = $00` |

The pointer sidecar SHA-256 was identical across all three runs:
`4a357593028188c9f89fc60da93a99804d68409490c35493de125a8a86cff9c9`.
The device-script records differed, but the retained `$D1BE/$D1DD` guest-read
value streams had identical fingerprints across the mouse replays and Button
I replay. A party-RAM writer trace differed in one comparison, with 26 fewer
writes at offset `0031` across PCs `$506A` and `$5079`; the trace does not
assign that offset a meaning or establish a cause for the difference.

These observations show that the scripts reached mouse-device reads while the
same watched pointer writes occurred. They do not correlate host deltas with
guest pointer coordinates, identify a click target, or prove a menu/game
action.

## Button I replay and next trace boundary

A separate state-only replay held Button I at frame 61. The input trace records
`raw=0001` and `scripted_mask=0001` at guest `$44D2`; the corresponding `$44C1`
read is also present. Its pointer sidecar also reaches the 20,000-event cap.
The watched pointer-register trace has no rows in
`$D515-$D5A6`, including none at `$D515`, `$D530`, or `$D588`. Thus this replay
does not exercise the previously identified `$D588` path.

At `$D1E0`, the observed `BEQ` targets `$D220`; the next trace should cover
`$D220-$D25F`. The observed `$D1BE` and `$D1DD` PCs repeatedly read logical
`$2928` and `$2923`; identical read streams across different scripted inputs
do not establish that the scripts affected those values. This is a bounded
instrumentation target, not an interpretation of the branch or its data. The
observed state at `$D1BE-$D1E0` has `A=00`, `X=01`, and `Y=00`; no field
semantics are assigned.

## Follow-up — bounded `$D220` state-only capture

Three later one-second loops retained `$D220` register observations without
the pointer-sidecar cap marker. They all stopped during the initial neutral
mouse samples before scripted movement or button input, and provide no cold
source provenance or watched pointer-RAM writes. See the [follow-up capture
report](theron-jp-state-only-d220-pointer-capture-20261202.md). This covers the
instrumentation boundary only and leaves mouse/game semantics unresolved.

## Limits and next step

The state remains rejected by the Firestaff save inspector. No cold CD/RAM
source receipt, loaded-code occurrence, active-map/pose join, VDC-I/O trace,
or paired in-game frame accompanies these runs. Extend the reference trace to
`$D220-$D25F`, repeat the controlled inputs, and require source-byte and
instruction-context joins before assigning meaning. Keep mouse hit testing,
gameplay, rendering, and native parity marked open.
