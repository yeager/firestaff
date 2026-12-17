# Stage-two startup CD fade

At $4011 the authenticated JP/US bootstrap calls $E02D after CLA.
The System Card 3 vector jumps to $F379. Its AND #$0F, STA $180F,
RTS sequence writes the low nibble to the CD fade register and
returns to $4014. The next LDA #1 and STA $FF lead to $4018,
the unexecuted JSR $E0D8. The service uses caller-owned live I/O
and needs no BIOS image at runtime.

The reference System Card 3 headered image has MD5
ff1a674273fe3540ccef576376407d1d and body MD5
38179df8f4ac870017db21ebcbf53114. The vector and service
instructions were checked in that image. The published
[BIOS method index](https://stum.de/2025/pcenginebiosoffsets/)
identifies $E02D as CD_FADE. The native projection writes through
the mapped bus at $180F. Its device owner determines actual gain
and hardware timing.

The caller supplies CPU, memory, clock and IRQ ownership. Each step
reports base instruction cycles. Device subcycles and interrupt
sampling remain caller owned. The service PCs are a bounded projection
and cannot execute arbitrary BIOS code. The tests authenticate regional
game media and use an explicit hardware fixture, including failed I/O
and a corrupted return frame. They stop before $E0D8.
