# Modern DM1 ultrawide presentation

The optional 32:9 Modern presentation retains the original central viewport,
HUD and input mapping. Separate world-only bands are drawn on either side.
A source-map ray walk rejects bands that could contain a Thing, projectile,
door or special terrain. Rejected views retain the fitted central canvas.

The lateral image uses an integer scale chosen from the drawable height,
bounded to 4×. Its maximum size is 2848 × 800. The independent OpenGL adapter
renders and presents the bands when the Modern GPU backend is available.
It does not share the central viewport's temporal history. The CPU reference
renders the same world-only scene if the GPU is unavailable or fails. The
CPU scratch allocation is bounded to approximately 83 MiB, plus an RGBA
image of approximately 9 MiB. GPU driver allocations are additional.

The image and its SDL upload are reused while the scene, camera, exposure
and scale remain unchanged. The source visibility gate is still checked
against the current map on every submission. The 4× cap limits memory and
work on large displays. At 2160 drawable lines the bands are still scaled
up for presentation. CPU fallback can be expensive during camera movement.
The bands do not contain source sprites, doors or interactive objects.

## Maximum canvas verification

With the PC 3.4 archive and an OpenGL-capable test build, set
`FIRESTAFF_PROGRESSIVE_TEST_GPU=1` and
`FIRESTAFF_PROGRESSIVE_TEST_4K=1` when running the Modern progressive
original-media test. The additional case exercises the 2688 × 1632 viewport
and 3840 × 2400 canvas used before fitting to a 4K drawable. It verifies GPU
presentation and source admission. It does not measure sustained frame rate
or the final physical display scaling.
