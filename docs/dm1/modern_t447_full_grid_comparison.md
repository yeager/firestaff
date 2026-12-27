# T447 full-grid Modern comparison

The original PC34 public-input route reaches T447 at map 1 `(6,0,S)`. The
test builds the 32×32 Modern grid from that authenticated map's raw square
types using the same wall, corridor, pit, stair, open-door, and inactive
teleporter classification as the optional host. It binds the test-only
source G91/G87 open frame, G315 button, G500 Scroll, and projected G613
Mummy. No host eligibility or presentation path changes.

At 448×272, the final source indexed viewport converted through its
presentation palette differs from the tone-mapped Modern CPU viewport by
RGB MAE **59.286/255**. Within the four source-owned object masks, MAE is
**8.895/255**. Outside those masks, static scenery MAE is **73.931/255**.
All 27,440 doubled object/frame pixels retain their material IDs when the
real map grid is substituted: frame 19,664, Mummy 7,520, button 240, Scroll
16. The hidden GL render has the same four masks with zero CPU material-ID
mismatches, zero nonfinite HDR samples, and CPU/GPU linear HDR MAE 0.0023.
Using the same ACES-like tone mapper, CPU/GPU viewport RGB MAE is
1.629/255.

For a 640×400 test-only composite that copies the original HUD bytes and
replaces only the 448×272 viewport, full-frame RGB MAE is 28.220/255 and
the copied HUD has zero changed pixels. The copied HUD result checks the
compositing boundary only; this is **not** a live host presentation receipt.
The source static wall/floor/ceiling artwork and Modern PBR materials have
different projection and shading contracts. This test cannot attribute the
73.931 static MAE separately to geometry versus material RGB without a
source wall-ownership mask, so it does not justify an exact-pose host
override. The broad source Thing guard and live GPU door gate remain closed.

Twenty warm test-only frames averaged 12.168 ms for the isolated CPU scene
and 0.647 ms for hidden GL render plus HDR/depth/material readback of the
full grid. These exclude simulation, postprocess, HUD composition, window
presentation, and exposure adaptation.
