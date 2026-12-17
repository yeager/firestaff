# Theron directional source flow

The bounded flow composes the mode-zero $D26B, $D5C1, $D2F9 and
$D312 projections with the existing joypad and command queue continuation.
The caller supplies the live IRQ, source shadows, mapped page 3 and
$2923. On $D26B entry, $44E7 maps $00+3 into MPR3, so the supplied
page must represent that resulting mapping.

A $D4EC route requires the caller to publish its effects and resume the
direction gate. The resulting $D353 or $D3BC route remains caller-owned.
After the entire $D312 call returns, the caller supplies the current page
and counter to resume the display and IRQ. A $CCBE route hands control to
the existing command continuation. The flow does not execute those external
routines or schedule interrupts.

Controlled tests compare the composed path with the individual source
projections using authenticated regional media. Live CPU scheduling and
world movement still require their source-owned producers.

The M11 physical-pad entry samples the current held keyboard/mouse observation
at the caller-owned pad IRQ boundary. It binds that sample to the mapped
pad port and executes the physical pad and IRQ tail. An inactive view or
invalid observation leaves the IRQ untouched. Native scheduling of this
entry remains a separate requirement.
