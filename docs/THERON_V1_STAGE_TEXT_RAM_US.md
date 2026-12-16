# Theron US stage text RAM

The US projection authenticates the complete track 02 BIN or ISO, then checks
the original instruction spans used to select, decode and copy the record.
The US ISO omits 225 sectors from the BIN user-data coordinate space. No
raw sectors are synthesized.

The US $6D:DB9F..DCxx decoder expands five-bit symbols from bank $75.
The existing record payload reader checks the decoder and resolves the three
bounds. The new reader expands the leading three newline-delimited fields
using the same dictionary rules. The $6C:D56B..D594 copy loops put the first
field in the stage name slot and concatenate the next two fields in the
auxiliary slot. Each loop replaces its final newline with zero. The four
name slots start at $2D15 with stride 8 and the auxiliary slots at $2D35
with stride 20, as selected by the $6E:DDF1/DDF9 pointer tables.

After the pointers have been selected, $6E:DDC9..DDEF measures each
zero-terminated field and writes its length and six times its length in
binary arithmetic mode. This helper models the final RAM contents and
the measurement, with caller-owned stage selection and prior RAM. It does
not emulate intermediate newline writes, CPU flags, or the full decoder
and subsequent rendering.

The authenticated US corpus has eight admitted records out of seventeen
type-2 entries. Admission requires a valid existing bounds/tail receipt,
three complete decoded fields, and room for both terminators. Other
records remain unresolved. The source copy loops have no corresponding
bounds checks, so rejecting an overflowing field is a host safety boundary.
The write helper requires a receipt and retained names from the same
authenticated media. It leaves RAM unchanged on failure.

A private PCE Fast cold run with the authenticated US track 02 and a
JP-audio test harness observed $6C:D56E/$D578 write THERON and its
terminator at $2D15..$2D1B on frame 2952. At frame 2954, the $6E:DDF0
consumer observed pointers $2D15/$2D35 and $A0..$A3 = $06,$24,$00,$00.
The optional trace arguments check these observations. Frame numbers
belong to this harness and are not game timing guarantees.
