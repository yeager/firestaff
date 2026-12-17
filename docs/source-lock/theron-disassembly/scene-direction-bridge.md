# Direction continuation RAM ownership

The $D312 bridge joins the authenticated $D312, $D353/$D3BC and
$D3C8 source adapters. It operates within the caller's suspended
$D2F9 invocation. A DONE result permits the caller to finish that
refresh. CALL_TURN hands the turn path to its existing owner.
POST_LOOKUP and POST_RECHECK expose the initialized post-search
continuation and working state for the existing post-search owner.

IRQ pad owns $28B8, $290D, $2920, C7, C9, CB and CD. IRQ sprite 0
owns the low X, low Y and packed flags. The zero-state owns
$2911/$2912. The sub312 gate owns $290E–$2910. The bridge's additional
bytes own C8, CA and DB. Source names use JP addresses for regional
counterparts. Other shadows remain with their existing owners.

The bridge reloads canonical RAM at external returns and publishes
changes before handing control out. A caller using another source
adapter on the bridge's live view must publish it before resuming.
External calls supply their actual N/Z flags. For the supported
$D4EC paths, $D546 returns A=0 from LDA, $D554 returns the negative
loaded byte, $D57E loads A=1 and $D50C loads A=$50. Each sets N/Z
from that A. Unsupported paths must remain caller-owned. Search
returns use the actual Z flag as well. The bridge does not synthesize
CPU flags, schedule IRQs, or execute external calls.

The optional test uses private original JP/US BIN/ISO media via
FIRESTAFF_THERON_TRACK02_{JP_RAW,JP_ISO,US_RAW,US_ISO}. Controlled
RAM cases verify alias propagation and handoffs without asserting
that those cases occurred in a live game.

## Turn continuation

The bridge now follows the $D394/$D3A2 check using the existing
authenticated turn validator. A negative result reaches $D372, which
samples input bit 7 first, then bit 5. It decrements or increments
$290E and re-enters $D388, or enters $D3BC when neither bit is set.
A nonzero positive result returns to the enclosing caller. A zero
result restores $2910 to $290E and selects C7 or C8 using CB.
$FF enters $D3BC, zero enters $D41A, and other values enter $D3AB.
The latter stores the selected mode and clears sprite Y for mode 5
before requesting the search. Each check remains caller-owned and
supplies actual N/Z flags. The older CALL_TURN enum value is reserved.
