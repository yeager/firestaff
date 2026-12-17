# Theron host scan frame

The frame driver advances the existing VDC display clock from a between-frame
boundary. Its callback runs before each line, after line start, after VBlank
status sampling and commitment, before line end, and when SAT completion
asserts an interrupt. The caller can service status reads between sampling and
commitment. The live VCE control byte is read at each line end.
Changing it at the wrap can skip counter zero and extend the frame.
The driver stops after 524 lines if repeated changes prevent a wrap.

The caller supplies CPU work, DMA cycles and interrupt delivery at the
appropriate boundaries. The driver establishes no CPU cycle budget or host
frame rate. A callback failure leaves partial clock and device progress.
Callbacks must not advance the scan clock independently.

The focused test covers 262- and 263-line frames, a delayed wrap, SAT completion, an
acknowledgment between VBlank sampling and commitment, and interrupted
execution. Authentic scan timing is verified separately by the existing
captured VDC trace tests.

The optional host scanout adapter samples live VDC/VCE state at each active
line before forwarding the line-start event. The caller supplies the live
background Y counter and updates device state at the appropriate boundaries.
Geometry must remain stable during the frame. The adapter publishes a
completed scanout to the native viewport, preserving the previous viewport
on failure. Staging storage must be separate from the viewport. The caller
still owns source execution, IRQ timing and cold-scene pose binding.

The host scanout reference test uses the same pinned private US frame 2951
capture as `theron_v1_scanout_reference` and verifies the indexed viewport's
pixels. Set `FIRESTAFF_THERON_US_SCANOUT_2951_PREFIX` and
`FIRESTAFF_THERON_US_SCANOUT_2951_SURFACE` to the private capture paths.

`theron_v1_host_cold_scanout_frame` connects a pending JP or US cold draw to
live scanout. It checks the device, viewport, presentation and world pose
throughout the callbacks. On successful publication it binds the viewport to
the pose and consumes the pending draw. On failure it leaves the draw pending
and the viewport unchanged by the helper. Device and clock progress still
require caller recovery. Source draw and CPU scheduling remain caller-owned.

The M11 cold scanout bridge binds the active game view, Theron profile,
viewport and world pose to the host scanout adapter. It checks these
bindings during callbacks and rejects publication while paused or when
the viewport does not match. Source execution and clock scheduling remain
owned by the caller.
