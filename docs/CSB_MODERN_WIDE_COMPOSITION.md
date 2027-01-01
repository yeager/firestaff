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
