# Source wait instruction boundary

The regional wait's CMP absolute takes five CPU cycles. BEQ takes four
when taken and two when not taken. The HuC6280 reference's LastCycle
samples interrupt state before its final cycle. The hardware callback
owns this sampling and advances the final cycle before returning the
actual boundary arbitration sample. The live timer is read after that
cycle for CMP.

One step executes only CMP or BEQ. It stops before PLP or at an accepted
IRQ boundary. A VDC IRQ reserves the existing host IRQ owner. The caller
must execute the CPU interrupt entry, System Card dispatch and return
with its live stack and mapping. No IRQ frame or handler execution is
invented. Other IRQ vectors remain caller-owned.

Callbacks must advance the real hardware, including stalls, and preserve
the source CPU and wait state. The API does not provide a host clock,
a general CPU executor or an IRQ timing guarantee.
