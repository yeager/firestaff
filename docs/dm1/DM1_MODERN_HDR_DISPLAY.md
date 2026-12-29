# Modern DM1 HDR display output

Choose **AUTO** as the renderer, enable HDR in the operating system
and start Firestaff on the HDR display. Modern DM1 tries direct PQ
on a compatible SDL GPU surface. If unavailable, it accepts active
linear output on Direct3D 11, Direct3D 12 or Metal, then falls back
to SDR. Only eligible Modern DM1 frames submit HDR. The launcher,
other modes and screenshots keep SDR content.

AUTO requires the launch window to report active HDR, finite positive
SDR white and headroom above 1. Launching on SDR keeps the normal
renderer for that session. Restart on the HDR monitor or use an
explicit request to prepare for a later display change. Selecting
**SDL** or setting `SDL_RENDER_DRIVER` skips automatic negotiation.
**SOFTWARE** always uses SDR. Renderer selection takes effect at the
next launch.

| `FIRESTAFF_DM1_MODERN_HDR10` | Preferred output | Fallback |
| --- | --- | --- |
| unset | Automatic detection with AUTO | SDR |
| `0` | Force SDR | SDR |
| `1` | Linear floating point | SDR |
| `pq` | Experimental BT.2020 with ST 2084 | Linear at startup when available, otherwise SDR |

Set overrides before launch. Unknown values disable HDR. Use `pq` to
start on SDR with an HDR10-capable device when the driver advertises
that capability, or `1` for the linear alternative.

## Direct PQ output

The PQ path requires SDL 3.4 or newer and a GPU device that supports
[HDR10 composition](https://wiki.libsdl.org/SDL3/SDL_GPUSwapchainComposition)
on that window and a sampleable R10G10B10A2 texture. Software rendering
uses SDR. With an explicit `pq` request, a driver advertising both
capabilities on SDR can activate PQ after moving to an HDR monitor.
If the driver withholds support at launch, Firestaff tries the linear
path. In that case restart on the HDR display to request PQ again.

Each frame requires live window HDR and usable headroom. The surface
capability is queried again on activation, after a monitor change and
once per second while HDR is enabled. A temporary loss of support
returns to SDR and permits a later retry.

The [SDL GPU renderer](https://wiki.libsdl.org/SDL3/SDL_CreateGPURenderer)
owns the window throughout. Firestaff borrows its device and requests
the [ST 2084 swapchain](https://wiki.libsdl.org/SDL3/SDL_SetGPUSwapchainParameters)
only for eligible Modern frames. It verifies the 10-bit format, stages
the already composited image, then submits a separate GPU command
buffer. Each frame has one presenter. Menus and fallback frames restore
the renderer's SDR swapchain. Loss of headroom, late viewport textures,
an active pixel grid and missing side data trigger SDR. A runtime
upload or submission failure disables HDR until restart. Screenshots
still use the SDR canvas.

The FP16 composition preserves interface white and scene highlights.
On Windows the SDR white level in scRGB units is multiplied by 80
cd/m². Other systems use the 203 cd/m² reference white from
[ITU-R BT.2408](https://www.itu.int/dms_pub/itu-r/opb/rep/R-REP-BT.2408-6-2023-PDF-E.pdf#page=7).
The display range is capped at 10,000 cd/m². The CPU applies the
[BT.709 to BT.2020 matrix](https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.2087-0-201510-I%21%21PDF-E.pdf#page=6)
before encoding each channel to full-range PQ. Half-code thresholds
are precomputed, so each pixel needs no power functions. Identical
consecutive FP16 rows share one encoded row. The encoder uses 15 KiB
of CPU scratch storage to avoid reading back mapped upload data.
SDL's built-in
GPU blit scales the packed values in PQ space. Side crops round to
whole source columns at the outer edges. SDL's swapchain API does not
expose HDR10 mastering or content-light metadata. Firestaff submits
neither MaxCLL nor MaxFALL.

At 3840×2400 the main 10-bit upload is 35.2 MiB. The optional
2848×800 side upload is 8.7 MiB on Metal and 8.8 MiB with
256-byte row alignment on Direct3D 12 and Vulkan. The
[SDL 3.4.22 Metal upload](https://github.com/libsdl-org/SDL/blob/release-3.4.22/src/gpu/metal/SDL_gpu_metal.m#L1813-L1819)
uses destination width for the source row stride, so padding would
shift each successive row by another 128 bytes at this width. Matching
GPU textures, in-flight copies, SDR fallback and the shared FP16
staging buffers are additional. A cached side upload can be reused
while lighting, brightness, geometry and reference white remain
unchanged.

## Linear display output

The renderer must support linear sRGB output and native RGBA16F
textures, with finite positive SDR white and headroom of at least 1.
With an explicit request, Direct3D 11, Direct3D 12 and Metal can keep
that renderer when the first monitor is SDR. Each frame still requires both the window
and the renderer to report active HDR with render headroom above 1.
SDL updates the [window properties](https://wiki.libsdl.org/SDL3/SDL_GetWindowProperties)
when the window moves between HDR and SDR outputs. SDL documents
the linear output path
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
handle the physical output transfer. This path keeps linear textures
throughout. The [SDL 3.4.14 Direct3D 11 renderer](https://github.com/libsdl-org/SDL/blob/release-3.4.14/src/render/direct3d11/SDL_render_d3d11.c#L2918-L2922)
rejects a request for HDR10 output through its renderer API.

The upload belongs to one matching canvas. The renderer checks
headroom again before presenting. Unsupported displays, the software
backend, missing scene data and failed HDR uploads use the existing
SDR frame. If linear renderer creation failed, restart on the HDR
monitor. Other backends still require HDR at startup. In particular,
[SDL 3.4.14 Vulkan](https://github.com/libsdl-org/SDL/blob/release-3.4.14/src/render/vulkan/SDL_render_vulkan.c#L2193-L2220)
can select an alternative swapchain surface format if linear output
is unavailable. Screenshots remain SDR.

## Progressive output

Large uploads use the shared row-striped encoder. It selects AVX2 on
supported x86 builds and falls back to scalar encoding elsewhere. Each
worker writes complete rows and joins before the upload is submitted.
The focused GPU test compares its output with the scalar reference,
including repeated rows, vector tails and padded pitches.

The GPU can write a second FP16 attachment in the same pass as the
SDR screenshot. It takes the scene after depth of field, bloom and
exposure and before SDR tonemapping. The progressive compositor
repeats the same scene sample at each adaptive canvas pixel. Only
samples with a verified scene owner use this attachment. The cursor
rectangle and shadow, composited door samples, resolved source edges,
unmodelled artwork and interface keep the original SDR values.

This path accepts even canvas scales from 4 through 12. Failure to
allocate or read back a larger page returns control to the fixed
1280×800 presenter. The fixed path uses 896×544 linear scene pixels and
CPU postprocessing.
At scale 12, the extra CPU staging space peaks at about 104 MiB for
a 3840×2400 canvas and a full-scale 2688×1632 scene. GPU resources
and SDL texture storage are additional.

## Wide side views

The lateral pass renders the same source-checked world on either side
of the central canvas. The GL backend returns an independent FP16
page before its SDR tone curve. CPU fallback converts the original
linear RGB with the same exposure, white point and highlight mapping.
Both paths keep the matching SDR upload. The sides use HDR only when
the centre uses HDR. Loss of display headroom, a failed upload or
failure to draw either strip restores SDR on both sides. A failed
allocation, readback or draw disables further HDR side attempts until
renderer restart. A changed drawable still rejects a stale crop.

The HDR side grid is capped at 2848×800. The additional CPU buffer
therefore uses at most 17.4 MiB. SDL texture storage and the GL
attachment are additional. Wider drawables stretch the side bands,
so details can look softer there than in the centre. The original
SDR limit remains 7832×2200. When HDR reduces the requested grid,
both grids must agree on visible geometry. The lighting cache tracks
display headroom and global brightness as well as scene and exposure.

## Verification

The transfer test checks repeated and distinct rows with pitch padding.
In a synthetic 3840×2400 CPU comparison, packing 4×4 repeated samples
took 11.6 ms after row reuse and 17.6 ms before. Fully varying samples
took 67.1 and 67.4 ms respectively. These local means over five runs
exclude GPU upload and presentation. All compared output bytes matched.

The transfer test compares 36,001 luminance levels to the forward PQ
equation and checks reference RGB vectors. At 203 cd/m², white is
code 594. The GPU test read back all three primary colours, white,
black borders and both vertically flipped sides from an offscreen
Vulkan R10G10B10A2 target. The test device reported no HDR10
swapchain support. A native PC34 Mummy replay with `pq` requested
used the SDR fallback.

A local startup probe tested AUTO with simulated HDR enabled and
disabled, SOFTWARE, SDL, a forced software driver and the explicit
overrides. Without PQ support, AUTO discarded an unverified linear
Vulkan renderer and returned to SDR. The offscreen SDR window used
OpenGL with the variable unset and with each of the three overrides.

A separate local probe simulated display properties, swapchain
negotiation and acquisition. It ran once with simulated HDR at AUTO
startup and once with explicit `pq` on SDR. It substituted a real Vulkan 10-bit
texture for the display target. The original PC34 torch encounter
began in SDR. Both sidestep routes ran with simulated HDR enabled.
The presenter returned to SDR before switching to PQ a second time.
At 1280×800 with headroom of four
times reference white, the map 8 G630 cast
after three idle ticks at (22,25,E) reached code 699. All 1,685
pixels above reference white were in the dungeon viewport. A
subsequent SDR frame requested the ordinary composition again.
This verifies staged data and GPU blits. The physical swapchain,
display luminance, mode changes and metadata remain unverified.

The display test simulates an SDR start followed by HDR activation,
loss and recovery through separate SDL window and renderer properties.
It rejects invalid white levels and headroom. The offscreen PC34
first-Mummy walk with HDR requested used OpenGL SDR fallback. This
checks the fallback and leaves physical monitor switching unverified.

A controlled PC34 map 8 entry at (22,25,E) followed by three idle
ticks reached the Vexirk cast. A local probe simulated display
headroom of four and inspected the staged pixels before upload.
The real offscreen GL scene produced the following results.

| Canvas | Scene scale | Pixels above SDR white |
| --- | --- | ---: |
| 1280×800 | 4 | 1,855 |
| 2560×1600 | 6 | 7,428 |
| 3840×2400 | 6 | 17,164 |

All canvas pixels were opaque. Every highlight fell inside the
viewport. The quieter Black Flame at (14,4,N) on map 12 had no
samples above white on these grids. The GL adapter test compares
a post-bloom impulse against the CPU mapping and checks that enabling
the second attachment leaves all SDR bytes unchanged. The SDL
test separately checks all 4,096,000 pixels of the 8× canvas against
6× scene taps, source masks, edge markers and HUD boundaries.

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


The PC34 map 0 check at (0,5,S) used a 3840×1080 drawable, source
map geometry and simulated headroom of four. Both backends selected
2848×800. No sample exceeded white at exposure 1. A controlled
exposure of 8 produced 31,076 left and 519,306 right above-white
samples with GL and 30,810 left and 516,955 right with CPU. These
counts measure the staged buffers before SDL filtering. An unchanged
frame reused the upload. A brightness change regenerated the samples
and introducing an open pit rejected the frame. A separate SDL
dummy-driver probe with simulated FP16 support checked top and bottom
row orientation, single-use submission, display loss and recovery
when drawing the second strip failed.
