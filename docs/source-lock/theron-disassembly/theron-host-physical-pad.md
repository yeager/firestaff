# Held desktop controls and physical pad

The optional M11 sampler runs after SDL event pumping when a native owner
explicitly requests a sample. It uses the existing keyboard, gamepad and
Theron pointer-panel mappings. The owner selects the title Run, startup
selection or dungeon context from its live state. Return/Space (or the
configured Accept action) maps to Run at the title prompt and Button I during
selection. Z/Action maps to Button I and X/Back or the right mouse button to
Button II. During the dungeon, the existing desktop Accept wait shortcut stays
outside the physical pad. Left mouse activates the existing directional panel
in the dungeon and Button I during startup.

The physical pad retains its select latch across host samples. Losing focus,
leaving Theron or opening an overlay releases held controls. Source pad polling
and IRQ scheduling remain owned by the native machine. The sampler does not
synthesize a press duration or dispatch a gameplay command. The existing
compatibility observer and its input routing remain unchanged. The ordinary
launcher does not yet bind or call this native sampler.
