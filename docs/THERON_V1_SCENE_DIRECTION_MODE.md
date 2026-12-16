# Theron direction mode dispatch

At JP $D3AB / US $D3B9 the selected byte is stored at $290D.
Mode 5 takes a separate branch and is deferred without changing
the helper state. Other nonzero, non-$FF selections continue into
the caller-owned $D479 / $D487 check. A nonzero check result
returns at $D419 / $D427. A zero result continues at $D3C8 /
$D3D6, copying the current $290D/$290E bytes to $290F/$2910.

The next instructions take the high nibble of $28B8 and index
$D616 / $D624. A negative table byte selects the fallback
X=3 at $D3E3 / $D3F1. Otherwise the byte indexes
$D471 / $D47F to obtain X for the next $D3F9 / $D407 call.
The fallback search and subsequent calls remain caller-owned.

The helper requires the check's post-call state and Z flag.
It does not execute the check, search candidates or commit
movement. The source reader authenticates regional BIN and ISO
media and retains the two small source tables. Tests cover every
input byte and selected mode, including the deferred branch.
