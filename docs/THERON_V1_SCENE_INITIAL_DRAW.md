# Theron initial scene drawing

The bounded initial draw composes the source-ordered $C807/$C710
bands with the $C81E/$C85D intervening calls. The caller supplies
the live stage slots, previous stage, neighbor flags, and the
direction and $2CFB bytes at the intervening boundary.

Only the path with a zero first $2CFB entry is supported. A preflight
pass checks the complete sequence before the live VDC observer sees
any writes. The stage and neighbor flags are committed in source order.

The media test compares a hash of the ordered VWR stream and the resulting
VRAM with the individual operations for every bounded stage and direction.
It uses authenticated regional Track 02 images. The separate
intervening capture test compares the cold JP stream with original
execution. This composition does not derive all live scene state or
publish a complete frame.
