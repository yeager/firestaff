# PC34 view-square layer handoff trial

## Source contract

ReDMCSB `DUNGEON.C` F0151 produces the negative-X wall at `(-1,16)` beside map-0 corridor `(0,16)`. `DUNVIEW.C` F0128 traverses view squares in painter order. At party `(1,16,W)`, the boundary is D2C, with GRAPHICS.DAT wall-set-0 graphic 102 placed in C709 at source viewport `(59,19)` size 106×74. The item in `(0,16)` draws later via F0115 and remains visible over that wall. At `(1,17,W)`, the boundary is D2R (graphic 100, C711, x149–223), followed by D1R item and D1C wall (graphic 97, C712, x32–191). At `(2,17,W)`, it is D3R (graphic 105, C706, x134–216), followed by D2R item and D2C wall (graphic 102, C709, x59–164). Source bitmap rectangles have fixed viewport positions rather than one consistent 3D plane depth.

A future read-only handoff would need a per-frame record containing map/square ownership, view-square ordinal, graphic ID, source indexed bitmap and active palette, transparent index, destination rectangle, and draw order. It must copy or retain pixels for the frame's lifetime before the source bitmap or palette changes. The Modern renderer could use that record as a clipped material layer, writing depth/material/normal/velocity consistently and preserving F0115 item order. The source graphics are shaded view art, so they cannot be treated as physically neutral PBR albedo without a reviewed material conversion. A flat post-render overlay would also break Modern lighting and depth at the seam.

## Bounded pixel-layer prototype

`tests/diagnostics/dm1_modern_source_square_clip_probe.py` applies the authenticated C709/C711/C706/C712 rectangles and F0115 item rectangles to paired 640×400 original-media source and attempted Modern frames, using final source pixels only as a stand-in for an in-memory bitmap handoff. It writes no image or game state. All covered pixels become source-exact, and the HUD remains unchanged, but pixels immediately outside the clip still disagree with the source:

| Party pose | Covered pixels | Outside-seam RGB MAE |
| --- | ---: | ---: |
| `(1,16,W)` D2C plus item | 31,376 | 26.231/255 |
| `(1,17,W)` D2R, D1C, item | 80,640 | 71.075/255 |
| `(2,17,W)` D3R, D2C, item | 41,640 | 58.671/255 |

The paired frames use the authenticated original PC34 data in the host's offscreen presenter. No independent DOSBox screenshot was captured for these three poses, and the prototype reads final frame pixels rather than owning GRAPHICS.DAT bitmap buffers. These limits prevent production admission. The current one-pose CPU Modern gate and adjacent classic fallbacks remain unchanged. A useful next proof is a frame-local F0128 wall-bitmap/palette receipt with exact overwrite order and a coherent reviewed material across the clip boundary.
