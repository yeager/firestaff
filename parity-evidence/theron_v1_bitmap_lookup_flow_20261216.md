# Plain bitmap lookup and partial transfer

$C4DA computes a three-bit row count and patches jump operands at
$C715/$C716, $C718/$C719 and $CA0C/$CA0D. The plain dispatch table
at $C946/$C94E selects the loop at $C956 for zero rows or an unrolled
suffix for rows 1–7. The second-half table is at $CA0E/$CA16.

$C6EC loads MARR and MAWR from $21+$92 (low-byte addition, with
carry discarded) and $22, selects VWR, and sets $99/$9A. With bit
zero of $9B clear, the patched plain path emits 8−$92 words per
half through the $A000 lookup. The unrolled path reloads MAWR
from $99/$9A between halves. The zero-row loop advances MAWR
continuously. Both reach $C71A, which calls $CA98 if $92 is
nonzero, and then advances the source cursor and destination.

The helper requires the $C4xx patches for the current $92 to have
been installed. It supports the plain branch and binary arithmetic.
The caller owns stable mappings, non-aliasing ordinary bus memory,
CPU state and IRQ timing. The masked branch and surrounding iterator
are outside its scope.

$B959 calls $B9A1 from the separate tile iterator. The source examined
here establishes no direct call from $C957/$C96D to $B9A1.
The composition therefore covers the proven $C6EC–$C71A path
and optional $CA98 continuation.

An isolated cold JP trace captured five complete flows. Replay matched
all 16 VWR commits per flow and the final cursor, source base,
destination and $99/$9A. The trace includes nonzero words and both
the unrolled and loop paths. It does not establish US runtime behavior
or the full caller state. Regional source checks authenticate RAW
and normalized ISO data. The private trace is not distributed.

Build the standalone C tests with the lookup-flow, bitmap advance,
partial VDC and bitmap VDC sources, plus the native VDC device,
write transport, DMA, SAT DMA, VRR, background and sprite sources.
The trace test accepts the private lookup-flow TSV as its sole argument.
The source check accepts `FIRESTAFF_THERON_TRACK02_JP_RAW`,
`FIRESTAFF_THERON_TRACK02_RAW`, and the regional
`FIRESTAFF_THERON_TRACK02_{JP,US}_ISO` variables.
