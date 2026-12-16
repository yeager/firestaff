# Theron US scene stage ownership

The authenticated US $6A:CBAD path checks the gate bytes $2DF8,
$2DFA and $DA. The successful $CBF7 call uses mode $82 for
the regional text decoder. $CC0A invokes $68:4248, which reads
the same $267C gate and three words as the JP override routine.
The following instructions increment the stage count and set
the busy byte from the source stage index.

US $6C:D3D7 clears the stage's four-byte-stride arrays.
$D507 calls $68:5B42 for direction selection, and $D52A calls
$68:4667 twice for the two randomized words. The RNG instruction
sequence matches the JP routine. $D55F stores bounds at
$2978/$297C and the corresponding later rows. $D5DD..D6A9
uses the same operations as the JP post helper with the US
stage-array addresses shifted by one. The index routine at
$68:5B8F has the same byte arithmetic as the JP routine.

The source reader authenticates the complete US BIN or ISO
through the retained payload reader, then checks instruction
span fingerprints for the regional paths above. The composition
uses the shared bounded init, word, bounds and post helpers.
It accepts caller-owned gate values, direction, random seed,
override bytes and an initial world from the same US media.
The logical slot field names follow the shared JP helper.

The party adapter binds the current native square after checking the US
identity label. The source $3F byte remains caller-owned.

The test checks the eight supported initial squares, gate failure,
two sequential allocations, the override and primitive results
with both identities. No US runtime trace establishes the live
trigger or complete side effects. The projection omits unmodeled
scratch writes, live chain mutations and drawing dispatch. It
rejects decimal mode and leaves outputs unchanged on failure.
