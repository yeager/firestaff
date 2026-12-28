# CSB Modern HDR output

Set `FIRESTAFF_CSB_HDR10=1` before starting Firestaff to request SDL's linear
HDR renderer. The supported SDL backends are Direct3D 12, Direct3D 11 and Metal.
Software rendering and unsupported drivers retain the normal SDR path. CSB
Modern checks the active renderer's HDR state and display headroom at runtime.
Source-owned screens and the Original presenter remain SDR content.

The GL renderer produces extended-range linear Rec.709 pixels. SDL and the
operating system handle display conversion and transport. This does not force
a particular monitor's HDR10 signaling or calibration. The current path reads
the GL result back to CPU memory and uploads it to SDL, so it has a bandwidth
cost, particularly at 4K and 32:9. Unsupported scene overlays fall back to SDR.
CPU screenshots are converted to clipped sRGB on demand.

The panoramic presenter composites the source HUD in linear light and retains
the same pointer mapping as SDR. Its HDR path adapts scene scale using the
completed private-context draw and readback time. HUD composition and upload
remain full size. Set `FIRESTAFF_CSB_WIDE_PERCENT` to a value from 50 to 100
to select a fixed scale, or set `FIRESTAFF_CSB_WIDE_DYNAMIC_SCALE=0` to disable
adaptation. The shared SDR path measures GPU time instead.

The SDL dummy/software fallback test verifies that requesting HDR does not
prevent SDR presentation. Physical HDR output, monitor negotiation and color
accuracy require testing on an HDR-capable display and supported backend.
The E and J original-media OpenGL tests cover panoramic extended highlights,
short-read rejection and the return to SDR. They do not verify a physical
HDR10 signal.
