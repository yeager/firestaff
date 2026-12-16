# Theron JP scene record bounds

The bounded bridge follows the JP path observed during the cold replay at
frame 4232. It accepts the source descriptor's packed word and the independent
stage offset supplied by the caller. It does not choose a descriptor or
advance a stage.

At $6A:CBE4 the caller loads $82 and calls $6D:DA6D. At $6A:CBEE
it calls $6C:D55F with X loaded from $BA. The $6D:DAA5 sequence
calls $68:535A, adds $71D8 to its returned X/Y, and maps bank $75
into the $6000 window. $68:535A reads the word at ($3A)+2 and
shifts it right three bits. The mode $82 path leaves ASCII newlines
as $0A when copying the record into $27F3. This bridge admits only
single-byte ASCII through the bounds fields and stays within the mapped
bank and the 8-bit source index range.

$6C:D55F copies three newline-terminated fields, skips two bytes after
the third newline at $D596, and invokes $D4BA three times with Y=4.
Each byte is reduced by $41 with byte wrapping and accumulated by
four-bit shifts. The stores at $D59D and the following two blocks
duplicate each decoded low and high byte at the corresponding stage
offset from $2977. The existing bounds helper performs these stores.

The observed source starts at bank $75:$71D8 (JP user-data offset
$9C9D8). The first decoded values are $00AF, $05DC and $0032. The
trace showed $BB=0 at the bounds call. The test deliberately uses a
different stage offset to verify address projection independently.

$68:5C8C loads indexed string pointers from bank $73 and calls a
NUL-terminated copier. It was absent from the cold frame's trace and
is outside this bridge. The US code has relocated addresses and a
different record layout. The JP bridge rejects the US identity until
its producer mapping is established.
