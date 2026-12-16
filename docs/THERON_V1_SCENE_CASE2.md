# Theron scene case 2

The bounded cursor models the source order after the caller selects case 2.
It ORs $5B into the stage flag, then exposes same-stage redispatch,
$CB65, $CB73, thirty $D69C row calls, $43C5, $437E, the increment
of $2926 and $420A. The caller must complete each action before advancing
the cursor. In particular, recursive dispatch and drawing remain caller-owned.

The JP and US source verifier checks the dispatcher, case body and call
site using hash-verified original Track 02 data. Addresses in the cursor
follow the JP listing. The US verifier checks the corresponding relocated
instructions. Stage capacity is a host bound. Live flag ownership and
the remaining dispatch cases are still open.
