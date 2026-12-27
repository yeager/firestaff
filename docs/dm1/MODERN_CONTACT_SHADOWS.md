# Modern floor contacts

`primitiveContactShadowStrength` defaults to zero. The progressive Modern
DM1 presenter sets it to 0.6. CPU and OpenGL restrict contact shading to
visible upward-facing floor samples. World-space contacts must also match the
floor plane, so a lower pit floor cannot receive the same contact. These
passes leave gameplay state, geometry, visibility and input unchanged.

For meshes, the renderer projects the lowest posed vertices onto the
floor along the camera ray. A broad shadow covers the stance. Mummies,
skeletons, Trolins and Demons have distinct left and right soles on
opposite sides of the mesh's local X axis throughout the sampled poses.
Each sole gets a smaller soft contact. Where two contacts overlap, the
stronger contribution wins. Other meshes retain one contact. Primitives
without mesh bounds use the broad light-directed projection.

OpenGL stores two ellipses per primitive in a bounded texture. An unused
ellipse has zero radii. The GPU adapter applies contacts to its linear HDR
target before temporal resolve. The CPU path can also apply the same
projection to HDR readback. Both paths approximate floor shading with
ellipses and do not trace the caster silhouette onto adjacent surfaces.

## Two-foot projection checks

The contact test compares independently transformed sole centers over
four meshes, sixteen animation phases, two attack states and four
facings. A separate 448×272 test isolates floor receivers under the
Mummy by adding the caster after rasterization. On RadeonSI the CPU
and GL red-channel samples were 54/54 and 57/57 under the soles, and
89/88 between them at full strength. The floor retained 20%, 23% and
62% of its linear red component at those positions.

A controlled original-media PC34 test used the Chani mirror and open
door at map 1 (6,0,S). The near G613 comparison changed only the
foot region, within x=373–522 and y=559–591 in the 1280×800 output.
That original world-space comparison left the distant G819 frame
byte-identical in both renderers.

## First Mummy at the open grate

In the [live combat route](modern_source_local_light.md#first-mummy-encounter)
group `0x10a9` crosses the first corridor on map 1 as the party watches
from (6,0,S). In the 224×136 viewport the rear G822 soles end at y≈72,
too close to the horizon for the world-space guard. The front G819
soles end near y=85. The ray from the camera through their center hits
the floor at z=5.90, inside a solid cell. F0098 still paints G78 beneath
both pairs of feet.

For these two authenticated corridor draws the renderers project the
bottom 0.18 units of the posed mesh into the jittered viewport. They
center a soft ellipse on each sole's bottom edge, with radii of 70%
of the projected width and 40% of the projected height. The whole
bounding box of each ellipse must be visible restored G78. A hidden
texel, a non-floor owner, an unverified door frame or a second model
disables this projection. Only upward-facing floor samples receive
shading. There is no broad shadow in this approximation. G613 keeps
its world-space contact and the original solid-cell and pit checks.

A local 1280×800 comparison against the previous code presented every
tick from 413 through 448. At tick 415 the new shadows changed 202 CPU
and 207 OpenGL pixels. At tick 427 they changed 567 and 569 respectively.
Both feet stayed darker than the lit strip between them on each of the
31 G822/G819 ticks, including the four dark ticks. The original indexed
screen, ownership mask and palette stayed byte-identical across the run.
Both renderers also preserved the complete output before the Mummy
appeared and on the three G613 ticks.

The real-media combat test checks both feet
against the gap with and without torchlight at G819 and with torchlight
at G822. The synthetic contact test checks receiver rejection and
jittered positioning at every supported even scale from 2 to 12.

After [stepping into the doorway](modern_general_static_ownership.md#stepping-into-the-first-doorway),
the party stands on the open grate at (6,1,S). D1 no longer draws
a door frame. At tick 417 G823 shows the rear of the Mummy at (6,3).
For this pose the open threshold square `0x98`, the corridor square
and the verified item and wall writers replace the frame check.
The same floor and visibility checks still apply to both sole patches.
The synthetic test also exercises this pose across scales 2 to 12.

With the same mesh and camera, adding the two sole contacts changed
494 CPU and 488 OpenGL pixels in the 1280 × 800 frame. On the right
foot the CPU red average fell from 144 to 113 and OpenGL from 144 to
113. The gap stayed at 136 in both. G613 at ticks 427 and 447 retained
its world-space contact and identical output in each renderer.

## Oitu profiles

ReDMCSB `DUNVIEW.C` F0115, lines 5321–5327 and 5529–5533 in the I34E
and I34M path, mirrors the side image at direction delta 1. The G654
profile and its scaled derivatives share the mesh reflection flag.
Reflecting the local X center of the low vertices before facing and
camera projection keeps the single soft contact under the mirrored
stance. Its radii are unchanged.

The controlled 448×272 floor test checks all four facings and compares
the reflected shadow with an independently translated plain caster.
On RadeonSI, 12,750 floor pixels changed when the profile was mirrored.
The mean absolute difference between CPU and GL on those pixels was
0.037 per RGB channel on an 8-bit scale.

In ten controlled PC34 map 11 views per renderer, only (25,13,W) and
(26,13,W) changed, by at most eight levels per channel. In the isolated
(24,13,W) view, the projected X center moved from 21.83560 to 21.95795.
Both centers land in a solid cell, so that shadow remains suppressed.
The east-facing control and the front and rear views also stayed
byte-identical. These checks cover selected poses and floor receivers.

## Shadows across procedural floor joints

The built-in Modern floor normal map tilts the lighting normal along
each joint. Where the Y component dipped below 0.9, the previous
receiver test left a bright line across the shadow. For a grounded
mesh over this stone, the renderer now accepts an upward-facing sample
only on the floor material and within 0.05 world units of the physical
floor. The original 0.9 cutoff still applies to custom normal maps and
casters without a ground footprint. Geometry, normal maps and shadow
strength are unchanged.

The isolated G654 stance above gained 492 shaded joint samples on the
local 448×272 run. The test compares CPU shading of GL attachments with
direct GL presentation and with the separate linear HDR contact pass.
It also rejects a wall sample, a displaced surface, a downward normal,
an unsupported normal map and a caster without mesh bounds.

A controlled English PC34 view at map 11 (26,13,W) uses magical light
99 for LIGHT0. In 7,332 source-owned floor samples through the Oitu
shadow, the CPU previously showed 26 isolated highlights and OpenGL
showed 19. Both now show zero. This check counts a red channel more
than 14 levels above both horizontal neighbours on the 1280×800
canvas. It measures the observed gaps in this view.

## Earlier single-item fixture

The 448×272 hidden OpenGL fixture finds 3,554 affected floor pixels in each renderer with complete coverage overlap for one item. It also checks the CPU path for all three primitive kinds. A local software GL run measured the shared overlay itself at about 0.11 ms for one primitive; cost scales with primitive count. Full frame timing varies with driver warmup and readback.
