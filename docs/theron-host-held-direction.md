# Held desktop direction input

The retail manual documents Button II plus Left/Right for turning.
The desktop's unmodified Left/Right bindings represent side-step
directions. The dedicated turn bindings and turn panel cells represent
the corresponding Button II chord. Forward and backward retain their
physical direction bits.

The observer combines all currently held keyboard directions with the
held primary mouse panel cell and the independently held Button II
modifier. The existing physical bit mapper supplies direction bits.
The observer clears the sample when focus or the active dungeon
context is lost. Mouse panel geometry remains desktop UI geometry.

This observation does not schedule an IRQ, execute movement, synthesize
Button I, or replace the existing click and keyboard command handlers.
The native IRQ owner must consume a current valid snapshot only at its
source pad-poll boundary. A standalone Button II is a held bit and does
not directly issue a world command. Other buttons and gamepad ownership
remain outside this adapter. Combined directions follow the source
consumer's behavior.

With `--debug`, changes to the observed sample are printed as
`theron-host-held`. The receipt explicitly reports that source IRQ sampling
is unbound. Host observation changes do not advance the source clock.
