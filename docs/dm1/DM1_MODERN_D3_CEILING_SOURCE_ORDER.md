# PC34 D3 partial door and ceiling order

ReDMCSB `Toolchains/Common/Source/DUNVIEW.C` F0118's D3C door-front
case (lines 6721–6746) draws rear Things, the D3 frame, and the button,
then calls F0111 for the D3 panel. F0111's PC34 branch (lines 4333–4335)
calls F0791 on the temporary indexed panel into the viewport with palette
index 10 transparent. C696/F0635 places D3 partial panel pixels beginning
at source viewport row 29. This is a 2D viewport blit, without a 3D depth
test. Later view-square drawing could still cover pixels in a particular
scene, so source order alone does not authenticate a final D3 screenshot.

The optional Modern GL fixture projects D3 source pixels above 448×272
row 75, but its physical ceiling at world height 0.5 occluded them in its
first pass. All eight D3 vertical/split states lost pixels only above that
row. A fixture-only second panel draw with `GL_ALWAYS` now reproduces the
C696 source masks exactly and writes the panel's own depth. It affects
only source clipped opaque panel pixels. Later near-square source drawing
can cover that panel in a real view, while this sparse fixture has no such
square. The live GPU door gate remains closed pending an original
same-pose D3 partial frame and surrounding-wall visibility check.

A local DOSBox-X 2026.08.02 public-input retry used the existing Hall
route and original PC34 data. After the authenticated D1 partial setup, a
rapid single accepted backward move produced a D2 view. The D2C vertical
state-2 G247/C696 panel matched **1,032/1,032 opaque pixels** in its
224×136 viewport crop; the [read-only probe](../../scripts/probes/dm1_pc34_d2_emulator_pixels.py)
repeats the check from private inputs. The crop SHA-256 is
`c3f2f91653be7b6331b9b454ba1b55f382f0d3e9ba642080a6d0eba0ada63416`.
No D3 partial frame resulted from the tested retreat timing: a second tap
without a gap or with 100 ms yielded the same D2 state-2 image, while
130–200 ms gaps reached an open D3 doorway. That boundary may reflect
input repeat/cooldown and door ticks; the emulator's internal state was
not traced. The same D2 source probe rejects the open D3 crop at only
76/1,032 matching opaque pixels. This does not prove that a D3 partial
frame is unreachable.

The emulator executable, generated screenshots, decoded source panels,
and route logs remain under ignored `.codex-scratch` directories. No
private game media or frame is committed. This receipt does not authorize
a GL depth change or live GPU closed-door eligibility.
