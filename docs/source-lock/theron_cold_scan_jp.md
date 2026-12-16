# Theron JP cold scene scan

At $6A:CD3F the nonzero mode path sets $BB=$A0 and $BA=$DA-1.
$CD8C clears $2DF9 and loads $40/$41 into X/Y. $CD93 calls
$68:50AF with $3F. That routine adds the direction vector into
$32/$33. $CD98 clears $B9. $CD9A scans $2C0B/$2C83 using
$BA+4*$B9, up to 30 entries. Only $FFFF is empty. $CDBA saves Y
and calls $5D8B for each occupied slot. $CDBD restores Y to $33
before the cursor increment. The modeled return supports type 6
only and relies on the far frame restoring $BA.

At $CDC8 the code calls $5034 with $32/$33. $CDCF follows the
ground chain and masks the type-3 attribute, or accepts $FFFE.
For $DA=1, $CDF4 copies $292B..$292D to $292E..$2930 and calls
$6D:CF02 then $6B:C7C6. The bounded cold path requires the
existing post-ground helper's conditions and stops before $C807.

The private JP replay at frame 4233 observed target (1,0), $BA=0,
and type-6 handles $D808/$D807/$D806 at cursor 3/4/5. $5034
returned $CC02. The scan test uses these observed handles in a
controlled live slot array and authentic source bytes and bank
tables. It does not execute $5D8B or claim the test's synthetic
world or post-ground shadows are a complete gameplay state.

The caller executes each handler, supplies the updated live slot
RAM and $32, binds the live map column and references at the final
coordinates, and owns the VDC draw and interrupt timing. Unsupported
handler types and non-cold post-ground states stop the projection.

An optional capture replay additionally uses the authenticated 8 KB
cold RAM snapshot and the loaded original map's initial tile, column
and reference tables. The snapshot is taken at $C7DE after the scan.
Its three occupied slots agree with the separately captured $CD9A
trace. The replay checks the ordered handles, bounded non-head bank
splices, ground lookup and post-ground copy. It supplies the observed
handler return shadows without executing the complete handlers. Initial map tables and the sampled source
bank do not establish later mutable game state.

Set FIRESTAFF_THERON_COLD_CAPTURE_PREFIX to the prefix of
vdc.before.ram and FIRESTAFF_THERON_COLD_SCAN_TRACE to scan.tsv,
along with a JP Track 02 path, to run theron_v1_cold_scan_capture.
The test pins the two private capture hashes. Missing inputs skip it.

The bounded detach-resume adapter composes the observed non-head
type-6 splice with the scan return. It validates the next scan state
before changing bank records. The caller supplies the live ground
handle and the source return shadows. Other handler branches remain
outside this adapter.
