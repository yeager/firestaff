# Theron JP boot-exchange input replay (2026-12-01)

## Scope and inputs

This reference-only replay checked whether a larger guest-input trace and the
source-scoped `boot-exchange` observer could retain a complete cold-start
sequence on authentic Japanese media. It used the authentic JP Rev. 1 CUE and
the original headered System Card 3.0 image. No save state was loaded. The
isolated TRV2 reference core predated the latest local instrumentation edits;
those edits are not part of this capture.

The run scheduled all 22 controller events. The System Card decision sidecar
reached its 2,048-row cap, so the wrapper rejected the capture package. The
input sidecar contains 1,055,362 guest-read rows through frame 4,767, below its
8,388,608-row limit. The event sidecar records all 22 scheduled events.

## Result and boundary

The replay verifier still rejects the controller-consumption chain: event
frame 2,880 has no controller-port read exposing its scripted mask before the
next event frame. Therefore, observing every scheduled event does not prove
that the guest consumed every mask. The capture did not establish the
`$E11D` BIOS carry-branch handoff, a game-owned poll, or gameplay. The header-
only skill-rank sidecar contains no candidate window. This is diagnostic
negative evidence only.

The run identifies two separate capture-tool issues to address before another
long replay: the decision trace cap prevents wrapper acceptance, and the
event at frame 2,880 is not joined to an exposing controller-port read. The
instrumentation cap was subsequently raised in the working tree, and the
PCE Fast indirect-jump follow hook was rewritten around source anchors after
a clean Mednafen 1.32.1 build exposed the old line-number patch landing in the
wrong function. Those working-tree changes have not yet passed a clean build
and are not claimed as verified here.

## Retained evidence

The raw capture and build outputs remain in the task-specific external TRV2
scratch directory; game media, firmware, screenshots, traces, and emulator
binaries are not committed. Capture ID: `586a3c1540a74941ad4a537fd26b61bf`.
The wrapper's rejection and the separate input-consumption verifier result
are both retained. Do not interpret the 22/22 event count as 22/22 guest
consumptions.

Next, rebuild the reference core from the official clean Mednafen 1.32.1
source, verify the source-anchored hooks, and use a bounded replay with
multi-frame Button I holds. Require the complete controller-read join and
`$E11D` handoff before attempting rank, active-map, or gameplay analysis. See
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md),
[System Card exchange analysis](theron-jp-syscard-command-exchange-analysis-20261201.md),
and [Theron TODO](../../../TODO-theron.md).
