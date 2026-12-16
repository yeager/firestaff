# Bitmap upload transaction

The bounded $B9A1–$B9FC path selects direct upload or VDC readback,
then applies the source masks and $BA05 buffer mutation when required.
The transaction uses the caller's mapped zero-page and bitmap buffer.
The direct path preserves the buffer. The readback path writes the
32 returned bytes before the mask and buffer stores.

The adapter requires binary arithmetic and ordinary non-failing bus
callbacks. Readback requires a mapped initial MARR, $B1 below eight
and a nonempty mutation within the eight-row buffer. Unsupported inputs
are rejected before device or bus writes. CPU flags, IRQ timing, MPR
ownership and the preceding destination calculation remain caller-owned.

The transaction test exercises direct upload, the initial latch
readback, a clipped readback and invalid boundaries. Individual source
and private trace checks cover the selection, readback, mutation and
partial upload helpers. This transaction has no production frame
scheduler binding yet.
