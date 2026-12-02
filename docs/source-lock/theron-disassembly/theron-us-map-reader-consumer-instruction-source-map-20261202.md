# US state-only map-reader consumer instruction source map (2026-12-02)

## Scope

This report records an offline source-map check for three logical PCs observed
in two authentic US PCE save states. The states are reference inputs only. The
full capture wrapper rejected both runs, and the states are not accepted as
cold-loader, gameplay, or native-parity evidence. This US standard-PCE result
is separate from the JP PCE Fast r20 map-reader/scratch investigation.

## Authentic media and state identities

The source media was US Track 02 `TQUS02.bin`, raw MODE1/2352, 8,104,992
bytes (3,446 sectors), locally rehashed during this report update, MD5
`f23601102138f87c33025877767ebf76`, SHA-256
`f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565`.
The verified 2048-byte-per-sector payload projection is 7,057,408 bytes,
SHA-256 `72355a0249e26d4d8a6b8676d2bf9c5faf4732caf2420850784016575ebe96be`.

State names, file sizes, and hashes are intentionally not published because
they identify user save-state data.

The autoload messages come from the isolated TRV2 run record summarized for
this update. The save-state files and raw trace logs are not present in the
current evidence workspace, so their identities, trace row counts, and runtime
MPR observations could not be independently rehashed here.
The reported states loaded in the standard PCE reference core; the wrapper
did not accept either package as a PCE Fast cold capture. Treat runtime rows
as provisional until the original trace artifacts are restored and audited.

## Trace and source-map result

The isolated run summary reported 286 standard-PCE rows and 688 alternate-state
rows, and said corresponding 64-byte contexts agree between the two states.
Those counts and the runtime mapping are not independently auditable without
the missing logs. The values below are the 64-byte windows and raw-image
locations recorded by that run. I independently checked every window against
the locally available authentic raw Track 02 file; each has exactly the seven
listed occurrences. This source-byte check does not verify that any occurrence
was loaded during either state replay.

The run summary reported MPR2=`$68` for `$5999/$599D` and MPR6=`$69` for
`$C208`, corresponding to physical `$0D1999/$0D199D` and `$0D2208`. Since the
trace logs are unavailable, treat those runtime mappings as provisional. The
source-image matches, independently confirmed here, repeat at 128-sector
intervals:

| Logical PC | 64-byte instruction window | Raw image offsets | User-data sectors and in-sector offsets |
| --- | --- | --- | --- |
| `$5999` | `a001b101aac8b101a86c032018650185039002e602a50285046885016885026c032082c2641c641da5160517f079a5140515f07346156614900d188a6516aa98` | `0x971f9, 0xe09f9, 0x12a1f9, 0x1739f9, 0x1bd1f9, 0x2069f9, 0x2501f9` | 263, 391, 519, 647, 775, 903, 1031; `+0x199` |
| `$599D` | `aac8b101a86c032018650185039002e602a50285046885016885026c032082c2641c641da5160517f079a5140515f07346156614900d188a6516aa986517a890` | `0x971fd, 0xe09fd, 0x12a1fd, 0x1739fd, 0x1bd1fd, 0x2069fd, 0x2501fd` | 263, 391, 519, 647, 775, 903, 1031; `+0x19d` |
| `$C208` | `b101aac8b1018598101129019f9807a5288f9802490185278a801bc528d006c8c8c88a8011a9018527c8b10185a0c8b10185a1c8b101859f20ed441a20f7443f` | `0x97b98, 0xe1398, 0x12ab98, 0x174398, 0x1bdb98, 0x207398, 0x250b98` | 264, 392, 520, 648, 776, 904, 1032; `+0x208` |


## Acceptance boundary and next evidence

The wrapper rejected both packages for incomplete cold-route provenance.
State A reported `dynamic receipts absent; host_keys=0 input=1752 irq=92
authenticated_cd_ram=0 (exit=124)`; State B reported
`dynamic receipts absent; host_keys=0 input=1536 irq=1 authenticated_cd_ram=0
(exit=124)`. These are bounded state-only reference observations. They do not
prove a cold CD-to-RAM load, identify which repeated source copy supplied the
runtime bytes, bind the PCs to a gameplay consumer, or establish active-map,
party-pose, movement, tile, rendering, or native parity semantics. The match
counts are source candidates, not unique source ownership. The result is US
standard PCE evidence; it does not establish equivalence with JP or PCE Fast.

The next source-provenance step is a same-session CD-to-RAM/load-source join
or an independent identification of the selected duplicate bank. Any gameplay
claim additionally requires an accepted authentic runtime capture and a
source-bound consumer join. Keep these state-only findings separate from the
JP PCE Fast r20 report and the cold-capture readiness gates.
