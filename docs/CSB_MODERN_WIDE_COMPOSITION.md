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
must match that full drawable extent. Pointer routing uses the same HUD
layout and world projection. Window-coordinate routing assumes the window
and drawable cover the same surface, with no letterboxing or additional
transform. Other input transforms need explicit conversion to drawable pixels.

Capture is lazy. The producer callback supplies top-left RGBA rows at the
requested layout dimensions, and the compositor overlays the saved HUD.
The callback and its context must remain valid until the next compose or
reset. This standalone path is not enabled in the game loop.

The focused SDL/OpenGL test compares the rendered output against the CPU HUD
compositor and a synthetic world at fractional scale, 32:9 and 4K. It also
checks deferred capture and texture ownership. It does not establish visual
parity with an original game scene or physical-display performance.
