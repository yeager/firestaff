# Modern DM1 depth of field

The Modern presenter focuses on the visible creature nearest the camera
centre. For the Giant Wasp, Vexirk, Trolin, Demon, Lord Chaos, Lord Order
and Grey Lord, the focus plane uses the posed eye geometry. Other creatures
use their source center. Foreground and focus-plane
pixels remain sharp, while the background receives a bounded disk filter
whose radius increases with distance. Nearer samples are rejected when
filtering the background to reduce silhouette halos. The HUD is composed
after the effect.

The CPU and OpenGL presenters use the same eight sample positions and
depth rejection. The maximum aperture radius is 3 pixels at a 448-pixel
viewport width, with a 12-pixel absolute cap at larger render sizes. With
no visible creature, the effect is inactive. Set
`FIRESTAFF_DM1_MODERN_DOF=0` to disable it.

Focus transitions use elapsed time and reset on camera cuts or after a
long interruption. The filter is a real-time far-field approximation.
It does not simulate foreground bokeh or a physical lens aperture.
The shared selector rejects creatures outside the horizontal field of view and
checks the center sight line against solid cells using the renderer's
source door-side rule. A partially visible creature may be skipped when
its center is hidden. A focused test covers a blocked corridor and both
door orientations, eye focus and competition between central and off-axis targets.
The focused CPU and offscreen OpenGL tests cover depth rejection and
presenter agreement. Full gameplay and hardware performance checks remain
open.
