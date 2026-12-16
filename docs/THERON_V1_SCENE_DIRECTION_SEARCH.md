# Theron direction search boundary

JP $D479 / US $D487 forms $CE from bit 0 of $2EBA and bits
7..1 of $2E3A, sets $290E to zero, and calls $D4EC / $D4FA.
The source repeats with increasing $290E on a negative result.
Zero returns immediately. A positive result compares $CD and
$CE, returning one when $CD >= $CE.

Otherwise the code starts at $290E=19 and searches downward.
Zero and negative results repeat the second search. A positive
result below $CE returns one. Otherwise the difference is
saved on the CPU stack and $290D/$290E are copied to
$20CB/$20CC. The third search decrements $290E, repeating on
negative results. A zero result restores the saved pair and
tail-calls the source check. A positive result at or above
$CE replaces the saved difference and repeats. Below $CE,
the previous difference is loaded into $CE and compared with
the absolute difference. A smaller difference returns one.
Otherwise the saved pair is restored and the tail check runs.

Each request represents one caller-owned $D4EC / $D4FA call.
Supply its post-call memory and N/Z outcome before resuming.
The caller must bound the number of requests. The helper
models stack distance privately and exposes source scratch
bytes. It does not implement the check or establish live
movement. The tests authenticate JP/US BIN and ISO instruction
windows and exercise boundary comparisons and search phases.
