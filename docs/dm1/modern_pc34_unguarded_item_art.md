# Original PC34 unguarded floor-item art

A bounded original PC34 map-0 scan found a source-visible floor item in the
current Modern eligibility cone at controlled party pose `(1,16,W)`. The
unmodified dungeon owns JUNK Thing `0xe8f2`, absolute cell 3, at `(0,16)`.
F0115 selects GRAPHICS.DAT graphic 527 and draws its native `27×10` indexed
bitmap at source-screen `(72,119)` with transparent index 10. Its source plan
has scale index `-1`, scale units 32, depth palette index 0, and no mirror.

The focused original-media test checks the source Thing and cell, the
no-sensor visible cone used by the Modern host, the exact F0115 plan, and a
bounded RGBA copy. It compares all 129 opaque source pixels with the final
`0x10` viewport bank and active original RGB8 palette; all 129 match. The
copy returns alpha zero for source index 10 and rejects an undersized buffer.

This establishes an art and palette handoff for one guard-eligible source
item, but it does not yet establish a matching Modern 3D billboard transform.
At the current Modern camera `(1.5,16.5,W)` with horizontal FOV `1.10`, the
generic source-cell position projects about 13 preview pixels left of the
doubled source bitmap center. A tuned position and size could match this one
view, while the original C2500/F0115 source uses discrete view-square sizes.
Modern continues to use its neutral item material until a live opt-in
preview can verify the same Thing, camera, occlusion, HUD, and input together.
