# Modern DM1 HDR display output

Enable HDR for the target monitor in the operating system before
launching Firestaff. Set `FIRESTAFF_DM1_MODERN_HDR10=1` and choose
Modern DM1 with the automatic renderer. Leave the variable unset
for the usual SDR output.

## Display contract

At startup the SDL window must report HDR. The renderer must support
linear sRGB output and native RGBA16F textures, with finite positive
SDR white and headroom above 1. SDL documents the linear output path
for Direct3D 11, Direct3D 12 and Metal. [SDL renderer creation](https://wiki.libsdl.org/SDL3/SDL_CreateRendererWithProperties)
and [renderer properties](https://wiki.libsdl.org/SDL3/SDL_GetRendererProperties)
describe the capabilities and dynamic display values.

The full Modern scene path sends linear RGB to SDL after postprocessing
and exposure. The brightest channel above diffuse white rolls towards
the reported headroom. All channels use the same multiplier to preserve
hue. Source interface colours, surviving spells and pressure plate
pixels are converted from sRGB at SDR brightness. A relative white of
1.0 lets SDL apply the system white level once. The floating-point
texture uses linear sRGB primaries. SDL and the display compositor
handle the physical output transfer. Firestaff does not generate an
explicit PQ/BT.2020 swapchain or set HDR10 mastering metadata.

The upload belongs to one matching canvas. The renderer checks
headroom again before presenting. Unsupported displays, the software
backend, missing scene data and failed HDR uploads use the existing
SDR frame. A session started on an SDR display requires a restart to
select the HDR renderer. Screenshots remain SDR.

## Current limits

The HDR scene occupies 896×544 pixels in the 1280×800 canvas, including
when SDL scales it to a 4K display. This path uses full linear readback
and CPU postprocessing. Progressive fallback scenes and the lateral
extensions on wide displays retain SDR highlights. The normal adaptive
high-resolution path remains available with HDR disabled.

The SDL 3.4.14 dummy-driver display test passed with the option enabled
and disabled. It checks display properties, binary16 conversion above
white, brightness, boundaries, protected source pixels and exact SDR
screenshot fallback. A 15-frame local conversion probe with six of
seven scene pixels selected took about 14 ms per frame. That excludes
scene rendering, GPU readback, upload and presentation. A separate
simulated SDL capability probe checked single-use uploads, a different
canvas, loss of display HDR and failed HDR drawing. The offscreen
driver fails the existing window restore assertion on both the baseline
and this change. A physical HDR display has yet to be verified.
