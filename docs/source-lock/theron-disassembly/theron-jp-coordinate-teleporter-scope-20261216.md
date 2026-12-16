# Theron JP coordinate teleporter scope and facing

The authenticated JP Track 02 movement routine at logical $C27A copies
the packed destination into the party coordinate workspace. At $C281–$C283
the party path stores $02 in the actor mask at $B3. The shared test at
$C2DB–$C2F3 calls $5391, compares its result, and intersects the decoded
scope with the actor mask. A scope without the party bit therefore does not
move the party. The adjacent monster and object paths use different masks.

At $C344 the routine calls $53A9, saves the processor flags, calls $53B0,
and restores the flags. The conditional path adds the current facing at
$3F before masking to two bits and calling $45DD. This supports relative
rotation on the party route. The packed field layout and absolute/relative
interpretation also match the reference CSB implementation. The scope test
and movement instructions above are from Theron's own JP data.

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
