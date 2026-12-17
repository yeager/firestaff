# Direction dispatch continuation

The existing input dispatch projects JP $D353 (US $D361). Its
CHECK_CURRENT and IDLE exits lead to $D3BC/$D3CA and $D41A/$D428.
The new reader authenticates both regions' complete entry windows and
the existing $D312 and $D353 source readers.

$D3BC calls $D4EC/$D4FA. Z enters idle, N calls $D479/$D487, and the
remaining outcome returns to the enclosing caller. A zero result
from that search enters $D3C8/$D3D6; a nonzero result returns.
The ordinary dispatch SEARCH exit uses the same search and post-search
boundary. CHECK_TURN remains owned by the existing turn continuation.

$D41A tests zero-page $DB. Zero enters the $D440/$D44E reset already
covered by the $D312 reader. Otherwise sprite flag bit 0 or Y >= $DE
calls $D588/$D596 with X=$18. Its result is caller-owned. The other
branch stores $0E for Y < $AA or $0D otherwise. Both then tail-call
$D479/$D487, whose result returns directly to the enclosing caller.
The reset returns A equal to the resulting Y.

The helper accepts live source shadows and explicit external results.
It does not execute $D588, $D4EC or $D479, select mapped memory, or
schedule an IRQ. Publish external writes before resuming. Search Z
is supplied independently of A. POST_SEARCH requires the existing
post-search owner to continue; its current interface additionally
requires a returned A of zero. Other combinations remain caller-owned.

The optional test requires the four private
FIRESTAFF_THERON_TRACK02_{JP_RAW,JP_ISO,US_RAW,US_ISO} inputs.
