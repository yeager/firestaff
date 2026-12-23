# T447 open door frame source receipt

The public original PC34 route reaches tick 447 with the party at map 1
`(6,0,S)`. The door at `(6,1)` is open (`raw 0x98`, DoorThing `0x0014`).
Its source door presentation receipt has no panel blit, but three frame blits:

| Source graphic | Final-screen rectangle | Final owned pixels |
| --- | --- | ---: |
| G91 top | `(61,45)` 102×4 | 406 |
| G87 left | `(44,46)` 25×94 | 2,308 |
| G87 right, source mirrored | `(155,46)` 25×94 | 2,248 |

The union is **4,916 final owned source pixels**. The frame zones overlap,
so the union is smaller than the sum. The test changes only decoded source
graphic pixels in memory to two distinct nontransparent palette indices,
draws both completed frames, restores the graphics, and verifies that the
restored frame is byte-identical to the original. This measures source
contribution after foreground Thing composition, not the opaque asset area.

The T447 Modern Mummy/button/Scroll test fixture does not yet include these
frame blits. A full same-pose viewport comparison or live Modern admission
would therefore omit visible source geometry. The existing live gate remains
closed. The next bounded step is a source-authored frame binding with its
mirrored right side and depth/order evidence, followed by full viewport and
HUD comparison and warm-frame timing.
