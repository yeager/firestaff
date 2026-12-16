# Theron bounded text copy

Bank $6D $DABB..$DAF4 copies bytes through ($B7),Y into $27F3,X.
Y starts at zero. A zero lead ends the copy. A high-bit lead copies
itself and the following byte without interpreting that second byte.
A single-byte $0A increments $2876 and is replaced with $B9. X and Y
advance as bytes. At termination the routine chooses $81 when $BB is zero
and $00 otherwise. It compares $27F2,X with $B9, increments $2876 when
they differ, then stores the terminator at $27F3,X and $27F4,X.

The caller supplies the initial X, $B9, $BB and $2876. The destination
view starts at $27F2 and has at least 258 bytes so both terminator stores
fit even at X=$FF. The source view contains 1 through 256 bytes. Source,
destination and result storage must be disjoint, including in the emulated
address space. The helper rejects host overlap, truncated input and loops
without a reachable terminator. It leaves destination and result unchanged
on failure. On success it returns X, Y, A and the updated counter. CPU flags,
bank mapping, timing and memory bus accesses are outside its scope.

The source verifier checks the authenticated JP Track 02 raw SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.
Set FIRESTAFF_THERON_TRACK02_JP_RAW to the private raw track. Missing media
returns 77. Optional FIRESTAFF_THERON_V1_TEXT_COPY_WRITES selects the private
write trace with SHA-256
`5b2b7bd62952b27ab1f79d9b60f988b17ac47956e306e81b2f6913f64bb3bc26`.
Its observed ASCII prefix matches the source resource. High-bit pairs,
counter wrap and index wrap are covered by source-derived unit tests,
with no claim that the captured ASCII prefix exercises them.

The bounded helper rejects destination accesses that alias the separately
supplied $2876 counter. It leaves all outputs unchanged on rejection.
