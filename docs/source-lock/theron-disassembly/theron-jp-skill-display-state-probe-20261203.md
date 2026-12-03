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

## Follow-up: same-run frame and instruction window (probe 17)

Probe 17 repeats the authentic state replay with a bounded 262,144-row
instruction window triggered at scripted frame 340 and an atomic PCE Fast
frame snapshot at rendered frame 350. Capture ID:
`f7347104f7754804b8649b4749118cba`. The frame receipt reports
`capture_boundary=after_VDC_RunFrame`, `rendered_frame=350`, and
`input_script_frame=350`. The retained cropped display image shows the same
four Apprentice skill labels. This ties the visible screen to the input and
CPU trace in one replay; it is still an emulator reference capture from a
save-state route.

The scripted-input verifier reports 5/5 events applied, 5/5 followed by
controller reads, and 5/5 reads with the scripted mask. Its five reads were
observed at non-System-Card poll sites, including PC `$44D2`; it does not
claim System Card polling or a cold handoff. The bounded instruction window
records execution at `$D4EC`, `$D515`, `$D52E`, `$D588`, and `$D534` during
frame 340. `$D588` was reached twice in the retained rows. The rank sidecar
still has only its header and zero complete windows at `$66A7`/`$6EBA`, so
the observed route cannot yet be labeled an XP-to-rank evaluator. In
particular, the A=`$06` store at `$D534` is recorded without assigning
meaning to `$C8` or interpreting that value as a rank.

More narrowly, the register-after-instruction rows show this route twice in
frame 340 (events 12,185–12,224 and 12,275–12,314). Each time `$D515` enters
with A=`$0E`, doubles it to X=`$1C`, reads the indexed pointer bytes `$F1/$78`
from `$77CE/$77CF`, and follows that pointer to observed values `$FF/$FE` at
`$D523/$D528`. The `$D52A CMP #$FE` therefore leaves the `$D52C BNE` untaken
in these two executions. The `$D588` helper is called with X=`$0C`; its
visible register sequence loads A=`$45` from `$2E7A`, reaches X=`$0A`, loads
A=`$87` at `$D598`, masks it to `$07`, observes Y=`$00` from `$2E1C`, and
returns A=`$06` at `$D5A6`. `$D534` then stores A=`$06` to `$C8` on both
passes. These are instruction/register trace observations; the window does
not include an independent data-read/write observer for those addresses, so
it does not authenticate the memory transaction stream or establish what
these values mean.

The frame-window observer ended at event sequence 273,550 / PC `$4624`;
the recorded `$D515` route occurs earlier at events 12,191 and 12,281.
Loaded code was not joined to an exact same-run Track 02 source occurrence.
The run therefore does not prove which of the repeated JP code copies was
active, rank calculation, experience-field linkage, cold boot, or native
Firestaff parity. Existing static JP listings and the seven identical
Track 02 copies remain source candidates only.

Evidence retained outside the repository on the external disk:

```text
/Volumes/Extern-disk/.codex-scratch/theron-skill-rank-frame-window-20261203/probe17/
```

Key SHA-256 values:

| Artifact | SHA-256 |
| --- | --- |
| `probe17.frame-window` | `a2f4fddb02528f8e03a4cfd4bf6be71c113177072482422214c70c2be162651e` |
| `probe17.trace.input` | `59baf46f34654bc609fadca3cd60ef0e0eb78ffd7d7f12d7fc4e438b92d93cca` |
| `probe17.trace.scripted-input-consumption` | `e7c7fbd26ad6e1a37e5ec727d8d469ea512335d827c41b731f13c1507f38d4a0` |
| `probe17.trace.skill-rank` | `6b9c15759880af5d4b67e4a1e39fc97a325d7e8298a4474e6ea9d253e7ec9967` |
| `probe17.trace.transition` | `5ed995de97f871acf74e017237899733b7f16f4b46e4f15c15b47471c941c045` |
| frame-350 receipt | `45cabb394799a64154b8314b9f3b3e5cf60940cee200d9bdd0eb5a36506113bd` |
| frame-350 surface | `2be8b7f8a2dc44b3984feebcc69b739ef9b0b9c93f0d48e4badffe4be1f533cf` |
| cropped frame-350 display | `b0559dcc164ec4e4405cd27da6641831a98cc6d87832fcefd5f7edd1e8943b69` |

Next evidence loop: add bounded data-read/write instrumentation for
`$2E7A`, `$2E1C`, `$D5A7..$D5C0`, and the `$77CE/$77CF` pointees; retain selector
and action context, text/tile fetches, and authentic XP bytes alongside the
frame snapshot. Source-bind the executing code before assigning game
semantics. The resulting instrumentation must distinguish observed CPU values
from independently recorded memory accesses and preserve the frame and input
receipts.
