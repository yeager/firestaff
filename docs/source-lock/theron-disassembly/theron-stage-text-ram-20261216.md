# Stage text RAM and measurement

The JP $6C:D55F path calls $5D97 with $BB, then copies the
three newline-terminated fields from $27F3. $D56B..$D578
writes the first field through $8A/$8B and replaces its newline
with zero. $D57B..$D594 writes the next two fields through
$8C/$8D, replacing the intermediate newline and terminating
the result. The bridge preserves the final RAM bytes outside
those writes. It does not expose intermediate bus writes.

The authenticated type-2 record points to bank $75 through
$71D8 + (packed >> 3), with the plain-text mode bits clear.
The existing JP record projection provides the selected packed
word. This bridge retains the first three fields for records
that fit the four 8-byte name slots and four 20-byte auxiliary
slots. Eight of the seventeen entries are supported. Other
source encodings and overflowing fields are rejected.

Bank $6E:DDB3 selects the two pointer words from $DDF1/$DDF9.
$DDC9..$DDEF scans both NUL-terminated strings. In binary mode
the resulting $A0/$A2 are lengths and $A1/$A3 are six times
those lengths for the bounded slots. The bridge reports these
values. Other CPU state remains caller-owned.

$D4BA reads four bytes from $27F3,X, subtracts $41 and
accumulates with four-bit shifts. The existing record bounds
projection and this bounded digit helper cover $41..$50.

The cold JP trace at frame 4232 writes THERON to $2D14,
writes newline at $2D1A and replaces it with zero. At frame
4234 $6E:DDF0 reports pointers $2D14/$2D34 and
$A0..$A3 = $06,$24,$00,$00. Captures remain private.

The RAM draw bridge measures the live slot and passes its terminated
name to the regional cursor and compact renderer. The auxiliary
measurement remains available for the source caller.
