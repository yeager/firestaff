# Test-only source silhouette projection

The original-PC34 graphic-differential probe supplies final ownership masks
for wall G93–G107, floor G78, and ceiling G79. A test-only image-space pass
uses those masks to classify Modern static normals while retaining the
rendered geometric depth, material IDs, colors, velocity, and source Thing
owners. ReDMCSB `DUNVIEW.C` F0098/F0128 supplies the source draw order;
F0128's D1C branch blits a fixed wall-set bitmap at lines 7831–7840.

| Original PC34 pose | Source static pixels classified at 2× | Depth changes | Object ID changes | CPU pass time |
| --- | ---: | ---: | ---: | ---: |
| Entrance map 0 `(1,3,W)` | 121,856 | 0 | 0 | 0.132 ms |
| T447 map 1 `(6,0,S)` | 94,388 | 0 | 0 | 0.235 ms |

The T447 source mask still leaves seven native pixels owned by G526/G527;
the pass does not invent a static owner for them. The existing original-PC34
isolated Modern object checks remain exact: 19,664 door-frame, 240 button,
16 surviving Scroll, and 7,520 Mummy doubled pixels with zero object-mask
changes. The hidden-GL comparison still reports 24 static wall-normal edge
differences at the full-grid T447 pose, and GPU readback remains finite.

These are single-run local measurements of the projection loop alone. The
normal match is by construction from the source masks. Colors are unchanged,
so the previously measured T447 static RGB error remains 73.931/255 and the
image does not yet gain source-visible art parity. The differential probe
mutates decoded graphics and redraws multiple frames per asset; it is valid
for an original-media test, not a live input. A live implementation needs a
bounded source ownership feed in the Classic draw scheduler and a GPU pass
that consumes it without replacing the geometric depth used by occlusion.
Only then can the scene be judged on two-pose color, depth, object, and frame
time evidence. This trial leaves the runtime renderer unchanged.
