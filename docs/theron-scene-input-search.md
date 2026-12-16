# Input search handoff

The $D479/$D487 search calls the direction checker repeatedly.
The input search adapter executes one pending check and resumes
the existing search state. It synchronizes $290D/$290E, $C7..$CA
and the sprite Y shadow with the input state. Sprite and search
shadows must match on entry.

Supply the current mapped 8192-byte MPR3 view and any live special
context on each call. The adapter retains neither. A CHECK or
TAIL_CHECK result requests another caller-scheduled step. ZERO,
ONE and TAIL_RESULT expose the returned A byte in the receipt.
The caller owns the source continuation after the search returns.

Invalid inputs leave all outputs unchanged. The caller owns IRQ
timing, bank changes and any later movement or collision decision.
The special-branch test redirects a private directory entry to an
authentic record and does not establish that the game selects it.
