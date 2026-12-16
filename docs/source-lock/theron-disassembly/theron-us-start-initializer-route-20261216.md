# US Akutuba initializer and first teleporter

The authenticated US raw Track 02 BIN has the initializer at user-data
offset $821F3. It writes 1, 0 and 0 to $3F, $40 and $41 through
`A9 01 85 3F A2 00 86 40 A0 00 84 41`. The sequence recurs at
$40000-byte intervals across seven quest banks. The JP initializer
has the same values at its own source offset.

The US candidate overlay at normalized user-data base $82000 has
the same party-mask initialization, coordinate transfer and
self-link/chain branch structure as the JP candidate. The US calls
at $C25D, $C27A, $C2C6, $C2CA and $C2D5 target $5393, $53A6,
$53AB, $53B2 and $45E3 respectively. The projected inline
return resumes at $C2DA and branches to $C328.

The US Akutuba source map has dimensions 5 by 7, tile $B8 at
(0,0), and tile $B4 at (2,3). The first ground word is $0400.
After 31 door records the first teleporter is `00 08 62 74 00 00`,
matching the JP record. The native route uses the existing resolver
and checks its resulting (2,3), facing 1 and same-level transition
before recording US provenance.

The seven US quest banks share the checked initializer and destination
copy. Their first maps and pads match the bounded route, with $08 in
the first link byte of quest 7. The native test checks all seven
quests against the authenticated BIN and full ISO.

The source verifier checks the complete US identity and these source
anchors. The static overlay projection does not prove the live US MPR
mapping or a captured US startup execution. The route applies to
direct level-zero startup for the seven quests. It does not establish a general
startup policy, all initializer side effects or full gameplay parity.
