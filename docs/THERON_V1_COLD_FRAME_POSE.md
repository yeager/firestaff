# Cold native frame pose

Cold scene publication binds the viewport snapshot to its source world,
dungeon, level, party position and facing. The production boot renderer
invalidates the snapshot when any of those values change. Returning to the
old pose cannot restore it. A new successful native publication is required.

Other native producers publish an unbound frame and retain their existing
contracts. Captured VDC viewports retain their separate ownership. M11 clears
the output when the boot renderer rejects a frame.

This check covers pose changes only. Changes to objects, text or other
world state at the same pose still require a live scene update and a new
publication. The check does not schedule rendering or implement that update.
