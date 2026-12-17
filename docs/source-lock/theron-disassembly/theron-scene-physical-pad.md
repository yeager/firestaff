# Physical standard pad

The native cold bus can delegate physical $1FF000 to this single-pad
adapter. The game reads the active-low action nibble when SEL is clear
and the direction nibble when SEL is set. The host supplies the held
state in the same bit order as the existing host pad adapter. Keyboard
and mouse bindings can update that state between CPU steps.

Other addresses delegate to the supplied callbacks, allowing composition
with the video and CD I/O owners. This adapter does not implement a
multitap, six-button pad or the PC Engine mouse protocol. Host mouse
bindings can still produce ordinary gamepad actions.
