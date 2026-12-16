# Theron scene palette uploads

The bounded helpers project the JP $6D:D9BC and $6D:DA15 paths onto
HuC6260 palette ports. $D9BC copies 32 bytes each from $6BF7 and $6C57
to $28BC and $28DC. The routine replaces $28EC/$28ED with $82/$00,
then uploads 32 words at $010 and 16 words at $030. $DA00 selects a source
from the $DA20 table and patches $DA15, which copies 32 bytes and uploads
16 words at $000. The cold capture selected $6BF7. The $68:4359 transfer reads
($CF),Y and writes $0404/$0405, with $D1/$D2 selecting the address
and $D3 the count.

A cold JP trace joined CD LBA 3830, user offset $3F7, to $76:0BF7
and the subsequent uploads. In that capture the first source begins
at ISO offset $2E3F7 and the second at $2E457. The offsets describe
that capture only. The caller owns the live source-bank selection and
dispatch. These helpers do not infer a scene palette from a fixed
media offset. Sprite palette uploads and interrupt timing are outside
this scope.

The media test accepts the private JP ISO or BIN and checks the captured
source pair and the resulting palette entries. The caller must verify
the complete media identity before invoking the test.

The US BIN and full ISO contain corresponding routines at $D9F7 and
$DA3A. Their port writes and scratch layout agree with JP, while the
transfer helper and self-modified instruction addresses differ.
The source verifier checks both regional instruction sequences and
the palette pointer tables. US tests use authentic bytes at the
corresponding bank window as inputs. Live US palette selection remains
unverified.

The bounded $D9FF/$DA15 selector uses the six source pointers at JP
$DA20 and US $DA5B. It copies the selected 32-byte palette from a
caller-supplied mapped $6000 window into scratch and increments the
source counter afterward. VCE upload is a separate operation. The
caller owns the live selector and bank mapping.
