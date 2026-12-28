# CSB Modern HDR output

Set `FIRESTAFF_CSB_HDR10=1` before starting Firestaff to request SDL's linear
HDR renderer. Set `FIRESTAFF_CSB_HDR10=pq` to request the native 10-bit
ST2084 swapchain when SDL 3.4 and the display backend support it. If native
creation fails, the request falls back to the linear renderer. The supported SDL backends are Direct3D 12, Direct3D 11 and Metal.
Software rendering and unsupported drivers retain the normal SDR path. CSB
Modern checks the active renderer's HDR state and display headroom at runtime.
It also requires a finite, positive SDR white point and rejects invalid
display properties. The CSB and DM1 HDR requests are independent when the
shared SDL renderer is linear.
Source-owned screens and the Original presenter remain SDR content.

The GL renderer produces extended-range linear Rec.709 pixels. In linear
mode SDL and the operating system handle display conversion and transport.
The optional native PQ path converts Rec.709 to BT.2020 and encodes ST2084
into an R10G10B10A2 swapchain. It requires a supported swapchain and active
HDR display properties. Neither mode controls monitor calibration. The current path reads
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

## Native PQ verification

The staging test covers SDR page conversion, linear viewport replacement,
invalid bounds and a 5120-pixel-wide PQ row with aligned upload padding.
The existing DM1 PQ code tests cover known ST2084 and gamut values.
A local X11 launch with the native request retained SDR presentation. No
physical HDR10 swapchain or signal was verified on this host.

Native PQ encoding runs on the CPU. Large frames are split into up to eight
independent row ranges using SDL threads. If a thread cannot be created,
the calling thread handles its range. A synthetic 3840×2160 encode took
about 49–50 ms serial and 8–10 ms with the row split on this host. These
short optimized-build measurements exclude GL readback, upload and
presentation. Native PQ remains opt-in pending physical display tests.

The staging layout regression also uses distinct RGB channels, an offset
viewport touching the right and bottom edges, and destination sentinels.
It checks channel placement, forced opaque alpha and rejection without
writes for invalid bounds or insufficient capacity.

## Metal upload rows

SDL 3.4.14's Metal GPU upload uses the destination width for the
source row stride. The shared PQ staging path therefore packs Metal
rows tightly and retains 256-byte alignment on other drivers. The
upload descriptor uses the stored pitch.

The CPU regression compares tight and padded 65-pixel rows. The GPU
readback test exercises a two-row texture and detects the mismatch on
Metal. The local host has no Metal device, so the macOS CI run is
needed to verify that backend.
