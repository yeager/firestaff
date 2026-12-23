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

The original T447 Modern Mummy/button/Scroll test fixture omitted these
frame blits. The source-owned frame binding below addresses their mask and
depth placement in a test-only scene.

## Test-only Modern frame placement

The follow-up fixture copies G91/G87 through the authenticated D1 source
blit rectangles, flips the right G87 frame, and binds three caller-owned
sprite textures at the inverse PC34 viewport projection. Its depth places
the source button in front of the frame. The Modern CPU and hidden OpenGL
fixtures each produce exactly 19,664 doubled frame material pixels (4,916×4)
with zero mask mismatches against the final source differential. Mummy
(7,520), button (240), and surviving Scroll (16) masks remain unchanged;
reversing primitive submission order changes zero material pixels.

At 448×272, the test-only twenty-frame CPU scene average was 12.205 ms;
the hidden GL render plus HDR/depth/material readback average was 0.777 ms
on the local offscreen driver. These numbers exclude game simulation, HUD
composition and window presentation. They establish mask/depth placement,
not full indexed source RGB or wall geometry parity. The live gate remains
closed pending a full same-pose viewport and HUD comparison.
