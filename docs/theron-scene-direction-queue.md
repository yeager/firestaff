# Theron direction return and input queue ownership

The $D26B entry clears $2911 with LDA #0 and STA $2911. The
direction-dispatch path can later replace it at $D57E. The queue
selector reads $2911 on its applicable $CCD5 path.

The initialization adapter projects the $2911 clear at $D26B entry.
The caller owns the rest of $D26B and the direction-dispatch writes.
At the supported $D2F9 return, the return adapter resumes the
existing $D26B and joypad post-processing projection. If it reaches
$CC4D, it dispatches the queue using the live sprite's $2911 shadow.
The remaining pending and queue shadows come from the caller.
IRQ aliases are refreshed after post-processing. Invalid inputs leave
the supplied state unchanged.

The adapter does not schedule an IRQ or execute other $D26B paths.
The host still needs a source-owned CPU/scan timing boundary and live
input state. Divide scratch and CPU registers remain caller-owned.

The media-gated test checks the entry clear and compares the composed
return with its component projections over held-input bytes, pending
states, queue equality and arithmetic modes on JP and US BIN and ISO.
