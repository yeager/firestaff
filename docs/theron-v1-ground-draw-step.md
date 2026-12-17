# Ground drawing continuation

The ground command owner can execute a pending DRAW with
`theron_v1_scene_ground_commands_draw_step`. Each call executes one
$C522 tile. When $C525 ends a row, the object renderer executes the
supported $C529 callback and resumes $C52E. It returns DRAW for the
next tile or hands the completed object's return PC to the ground
handler. The handler may request another draw.

The callback's A comes from the advanced $21. Y comes from $81 after
a nonempty transfer and $20 after the empty $C612 path. The cold JP
flag audit verified the first byte at $C618 against entry to $C6C3 for
64 windows, with 61 nonempty and 3 empty. The private trace SHA256 is
`8385a1aeca8da0d305dd69c61b6e4ed0a886e9d338e0c33d8f769baeabb0cf23`.
All 64 A/Y handoffs matched. The capture uses CPU-local Y.

The caller supplies the live bus, MPR mapping callbacks and VDC. This
adapter does not construct world scratch, schedule IRQs, or replace
the separate $C81E/$C85D glyph and rectangle operations. The cold boot
publication path still requires a source-owned live scene state before
it can invoke the ground command owner.
