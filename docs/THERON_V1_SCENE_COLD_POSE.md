# Theron cold initializer pose

The authenticated JP $68:41EC / US $68:41EF initializer writes
$00 to $3E, $01 to $3F and $00 to $40/$41. It then increments
the regional counter and calls the next startup routine. The
source reader checks these instructions against the complete
JP/US BIN or ISO and retains their immediate pose values.

The cold JP trace observed $3F/$40/$41 = 01/00/00 at
$6A:CB9A in frame 4232, with gate $2DF7=1, $2DF9=0,
$DA=0 and seed $2942. Its current-square lookup returned
$0400 and selected the $0800 record. The teleport wrote the
separate 2/3 pose at frame 4238. The native initialized
gameplay world already contains 2/3/1 after its teleport
projection. The two poses belong to distinct phases.

The projection does not establish that the initializer values
still hold at an arbitrary later gate. The caller must establish
the cold startup route and gate state. For the observed route,
pass the returned x/y explicitly to the existing regional stage
preparation or initial ground lookup, and direction to the stage
owner. Bind the world to the same authenticated media. Leave
the gameplay world unchanged. A live or resumed scene requires
its own current-pose state.

The helper does not execute the gate, timer, teleport or drawing.
The tests authenticate all four media forms and check the
initializer values. Live US gate timing is unverified.
