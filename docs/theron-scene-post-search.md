# Post-search mode selection

At $D3C8/$D3D6 the source saves $290D/$290E to $290F/$2910.
The existing mode selector chooses a first index or the fallback
path. This adapter continues through $D3F9/$D407 and the nested
$D479 search using the live $C7..$CA bytes. The $D46D/$D47B table
has eight verified entries. Its values index the zero-page bytes
through their $20C7 address alias.

A nonzero nested search result returns A=1. A zero result repeats
the lookup with the updated zero-page bytes. An empty first lookup
enters the fallback. The fallback restores the saved pair, calls
$D4EC/$D4FA and uses its returned X for the next lookup. Empty
fallback lookups decrement X until the $D41A/$D428 idle boundary.

Each step uses the current mapped bank and optional special context.
The caller owns IRQ timing, the nested search steps and the next
source branch after RETURN or IDLE. The entry requires an actual
caller branch to $D3C8/$D3D6 with a zero search result. Search callers
that branch elsewhere must handle their own continuation. X beyond
the verified table is rejected without changing outputs.
