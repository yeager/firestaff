# Modern wide alcove contents

ReDMCSB DUNVIEW.C F0107 and DUNGEON.C F0149 identify the three
alcove ornaments. Only a front-wall alcove invokes F0115 with the
zero cell order. F0115 draws C05–C10 objects from the absolute cell
opposite the viewing direction, using G2029, G2030, G0217 and G0223
for the C2548 zone, scale and pile shifts. The center-lane chest
selects its adjacent alcove graphic.

The wide path projects these source images onto the front wall plane,
clips them to that wall and orders them in the source list order.
The depth bias separates the image layers from the wall. Extra lateral
cells use the nearest source lane. Objects with a scanned DM1 model
(`csb_v22_gl_scan.c`) are drawn as that model at the same zone and width,
leaning towards the party and flattened just in front of the wall. They cast
no shadow, not even on the shelf. A lit or unlit torch, the chest and other
graphics without a scan stay planar, and so does everything with
`FIRESTAFF_CSB_MODERN_STONE=0`. The rest is a planar presentation of the
source image, with an approximate shelf depth, and does not provide
individually modeled 3D objects. Alcove projectiles and explosions
remain unsupported and cause a fallback. Groups are not drawn by
the alcove pass.

Focused F31E/J graphics tests compare source zones, scaled dimensions,
shifted C696 origins, projection and facing admission for all seven
source front slots, four headings and six object classes. Controlled
F31E/J OpenGL tests use an original object record and a constructed
alcove, compare CPU readback with the shared texture, and check wrong
cell and ordinary wall suppression. They do not establish natural
encounter parity or original-emulator pixel equivalence.
