# Theron file-manager observation

The optional Mednafen 1.32.1 patch in
[`scripts/mednafen_1.32.1_theron_file_receipt.patch`](../../scripts/mednafen_1.32.1_theron_file_receipt.patch)
observes the original dispatcher around `$DF26/$DF29` and the file manager
at `$4000/$41A2`. It leaves guest instructions and memory unchanged. It uses
Mednafen's debugger peek scope and restricts reads to the expected mapped
RAM banks. It is intended for collecting evidence with original media.

Verify the patch against a pristine source tree before applying it.

```sh
scripts/verify_mednafen_theron_file_receipt.sh /path/to/mednafen-1.32.1
scripts/verify_mednafen_theron_file_receipt.sh /path/to/configured/mednafen-1.32.1 --compile
```

Apply the patch with `patch -p1` from a separate Mednafen source copy, build
that copy, and set `FIRESTAFF_THERON_FILE_RECEIPT=1` when starting it.
The verifier checks the original CPU source SHA-256 and the resulting
source SHA-256. The optional compilation requires a configured source tree
and a C++ compiler.

The log records the request, return status, mapped data hash, entry and
write stack. The entry and write records are armed only after a successful
read of one of the two source-bound 8192-byte overlays. Their FNV-1a hashes
are `337de858` for US and `c5a76147` for JP. A missing record is inconclusive.
The existing natural JP trial did not reach the file-manager read. No
natural file-manager loading or game-driven save is established by this
instrumentation alone.

The [original English manual](https://mocagh.org/ftl/theronsquest-manual.pdf)
describes automatic saves after stage completion and simplified movement
using Button II with a direction. A mid-stage emulator state serves as
research evidence and does not establish a game-produced backup save.

## System Card creation and readback

The focused differential test creates a record using the JP source-observed
$0193-byte transfer length and an authentic backup payload prefix. It compares
the entire backup window with the original System Card instruction path, then
reads the record back through the original BM_READ path. Directory layouts
with one and three preceding records are test fixtures. This verifies the
System Card operation for those inputs. The live game file-manager caller
and a progressed save and reload remain unverified.

The original BM_READ path also reads a $0193-byte prefix of an existing
$0199-byte payload without changing the six remaining destination bytes.
The differential fixture checks this after the short write. The live game
caller still requires an observed file-manager entry and return.
