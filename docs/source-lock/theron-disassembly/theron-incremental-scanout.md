# Incremental host scanout

Bind the host line clock to `theron_v1_incremental_scanout_event` with
a zero-initialized scanout object as context. Begin at physical frame
origin with the same live VCE control pointer used by the line clock.
The caller owns devices, viewport, staging memory and the forwarded
CPU/IRQ callback. Keep all of them alive throughout the frame.

The adapter follows the active-line selection and validation in
`theron_v1_host_scanout_frame`. It samples the live VDC, palette,
background X and caller-owned background Y before forwarding
LINE_STARTED. BEFORE_LINE work can update those values. Geometry and
the low three VCE control bits must remain stable during active rows.
The adapter forwards the remaining events in their original order.

After the host line clock reports FRAME, call finish before beginning
the next frame. Finish validates the complete staging frame and uses
the existing atomic viewport publisher. Failure leaves the viewport
unchanged. Staging and device state can be partially advanced. Abort
and recover or rebuild the clock as appropriate. The caller must not
modify the viewport or scanout state during the frame.

This adapter does not generate CPU work, background Y updates, IRQ
delivery, display timing, or source scene selection. It samples at the
existing line-start boundary and does not model subline changes.
The indexed viewport publisher admits at most 256 distinct colors.
