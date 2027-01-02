# CSB Modern wide composition

The standalone SDL compositor accepts a full drawable-sized RGBA8 OpenGL
world texture and overlays the three F31 HUD strips from the original indexed
320x200 page. It queues SDL draws and leaves presentation to its caller.
The caller owns the producer, GL context and SDL renderer. Flush SDL before
producer GL work and reset the compositor before destroying the producer
texture or renderer. A failed compose invalidates deferred capture; clear the
renderer before using the existing fallback.

The layout accepts drawable sizes up to 16384 per axis and aspect ratios from
8:5 through 32:9. The renderer must use the full output with logical scaling,
custom viewport, clipping and render targets disabled. The world projection
must match that full drawable extent. It is the original camera of the
224x136 view, placed so that this view fills its opening in the HUD at the
HUD's scale (height/200); the world continues outside the opening on all
sides. `csb_v22_wide_frame_build` builds it. Pointer routing uses the same HUD
layout and world projection. The 320×200 HUD stays in one piece in the middle
of the output and the world continues on both sides. Window-coordinate routing assumes the window
and drawable cover the same surface, with no letterboxing or additional
transform. Other input transforms need explicit conversion to drawable pixels.

Capture is lazy. The producer callback supplies top-left RGBA rows at the
requested layout dimensions, and the compositor overlays the saved HUD.
The callback and its context must remain valid until the next compose or
reset. The live Modern presenter uses this compositor on supported drawable
aspects and falls back when a frame cannot be composed.

The focused SDL/OpenGL test compares the rendered output against the CPU HUD
compositor and a synthetic world at fractional scale, 32:9 and 4K. It also
checks deferred capture and texture ownership. It does not establish visual
parity with an original game scene or physical-display performance.

The live presenter defaults to native scene resolution with asynchronous
GPU-timed scaling when timer queries are available. It selects among
100, 85, 70 and 55 percent using the existing hysteresis. Without a timer
the default is 70 percent. Set FIRESTAFF_CSB_WIDE_PERCENT to a fixed
percentage from 50 through 100 to override scaling, or set
FIRESTAFF_CSB_WIDE_DYNAMIC_SCALE=0 to use the fixed 70 percent default.
The GPU measurement excludes SDL composition.

## Steps and turns

A step to the next square and a quarter turn show as a glide of 180 ms. The
game has moved at once, as in the original. Only the camera is late, so the
rules, the clicks and the replays do not change. `csb_v22_glide.h` holds the
timing and the camera, and `m11_csb_v22_wide.c` the game as seen from the square
that the party left.

- The first part is drawn from the old square and the last part from the new
  one. Both cameras stand in the same place where one takes over from the other.
  A side step and a turn change in the middle, a step ahead after 58 percent and
  a step back after 42. There the corner of a passage beside the party has just
  left a 16:9 picture.
- The eye is 71/58 of a square behind the party. In a turn it would swing
  through the rock beside the party, so it moves into the party's square and
  out again.
- `find_around` in `csb_v22_wide_scene.c` adds the squares that only an eye on
  its way can see: plain floor, ceiling and walls. Still views do not get them.
- The torch goes with the party (`csb_v22_glide_carried`).
- No older frame is mixed in on the way. The temporal history smeared the stone
  and made its light weaker while the camera moved.

A door goes evenly from step to step in one tick of 166 ms
(`csb_v22_door_glide.h`). The mesh is built for one of the steps 1 to 3, and
`move_door_panels` pushes the panel the rest of the way, so its fittings follow.

Creatures and missiles (`csb_v22_creature_walk.h`) are drawn on the way from
where they stood on the map to where the game has them, 240 ms for a creature
and one tick for a missile. Their places are kept on the map, so a turning
party does not disturb them.

Stairs, pits, teleporters farther than one square, half turns and steps through a
false wall do not glide.
When two glides in a row have a frame of more than 70 ms, the next 20 steps
show still views. One late frame may come from another program. Scripted
runs have no clock and never glide. `FIRESTAFF_CSB_MODERN_GLIDE=0` turns it off.
Original has no such movement, and neither has the narrow 4:3 window.
