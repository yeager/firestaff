# Theron scene object handler return

The JP source reader authenticates the complete BIN or normalized ISO and checks
the handler return, far-call frame, and scan continuation. $CC80 restores the
stacked original handle. The $CA9A call uses $453A with a $09-byte scratch
frame. $453A saves $B3..$BB and $4578 restores them, including the scan
cursor $B9. The $45DD far wrapper restores MPR6 before $5D90 returns to
$CDBD. $CDBD pulls the saved Y, $CDBE writes $33, and $CDC0 increments
$B9. The comparison at $CDC4 branches to $CD9A below $1E, otherwise execution
reaches $CDC8 and the $5034 boundary.

Cold JP frame 4233 showed handles $D808, $D807, $D806. At $CC80 the temporary
$B9 was $0D, while at $5D90 it was restored to $03, $04, $05 respectively.
The next scan used $04, $05, $06. The saved Y was zero. This is one observed
route. The helper projects only the restored handle, Y, and scan decision.
It requires the original saved cursor and Y and a type-6 handle. It does not
execute the handler, emulate the stack or bank registers, or implement $5034.

## US source

The US reader checks the relocated handler and return instruction windows
against the original Track 02 bytes. The bounded type-6 return uses the
same saved-handle contract, with a separate region tag. JP and US BIN and
ISO tests reject mismatched source tags. The live renderer does not yet
execute this handler through the native startup path.
