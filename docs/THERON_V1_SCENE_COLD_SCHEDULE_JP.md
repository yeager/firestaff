# Cold JP source callback scheduling

At $68:403D the startup calls $4190. The latter increments
$2EFB at $41FC and calls the $6A:CB9A allocator through the
$4200 bank gateway. $4205 clears the mode after the allocator
returns. The first draw occurs inside this allocator.

In the private cold JP trace, $6A:CC9A saw mode $01 and called
$CD3F with A=$A0. The path reached $6A:CE07 and $6B:C7C6,
then $C807 with previous selection $FF and stage zero.
$CE55 updated the stage flag after the draw. IRQs were enabled
at the sampled boundaries and the timer advanced from $07 to
$0D while the allocator remained active. $4205 ran afterward.
The trace is private and the observed timing is not a host schedule.

The scheduling adapter keeps the source wait active across the
caller-owned $4190 callback. At the nested $4200 boundary, it
increments and retains the live mode across the allocator callback.
The callback can use the existing cold scene initialization and
$C807 draw adapters in source order. The caller executes the
intervening source work, supplies live shadows, and delivers IRQs.
The adapter does not emulate those operations or publish a frame.

After $4190 returns, the existing startup wait handles the $267C
branch and $4526 entry. Use its sample, poll and clear operations
on the embedded startup owner. Callback failure can leave source
effects in place and the schedule cannot be restarted. The
allocator mode is cleared on callback return, including failure.

The test authenticates JP and US BIN/ISO source windows, admits
JP only, and exercises nested callbacks, IRQ interleaving, duplicate
entry, failure and the separate timer wait.
