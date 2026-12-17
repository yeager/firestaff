# Direction refresh subroutine

The authenticated regional Track 02 bank $6B contains JP $D312–$D324
(US $D320–$D332) and JP $D440–$D46C (US $D44E–$D47A). The reader checks
both complete instruction windows and the existing input-action source.
The first window tests the three pending bytes with OR, returns if any
are nonzero, and branches to the second window if $2DFA is nonzero.
The second clears mode and repeat, clamps the X low byte to at least
$2E, and writes Y=$DE and flags=0 if flag bit 0 is set or Y is at least
$DE. US shifts the relevant $2DFA and $2E addresses by one.

Otherwise $D325 (US $D333) calls $D4EC (US $D4FA). The caller must
execute that routine and update live state before resuming. The existing
direction gate then models $D328–$D352 (US $D336–$D360). Its exits are
$D353/$D361 or $D343/$D351, the latter jumping to $D3BC/$D3CA for
another external check. Neither is a subroutine return. Execute the
remaining source path before finishing the enclosing $D2F9 refresh.
Only the direct return routes may immediately finish that refresh.

The helper shares pad and sprite shadows with the IRQ; other listed
bytes are caller-owned. It does not schedule IRQs, execute external
calls, or establish that a particular live invocation occurs.
The optional test requires the four private Track 02 inputs named
FIRESTAFF_THERON_TRACK02_{JP_RAW,JP_ISO,US_RAW,US_ISO}. No game bytes are stored
outside the small instruction checks.
