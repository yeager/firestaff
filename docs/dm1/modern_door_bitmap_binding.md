# Read-only PC34 door bitmap binding

`dm1_modern_door_bitmap_capture` copies a single source square's D1, D2, and
D3 front-door indexed GRAPHICS.DAT bitmaps, optional ordinary ornament bitmap,
and the selected 16-color dungeon RGB palette. Its source IDs come from
`Dm1ModernSourceDoor`, populated from DoorThing.Type and Map.DoorSet0/1.
The caller supplies the current map's F0173 local-to-global door ornament
table; absent or invalid translation rejects the entire capture. The snapshot
owns its bytes and survives asset-loader shutdown. Each capture is atomic and
bounded to 262144 pixels per bitmap.

The original-media oracle test loads the installed PC34 GRAPHICS.DAT and
compares every captured panel byte and map0's ornament 448 byte to the
decoder's original indexed slots. The map0 F0173 ordinal 1 maps to global 7,
as observed in the live PC34 game view at door square (1,2). It also checks
the active VGA palette and lifetime after loader shutdown.

With `FIRESTAFF_DM1_MODERN_DOOR_BITMAP_RECEIPT=1`, the live Modern host copies
the authenticated current-map F0173 table, captures each source door square,
logs panel/ornament IDs, palette level and a diagnostic indexed-pixel digest,
then releases the copied bitmap. Original PC34 map0 yielded:

```
door (1,2): raw 9c; panel 248,247,246; ornament ordinal 1 -> global 7,
            graphic 448; palette 0; digest b64c3b5f3dda6943
door (5,9): raw 94; panel 248,247,246; no ornament; palette 0
door (1,14): raw 9c; panel 251,250,249; no ornament; palette 0
```

The receipt is opt-in diagnostics only and does not change presentation.
At map0 party (1,3,N), the 640×400 presented screenshot with the receipt flag
matched the prior Modern CPU screenshot byte for byte after RGB decode. The
flag is off by default. The logged digest covers raw indexed bitmap pixels;
the palette level is logged separately.

## Fixture-only GPU panel study

`dm1_modern_door_bitmap_bind_panel_preview` converts one chosen D1/D2/D3
indexed panel to caller-owned RGBA using the captured source palette. It binds
the image to reserved material layer 15 for one explicit door cell. Only a
fixture sets `panelPreviewMaterialId`; the host leaves it zero. The GPU maps
the source image top row to the top of the door slab. The study skips the
generic geometric bolt overlays because the original bitmap already carries
them. It retains the frame and physical depth.

The hidden OpenGL fixture uses original map0 door (5,9), an ornament-free
Type0 panel: D1 graphic 248 (96×88), D2 247 (64×61), D3 246 (44×38).
All three render into 70,200 material-15 pixels at 448×272 and have distinct
HDR means. On the local hidden GL fixture, three uploads plus renders took
66.3 ms total; 16 warm D3 renders averaged 1.41 ms each. Diagnostic images
can be written under a caller-selected scratch
directory with `FIRESTAFF_DM1_DOOR_PANEL_PREVIEW_DIR`. The original indexed
pattern and vertical orientation are visible in the GPU panel. The physically
lit result is darker than the palette-mapped source art, so this is not a
classic appearance match. The current 64×64 material upload also downsamples
the source panel and prefilters the environment at each upload. This path is
not suitable for per-frame live binding. Ornament composition, palette
remapping at distance, F0111 flips and masks still need source parity before
the GPU closed-door gate can open.

This module does not compose ornaments onto panels, apply F0111 flips,
F0109 scaling, door masks, or two thing passes. It does not install source
art into Modern CPU/GPU rendering. Closed source doors therefore remain on
the existing CPU gate. ReDMCSB DUNVIEW.C F0111 and DUNGEON.C F0173/F0174
own those source decisions; `src/engine/m11_game_view.c` uses the same helpers
in `m11_dm1_door_panel_graphic` and `m11_dm1_door_ornament_info`.
