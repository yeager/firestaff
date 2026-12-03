# JP map-locator data-read analyzer (2026-12-03)

## Purpose

`scripts/analyze_theron_jp_map_locator_context.py` validates byte-level reads
from the authentic Japanese Rev. 1 Track 02 locator table. It joins captured
reads to the preceding `$50D2` or `$50D6` instruction context, verifies the
pointer-plus-Y effective address, checks HuC6280 MPR3 logical-to-physical
mapping, and compares each read value with the authenticated source bytes.

The source BIN is identified by its 8,102,640-byte size, MD5
`b7afb338ad31be1025b53f9aff12d73a`, and SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`. The
114-byte table spans logical `$6A91-$6B02`; its raw Track 02 offset is
`0xB1061`, and its SHA-256 is
`30fd48219520053e4588aecc357bd211a6c3a3f3cb217dfb40c41544426431db`. The
instrumented MPR3 `$74` window maps these bytes to physical
`0x0E8A91-0x0E8B02`.

## Evidence boundary

The analyzer fails on missing or truncated read rows, malformed mappings,
non-monotonic event order, missing same-frame reader context, a pointer-plus-Y
mismatch, or a byte mismatch against the authentic JP image. A pass establishes
only that the captured CPU read and effective address agree with this source
table. It does not identify which loaded source copy supplied the executed
reader, interpret the table entries, or prove active-map selection, pose,
tile, gameplay, or native parity.

The movement-context instrumenter now emits `map_locator_list_read` rows from
the mapped `$6A91-$6B02` span only while `$50D2` or `$50D6` is the current
instruction PC, MPR3 is `$74`, and the logical-to-physical mapping agrees. The
observer has a separate counter and truncation marker. Its structural test
applies the source instrumenter twice to check that the patch is idempotent.
The existing cold run 1 predates this observer and recorded no such rows; its
rejected handoff remains bounded negative evidence only. No accepted gameplay
capture with joined locator reads is currently documented. A capture must
retain both reader-context and data-read rows without quota truncation before
the analyzer can report a positive result.

## Tooling checks

The schema tests use a tiny byte fixture created in a temporary directory; it
is test tooling data and is not game evidence. With authentic media available,
set `THERON_TRACK02_BIN` to the user-owned JP Rev. 1 Track 02 BIN to include
source-projection checks. No game media is stored in this repository.
