# IRQ2 clear-branch continuation

When the $E74C BBR2 selects $E7B3, the source tests $F2 bits 6,
5, 4 and 3 in sequence at $E7B3/$E7C5/$E82D/$E842. A clear bit
branches to the next test or $E866. A set bit falls through to the
corresponding hardware-work block. This projection stops before that
block and does not perform controller writes.

The caller supplies the live $F2 value and owns instruction timing.
The projection requires $F2 to remain stable across these four tests.
The optional source verifier checks the original System Card MD5 and
the branch bytes. Runtime requires no ROM. The post-E98A trace contract
observes the earlier $E74C branch state, but does not establish that
every later branch is taken in a particular run. The tests exercise
all possible live byte values without claiming a captured $F2 value.
