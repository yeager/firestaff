# VDC display clock status ownership

The host retains the Theron boot profile, world, viewport and
asset bundle after detaching the startup receipt. The ordinary
render callback presents a frame and can run more than once.
The simulation idle tick is a separate host operation. Neither
currently owns a persistent VDC or source scene clock.

This adapter binds one VDC device to the existing scan clock.
The host supplies physical frame and scanline boundaries and
the live VCE control at line end. It keeps the VBlank ($20)
and SAT completion ($08) status bits until a status read.
At physical VBlank, line_begin performs the SAT copy and returns
the event. The caller runs the lead-in CPU work, then calls
vblank_sample to read CR bit 3 and latch VD when enabled. The
caller runs the next two CPU cycles, then calls vblank_commit.
Only a still-latched VD asserts the modeled IRQ line. A status
read in those cycles can clear VD before assertion.

VBlank status is set only when CR bit 3 enables its IRQ.
SAT completion is reported by the existing scan clock when
the DCR interrupt is enabled. Reading the modeled status
clears the latch and the SAT pending indication.

The status bits and enable checks follow the PCE Fast VDC
behavior. Its VBlank event sets VDCS_VD=$20 when CR bit 3 is
set, and SAT completion sets VDCS_DS=$08 when DCR bit 0 is
set. A VDC status read acknowledges status bits and the VDC IRQ.

The adapter does not generate CPU IRQ execution, advance the
scene timer, schedule host time, or model raster, VRAM DMA,
sprite collision or overflow status. The host must route
the pending status through its CPU mask and source IRQ owner,
provide other status sources, and advance DMA at the applicable
boundaries. Call the clock only from the timing owner.
A render callback must not advance it.

The test covers enabled and disabled VBlank, SAT completion,
status acknowledgement, frame lifetime, invalid ordering and CR changes
across both sample and assertion boundaries.

## Horizontal timing at the draw boundary

Mednafen 1.32.1 `pce_fast/vdc.cpp` uses live HSR/HDR in
`CalcStartEnd` at active draw. Incremental scanout accepts changes during
blanking before the first active draw and checks the new staging span.
The current frame rejects later horizontal changes because its projection
has a single width. Focused tests cover shrinking, expansion and overlap.

The active raster is clipped to the dot-clock line boundary before background
fetches. Unknown BAT entries beyond that boundary do not suppress a frame.
The focused regression also verifies suppression for unknown visible entries.

Dot-clock changes before the first visible line and before active drawing
are accepted. Later changes retain the previous complete frame until a
per-line projection is available.

The VBlank interrupt line is capped at 261. DMA remains in active-display
mode until the configured VDW interval ends, including tall displays.
