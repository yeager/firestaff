# Initial scene sprite

The JP initial path at $68:4927 calls the clear and $BA4A outline list, then
$68:4950 calls $C1DF with inline bytes `C3 7E 00 82`. The US equivalent at
$68:4956 uses `AA 7C 01 82`. The sprite pointer selects relative bank 0
at $7EC3 in JP and relative bank 1 at $7CAA in US. The source header is
`02 50 5F 14 21 18` in both versions.

$C1DF/$C39E decode the source geometry and $C515/$C618 draw the source tiles.
The bounded reader admits the observed three tile records and the zero
terminator. Each tile has a mask and plane 3 data. A set bit in the tile
flags selects eight literal bytes, and a clear bit selects the $C5E1
dictionary reference. The second tile's JP reference is `0F 45` at
relative bank $0B offset $0F44, and US uses `1F B0` at relative bank $0A
offset $1FB0. Both expand to the same eight source bytes. The drawing path
is restricted to surface base $5200, stride $00C0, the observed source
geometry, and VDC increment one. It preserves destination bits selected
by the mask and ORs the source plane 3 bits.

On the cold JP capture, source VWR indices 2528–2559 and 2568–2583 are
the 48 sprite writes. Indices 2560–2567 and 2584–2591 are interleaved
$6D:D6AE..D6E9 SAT writes and are outside this helper. The $69:C93F write
at index 2535 sets $542F to $8100. A later $71:A3F2 write preserves this
bit. The native initial draw invokes the helper immediately after the
initial outline and before stage drawing. This helper does not implement
the general $C1DF sprite decoder, SAT uploads, or timing.

The optional test accepts authenticated JP/US BIN and full ISO paths in
the standard Theron media environment variables. With both
FIRESTAFF_THERON_COLD_BEFORE_VRAM and FIRESTAFF_THERON_COLD_VWR supplied,
it replays the source prefix and compares all 48 ordered writes against
the cold JP trace. The source capture uses Mednafen PCE Fast with a
capture-only VWR hook between $6B:C7DE and $6A:CE16. The input snapshot
and trace are private external fixtures. Their SHA-256 values are
`477e185bbb73344786bb09fa5e36eec7da41f75fab3719dc99df2b30ad21a4b2` and `e8e8e1ba88369cebea352cfe85623c045340524a5f5662e474c326857293d8c3` respectively.
