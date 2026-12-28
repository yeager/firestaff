# CSB Modern HDR output

Set `FIRESTAFF_CSB_HDR10=1` before starting Firestaff to request SDL's linear
HDR renderer. The supported SDL backends are Direct3D 12, Direct3D 11 and Metal.
Software rendering and unsupported drivers retain the normal SDR path. CSB
Modern checks the active renderer's HDR state and display headroom at runtime.
It also requires a finite, positive SDR white point and rejects invalid
display properties. The CSB and DM1 HDR requests are independent when the
shared SDL renderer is linear.
Source-owned screens and the Original presenter remain SDR content.

The GL renderer produces extended-range linear Rec.709 pixels. SDL and the
operating system handle display conversion and transport. This does not force
a particular monitor's HDR10 signaling or calibration. The current path reads
the GL result back to CPU memory and uploads it to SDL, so it has a bandwidth
cost, particularly at 4K and 32:9. Unsupported scene overlays fall back to SDR.
CPU screenshots are converted to clipped sRGB on demand.

The panoramic presenter composites the source HUD in linear light and retains
the same pointer mapping as SDR. Its HDR path prefers asynchronous GPU
elapsed queries for the private-context draw. These exclude readback and
SDL upload, which remain full size regardless of scene scale. If the driver
cannot provide a usable query or reports an invalid elapsed time, the
controller falls back to completed draw and readback wall time. It resets
the timing window when switching to the fallback. Set
`FIRESTAFF_CSB_WIDE_PERCENT` to a value from 50 to 100
to select a fixed scale, or set `FIRESTAFF_CSB_WIDE_DYNAMIC_SCALE=0` to disable
adaptation. The shared SDR path measures GPU time instead.

Automatic panoramic rendering starts at 70 percent above 1080p pixel
count and 55 percent above 4K pixel count. It can recover resolution after
the timing window on faster hardware. This avoids allocating full-size
scene buffers before the first measurement. Failed allocations retry at
lower scales. Explicit fixed scales retain the requested value.

The SDL dummy/software fallback test verifies that requesting HDR does not
prevent SDR presentation. It also checks the shared display-property
validation with synthetic HDR, invalid white-point and SDR properties.
Physical HDR output, monitor negotiation and color
accuracy require testing on an HDR-capable display and supported backend.
The E and J original-media OpenGL tests cover panoramic extended highlights,
short-read rejection and the return to SDR. They do not verify a physical
HDR10 signal.

The panoramic HDR path first tries packed binary16 RGBA for GL readback and
the SDL streaming texture. This reduces the application-side transfer and
buffer size from 16 to 8 bytes per pixel. The indexed HUD is composited in
the same format. If the readback or SDL presentation rejects it, the
session uses the existing float32 path until it is reopened. Screenshots
decode the borrowed half buffer only when requested. The SDL backend may
perform its own format conversion, so this does not establish a measured
reduction in driver or compositor bandwidth.

## Local rendering check

The original-media wide benchmark on Mesa llvmpipe used a controlled
corridor, PBR/HDRI and temporal AA. Five measured shared-output frames had
median completed times of 35.99 ms at 3840×2160 with 50% scene scale,
90.64 ms at 3840×2160 with 100% scale, and 69.05 ms at 7680×2160 with 50%
scale. The corresponding readback medians were 39.34, 95.27 and 74.31 ms.
These short software-renderer measurements exclude live actors and SDL
presentation. They do not establish sustained hardware performance or
physical HDR output.


For binary16 output, panoramic layouts at or above 1080p may read only
the world regions. This requires at least 35 percent HUD coverage and
at most four read rectangles. The source HUD fills the omitted pixels
before presentation. A failed partial read is replaced with a full
read. The float fallback and layouts below that coverage retain the
full readback. The optimization does not reduce SDL's full-frame upload.
