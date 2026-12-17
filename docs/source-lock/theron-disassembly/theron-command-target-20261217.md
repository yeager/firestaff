# Theron queued command target projection

The bank-qualified JP trace records $6D:D395 with A=$03 at frame 4408,
$6D:D3CB jumping to $CD87, and $CD8D storing $03 in $BB. The earlier
$CC99 write set $2905=$03 at frame 4400. This observed II+UP sequence
does not establish that a bare direction produces the same command.

At $CDA0 the source subtracts three from $BB and indexes the forward and
lateral tables at $77C6/$77CA (US $77D4/$77D8). After $4D71 it reads
the origin tile with $50F1 (US $50F6). When the tile class is $60 and
the selector is two, it returns through $CCEF with A=tile & $04.
Otherwise $506A (US $506F) transforms the live $40/$41/$3F grid pose
with the selected offsets. $CDE8/$CDEA stage the result in $BA/$B9.
$CDEC reads the candidate tile. The $60 class branches separately
through $CDF9; all other classes continue at $CE15. The projection stops
at this dispatch and does not decide collision or commit movement.

The caller supplies the live post-$4D71 pose, map dimensions and
$2A/$2C map reader. The callback must address the same live map and
honor mutations. Negative and out-of-range coordinates read as zero.
A missing in-range tile is unsupported. The source reader authenticates
the full JP/US BIN or ISO before retaining the vectors and checking
the instruction spans. The bounded projection does not execute $4D71,
bank switching, $44E7, the later dispatch, or world writes. Source
scratch bytes on the early return are not a full CPU-state projection.
