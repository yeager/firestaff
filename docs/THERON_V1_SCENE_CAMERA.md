# Theron scene camera coordinates

JP $68:50AF adds a single direction vector from $5084/$5088 to
the incoming X/Y coordinates. The $6A:CC1D path loads party X/Y
from $40/$41 and facing from $3F. It calls $50AF at $CC2C and
then $5034 at $CC2F with the resulting square.

In the private cold JP capture, frame 4232 records party (0,0),
facing 1, $68:50AF returning (1,0) at $50C6, and the $5034
call with (1,0). This query is one square ahead of the party.
The scene later reads $D806/$D807/$D808 from cached slots.
The capture does not establish that the adjacent query populated
those slots. The $68:5B8D indexing routine computes
(4 * stage + direction) modulo 256 for the $2C0B/$2C83 arrays.

A separate source route at $70:CFF8 reads command bytes 3 and 4
into $2F/$30, then calls $68:506A with party coordinates and
facing. It adds the first offset along facing and the second along
(facing + 1) & 3. This route was not observed in the cold window.
The helper models the coordinate calculation for a caller-supplied
current command. It does not derive command order or claim that
the $70 route produced the observed cached scene slots.

The source reader authenticates the complete JP or US BIN or ISO and
checks the regional instructions and direction tables. US relocates the
vector tables to $5089/$508D and the transform to $506F. Coordinates and
offsets wrap at 8 bits. For the command transform, final_direction
is the $31 value after $506A. For the adjacent transform it is the
input facing, which selects the single vector. Invalid input
leaves the output unchanged.

The standalone test exercises every pair of offset bytes for all
four facings, wrapping coordinates, adjacent squares, malformed
inputs and media authentication.
