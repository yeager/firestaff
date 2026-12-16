# Theron JP coordinate teleporter scope and facing

For this JP Track 02 overlay, the logical address equals the raw BIN offset
minus $96820. The mapping is checked by the absolute JMP $C332 and JMP $C3E3
targets, which land on the corresponding pit and stair dispatch comparisons.

The party path stores $02 in the actor mask at $C203–$C205
(raw $A2A23, bytes A9 02 85 B3). The shared tile test begins at
$C23B (raw $A2A5B), and the open bit is tested at $C24C. The scope
decoder call at $C25D and mask intersection at $C26D–$C277
(raw $A2A7D and $A2A8D) determine whether the actor is included.
The adjacent monster and object paths use different masks.

The packed destination decode begins at $C27A (raw $A2A9A). The
coordinate TII at $C2AF copies the packed x/y pair. At $C2C6–$C2D5
(raw $A2AE6) the routine calls $53A9, saves the processor flags, calls
$53B0, and restores the flags. The conditional path adds the current
facing at $3F before masking to two bits and calling $45DD. This supports
relative rotation on the party route. The packed field layout also matches
the reference CSB implementation. The scope test and movement instructions
above are from Theron's own JP data.

The native regression uses the authentic Ak-Tu-Ba coordinate pad for four
incoming facings and changes only the decoded scope for the excluded-party
cases. This checks the host implementation against the decoded fields.
It does not establish a captured original-game movement or full rendering
parity.

Door initialization uses bit 2 of the map byte. The Theron format editor
defines this as `dm_tile_door.closed` in
[DMBUILDER6 src/tile.h](https://github.com/gbsphenx/dmbuilder/blob/7f080387adc13a5b9ea1383c0604f97c8f78c2b2/DMBUILDER6/src/tile.h#L51-L58).
The native loader preserves the independent door record fields. Opening or
closing an authenticated closed door remains gated pending evidence for
the original interaction consumer.
