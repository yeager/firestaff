# Post-search default check

At $D3C8/$D3D6 the source saves mode and auxiliary bytes and selects
a directional row. The existing post-search owner performs the bounded
lookup and fallback. Its new entry accepts the returned Z flag directly.
The flag-aware resume also uses Z for the $D40E/$D41C branch after
the nested search. Existing A-based APIs retain their behavior.

The $D3EC/$D3FA fallback calls $D4EC/$D4FA. Mode zero goes to
$D4FE/$D50C; mode >= $0D with $DB zero clears the mode and takes
that same path. The default helper authenticates the complete regional
$D4EC–$D514/$D4FA–$D522 span and the existing $D588/$D596 source.
It projects the call with X=$0C, stores C7=CA=$FF, C8 from the
helper, C9=2 and $2911=$50. A=$50 and X comes from the helper.
Y is supplied at entry and changes only on the visibility-read path.
The $C5/$C6 pointer is untouched.

The opt-in post-search step accepts current mapped table, $DB, entry Y
and visibility. It rejects unsupported paths and indices outside the
existing verified $D46D/$D47B lookup range without changing state.
The caller owns live mapping and timing. No claim is made that these
controlled inputs occur in a live scene. The focused test accepts
FIRESTAFF_THERON_TRACK02_{JP_RAW,JP_ISO,US_RAW,US_ISO}.
