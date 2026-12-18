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

Outside latched burst mode, when both VDC layers are disabled, the line
uses VCE color $000 and does not read VRAM. A frame can contain enabled and disabled lines. Unknown
VRAM suppresses publication only when an enabled layer fetches an
unknown BAT or pattern word. Unrelated unknown words do not affect the
frame. Visible sprite pieces use the live SAT snapshot and guard their
pattern words. This matches the PCE Fast MixNone backdrop path and the observed Theron US
display-control transitions during cold startup.

Vertical timing registers are latched by the scan clock at frame origin.
Changes to VSR, VDR or VCR take effect on the following frame. HSR and HDR
remain guarded during active lines. The US replay changed VCR from $F6 to
$04 while both layers were disabled.

VCE control bit 7 selects colorburst removal. The native scanline samples the
control at each line and uses the default PCE Fast VDC_SetPixelFormat mapping
(mednafen/src/pce_fast/vdc.cpp:266-400). The full 512-color domain is checked
against that mapping. The authenticated US frame uses color mode.

Burst mode is latched at VDW entry and emits VCE $100 for the frame.
The PCE Fast reference is mednafen/src/pce_fast/vdc.cpp:1194-1201,
1330-1340 and 1401-1405. A control change after the latch takes effect
at the next VDW entry.

Raster IRQ comparison samples the live RCR and CR registers at line start.
The counter advances at line end and resets on entry to VDW. This follows
PCE Fast vdc.cpp:1330-1340, 1362 and 1522-1526. Writes between lines
therefore affect the next comparison.
