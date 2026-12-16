# Input idle continuation

The input dispatch can reach $D41A/$D428 directly when its selected
value is zero. The current-direction check can reach the same address
when its result is zero. The adapter composes those two entries with
the source-verified idle dispatch.

At $D41A/$D428, zero $DB clears the mode and repeat counter and
normalizes the sprite shadows. Nonzero $DB selects a mode and jumps
to $D479/$D487. The adapter initializes the existing search state at
that boundary, including the sprite-derived values. A selected zero
or $FF is still passed to the source search initializer. Subsequent
checks may reject those modes.

The caller supplies the live $DB and visibility bytes, the mapped
MPR3 bank and any special-check inputs. The current-check receipt
changes only when that check was executed. Other routes and invalid
inputs leave all outputs unchanged. The caller owns the preceding
direction gate, IRQ timing and subsequent search. No movement or
collision result is produced.
