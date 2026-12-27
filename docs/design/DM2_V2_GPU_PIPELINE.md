# DM2 V2 GPU viewport

DM2 V2 currently presents an indexed 2D dungeon view. The optional
`FIRESTAFF_EXPERIMENTAL_DM2_GPU_SCENE` target is a separate SDL3 GPU experiment;
it does not replace the game viewport or change V1 game state, input, HUD, or
timing. It accepts caller-owned compiled shaders and records a depth-tested
cube into a caller-owned color target. Its fragment shader has a single
direct GGX light and exposure mapping. This is a rendering foundation, not a
playable 3D dungeon or a complete PBR pipeline.

## Rendering contract

- The gameplay runtime owns map tiles, party pose, object placement, and
  interaction hit regions. The renderer consumes a read-only snapshot.
- Original indexed artwork and the V1 presentation remain available. 3D is
  opt-in and must fall back when the GPU or required shaders are unavailable.
- The game HUD is composited after the 3D viewport. Rendering must not advance
  game ticks, RNG, events, or AI.
- All visible geometry must use one color space, material representation,
  camera, light list, and depth convention. Alpha-cutout sprites need explicit
  depth and shadow behavior; transparent objects need separate sorting.

## Remaining work to meet the requested quality bar

1. Build authenticated map geometry and object placement from read-only DM2
   state, with a matching interactive viewport and HUD composition.
2. Add material textures for base color, metallic/roughness, normal, and
   occlusion; import only project-created or locally authorized art. Validate
   tangent space, color-space conversions, and texture mipmaps.
3. Add an HDR environment, diffuse irradiance and prefiltered specular
   reflections, plus local lights, shadow maps and contact shadows.
4. Render to linear HDR targets and add cinematic tone mapping, restrained
   bloom, atmospheric depth, and a consistent exposure policy.
5. Add temporal anti-aliasing with motion vectors and history rejection;
   apply velocity-based motion blur only to moving scene geometry. Keep UI
   sharp and provide controls for users sensitive to blur.
6. Measure frame time and memory on supported GPUs. Use bounded light and
   shadow counts, material batching, mipmaps, resolution scaling, and quality
   tiers. Check visual results against the original scene at the same pose.

The shader source under `shaders/dm2_v2_scene.*.glsl` requires offline SPIR-V
compilation for the Vulkan backend. Other SDL3 GPU backends need their own
compiled shader formats. Do not treat shader compilation or a submitted GPU
command buffer as proof of the final image or gameplay parity.

## Playable viewport integration seam

`src/engine/m11_game_view.c` draws and accepts the DM2 source frame before it
adds inventory and HUD elements. `src/engine/render_sdl_m11.c` then expands
the indexed framebuffer and presents it through `SDL_Renderer`. The first
playable 3D slice must use a read-only depth-three cell window from the live saved-map
owner and party pose, cover only the 224x136 dungeon viewport, and retain the
existing V1 frame as fallback. Verify tile topology, doors, pits and object
occlusion against the same source frame. SDL's GPU renderer exposes its
`SDL_GPUDevice`; `dm2_v2_gpu_scene_wrap_for_renderer` checks device identity
and wraps an RGBA8 GPU target as an `SDL_Texture` for presentation. Other
renderer backends remain on the existing V1 presentation path. A local
offscreen test passed, but M11 does not yet select this path.
`dm2_v2_scene_capture_cells` supplies a bounded raw-tile
window when given the live dungeon owner, map and party pose.
`dm2_v1_runtime_get_party_pose` supplies the current map and pose together,
rejecting a mismatch between the runtime and game-state map owners. The
session snapshot can still be stale after stairs. Dynamic records and
live M11 composition remain open.
`dm2_v2_scene_build_mesh` now converts the bounded snapshot's wall and floor
types into camera-relative unit geometry and exposes masks for special tiles,
map edges and missing record overlays. It does not emit a complete scene.
The optional `dm2_v2_gpu_scene_draw_mesh` consumes these admitted instances
in one GPU render pass; a local Vulkan readback verifies that authenticated
map-0 wall/floor cells produce pixels. All instances currently share one
flat material and omitted cells stay absent.
`dm2_v2_scene_capture_doors` can join type-4 cells to live source door states
through a read-only callback. Its local original-media fixture uses injected
states, so live door geometry and animation remain unverified.
`dm2_v2_live_scene_capture` now joins the committed V1 pose and boot-owned
dungeon to the cell, mesh and live door receipts. It rejects a pose mismatch
and only commits a complete snapshot. The authentic DOS New Game test covers
four map-20 headings. The snapshot still has unresolved tiles and records.
The live door receipt calls `dm2_v1_runtime_get_door_state` for type-4 cells.
An authentic DOS New Game test scans the mounted dungeon for a door, captures
its cell through the live scene owner and checks the state and cell index
against the runtime query. This verifies the read-only bridge, not door
animation, geometry, material selection or a presented 3D frame.
The live capture now follows each admitted door cell's mounted DB0 chain and
stores its record handle, raw `w2` and decoded type, opening direction,
ornament and button bits. The focused DOS original-media test compares those
fields with the mounted record. Missing or short records remain explicitly
unresolved; these fields do not establish panel orientation or GDAT art.
The receipt also selects the mounted map's door graphics slot and queries
the corresponding `DOORS/dtImage` entry. Its field and receipt hash identify
source material without copying pixels into the scene snapshot. A missing
entry remains unresolved. The current 3x5 capture reaches panel image fields
0, 1 and 2. A mounted DOS live-door check directly selected fields 1 and 2
at distances 2 and 3. A bounded RGBA8 intake now expands a V1 source-owned
door command with its local palette, raw-pixel color key and an explicit M11
RGB8 palette snapshot. The DOS GDAT door-plan test checks every converted
pixel against the source command, with separate raw-key and corrupt-receipt
cases. An opt-in SDL GPU upload now creates an sRGB sampled texture and waits
for a transfer fence; an offscreen two-by-two test reads back identical bytes.
An original-media DOS test also uploads the decoded 96x88 `DOORS/0/dtImage/0`
image with its local palette and color key, and matches the full byte readback.
It also uses the mounted DOS interface RGB6 palette with M11's VGA expansion.
It constructs the command from mounted entries rather than a live frame.
The recorded upload API can place the texture copy before scene and panel
draws in a caller-owned command buffer without a separate fence wait. Synthetic
offscreen readback verifies that sequence in one submission. The load-time
helper still waits for completion. An eight-entry cache reuses textures only
for identical expanded pixels and reports full capacity to its caller. The
live renderer still needs cache eviction and frame ownership before using
this path in play.
The optional offscreen GPU panel pass now samples that owned texture on a
camera-facing quad. Local synthetic crop and mounted DOS 96x88 readback
match each rendered RGB pixel within one sRGB value, including keyed pixels.
One mounted near-door New Game pose also joins a consumed V1 plan to the
active M11 palette and rejects stale frame generations. An opt-in test takes
that owned live panel through GPU upload and sampled readback after V1's next
draw, matching every RGB pixel within one sRGB value. The production M11
renderer does not yet consume this GPU pass; source-accurate placement and a
playable viewport remain open. A synthetic GPU fixture now verifies shared
depth occlusion between a scene cube and a door panel, including keyed
transparent pixels.
The closed-door adapter now maps a fully sourced live receipt to the mesh's
camera-relative unit-cell center; a mounted DOS New Game pose verifies its
center. Unit panel dimensions remain provisional, and moving doors are
unresolved. Field-zero fallback at distances 2 and 3 still needs source-frame
validation.
The material bridge now owns its expanded RGBA pixels and source crop after
the V1 command is released. The original-media plan test checks the copied
receipt fields, and the offscreen upload test frees its decoded source image
before transfer. A live frame identity and active M11 palette are captured
for one DOS pose; broader scene and platform coverage remains open.

## Viewport destination and SDL composition

The mounted retail DOS `RECT_7` receipt supplies the dungeon destination at
(0,40), 224x136. `DM2_V2_LiveScene` copies its rectangle and hashes when the
M11 V1 runtime frame is accepted; it does not retain the borrowed RAW4 pointer.
The M11 SDL renderer has a one-frame, same-renderer texture hook that draws
over the scaled dungeon rectangle immediately before presentation. The
indexed frame and HUD remain the V1 presentation source. An offscreen test
covers both normal and resolution-targeted present paths, bounds and one-shot
lifetime. A mounted DOS New Game check compares the scene metadata with the
source receipt. No production frame owner supplies a GPU scene texture yet.
An opt-in offscreen test now uses M11's actual SDL GPU renderer and device,
draws the scene into a sampler-capable RGBA8 color target, wraps it as an
SDL texture, and presents it through the one-frame hook. It checks dungeon
versus HUD pixels and one-shot consumption. This test passes on the local
GPU renderer. The normal presentation route still needs source-complete
materials and geometry before it can select V2. The optional
`DM2_V2_GPUFrameOwner` now encapsulates same-device scene, target and wrapper
allocation, one-command-buffer frame submission and reverse-order release;
the test and an explicit development preview exercise it.

## Experimental live preview

When built with `FIRESTAFF_EXPERIMENTAL_DM2_GPU_SCENE=ON` and a shader
compiler, M11 embeds the prototype SPIR-V scene shaders. A developer can
request the live preview with `SDL_RENDER_DRIVER=gpu`,
`FIRESTAFF_DM2_V2_GPU_PREVIEW=1` and `--presentation-mode v21`. After V1
accepts a DM2 frame, the presentation loop captures the boot-owned live
scene without ticking the world, submits its mesh on the renderer's GPU device
and queues the resulting texture for the authenticated 224x136 rectangle.
M11 releases the owner before the renderer. Failed capture, missing GPU
support or shader admission leaves the normal V1 view intact. The optional
offscreen tests verify embedded-shader queueing, one-shot composition and
the indexed fallback on SDL's software renderer. A local original-media CLI
regression reaches the DOS New Game
runtime at map 0 (1,8,N), verifies the preview marker on SDL GPU and its
absence on SDL software, and checks accepted real-asset V1 frame receipts.
It does not compare the visible GPU pixels to DOS. No walked real-window source
comparison has validated the preview's geometry or appearance. Doors, record
overlays, GDAT materials, IBL, shadows and post-processing remain pending.
The explicit preview screenshot path reads the SDL renderer only when a
screenshot is requested. Its local paired DOS New Game capture differs from
the software fallback in 30,085 of 30,464 viewport pixels. The CLI test
requires at least 1,000 differing viewport pixels, guarding against a CPU
staging screenshot that silently omits the GPU overlay.
