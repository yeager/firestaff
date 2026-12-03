# Theron JP skill display state probe (2026-12-03)

## Result

An authentic Japanese Akutuba F5 save state was loaded in an isolated,
instrumented Mednafen PCE Fast reference build. A scripted Select and
controller sequence opened Theron's information screen and briefly revealed
the four displayed ranks: Apprentice Fighter, Apprentice Ninja, Apprentice
Priest, and Apprentice Wizard. The screenshot confirms that this authentic
state can reach the skill display. It does not show the rank evaluator running
or connect displayed ranks to experience values.

The probe used five scripted controller events:

```text
select@60:1,left@100:60,up@200:60,down@280:20,i@340:180
```

All five events were recorded as applied and read by the controller observer.
The status-screen screenshot was captured during the transient skill display.
Repeated fixed-time screenshots show that this display is transient, so wall
clock timing alone is not a reliable trigger for the next capture.

## Trace result and limits

Capture ID: `833808dd66664cc4b21f2f48c9906031`.

The skill-rank sidecar contains only its header and no complete candidate
windows at JP `$66A7` or US `$6EBA`. Thus the current entry-PC hook missed the
execution associated with the visible skill screen. This is not evidence that
the static candidate is unused. The state-only run has no cold System Card
handoff and its loaded code was not joined to an exact same-run Track 02 source
occurrence. No runtime formula, XP-to-rank mapping, or native parity claim is
made.

The next trace should cover the transient skill-screen action with bounded
instruction sampling and retain MPRs, event order, and the frame of the
screen transition. It must identify the actual rank-producing execution and
join the displayed result to the corresponding helper returns and authentic
experience fields before Firestaff derives levels from XP.

## Retained evidence

The raw state and diagnostic traces remain outside the repository on TRV2 and
the external evidence disk. The screenshot and input trace are retained at:

```text
/Volumes/Extern-disk/.codex-scratch/theron-skill-rank-ui-probe-20261203/status11-screen.png
/Volumes/Extern-disk/.codex-scratch/theron-skill-rank-ui-probe-20261203/run11.input
```

Screenshot SHA-256:
`93262d0b6a0f7c2227abcc231a7511a78d1a143d4b30a5b55b65ac51fcb5849a`.

Input trace SHA-256:
`6eca50c19819c721f6f0b7f2c00351fed1c762af827352f8fc96d9d3b34c2e52`.

See the [rank trace tool contract](theron-skill-rank-runtime-trace-tool-20261201.md),
[static evaluator candidates](theron-skill-level-evaluator-static-candidates-20261201.md),
and [Theron capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
