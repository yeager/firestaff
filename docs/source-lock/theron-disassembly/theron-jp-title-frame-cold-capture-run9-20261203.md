# Theron JP cold title/story frame capture (run 9, 2026-12-03)

## Capture scope

Run 9 used authentic Japanese Rev. 1 Track 02 and System Card media in a cold
PCE Fast reference session. The scheduled input timeline moved RUN to frame 480
and held it for 240 frames; Button I holds followed at frames 780 through
2700. An exact rendered-frame snapshot was requested at frame 2880. This is a
reference capture only; it does not add an emulator dependency to Firestaff's
native runtime.

## Frame 2880 observation

The snapshot receipt aligns rendered frame 2880 with input-script frame 2880
at shared event sequence 1,161,366. The surface is 512×242 pixels, with active
PCE display rectangle `0,4,256,232` and format tag `0004208208600210`. The
active display shows a Japanese story-card screen. This records displayed
pixels at that frame; it does not identify a game-owned scene or establish
gameplay.

| Artifact | SHA-256 |
|---|---|
| Frame PNG | `a80dde3db0b68989d4e4b9415c45f3b17313140abb35903ea92eb56e2a656582` |
| Frame receipt | `a7e007358895553864741a62013d3539ba53af612ccc80693c6d4bd5d87f819b` |
| Raw frame surface | `5abaa95e0f27551c9b6c06c487e6b8e45b09f5d7538fbf8e66f7c25b9c26fa22` |

The snapshot bundle is retained outside Git on the external disk. The frame
receipt and surface are the source artifacts; the PNG is a decoded view of the
recorded active display rectangle.

## Verification boundary

The full capture wrapper rejected the package. No BIOS `$E11D` handoff, CD IRQ,
game `$E009` dispatch, or accepted transition was recorded. The selected
`run-path` System Card I/O/RAM filter retained only 2 of the verifier's 30
required addresses, leaving 28 absent; the decision trace also reached its
configured row cap. Those filtered traces are not a wrapper-accepted handoff
capture. The captured frame therefore does not prove that the scheduled input
caused the visible screen, that the retail gameplay loop was entered, or that
the active map and party pose are known. Native gameplay and visual parity
remain unproven.

See the [exact-frame snapshot guide](../../theron/THERON_EXACT_FRAME_SNAPSHOT.md),
[run 6 frame-5400 report](theron-jp-pce-fast-frame5400-cold-capture-run6-20261203.md),
and [open Theron work](../../../TODO-theron.md).
