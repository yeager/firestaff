# Post-search idle continuation

The post-search fallback can jump to $D41A/$D428. The adapter
consumes that boundary using the existing authenticated idle dispatch
and synchronizes the input and sprite shadows.

With $DB zero, the source clears the mode and repeat counter and
normalizes the sprite before returning. With $DB nonzero, the
source selects a mode and tail-jumps to $D479/$D487. The adapter
initializes the search and returns SEARCH. Its eventual result
returns to the original caller of the idle path. It must not be
fed to the completed post-search continuation.

The caller supplies the live $DB and visibility bytes. The source
may select zero or $FF as the mode; the bounded direction checker
can reject a subsequent check for unsupported modes. The caller
owns IRQ timing and the search continuation. Invalid inputs leave
all outputs unchanged.
