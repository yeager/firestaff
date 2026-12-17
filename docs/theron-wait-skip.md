# Source wait loop cycle accounting

JP $452B / US $4531 is CMP $28B7 followed by BEQ to the CMP.
For a stable timer equal to the saved LDA result, CMP absolute takes
five CPU cycles and the taken branch takes four. Each complete iteration
returns to the same instruction with C and Z set and N clear.

Cycle counts follow HuC6280 absolute CMP and taken relative BEQ.
The existing source reader verifies the regional instruction bytes.
At the final BEQ's last cycle, the interrupt status latch samples
the post-CMP P. The caller must update its CPU interrupt-sampling
latches and advance its hardware clock over the returned interval.

The bounded skip consumes whole nine-cycle iterations only. The caller
must establish an uninterrupted horizon and advance the hardware by the
returned cycles. It must handle any remaining cycles, IRQ sampling,
timer changes and bus stalls at the real boundary. The helper supplies no
wall-clock rate and cannot establish the horizon itself. It is not a
general CPU executor or an IRQ scheduler.
