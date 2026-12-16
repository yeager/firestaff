# Theron cold scene startup transition

The JP cold replay records the seed writes at $68:4650/$465A/$465D,
then $68:421D clears $DA. $6E:DDAF sets $2DF7 to 1 after
$2DF3..$2DF6 receive $FF. At $6A:CB9A the gate reads
enabled=1, busy=0, count=0 and seed $2942. Two calls to
$68:4661 advance the seed to $84E8 and $621A before
$6A:CBFD sets $2DF9=1 and $CC00 increments $DA.
$CD8C clears busy on the next captured frame.

The startup seed routine reads $28B7 twice. The capture's
seed is consistent with samples $00/$00. The samples themselves
were not captured. Interrupts can occur between reads. The
existing timer helper preserves the carry between the additions.
The trace also does not establish a universal absence of other
RNG consumers or the complete ownership of the busy clear.

The US source has the corresponding $2DF8/$2DFA addresses,
$68:4650 seed routine, $68:4667 RNG and $6A:CC10/$CC13
count transition. The source reader checks the regional code
against the authenticated JP or US BIN/ISO. No US live capture
is claimed.

The bounded wrapper accepts the caller's two timer samples,
observed gate seed, busy and direction, stage memory, world
and override. It admits the cold path only when the seed from
the samples equals the gate seed. It projects the $DA reset,
enable write and successful first stage allocation. Other
source events and intervening RNG advances remain caller-owned.
Failure leaves the state and receipt unchanged.

The optional trace checker accepts the write and gate TSV files
from the opt-in private Mednafen probe. The recorded write
SHA-256 was d5b0ff411cc00c686051c6c8e86377ec9b023d0f8c2d3c4a6926f89f8cff6ce2
and the gate SHA-256 was
0d94a67a199d228712bb15130c5dd56630afe46b7bfb7e1bac3f595a01e10eb2.
The checker validates the observed sequence and physical addresses.
It cannot authenticate the emulator or media from the TSV alone.
