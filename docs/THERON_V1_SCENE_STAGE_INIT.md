# Theron scene stage direction initialization

The bounded helper models $6C:D504..D528 and $68:5B40 in JP. The US
equivalent calls $68:5B42 and uses stage array addresses one byte higher.
The caller supplies the live $DA count, $3F direction and X destination.
The search walks existing stage indices backwards and matches $2947,X
with a nonzero $2977,X or $297B,X. It tries up to four directions.
The selected direction, flag 04 and original direction are written
to the corresponding stage fields. If all four directions match, the
four-step wrap selects the original direction.

The helper does not execute $4661, initialize the other arrays, or infer
the live count and direction from a map. Cold JP capture observed
$DA=00, $3F=01 and X=00, followed by direction 01 and flag 04.
The count subsequently became 01 at $6A:CC00. The later map handle
and the earlier text-derived bounds are distinct observations.

The source test authenticates private JP and US Track 02 raw media with
the recorded SHA-256 identities. Missing media exits 77. Original media
and capture logs remain private.
