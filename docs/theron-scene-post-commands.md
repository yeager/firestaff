# Theron post-command scene continuation

After the ground command parser returns DONE, $B0EC (JP) or $B16F (US)
tests $271C. A zero value invokes $A61D with inline bytes $21,$34,$01.
The immediate $FFFE handle path is projected. Other handles yield LOOKUP
with the source call target, inline address and continuation. The caller
executes that call and resumes with the actual X/Y and live RAM.

The $B075/$B0F8 predicate then reads the live $47 and $48. A match for
$47=$A0 and ($48 & $0C)=$0C enters $C188. Otherwise the next PC is the
RTS at $B103/$B186. The returned N/Z/C bits describe the predicate.
DISPLAY includes the inline data address. Call display_begin with the
live bus and RAM to project $C188's descriptor and $5981 pointer frame.
This yields $C39E with its return PC $C19A and live A/X/Y. The caller
retains the saved pointer in display_saved_pointer until the source $59A3
return completes.

The bus must expose the source code and inline bytes under the live MPR
mapping, with MPR5=$70 and MPR6=$69 at entry. RAM aliases MPR1. Binary
arithmetic is required. CPU stack, interrupts, timing, $C39E clipping,
$C188 direct VDC operations and final pointer restoration remain caller-owned.
This helper does not render the display or assume the $C39E outcome.
