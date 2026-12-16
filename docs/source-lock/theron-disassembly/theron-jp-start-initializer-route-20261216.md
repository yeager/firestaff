# JP Akutuba initial pose and coordinate teleporter

The cold JP trace records writes at CPU $41F2, $41F6 and $41FA
to zero-page $3F/$40/$41 with values 1/0/0. The source bytes at
normalized user-data offset $819F0 are `A9 01 85 3F A2 00 86 40
A0 00 84 41`. This sequence also appears in the six following
$40000-byte banks. The $C1FC copy transfers the initialized coordinates
to the party. At (0,0) the JP map byte is $B8 and the source coordinate
teleporter record is `00 08 62 74 00 00`. The $C2AF copy transfers
destination coordinates (2,3). The destination's $B4 square is closed.
The $C2C6–$C2D5 path uses $53A9 and $53B0 to extract the absolute
flag and rotation from record byte $74. Absolute rotation is 1.
The observed initial $3F=1 also establishes the initialized direction.
The $27F1 value observed in a later rendering trace comes from $37
scratch and does not establish a saved party direction.

The private cold trace SHA-256 is
`68a5350843765d1b7f046fe95b385f505e19255c4cba816e7a5b66ed963e1959`.
The source verifier accepts the authenticated JP raw Track 02 through
`FIRESTAFF_THERON_TRACK02_JP_RAW`. Its source offsets are in the
normalized 2048-byte user-data stream. An optional executable argument
also checks the native initialization path. The C test additionally
accepts the authenticated JP ISO projection and US raw media.

The native route initially covered direct verified JP Akutuba startup. It
checks the source identity, map squares and exact teleporter record,
then uses the existing coordinate resolver and consumes the pending
same-level transition without ticking the world. The resulting level
pose carries a distinct provenance value. The bounded projection now
also covers the six other quest banks after checking their first map
and pad. Quest 7 has $08 in the first link byte. The cold execution
evidence remains specific to Akutuba. This does not establish a
general startup policy, all initializer side effects, original UI or
sound behavior, or a full save-game state.
