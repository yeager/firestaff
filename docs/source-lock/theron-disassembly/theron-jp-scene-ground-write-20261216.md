# Theron JP scene ground writes

The cold JP replay records three writes to physical bank $74 at frame
4233. The first two are $6E:CC56/CC5B to logical $77A3/$77A4,
writing $FE/$FF. The third is $6A:CDEB to $77A5, writing $00.
The detailed trace records $36/$37=$FFFE and $B7=$77A3 at the
first two writes. At the third it records $36/$37=$CC02 and
$3A/$3B=$77A3. The first predecessor handle is not captured
by that trace. $CC02 is an equivalent type-3 handle for the
observed address using the initial table values.

At $6E:CC39..CC5B the source resolves a predecessor with $5142,
saves its pointer, obtains the candidate's next word through
$5179, restores the predecessor bank and writes the next word
low byte first. The candidate's later $FFFE write is outside this
helper. The caller must establish the list walk and supply the
resolved predecessor and successor.

At $6A:CDDB..CDEB the source tests the handle type. The type-3
path resolves the handle through $5142, reads byte 2 and stores
that byte AND $80. The helper supports type 3 only. Both operations
read the live $69E3/$69F3/$6A03/$6A13 tables through MPR3
mapped to base+$0C. The source multiplies the ten-bit index by
the stride, adds the 16-bit base, and maps the target bank plus
the live zero-page bank base. Targets crossing the bank boundary
are rejected. Table and target views may alias, as they do in
the observed replay. The caller owns live memory and scheduling.

The optional `FIRESTAFF_THERON_GROUND_WRITE_TRACE` test input
is the private six-column CPU write trace. The test compares the
three ordered $74 writes to the source-derived projections. It
requires authentic JP Track 02 through
`FIRESTAFF_THERON_TRACK02_JP_RAW`. The replay covers one cold
input sequence and does not establish a general live list state.
