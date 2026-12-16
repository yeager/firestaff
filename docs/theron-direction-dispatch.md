# Theron direction dispatch

The authenticated regional $D54C path consumes the coordinate reader's
control byte and the live $290E value. It advances through three-byte
records, including $FF coordinate records, until the source returns.
The $D550–$D580 path also updates the sprite shadows. The zero and
negative return paths leave those shadows unchanged.

The media test covers JP and US BIN and ISO, including a multi-record
skip and regional sprite-X differences. It supplies the live bank window,
X and initial shadows. The bounded projection does not establish that the
scene selected this bank or that collision and party movement succeeded.

The direct $D4EC/$D4FA check composes the pointer setup, coordinate
dispatch and existing search or turn continuation for modes 1 through 12.
The authenticated table test drives the search to its return and checks
the turn continuation in both regions. The $D588 special case remains
unsupported. The caller supplies live MPR3 and sprite state.
