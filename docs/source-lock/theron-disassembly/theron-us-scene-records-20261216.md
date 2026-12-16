# Theron US scene records

The US raw Track 02 identity is `f23601102138f87c33025877767ebf76`.
The reader authenticates the complete image and checks the relevant
instruction spans before publishing a retained projection. It supports the
authenticated US BIN and full ISO. CloneCD and other identities remain
outside this reader.

The user-data bank base for this US image is $82000. The $44ED helper
adds $00 (assumed $68) and maps MPR3. At $6A:CBDF the caller follows
$36/$37 until type 2 using $68:5111 and $68:517E. The $68:514B address
helper uses the tables at $74:69B7, $69C7, $69D7 and $69E7. Their
first four strides are 4, 6, 4 and 8, bases $750F, $758B, $7723 and
$7767, and bank selectors $0C. The spans stop at the next base and
then at $8000. These are storage bounds, not asserted object counts.

The $6A:CBF7 call passes mode $82 through the inline far-call
trampoline to $6D:DB9F. $68:512F selects a type-2 descriptor.
$68:535F masks the low three bits of the word at descriptor offset 2
and shifts twice. $6D:DBDF adds the result to $71D8, maps bank $75
and reads packed symbols. Each little-endian word contains three
five-bit symbols, most significant first. Values 0–25 produce A–Z,
26 produces a space, 27 a period, 28 the mode's newline ($0A),
29 a single dictionary byte and 30 up to four dictionary bytes.
The dictionary begins at $75:7450. Value 31 ends decoding when
it is not a dictionary argument.

$6C:D55F copies three newline-terminated fields and skips two
bytes after the third newline. $6C:D4BA reads each of three
four-byte values. $6C:D59D and the following stores duplicate each
low/high byte into the stage-offset table. The bounded reader accepts
only A–P in the twelve value positions and keeps at most 256 output
bytes. It does not model arbitrary text output or source index wrap.

The authentic US BIN yields eight supported type-2 records among
the 17 projected entries. The first is THERON with values $00AF,
$05DC and $0032. The remaining nine do not satisfy this bounded
three-field contract. The caller owns the initial handle, stage offset,
live object chains and gameplay selection. No runtime trigger is inferred.

The initial-ground join accepts the authenticated US BIN world and retained
US scene snapshot. It uses the ground-reference ordinal from the original
column-major map layout and passes the selected word to the US record
reader. It preserves output buffers on failure. The join does not infer a
live scene selection or a graphics dispatch. The source-backed test compares
all map coordinates with the bounded reader and checks selected results
against the original image.
