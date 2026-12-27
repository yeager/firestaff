# PC34 D1 partial door: authenticated pose versus optional GL fixture

Original PC34 at map0 party `(6,9,W)`, tick 288, has door `(5,9)` raw
square `0x93`, vertical travel state 3. The captured DOSBox-X D1 panel
matches original G248/C696/F0635 on all 3,339 opaque source pixels. The
same-state Firestaff classic viewport matches DOSBox-X at all 30,464
pixels. These original-media and emulator receipts are recorded in
`modern_door_bitmap_binding.md`.

At twice the source viewport size (448×272), the opaque source panel spans
`x=128..319, y=30..163`. The hidden GL fixture now accepts
`FIRESTAFF_DM1_DOOR_EMULATOR_POSE=1` to render from the same party cell and
facing. Before the fixture-only C696 geometry adjustment, material 15
spanned `x=89..358, y=12..227`; afterward it spans the exact source
rectangle. The source rectangle is also asserted by the focused fixture.
Only `panelPreviewMaterialId` uses this geometry; the live host does not
bind that field, so the default door path and gameplay are unchanged.

The box-filtered panel RGB is separately gated by
`FIRESTAFF_DM1_DOOR_PANEL_BOX_PREVIEW=1`. Its 64×64 upload averages source
RGBA with premultiplied alpha, while retaining nearest source alpha for
the door's silhouette. At source pixel centers, opaque G248 RGB error
falls from 21.46 to 15.10/255 MAE (95th percentile 73.00 to 43.82).
The rendered 448×272 state-3 frame changes by 1.44/255 RGB MAE overall;
the original panel mask counts stay 36,723 closed and 30,615 state-3
samples in the pre-calibration camera. Ten warm hidden-GL runs showed
median D3 render time 1.497 ms before and 1.498 ms with the opt-in upload.
The filter is a fixture study and does not change the default texture
upload or shader.

Matching the rectangle alone was insufficient: the first same-pose GL
material mask covered 13,698 pixels against 13,356 pixels in the 2× source
opaque mask, with intersection over union 0.8121. Reversing the west-side
panel UV raised IoU to 0.8719. A fixture-only 96×88 nearest source panel
texture then produced **13,356/13,356 exact mask pixels**, IoU 1.0, with
no false positives or negatives. The focused original-media fixture now
asserts this exact 448×272 mask when the comparison box filter is off.

This verifies the D1 state-3 panel silhouette at one cell and facing. The
sparse fixture scene, PBR lighting, stone surround, source draw order, and
other depths/orientations are not proven against the emulator. The panel
path is activated only by `panelPreviewMaterialId`, which the live host
does not bind. The live GPU closed-door gate remains closed. No private
frame or source media is committed.
