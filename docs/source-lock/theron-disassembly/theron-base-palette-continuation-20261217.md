# Theron base palette nonzero continuation

At $6A:C1D1 the nonzero mapped record branches to $C1E4 in both
regions. The 53-byte span $C1E4..$C218 has SHA-256
`721387996cbc8b37178358d361cb295595a1bed742282779b04e15c30f13cf72`
in JP and `23d2d7fc8b77c820319cff5b634639dbe441a78a7bfa4be1598254dfc2eb3e2a`
in US. The reader checks the complete regional instruction bytes.

$C1E4 loads X=3 and $C1E6 stores X in $BB. Each pass calls
$5B60, $5BC6, loads X from $BB and calls $58E0. The BEQ uses
the returned Z flag. The nonzero path calls $52A1 and stores A
at $B1,X; the zero path stores zero there. $C1FE loads A=0,
then $C200 calls $5B62 and $5BC6, loads X from $BB and
calls $58E0 again. The same conditional call/store targets $B5,X.
$C216 decrements X and branches to $C1E6 while nonnegative.
The fallthrough at $C219 sorts and calculates the selection.
US substitutes $5B62, $5BC8, $58E2 and $52A6 for the respective
first, shared, predicate and value calls. Its second setup call
is $5B64.

The continuation requests each external call in order. The caller
executes it and supplies returned A/X/Z, live $BB and live $B1..$B8.
The caller owns other CPU state, MPR mapping, IRQ delivery and any
external side effects. Stores outside the eight slots and a second
store that changes the loop index are rejected. The helper does not
execute or infer the external subroutines. After the loop, use the
existing selector calculation and pass its Y to
`theron_v1_palette_schedule_base_index` with the live table and bank.
The schedule advances only after the bounded copy succeeds.

The existing selector and schedule tests authenticate JP/US BIN/ISO
source and exercise controlled external returns, both branch outcomes,
invalid indices and the schedule handoff. They do not establish the
live values produced by the external calls or actual IRQ timing.
