# Theron direction coordinates

The authenticated $D515 setup selects a pointer from the regional table.
The $D539 loop reads C9, CA and a control byte through that pointer.
$FF repeats, zero returns and other values continue to the next source
branch. The bounded projection requires the caller's live MPR3 window and
the entry value at $D515.

The tests check all twelve table entries in authentic JP and US media.
They establish the result conditional on bank $6B and the supplied entry.
They do not establish that the scene selected that bank or entry, or that
the subsequent collision checks accepted movement. Live source state and
the remaining branches are still caller-owned.
