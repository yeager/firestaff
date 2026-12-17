# Theron cold background palette publication

The background source copies 32 bytes from $6BF7 to $28BC and 32
from $6C57 to $28DC. It changes $28EC/$28ED to $0082, then queues
32 colors from $28BC at VCE $10. After the wait, JP $D9E9 / US $DA24
changes $28CE/$28CF to $0082. The source pointer remains $28BC,
so the next 16 colors at VCE $30 repeat the first block with word 9
replaced. The native helper applies these transfers in order.

The US frame-5135 reference has VCE indices $10..$3F last written
by $68:4375 at frames 2950 and 2951. These 48 final colors match
the corrected source projection. Their little-endian FNV-1a 64
digest is `8b2be51770c29df1`. The native test checks the digest
for US BIN and ISO and checks the individual transfers for JP/US.
This comparison does not establish full palette, IRQ or frame parity.

The private VCE and owner capture identities are pinned in
`tests/test_theron_v1_us_cold_palette_reference.py`. Set
`FIRESTAFF_THERON_US_COLD_FRAME_OWNER_DIR` to the capture directory
and run that script with Python 3 to verify the reference. It returns
77 if the directory is unset. No captured colors or media are bundled.
