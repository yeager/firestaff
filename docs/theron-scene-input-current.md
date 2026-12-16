# Current-direction input check

At JP $D353 / US $D361, the input dispatch can call the current
direction check at $D3BC / $D3CA. Its return is tested for zero,
then for a clear negative flag. Zero reaches the idle boundary,
a positive result returns, and a negative result calls the search
at $D479 / $D487.

The bounded adapter composes the existing dispatch and direction
check and initializes the existing search state when needed. It
requires the live sprite and input shadows, mapped MPR3 bank and
search scratch bytes. The optional special context supplies the
additional live inputs for $FE records. Inputs must belong to the
same authenticated region. Other dispatch routes return OTHER
without changing state so the caller can handle them separately.

This adapter starts after the direction gate. It does not sample
host input, schedule an IRQ, execute the search, or commit movement.
The caller owns those boundaries and the subsequent mode handling.
