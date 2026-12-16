# Theron startup BAT waits

The startup display reaches two $4526/$452C waits around the BAT copy.
The adapter binds each wait to the current startup display phase and its
authenticated regional source. Enter enables IRQs, and the separate timer
sample allows an IRQ before the first read. Polling a changed timer restores
the prior IRQ-enable state and advances the matching BAT phase.

The caller owns IRQ delivery, other IRQ work and DMA cycles. A pending
wait leaves the display phase unchanged. The adapter does not infer a host
frequency or deliver interrupts. The boot media test exercises both waits
with the real regional source and completes the intervening VDC DMA.
