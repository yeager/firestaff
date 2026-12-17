# Theron startup instruction timing

The source sequence uses HuC6280 base instruction cycles. The opcode
and branch condition come from the live CPU and mapped source bus.
The two authenticated block transfers are 32 bytes each, so their
base cost is 17 + 6 × 32 = 209 CPU cycles.

The instruction table is documented in the
[HuC6280 instruction reference](https://github-wiki-see.page/m/uli/huc/wiki/HuC6280-Instruction-Set).
The [PC Engine CPU design document](https://zeograd.com/c_download/94/designdoc.pdf)
also lists instruction timings. The implementation excludes decimal and
transfer mode. It does not model device stalls, CPU speed, bus subcycles,
interrupt entry, or interrupt return.

The existing VBlank CMP/BEQ implementation advances its hardware callbacks
and samples IRQs. Its results report zero additional cycles. All other
successful steps report base CPU cycles for the hardware owner to advance.
The caller must supply actual mapped memory, clock and IRQ ownership.
