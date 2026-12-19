# Nexus gameplay scene sessions

The native viewport can render a source-bound scene through an engine-owned
session. The session owns its texture allocations, projection and raster
workspace, frame, transforms, and copies of the camera matrices and scene
settings, display descriptor, command state, HUD marker, and material remap
bytes. Installation checks
the current level's source receipt and byte identity. The first frame is
rendered before publication. A failed installation leaves the existing session
in place.

The caller supplies the scene, HUD, and VRAM allocator state for the same
verified scene. Referenced display memory, packet state, shading, HUD assets,
and optional scanline snapshots must remain valid for the session's lifetime.
The VRAM seed and level header are copied during installation. The viewport
binds the current party and recalculates the camera and light direction each
frame.

When both HUD asset pointers are unset, session installation binds the engine's
STABG panels and MENU.BPK leader marker. The binding checks the canonical
STABG source against the loaded surface and requires all eight panel maps.
The caller still supplies the verified marker display state and VRAM placement.
The resource pointers remain owned by the engine.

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
word. The VDP1 command width decoded from that word is zero, so the scene
rasterizer still rejects it as a drawable texture. The real-data test cycles
the texture resources through LEV01 to LEV15 and back to LEV01 using a
title-capture allocator seed. Set `FIRESTAFF_NEXUS_TEXTURE_CYCLE_LEVEL01`
to the canonical LEV01.DGN path with the remaining retail levels alongside it
to enable this test.
