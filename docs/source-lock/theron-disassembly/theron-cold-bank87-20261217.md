# Cold scene bank $87

A cold JP replay reached $C1F1 at frame 4231 with MPRs
`FF F8 68 69 6A 87 69 00`. Its caller was $68:$4167
`JSR $C1DF` with inline bytes `EC 7D 01 82`.
The original System Card copied 8192 bytes into CD RAM bank $87 at
$EA9C. Each byte equalled the immediately preceding CD data-port read.
The four sectors were LBA 3897–3900, offsets 0–2047 each. The preceding
$3840 CD_READ at frame 4198 had A=$10, X=$93, Y=$06, with return to
$3A07 (raw return $3A06). The preceding read at frame 4180 had X=$83.
The last read maps banks $84–$87.

A cold US replay independently recorded 8192 $EA9C writes to bank $87
from LBA 3393–3396, each equal to the immediately preceding data-port
read. Both captures had MPRs `FF F8 84 85 86 87 6B 00` during the
bank write. The US bank's CD-to-RAM provenance is established by the
byte trace. Its preceding command caller was not separately traced.

The ISO offset is $4F800 for both regions. Track 02-relative sectors
are $9F–$A2. In normalized raw user-data coordinates the start is
$BF800 for JP and $C0000 for US, equal to the region's code base
($81800 or $82000) plus `($87 - $68) * $2000`. The ISO conversion
subtracts 224 JP or 225 US sectors. Raw BIN conversion includes the
corresponding sector headers.

Captured SHA-256 values are
`45b90255b078a93cff7bc3585dcb3a8381b6a84e2dd81ef435abdb1c9c4ea539`
for JP and
`9a8923a2c3ac2032ad0a2829e154d3e5de820fcbefc6dc4b56bd79d969a2bf6e`
for US.

The helper projects only this observed cold transfer from hash-verified
regional Track 02 media. It does not execute BIOS, select arbitrary CD
requests, populate other banks, initialize work RAM, or establish when
a later mutable bank remains unchanged. The caller owns live storage,
mapping, write effects and timing. No game bytes are embedded.

The private probes recorded a write and preceding CD-port value for
every byte. Their text records use literal backslash-n separators.
The test compares every projected byte to the authentic media and checks
the captured FNV-1a fingerprints.

The same 16-sector transfer was captured in full. Banks $84, $85 and $86
contain 8192 bytes each from Track 02-relative sectors $93–$96,
$97–$9A and $9B–$9E respectively. JP LBA ranges are 3885–3888,
3889–3892 and 3893–3896. US ranges are 3381–3384, 3385–3388 and
3389–3392. All 32768 writes per region matched the immediately
preceding CD-port bytes. The new helper projects only the first three
banks of this transfer into caller-owned storage. It does not initialize
bank $80–$83, work RAM, or CPU timing.

The preceding transfer copied banks $80–$83 from Track 02-relative
sectors $83–$92. Each region has 32768 observed $EA9C writes, all
equal to their immediately preceding CD-port byte. The complete transfer
matches ISO offset $41800. JP LBAs were 3869–3884 and US LBAs 3365–3380.
The JP preceding $3840 call had A=$10, X=$83, Y=$06 at frame 4180.
The bounded projection does not establish a general CD command handler.

An earlier 16-sector transfer populated banks $7C–$7F from Track 02
relative sectors $73–$82. The observed $EA9C writes matched each
immediately preceding CD-port byte. The JP LBA range was 3853–3868
and the US range 3349–3364. Both captured MPRs were
`FF F8 7C 7D 7E 7F 6B 00`. The complete 32768-byte ISO slice starts
at $39800 in both regions. This projection does not establish a general
loader or the source command caller for that transfer.

The captured concatenated SHA-256 values were
`1631a774efdcfd63246532369d9ac5a32330f6acf5dd59c9f4a4e312ae859847`
for JP and
`8f0ed364de9ff063f3ef7c18fe4503debf7be733a580812f82836775bc7dc3b3`
for US.

The preceding transfer populated banks $78–$7B from relative sectors
$63–$72. The 32768 observed $EA9C writes per region matched the
immediately preceding CD-port byte. JP LBAs were 3837–3852 and US
LBAs 3333–3348, with MPRs `FF F8 78 79 7A 7B 6B 00`. Both captures
match the complete ISO slice at $31800. Its SHA-256 is
`04888f0d9cd66036c051346ece13f13cd2002829a34b8c350e1679fad443e348`
for JP and
`450acd125bd4f68bc36bcb066dba410cd5229bb04aa52f9859051f20b6f3a09d`
for US.

Bank $78 overlaps the existing JP bitmap initial-bank receipt. Its
source coordinate is $A1800 ($95800 + 6*$2000), which is the same
media slice as the cold transfer. The regression checks equality
against that owner. The two receipts describe the same initial bytes;
a live mutable bus should have a single owner for bank $78.

Banks $74–$77 were also populated by one 16-sector transfer. The
32768 $EA9C writes per region matched the immediately preceding
CD-port bytes. JP LBAs were 3821–3836 and US LBAs 3317–3332.
The observed MPRs were `FF F8 74 75 76 77 6B 00`. The complete
ISO slice begins at $29800. Its SHA-256 is
`7af1d1b9750be1e53dba26e6a332bb151eb190e0e91474101c5271a279abd95a`
for JP and
`109ae1fd6c97569aa60724aa54b09080533a8b821eb9f080c7a9f34367760bf5`
for US.

All four banks overlap the existing JP bitmap initial-bank receipt.
The regression compares each bank with that receipt. The cold projection
and bitmap receipt describe the same bytes. Live storage should retain
one mutable owner per bank.

Banks $70–$73 were populated by one 16-sector transfer. The
32768 $EA9C writes per region matched the immediately preceding
CD-port bytes. JP LBAs were 3805–3820 and US LBAs 3301–3316.
The observed MPRs were `FF F8 70 71 72 73 6B 00`. The complete
ISO slice begins at $21800. Its SHA-256 is
`ee922a9be3c35d20ffcff598c4a118f47922b1b59a093a622c57850f1e6f50f6`
for JP and
`fcf150e7480f35ff88973b67834150b9c2ffc092a87906ae2a7516f430690e11`
for US.

Banks $72–$73 overlap the existing JP bitmap initial-bank receipt.
The regression compares those banks with that receipt. The cold projection
and bitmap receipt describe the same bytes. Live storage should retain
one mutable owner per bank.

Banks $6C–$6F were populated by one 16-sector transfer. The
32768 $EA9C writes per region matched the immediately preceding
CD-port bytes. JP LBAs were 3789–3804 and US LBAs 3285–3300. The observed MPRs were
`FF F8 6C 6D 6E 6F 6B 00`. The complete ISO slice begins at $19800.
Its JP SHA-256 is
`3ce7f1a06dada93a3741d632deae0eac79588bf2c986a4e8550d8b1f4853ddbc`.
Its US SHA-256 is `0caeec4db61298f4cc3870f1f8fcf503f55ba60f57a52d5b17ccf9c3435e6145`.

Banks $68–$6B were populated by a 16-sector transfer. The 32768
$EA9C writes per region matched the immediately preceding CD-port bytes.
JP LBAs were 3773–3788 and US LBAs 3269–3284. The observed MPRs were
`FF F8 68 69 6A 6B 6B 00`. The ISO slice begins at $11800.
Its SHA-256 is `21447ddadaaa99d018bffe773c8ddb813306ccfc5b139859bdfeb220d15f34be`
for JP and `03c7eca580332755324d6604eb4c0e4eac7176f0075b35eec92e5145eadc493c`
for US.

Earlier writes to some of these banks used a different MPR mapping
and CD source. The projection represents the observed subsequent
16-sector transfer, and does not model the earlier writes or their timing.

The first observed CD writes into bank $80 cover offsets $0000–$17FF.
BIOS $EA9C writes 6144 sequential bytes from JP LBAs 4669–4671 or
US LBAs 4165–4167 with MPRs `FF F8 80 81 82 83 84 00`. Both captures
match the track-02 ISO slice at $1D1800 byte for byte. Its SHA-256 is
`e01b29fceb5adac7385b2037e30642b3b1231f88f1fc3294240d155c1c6c8168`
for JP and
`37a0006cecb34b516513c03dbada6668b2f80b5f85b68637f3519183d2f11a72`
for US.

The bootstrap receipt covers only these initial 6144 bytes. Game code
subsequently writes to banks $80–$83 before the later scene transfer.
The intervening writes and earlier overlapping CD reads require live
execution and are not represented by this receipt.

The initial bank $80 bootstrap contains a straight-line block at
$40FA–$411D. In both regions the eight stores occur at $40FA, $40FD,
$4102, $4107, $410C, $4111, $4116 and $411B before JSR $42D1.
The observed writes target the live MPR-2 bank $80. JP targets
$4EC0, $475B, $476C, $476D, $476A, $476B, $4757, $4EBE.
US targets $517B, $475B, $476C, $476D, $476A, $476B, $4757, $5179.
The projection validates all 36 live instruction bytes and returns the
ordered stores and continuation PC. The caller owns memory mapping,
bus effects, CPU flags and interrupt scheduling. Later initialization
and overlapping CD reads remain outside this block.

At $411E the bootstrap calls $42D1. Both regions clear a regional byte,
write the source pointer to direct-page $FA/$FB, set $F8 to $FF and call
BIOS $E057. The source window $42D1–$42ED is validated before either
projection. The first cold call returned A=$01 and $F8=$00 in both
captures. On A other than $FF, $42E7–$42ED stores the live $F8 value
to the regional byte, clears carry and reaches RTS. On A=$FF, the
branch reaches $42EE with carry set and Z set. The fallback, BIOS
execution, stack and timing remain owned by the caller.

The caller resumes at $4121 after the $42D1 routine. BCS and BEQ
both target $413F, which calls $4179 and resumes at $4142. The
non-taken path begins at $4125 and remains caller-owned. The bounded
route validates the two live instruction windows and accepts actual
carry and zero flags from the returning routine.

At $4179 the caller invokes $4512, which calls BIOS $E04B, then
compares $20FC with $9B and subtracts $01 and the resulting borrow
from $20FD. BMI at $417C selects $41AB or the regional zero store
at $417E. The first JP and US traces both returned FC=$DE, FD=$07,
A=$06, carry set and executed the zero store. The bounded projection
validates both live instruction windows and the RTS target. It accepts
binary arithmetic only and leaves BIOS execution, stack, timing and
other flags to the caller.

After the regional STZ, $4181 executes TII from the cleared byte to
the following byte for $0198 bytes. The captured first and last writes
match the forward overlap in JP and US. The destination ends immediately
before $505E (JP) or $5319 (US). The caller must perform each live read
and write in order. The projection provides the transfer descriptor.
At $4188–$41A7 eight immediate values are stored to direct-page $F8–$FF.
The next pending call at $41A8 targets BIOS $E051. Its effects and timing
remain caller-owned.

System Card 3 $E051 jumps to $F955, whose first call is $FC32.
The $FC32 BSR $FC49 owns mapping setup. Its $FC34–$FC41 loop compares
$8000–$8003 against $F8A9–$F8AC, in descending order. The authentic
JP and US cold traces both observed X=$03,$02,$01,$00 with A=$4D,$42,$55,$48,
then X=$FF at $FC41 and a successful return to $41AB with A=$00.
The live mapped read is authoritative. The emulator's raw FastMap
pointer for bank $F7 does not represent its CPU read handler.
The step helper validates the System Card 3 loop and reference bytes.
It leaves mapping setup, failure unwinding, heap allocation, BIOS return
and timing to the caller. The optional firmware test requires the
original 512-byte-header System Card 3 image.

The captured firmware file SHA-256, including its 512-byte header, is
`df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1`.
The optional test checks the file size and relevant instruction/reference
bytes. Verify the full-file hash separately when reproducing the capture.

The bounded mapped bus binds caller-owned storage for the PC Engine CD
configuration. Eight MPRs select 8 KiB physical banks. Banks $00–$3F
read the 256 KiB System Card ROM, $68–$87 use CD RAM, $F8–$FB mirror
the 8 KiB main RAM, and $F7 exposes the enabled 2 KiB backup RAM.
Other banks, including $FF I/O, require a device callback. The CD I/O
owner updates the backup-RAM enable latch explicitly. ROM writes are
discarded. This model excludes SuperGrafx, Arcade Card and CPU timing.
The bus does not initialize memory or synthesize the boot state.

The authentic JP/US bootstrap regression now executes the bounded
initial stores, $4179 result and 408 sequential TII bus copies against
shared live storage, then applies the direct-page parameter stores.
The supplied $4179 BIOS result is the captured cold result. Full CPU,
BIOS, CD and interrupt execution remains outside this component.
