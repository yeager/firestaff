# Theron scene row callback

The bounded adapter projects the observed cold scene row callback from
$C529 through the $45DD (JP) / $45E3 (US) bank trampoline and $6D:D657.
It stops at $C52E. The caller resumes the bitmap row separately.

The source reader authenticates the complete Track 02 image and verifies
the trampoline and $D657–$D6EC instruction bytes for each supported
regional BIN/ISO projection. The US callback relocates three RAM operands
by one byte. The trampoline's self-modifying target, $D4/$D5 and $D8/$D9
are written on the bus. The observed inline bytes $57,$B6 select $D657
in bank $6D when $00=$68. The original MPR6 is restored after the callback.

The callback clears $2927, updates the two source-owned rectangle records
under the original conditions, and sends the ordered VDC port writes to
the live device. It leaves CPU stack, flags, IRQ scheduling and all other
CPU execution with the caller. The bus must map MPR1 to work RAM, MPR2 to
the writable source trampoline bank and MPR6 to the source caller bank;
all bus operations and mapping changes must succeed. The adapter rejects
other inline targets and decimal mode before writing. It does not claim
general trampoline support or a complete CPU implementation.

The optional `FIRESTAFF_THERON_ROW_CALLBACK_TRACE` test consumes the
private cold JP trace from an instrumented Mednafen run. The verified
run's `plain.log` SHA-256 is
`a4cb80500b19c8f75a6844baf16e7f712332379f4cda25f7ce38aed6960543fd`.
Check that hash before using the trace. The 55 observed calls are
compared at $C530 after accounting for the caller's $C52E STZ $24.
The test compares the full captured zero page, $2900–$2EFF,
trampoline operands, restored MPR6, returned A/X/Y and eight ordered
VWR words per call. Source instruction checks also cover JP/US BIN/ISO.
There is no US live trace comparison here. The private trace and game
media are not included in the repository.

Run the standalone `test_theron_v1_scene_row_callback` with the usual
Track 02 environment variables and optionally the trace variable above.
The test exits 77 when no media paths are provided.
