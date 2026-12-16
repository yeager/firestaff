# Theron VDC write transport

The native write-port helper shares the HuC6270 register selection and VWR
word transfer used by the existing VRAM trace verifier. Port 0 selects a
five-bit register. Ports 2 and 3 write the low and high bytes. Selecting
register 2 stages the low byte and commits the word on the high-byte
write. Register 0 supplies the 15-bit VRAM word address. Register 5 bits
11–12 select increments of 1, 32, 64 or 128 words. The address register
wraps at 16 bits and the VRAM address uses its low 15 bits.

This is the write transport only. Display timing, reads, DMA, interrupts,
and the game-owned producers of register writes remain separate work.
The helper does not establish a native dungeon image by itself.

The existing atomic VRAM trace verifier now calls the same transport.
The bounded unit test covers register selection, word writes, address
wrapping and all four increments. The trace verifier can additionally
compare committed words against an authentic same-instant VRAM snapshot
when the private capture is available.
