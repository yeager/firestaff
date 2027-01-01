# Optional DM1 Modern geometric viewport

Selecting DM1 V2.2 Modern enables the geometric CPU scene by default.
`FIRESTAFF_DM1_MODERN_3D=0` disables it; `=1` also enables the opt-in
V2.1 preview. Ordinary V2.2 selection also requests eligible GPU rendering
and presentation. Explicit GPU settings retain control. Source-owned draws
retain their per-pose guards and CPU fallback.

For ordinary V2.2 selection with `FIRESTAFF_DM1_MODERN_3D` unset,
unset source ownership, source surface, general static ownership,
wall ornament, floor receipt, creature draw, and projectile draw flags now
request their guarded paths in PC 3.4, Atari ST 1.x, Amiga 2.x and Amiga 3.6
(`dm1_modern_source_admission.h`). Explicit scene selection preserves the
previous diagnostic defaults. Explicit feature settings retain control.
Unsupported editions and unrepresented source draws fall back to Classic.

`FIRESTAFF_DM1_MODERN_3D=1` enables the geometric scene in DM1 Modern
presentation (`V2.1` or `V2.2`) when the live source viewport contains only
supported bare wall/corridor geometry. The source framebuffer continues to
own game input and HUD. The preview renders the 224×136 viewport at 2× and
composites it into a 640×400 presentation frame. Original presentation and
all other games retain their existing render paths.

The host reads the current dungeon map and party pose. It declines the
geometric view when a visible nearby tile is a door, pit, stair, teleporter,
fake wall, or contains a visible source thing. Invisible sensors alone do not
force a fallback. This keeps incomplete object coverage from displaying an
empty walkable corridor over a source-owned obstacle. Texture and material
bindings are provisional; this is a geometric preview, not finished art.

An original-PC34-media native launch with the opt-in flag and a 640×400
on-screen right-arrow click rendered a geometric wall viewport at party pose
`(map0,1,3,W)`. The same click with the flag disabled reached the same pose
and retained the classic viewport. The HUD uses the existing EPX 2× indexed
expansion before compositing; the right HUD/control strip (x448–639,
all 400 rows) had zero differing pixels across the two presented frames.
The other bands outside the 3D viewport were not included in that count.
A 58-frame local offscreen timing sample
of the full geometric render, composition, texture upload and present
measured 12.52 ms median and 17.96 ms maximum at 640×400. These values
depend on the local host and do not include full scene objects or final
texture assets.

## Original Hall floor-item guard

A public-input replay of the original PC34 media recruited the C127 champion,
waited for the Hall pressure plate to open its door, and reached party pose
`(map0, 4,14,S)`. The source square `(4,15)` is `0x38` and contains scroll
thing `0x5c00`. The Modern prefilter also encounters textstring thing `0x0803`
(`THING_TYPE_TEXTSTRING=2`) at `(7,16)`, which lies in its nearby visibility
region. Textstring presentation has not been validated for this scene, so the
host keeps the source viewport. CPU Modern, explicit GPU Modern, and classic
640×400 presented captures at this pose were pixel identical, including the
HUD (full-frame RGB mean absolute error 0). This verifies fallback behavior;
it does not verify a Modern creature or floor-item rendering frame.

Source viewport construction in `m11_game_view.c` maps TextStrings to
inscription ornaments only on wall-like squares; corridor TextStrings instead
serve party-entry text. A temporary corridor-only guard skip confirmed that
`0x0803` cannot supply viewport pixels at this pose, but exposed a second
nearby guard: wall TextString `0xc86b` at `(5,17)` on raw wall square `0x11`.
That wall may supply visible inscription art. The skip was not retained, and
the Hall scroll stays on the classic path until wall TextString ownership is
validated.
The PC34 wall/dynamic probe can exercise V2.2 defaults with
`FIRESTAFF_DM1_WALL_DYNAMIC_PROBE=1` and
`FIRESTAFF_DM1_WALL_DYNAMIC_DEFAULT_PROBE=1`. Leave the Modern source
and 3D overrides unset. The probe checks exact wall and dynamic ownership
at three original-media poses.

The original-media `FIRESTAFF_TEST_DM1_DEFAULT_GPU_PROBE=1` check verifies
that default GPU rendering invokes the callback and that a rejected callback
falls back to the CPU. GPU presentation still requires a separately eligible
frame.
