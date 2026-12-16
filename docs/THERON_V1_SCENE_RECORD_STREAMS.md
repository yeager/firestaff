# Theron scene record streams

This projection preserves the $82-mode decoded bytes for all seventeen
type-2 descriptor table entries. It authenticates the complete JP or US
track through the existing regional snapshot reader. The caller retains
ownership of selecting a record and deciding how its contents are used.

For JP, $6D:DA6D maps the source bank after $68:535A extracts the
descriptor word and shifts it right three bits. The loop at $6D:DABB
copies literal bytes to $27F3, copying a second byte for a high-bit
lead byte. A zero lead byte ends the stream. The final stores write two
zero bytes in $82 mode.

For US, $6D:DB9F uses $68:535F to clear the low three bits and shift
right twice. The $6D:DBDF..DC89 loop expands three five-bit symbols
per little-endian word. Symbols 29 and 30 select the one-byte and
four-byte dictionaries at $75:7450. Symbol 31 ends decoding when it
is not a dictionary argument. $6D:DC8B..DCA7 writes the two zero
bytes for mode $82. Both readers reserve space for these final stores
and reject streams exceeding the bounded output or input window.

The lengths exclude the terminators. The newline count and
`first_three_fit` classify the byte lengths of the first three
newline-delimited fields against the 8-byte and 20-byte stage slots.
This classification does not establish that the descriptor contains
stage bounds or that the stage-copy path is appropriate for it.
Several message records have fewer than three newlines. The original
$6C:D56B copy loops search for newlines and do not stop at NUL, so
these records cannot safely be treated as stage records.

The source-backed corpus test checks every decoded stream against
independently computed lengths, newline counts and byte fingerprints
from the authenticated BINs, and repeats against the equivalent ISOs.
The first cold-record copy and measurement have separate trace tests.

The boot profile retains the authenticated regional streams before the
temporary media buffer is released. Selection and presentation remain
separate responsibilities.
