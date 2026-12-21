# Nexus gameplay scene sessions

The native viewport can render a source-bound scene through an engine-owned
session. The session owns its texture allocations, projection and raster
workspace, frame, transforms, and copies of the camera matrices and scene
settings, display surface and memory, command state, HUD marker, and material remap
bytes. Installation checks
the current level's source receipt and byte identity. The first frame is
rendered before publication. A failed installation leaves the existing session
in place.

The caller supplies the scene, HUD, and VRAM allocator state for the same
verified scene. The session copies the display surface, VRAM, CRAM, and register
image at installation. Optional scanline snapshots and HUD assets must remain
valid for the session's lifetime.
Capture-profile sessions enable the source-bound mode-0 polygon path alongside
textured sprites. Both paths use the scene's verified material and lighting
state. The capture installer regression checks this binding for restored and
reallocated texture banks.
`nexus_v1_gameplay_session_install_capture` builds the scene binding from the
engine's authenticated active level and a supplied hardware profile. The
profile supplies the display, raster and packet state, HUD placement, parent
matrices and projection options. The installer derives the texture bank and
renderer globals from the verified level and work RAM. The caller establishes
that the profile and seed belong to the same scene. Failure preserves the
previous session.
`nexus_v1_launcher_start_retail_new_game_from_capture` starts the authenticated
first level and installs the supplied matching capture profile after the
source-owned player pose is bound. Its receipt distinguishes a valid start,
scene installation and a rendered viewport. An installation failure retains
the validated start for retry and preserves any existing scene. Capture
inputs must remain valid across level loading and must belong to that level.
The ordinary menu route still requires a native producer for this profile.
The VRAM seed and level header are copied during installation. The viewport
binds the current party and recalculates the camera and light direction each
frame.

When both HUD asset pointers are unset, session installation binds the engine's
STABG panels and MENU.BPK leader marker. The binding checks the canonical
STABG source against the loaded surface and requires all eight panel maps.
The caller still supplies the verified marker display state and VRAM placement.
The resource pointers remain owned by the engine.

`nexus_v1_gameplay_session_install_from_work_ram` decodes the camera block,
light, clip bounds, projection scales and depth limits, depth configuration,
texture bases and material remap
from caller-verified high work RAM. It checks the level header, descriptor
count, palette address and queue size against the supplied resources before
installing the session. The session copies the remap and the decoded state.
Projection globals at `0x060970ec..0x06097100` are referenced by the SH-2
projection parameter setup at `06089a0a..06089a22`. The session uses the
decoded values for both scene and HUD rendering.
The VDP1 Gouraud table address is checked against the paired pointer and word
at `0x06095230` and `0x06095234`. Its 32 tables are verified against the
canonical DM.BIN luminance levels before the session is installed. The depth
bias follows the SH-2 literal at `0608f450`.
When the captured light matches the retail gameplay profile, its heading
follows the player on subsequent frames. Other captured light profiles remain
explicit overrides.
The installation also materializes the VDP2 register shadows into session-owned
storage. The work RAM can be released after installation.
This entry point restores an already loaded VDP1 bank from the supplied VRAM
snapshot. It checks the free-list head against work RAM, validates the free
list and checks every descriptor, image and palette against the retail DGN.
The ordinary installation entry point instead loads a bank into a pre-load
allocator seed. A released capture can expose additional free spans and does
not necessarily reproduce the original allocation order.
The caller still establishes the same-scene ownership of the work RAM,
allocator seed and display resources. The helper does not establish that
ownership from a memory image alone.
`nexus_v1_gameplay_session_update_from_work_ram` refreshes an installed
session's material remap, projection, bounds, shading and light from a
verified snapshot of the same level. It checks the level identity, descriptor
bytes, palette bases, display register shadow, queue size and Gouraud tables.
The caller must retain the matching display and texture resources. The live
game state continues to supply the player pose. A successful update invalidates
the previous frame until the viewport renders again. A rejected update leaves
the session unchanged.
RAM-only updates materialize the SH-2-controlled VDP2 register shadows into
the retained register image. Hardware-only registers and display memory stay
unchanged. Use the capture update when the display memory also changes.
`nexus_v1_gameplay_session_update_from_capture` additionally copies VDP2
VRAM, CRAM and registers from a caller-verified matching frame. The VDP1 base
surface remains owned by the session. The work RAM shadow is checked against
the supplied registers before any state is published.
The caller supplies display memory containing the current HUD panels and
palette. Composition preserves those bytes instead of uploading the static
STABG panels over them. Subsequent RAM-only updates retain this display.
When DM.BIN is supplied by the engine cache, the installed binding retains
that resolved reference. When HUD resources are resolved from the engine,
the session copies the resolved leader marker and retains the engine UI.
The supplied VDP2 register snapshot must match the work RAM's shadow-controlled
registers. Hardware-only register values remain independently supplied.

While the Magic ring is open, the session reuses a successful palette join
when its owned MENU.BPK and the complete CRAM and register snapshots remain
unchanged. A changed snapshot is checked against the retail palette again.
An invalid join leaves the installed scene and the cached valid snapshot intact.
The retail scene regression exercises repeated ring selections and rejection of
a changed CRAM snapshot.
The gameplay render workspace also retains the eight decoded ring sprites.
It compares the complete menu and display snapshots before reuse and validates
changed inputs against the retail source. The regression compares all six
selections with the uncached compositor and checks rejection of changed menu
and CRAM bytes.

The optional integration case uses
`FIRESTAFF_NEXUS_SCENE_STATE_CAPTURE_DIR` with the pinned New Game work RAM.
With `FIRESTAFF_NEXUS_SCENE_NEXT_WORK_RAM` set to the pinned moved-up snapshot,
it also checks that the remap changes and the refreshed scene renders.
The integration case requires the frame-300 display fixture and the Japanese
MENU.BPK and STABG.BIN fixture paths used by the HUD tests.
`FIRESTAFF_NEXUS_SCENE_DISPLAY_CAPTURE_DIR` enables an additional pinned
statistics-screen capture with changed VDP2 memory and palette.
It checks installation from captured VDP1 VRAM, rejection of mismatched
descriptors, free-list heads, texture bytes, Gouraud tables and palettes, and rendering after
the input RAM is released. The test uses the matching captured VDP2 VRAM,
CRAM and registers and rejects a mismatched register snapshot. The test still
uses a separately constructed VDP1 clear surface and scene configuration, so
it does not establish full-frame parity.

Level replacement, failed loads, and shutdown retire owned sessions. The
viewport stays closed to rendering until another binding is installed.

The integration test exercises installation, replacement, rendering, and
retirement with retail LEV01 data. Its allocator seed is derived from the
captured title state as a pipeline fixture. This does not establish a
verified live LEV01 allocator or display state. A production startup provider
for those resources is still needed before automatic gameplay binding can be
enabled.

The viewport exposes its latest scene status through
`source_scene_status`. With engine debug enabled, changes in rendering status
are written to standard error. The status distinguishes source identity,
DM.BIN, lighting, party, queue, and scene-render failures. Retail levels without
a bound gameplay scene report that the verified scene is still required.

The retail texture loader stores the raw size word as `width * 32 + height`
at SH-2 `060833ee..060833f6`. LEV05 descriptor 92 has a six-pixel source
width. Its allocation and upload retain the source byte count and raw size
word. The VDP1 command width decoded from that word is zero. The source-bound
rasterizer checks the original size word and uses Ymir's one-texel,
one-row fetch behavior for this encoding. The real-data test
`nexus_v1_scene_zero_width_real` compares the result with a controlled quad
using the first retail texel. It requires the canonical LEV05.DGN through
`FIRESTAFF_NEXUS_DATA_DIR`. The real-data test cycles
the texture resources through LEV01 to LEV15 and back to LEV01 using a
title-capture allocator seed. Set `FIRESTAFF_NEXUS_TEXTURE_CYCLE_LEVEL01`
to the canonical LEV01.DGN path with the remaining retail levels alongside it
to enable this test.

When a gameplay scene is already bound, M11's retail New Game handoff renders
that scene and admits the transition only if its native framebuffer is ready.
It uses the scene's failure status when rendering fails and keeps the title
menu available for retry. The native pointer coordinate space uses all 224
scanlines for a ready scene. Installing the scene still requires the verified
source inputs described above.

The launcher can register a synchronous gameplay producer with
`nexus_v1_launcher_set_gameplay_provider` after initialization. The ordinary
New Game action calls it after the authenticated level and player pose have
been loaded. The producer supplies the capture profile, allocator seed and
work RAM for immediate validation and installation. Its returned spans must
remain valid until the start call returns. A failed producer or installation
reports `blocked-scene` and retains the validated start for retry. An installed
session is reused on subsequent start calls. Shutdown unregisters the producer.

The retail integration test exercises rejection, retry and scene rendering
through the ordinary start entry point using the existing capture fixture.
No native producer is registered by default. Automatic gameplay admission
still requires a producer that establishes the live scene's provenance.

`nexus_v1_gameplay_session_install_reallocated_capture` rebuilds the texture
bank in a private pool reset from validated work-RAM slots. It retains the
supplied VRAM's reserved shading data and checks the same scene state as
capture installation. The LEV01 regression compares the resulting native
frame with the restored-bank frame and verifies rejection of a mismatched
palette pointer. Both frames agree in this fixture. Allocation addresses and
history can differ from the captured game. This path still requires the
verified display, renderer globals and HUD profile.
Set `reallocate_texture_bank` in the capture profile to select this path
through the ordinary launcher provider. The default value of zero restores
the captured bank. The launcher regression exercises both modes and retries
after a rejected pool pointer.
The rebuilt path verifies the captured bank before allocating the replacement.
It retains the original descriptor bytes for subsequent work-RAM checks,
since the native allocation addresses can differ. The retail regression
updates and renders a moved snapshot through the rebuilt session and rejects
an altered source descriptor.

### Debug New Game capture source

Set `FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR` to the external directory containing
the pinned Japanese New Game control dump, then enable Nexus debugging with
`--debug`. The directory must contain `wram-hi.bin`, `vdp1-vram.bin`,
`vdp2-vram.bin`, `vdp2-cram.bin` and `vdp2-registers.bin`. The loader checks
the exact size and hash of each file. An invalid configured capture blocks
New Game with `blocked-scene`. The files are read without modification.

The debug source supplies the observed initial LEV01 renderer state. The
launcher authenticates the loaded level and captured texture bank, rebuilds
the bank in the validated pool, and renders using the live native party pose.
The leader marker follows the current scene queue. The original source
capture remains external to the repository.

This source supports the pinned Japanese LEV01 start only. It retains the
captured projection and display globals until a verified update is supplied.
It does not establish full frame parity, live HUD statistics, other levels,
or an automatic native implementation of the Saturn startup state.
The retail integration test enables the source with the environment variable,
starts through the ordinary launcher, moves the player, and checks all four
party sizes for changes outside the HUD region.

The public M11 launch path also supports the initialized empty party. In this
case the compositor clears captured panel slots using the verified blank tile
and omits the leader marker. Recruiting a champion restores the corresponding
source-backed panel and marker. The real-data `m11_nexus_retail_start_real`
test exercises title input, New Game, the empty viewport, and keyboard and
mouse movement after a test-only recruitment. It also cycles the leader
through all four recruited slots and checks that the resulting pixel changes
stay within the HUD. Set
`FIRESTAFF_NEXUS_LAUNCHER_FIXTURE_DIR` to the extracted retail data directory
and configure the capture and HUD assets as described above.

The empty HUD uses the captured page's blank tile as its background.
An independent empty-party hardware capture is still needed to verify its
appearance against the original.

## Runtime camera input check

With `--debug`, the native Nexus pose receipt reports the level, cell,
cardinal direction, continuous heading, height, subcell offsets and most
recent travel status. The game-action receipt uses the native cell and
cardinal direction after the pose is bound. The cardinal direction can remain
unchanged while the continuous camera turns.

Run `tests/test_nexus_v1_runtime_camera_input.sh <firestaff> <writable-dir>`
with `FIRESTAFF_NEXUS_CUE`, `FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR` and
`FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR` pointing to the verified retail
fixtures. The CLI probe exercises the mouse movement pad, keyboard turn
and forward movement at a 320 by 224 window size. It checks the native
heading and subcell movement. The check uses the debug scene provider and
does not establish automatic scene binding for ordinary launches.

The held movement path also checks the configured primary and secondary
movement bindings after the usual directional keys. The optional
`tests/test_nexus_v1_runtime_custom_motion.sh` regression uses Xvfb and
xdotool with the same capture variables. It binds forward to Y and checks
that movement repeats while the key is held and stops after release.

## Retail texture upload corpus

`nexus_scene_texture_corpus_real` checks the native upload path against the
Structure2 decoder for every descriptor in the 16 hash-verified Japanese
retail levels. The corpus contains 1,678 textures, including 1,553 indexed
textures and 287 palette references without a new palette offset. The test
checks uploaded image bytes, palette words, descriptor dimensions and allocation
sizes. It includes the six-pixel-wide LEV05 descriptor 92. The upload addresses
are test placements, so this check does not establish level allocator history
or scene rendering parity.

## Source-derived VDP1 viewport geometry

Gameplay session installation derives the centered VDP1 origin and system
clip from the authenticated DM.BIN viewport constants and the active VDP1
register shadows. It checks the supplied raster geometry against that result.
User clipping, palette selection and command ordering remain independently
bound. The cold-game regression checks the derived 160,112 origin and 319,223
system clip and starts a native scene from the verified debug capture.

The viewport raster derivation uses the retail VDP1 control-field writers at
`060837be`, `060837fc` and `06083832` for local, system and user clipping
commands. The writer preserves packet fields owned by the allocator and linker.
The caller still supplies the active coordinates and command order. The
regression checks the user-clip fields against the cold capture coordinates
and verifies that a changed source literal leaves the packet untouched.
Executed control packets update the shared raster state in bus byte order.
Local coordinates use signed 13-bit values and clip coordinates use unsigned
13-bit values. The regression checks that a local-coordinate update preserves
the preceding user clip and that skipped commands leave the state unchanged.

Scene refresh also derives VDP1 geometry and the even/odd coordinate selector
from the current RAM shadows. Unsupported register modes reject the refresh
before changing the installed scene. The cold-game regression exercises a
private FBCR shadow change, renders the updated scene, and checks that an
unsupported mode preserves the previous frame.

For reallocated gameplay banks, the Gouraud table is reconstructed from the
verified DM.BIN levels at offset `0x3a180`. Its destination is the second
reserved pool pointer at `06095230`, validated against the initialized pool
layout. Reallocated texture resources start with a fresh VRAM image. The
texture loader populates the image and palette regions from DGN data.
Other reserved regions remain zero in this texture-owned image. When an
original VDP1 image is supplied, its texture bank is checked independently
during installation. Reallocation also accepts a missing VDP1 image and
builds the bank from the verified DGN and work-RAM layout. The cold capture
test exercises both paths. It clears the table and modifies the first command
slot in a private copy, then checks all 128 restored words and the untouched
fresh slot in the installed bank. The scene globals and VDP2 display still
come from the authenticated capture in this test.

The NBG2 name initializer models the retail fill at `060380bc` for layer two.
It reads the destination and blank name from DM.BIN at `0604b90c` and
`0604b948`, then writes the first 4096 bytes of the name page. The remaining
page and character data retain their existing owners. The cold capture
regression poisons that span and verifies the restored bytes against the
authentic VDP2 image.

Verified gameplay sessions also use this fill when preparing the HUD. Before
reinitializing, the renderer checks every name outside the active panel slots
against the retail blank name. It retains the existing page if any other names
are present, then uploads the active panels normally. The cold capture test
checks both panel replacement and rejection of an incompatible page.

The retail STABG character bank occupies `0x64000..0x705bf` in the
verified gameplay captures. Pattern names reference the original tile IDs
relative to that bank and preserve the source horizontal flip bit. The HUD
uses these names when the complete resident bank matches the source. The
bank initializer can restore all 791 tiles in a caller-reserved span. The
frame-300 regression checks the entire VRAM image after restoring the bank
and both captured panel maps.

Gameplay profiles may reserve the bank with `initialize_stabg_tiles`. Verified
session installation and capture updates then restore it from STABG before
identifying panels. The cold-start regression corrupts the input bank and
checks that the session restores it without modifying the caller's memory.
The HUD also regenerates occupied panel names from STABG in these profiles.
The frame-300 regression erases the captured names and compares the resulting
composition with the original frame.

The viewport records the party values used in each successful HUD render.
The game tick requests a redraw when health, stamina, mana, their maxima,
portrait, liveness, leader, party membership or the dash icon changes. The
cold-start regression changes health without issuing a movement command and
checks that the next tick updates the composed frame.
The viewport also records the live placement, height and heading used for the
last successful frame. A pose change requests a redraw on the next tick even
when no movement command was queued. The regression changes the heading and
checks the resulting frame against the preceding one.

The pinned gameplay profiles also initialize the 224-word back table at
`0x7f000` using the retail DM.BIN initialization endpoint. Installation and
capture updates require BKTA `8003:f800`. The cold-start test poisons the table
and verifies restoration against the capture. Profiles with a changing back
table must leave `initialize_back_table` disabled.
