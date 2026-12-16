# Theron scene input action boundaries

The source checks cover JP and US Track 02. The caller must establish
the live bank, state and call path before invoking either helper.

At JP $471D / US $4723 the IRQ calls $D26B / $D279 with bank $6B
mapped. This entry clears $2911, selects bank $03 through the regional
$44E7/$44ED helper, and branches on $290D. A nonzero mode calls
$D2F9 / $D307. The zero-mode path uses the direction nibble and
source tables at $D616/$D624 and subsequent indexed tables. Its
sprite and bank operations remain caller-owned.

At JP $D328 / US $D336, a nonzero low input nibble branches to
$D343 / $D351. Otherwise the high nibble is compared with $2912.
An unchanged value increments $2920 with byte wrap. Values below
12 branch to the same other-input path. A changed value or an
increment reaching 12 clears $2920, stores the high nibble in
$2912 and copies $290D/$290E to $290F/$2910. Execution then
continues at $D353 / $D361. This helper stops there. The captured
JP UP replay reached $D328 and wrote $10 to $2912 at $D349.
That trace did not establish a successful movement.

The IRQ's $4772 (JP) call after $4505 maps bank $6D for $CC4D.
The first branch checks $2E06 (US $2E07). With pending state
nonzero, bit 0 of $CB can return immediately. Otherwise the code
increments the first eligible counter, $2E03 or $2E05 (US
$2E04/$2E06), then increments $2922/$2923, copies the pending
and adjacent bytes to $2E7A/$2E3A (US $2E7B/$2E3B) and clears
the pending byte. Zero pending state continues at $CC80. The
remaining queue processing is outside this helper.

The tests authenticate both BIN and ISO editions, check regional
instruction windows, exhaust the direction-gate byte inputs and
test pending-branch combinations. These checks do not establish
live selection, full movement, queue processing or SDL integration.
