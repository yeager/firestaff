# Theron scene scan resume

The JP projection composes the authenticated $CC80/$CDBD handler return
with the $CD9A slot scan. It restores the saved scan cursor, increments it,
and visits the current $2C0B/$2C83 slot arrays until a non-$FFFF handle is
found or cursor $1E is reached. The $5B8D index is four times the cursor
plus the restored direction. At $CDC8 the caller loads $32/$33 and calls
$5034. The projection stops at that call and reports the coordinates.

The handle at the ground-call boundary remains the restored handle if the
returned cursor was already $1E. If the scan skipped any empty slots,
$36/$37 contains $FFFF. A caller must supply the live slot RAM, the
pre-handler cursor and stacked Y, current $32 and restored $BA. No object
handler or ground-chain dispatch is executed here. The next item is yielded
without interpreting its type. Missing or malformed inputs leave output
unchanged.

The cold JP trace at frame 4233 returned from $D808/$D807/$D806 with cursors
$03/$04/$05 and then reached $CD9A at $04/$05/$06. The corresponding scan
trace reached $CDF4 with ground handle $CC02 at (1,0). These observations
cover one route. The unit test uses a format-only slot snapshot and checks
the source instructions against authentic JP BIN or normalized ISO.

## US source

The US scan-resume reader checks the relocated source windows and
continues the bounded slot scan with a US source tag. The original-media
tests cover both regions and representations. Live scene integration
remains open.
