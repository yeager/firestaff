# Same-frame static ownership feed at two PC34 entrance poses

An opt-in `FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP=1` fixture now records the
Classic PC34 viewport's wall, floor, and ceiling ownership while drawing the
authenticated entrance poses, map 0 `(1,3,S)` and `(1,3,W)`. F0098 seeds the 224×136 page
with the current ceiling and floor bands. F0128/F0104 front and side wall
blits overwrite wall-owned pixels in their actual draw order. The feed uses
the mounted decoded graphics and the existing source receipts. It does not
mutate graphics or redraw the scene. ReDMCSB `DUNVIEW.C` F0098:2962–3000 and
F0128:7831–7840,8318–8561 establish the source order.

The focused original-PC34 probe compares this feed with the independent
graphic-differential final masks at all 30,464 native pixels in each pose:
**zero ownership mismatches in both**. Bootstrap `(1,3,S)` has 16,311 wall,
9,970 floor, and 4,183 ceiling pixels; turned `(1,3,W)` has 24,864 wall,
3,584 floor, and 2,016 ceiling pixels. Modern CPU and hidden GL readback
consume the feed after geometric rendering with zero projected normal mismatches.
Geometric depth, color, velocity, and object material IDs are retained. The
T447 source-art fixture still passes its exact door-frame, button, Scroll,
and Mummy object masks, with the established 24 CPU/GL static wall-normal
edge differences before source projection.

In local 50-frame warm runs, the bootstrap source draw averaged 0.328 ms
without the feed and 0.351 ms with it; the turned pose measured
0.350–0.371 ms without and 0.386 ms with the feed. These are indicative CPU measurements,
not a frame-time budget. The earlier CPU/GPU renderer readback comparison at
the entrance stayed finite. GPU-native post presentation is disabled when
this fixture consumes the feed, because that post path reads its internal GPU
normals rather than the corrected host frame. The regular CPU post path
consumes the corrected normals for either renderer backend.

The full 640×400 composition check found zero changes outside the Modern
448×272 viewport, including the source HUD, in both poses. This fixture
still does not change static RGB: at T447 the measured static error remains
73.931/255. The feed is restricted to the entrance because
other poses can have object and ornament overdraw, source pits, stairs, and
multiple wall zones. Extending it requires tagging every final owner in the
Classic scheduler before exposing it as a general Modern material input.
