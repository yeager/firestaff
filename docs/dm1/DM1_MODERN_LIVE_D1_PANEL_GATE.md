# Optional original PC34 D1 vertical panel binding

`FIRESTAFF_DM1_MODERN_GPU_D1_PANEL=1` admits one live Modern GPU door
view only when `FIRESTAFF_DM1_MODERN_3D=1` and
`FIRESTAFF_DM1_MODERN_GPU=1` are also set. The admitted state is original
PC34 map0 party `(6,9,W)`, source door `(5,9)` raw square `0x93`, vertical
travel state 3, at D1. Other partial and closed doors retain their existing
classic or CPU presentation. The default is unchanged.

The host copies G248/G247/G246 and the LIGHT0 palette through
`dm1_modern_door_bitmap_capture`, verifies source door metadata and the
decoded-image-plus-palette digest `6410821d1c927f54`, and converts G248 to
caller-owned RGBA. Source transparent index 10 becomes alpha zero. The
GL backend refreshes its native 96×88 panel texture independently of the
material/HDRI cache; unchanged RGBA is reused, changed RGBA uploads before
render. The snapshot and RGBA are freed after synchronous rendering. Any
capture, digest, bind, or GPU failure returns to classic presentation for
this partial state. No gameplay or source state is modified. The digest is
an integrity check for this one original-media study, not an art approval.

The authenticated DOSBox-X tick-288 D1 state-3 panel has 3,339 opaque
source pixels. Firestaff classic matched the same DOSBox viewport at all
30,464 pixels in the prior original-media receipt. The hidden GL fixture
at the same party cell/facing reproduces the doubled C696 panel mask at
13,356/13,356 pixels with no false positives or negatives. The GPU's
physically lit panel differs from the original palette: RGB MAE is
39.41/255 over those panel pixels, and the sparse fixture's full viewport
MAE is 62.12/255. These comparisons use the locally captured original
frame and source panel; neither is committed. A live full-frame Modern GPU
versus DOSBox capture is still needed before the door gate can expand or
become a default. In particular, neighboring stone and HUD parity at this
pose are not established by the sparse fixture.

The focused original-media bitmap and hidden GL tests assert admission,
tamper rejection, source alpha mask, same-pose UV projection, and a
same-revision texture refresh. The hidden offscreen fixture measured
2.579 ms per warm 448×272 D1 render plus HDR/depth/normal/material
readback over 16 frames. This timing excludes host HUD composition and
actual route input.
