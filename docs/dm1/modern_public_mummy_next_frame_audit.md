# Public PC34 first-Mummy next-frame audit

The opt-in `m11_dm1_pc34_next_mummy_frame_audit` follows the unchanged
original-media Hall, CHANI, first-door, first-Mummy inputs to T447. As with
the existing T447 art fixture, it bypasses only two preexisting HoC plate and
hurt-audio assertions in this diagnostic mode; the normal combat test retains
them. It then advances the public source clock through idle ticks without
changing the party, creature, or game state.

At T448, the next public frame retains C04 owner `0x10a9`, native graphic
613, absolute rectangle `(80,62) 64×82`, mirror 0, and depth-palette checksum
`91b980b6`. Its projected bank-16 RGBA bytes match T447 exactly. All 1,880
opaque projected pixels match the final T448 Classic RGB frame and use VGA
bank 16. The test stops successfully after a bounded 64 idle ticks; through
T511, the recorded graphic, rectangle, mirror, and palette checksum do not
change. It does **not** establish that the source creature Aspect or final
bitmap bytes are unchanged at every intervening tick, and it does not claim
a second animation/depth pose.

The T447 source floor-item receipt also identifies Thing `0xdc1d` in map 1
cell `(6,3,3)`, graphic 500, destination `(110,99) 17×3`; projected RGBA
copy succeeds. This is diagnostic context for the combined T447 button,
Mummy, and floor-item ordering work.

ReDMCSB `DUNVIEW.C` F0115 owns the creature bitmap and G0221/G0222 depth
palette; `VIDEODRV.C` F8161/F8151 presents C007 through VGA bank 16.
`GROUP.C` F0179 may update source Aspect on later ticks, but this bounded
presentation receipt does not map that state to another visible bitmap.
Other turns attempted after T447 made the Mummy receipt absent, and a forward
step was blocked; those observations are not a validated alternate route.
The live Modern creature gate remains closed.
