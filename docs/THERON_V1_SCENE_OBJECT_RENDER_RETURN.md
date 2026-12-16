# Theron object render return

The bounded JP $6A:D83E/$D8CB path covers object stages 2 through 5
after the $6E:CF91 call. $D8CB calls $D69C with the stage and direction.
$D69C saves its local registers through $68:453A. When the direction
bounds are nonzero, $68:5B97 compares direction+1 with $DB. If unequal,
$B9 becomes zero and the stage greater than one returns at $D6C2.
The saved $B8 is restored. With $B8 zero, $D8CB skips $68:5BA3 and
$D8DD increments $2926 modulo 256.

The helper admits only that early-return path. It updates the supplied
counter and leaves all other state to its caller. Other stages, zero
bounds, nonzero $B8, and a matching $DB are rejected without changes.
It does not draw the world or model the remaining $D69C branches.

Private cold JP tracing observed stages 5, 4 and 3, direction 0,
$DB=0, bounds $00AF and $B8=0 at $D8CB. The trace reached $D69C,
$D6B1 and $D8DD for each stage without reaching $D791. The source
instruction checks authenticate the route and counter increment.
The standalone test accepts `bin <JP raw track>` or
`iso <JP normalized ISO>` and exercises the observed inputs, counter
wrap and unsupported branches.
