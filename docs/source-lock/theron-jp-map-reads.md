# Theron JP map read observation

The private PCE Fast read observer recorded the original CPU's indexed
map reads. The logged PC $4FD4 is the instruction pointer after the
load. For map index 1, the mapped bank was $74 and the logical map
base was $6B26. The original source starts at Track 02 user offset
$29B26. This map uses 18 by 12 cells in column-major order, with
offset `x * 12 + y`.

The observed reads at (5,0), (5,1) and (5,2) match original bytes
$30, $20 and $30 at user offsets $29B62, $29B63 and $29B64.
The raw trace SHA-256 was
`b9ce4c4d8e79590bbb2e57a3c5ef5f7f4442108e8af264cd3da79e80f3d9d93e`.
The original media and raw trace remain private.

With an independently captured read trace and the original raw JP
Track 02 BIN, run

    python3 scripts/verify_theron_map_reads_jp.py "$TRACK02_BIN" "$READ_TRACE"

The verifier checks the original BIN hash and the relevant MODE1
sector headers. Its result applies to this observed map. It makes no
claim about other maps, a level transition or a game-driven save.
