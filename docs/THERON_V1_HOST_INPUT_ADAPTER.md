# Theron host input adapter

The native SDL view already maps keys and a host-drawn twelve-cell mouse
panel to Firestaff input tokens. Viewport mouse clicks have no proven
source-owned hit-test consumer. The new pad adapter provides a separate
path for hosts that own held controller state. It is not connected to
SDL or the live IRQ scheduler by this patch.

JP $44B0 and US $44B6 write $01, $03 and $01 to $1000, read the
direction nibble, write $00 and read the button nibble. The game shifts
the first sample, combines it with the second and inverts the byte.
The adapter supplies those two active-low samples from held controls
and can call the existing source latch. Source $44DF..$44E5 (US six
bytes later) can jump to $E000 when the low four buttons are all set.
The caller owns key binding, polling cadence and subsequent IRQ dispatch.
The existing source handler owns its repeat and button-II behavior.

The optional PCE mouse port models the reference peripheral's relative
motion, active-low button read, nibble shift and CLR latch timing.
Its behavior is based on Mednafen 1.32.1
src/pce/input/mouse.cpp, PCE_Input_Mouse::Update, Write and Read.
The source game has no demonstrated live mouse-port consumer in the
current evidence. This port is not attached to gameplay or SDL.
The $C1DF/$C39E code is a cursor/rectangle path and cannot by itself
establish hardware mouse polling or viewport click semantics.

Tests cover every held pad byte against the existing source latch,
authentic JP and US BIN/ISO polling instructions, and mouse packet,
clamping, timing, button and invalid-time behavior. The mouse tests
check the peripheral model and do not establish original game use.
