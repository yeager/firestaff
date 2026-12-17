# Cold CD_EXEC and local CD_READ data phase

System Card 3 (ROM SHA-256
`df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1`)
contains `$E00F JMP $EBEC`. At $EBEC–$EBF5 it copies the requested
$FA/$FB destination into $2282/$2283. $EBF6 calls $EC05 with BSR.
For the observed stage-two call at $40A4 the outer return address is
$40A6 and the BSR return address is $EBF7. The helper stops before
$EC05 with both frames on the live stack.

The caller supplies the actual CD_READ execution and RTS to $EBF8.
The source compares A to zero. A nonzero result jumps to $E0F3,
whose execution is outside this helper. A zero result loads X=$FF,
sets SP=$FF and jumps through $2282. The helper supports the observed
$4000 destination and leaves its loaded entry unexecuted.

The CD_READ source path for $FF=1 uses $EA79 and writes bytes to
`($FA),Y` at $EA9C. $EABE is a separate $FF=$FF VDC path.
The data helper supports the observed local-memory requests
of 2 sectors at $3000 and 17 sectors at $4000. It owns a single
authenticated immutable copy of Track 02. Supply the actual physical
LBA and INDEX 01 from the live TOC, and write each byte through the
live mapped bus at the authorized data event. The caller owns MPRs,
CD status, timing, IRQs, CPU register evolution in CD_READ, and
its eventual return. No service completion is synthesized.

The test uses authenticated JP/US BINs and JP ISO, checks every
transferred byte against the source, and exercises failed writes.
It composes the existing stage-two return with CD_EXEC and supplies
explicit test service results for both branches. These results test
control flow and are not a claim of observed hardware completion.
