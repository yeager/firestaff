# Modern source primitive materials

The opt-in Modern host maps live ReDMCSB `THING_TYPE_PROJECTILE`,
`THING_TYPE_GROUP`, and item thing types to material IDs 3, 4, and 5.
The source thing list, group count/cells/health, and projectile record
continue to decide whether a primitive exists and where it appears.

Each of those three materials now has its own neutral 16×16 procedural
albedo, normal, and roughness map. These are placeholder surfaces. They
do not claim to reproduce source creature or item sprites. The existing
classic fallback for unsupported ornaments, sensors, and door states remains.
The admitted authored PBR+HDRI preview still replaces only wall, floor,
and door maps. Copying its candidate scene back would leave pointers into
the candidate's stack-owned object maps, so the host copies only the three
admitted material records and environment after both admissions succeed.

A focused scene render test checks deterministic maps, distinct roughness,
and a changed primitive HDR color when its maps are removed. A hidden GL
object smoke test passes. A live original-PC34 media run at map 0,
party `(1,3,W)`, 640×400 presentation, produced a pixel-identical full
frame to the previous admitted PBR+HDRI screenshot; that corridor contains
no visible source primitive and therefore does not validate live item or
creature appearance. The five-second frame-compose/present window averaged
17.77 ms, maximum 19.81 ms. The feature remains opt-in.
