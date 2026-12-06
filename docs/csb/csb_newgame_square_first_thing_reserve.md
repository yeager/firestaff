# CSB new-game SquareFirstThing reserve

Original `LOADSAVE.C` F0434:1985–1992 retains the disk row count, then adds
300 SquareFirstThing entries for a new game. Lines 2019–2029 fill the added
entries with THING_NONE (`0xffff`). The source/save parser alone must not
apply this policy.

Firestaff retained only the disk count. The inspected original FM Towns
English and Japanese dungeons each contain 65 occupied rows and no free
tail. Native placement on a new square can therefore fail even when an
unlinked object is available. Sole-owner movement is a different case:
F0164 compaction can free a source row before linking its destination.

The explicit fresh-game initializer inserts 600 bytes in the owned RAM
layout, initializes 300 free rows and adjusts the live header and absolute
section offsets. Existing payload bytes, relative map descriptors and
cumulative column counters remain unchanged. Bounds and allocation failure
leave the input intact; a lifetime flag prevents a second expansion.
It runs before publication in both fresh boot paths. Bonus replacement is
also a new game: `COMMAND.C`:2443–2451 distinguishes it from Resume, and
`LOADSAVE.C`:2308–2334 selects the bonus file before the same F0434 load.
Its reserve is initialized before unloading the old world.

The generic parser and saved-game imports retain their existing count.
This initializer accepts the original byte-map layout; CSBWin DSA extensions
need their own initialization policy.

## Verified checks

An internally consistent baseline build fails the missing-reserve and native
new-square-placement checks in both Release and strict ASan/UBSan. The final
candidate passes 359 checks in both modes, including allocation failure and
the public bonus replacement path. Keeping the same enlarged structure but
omitting the bonus initialization reproduces three bonus assertions.
The original two-slot C37 movement test and 64-case C49 timing test also
pass both modes. These fixtures are synthetic source-comparison checks.

Local stdin probes additionally parse three existing original payloads:

| Payload | Disk rows | Live rows | Added free rows |
|---|---:|---:|---:|
| FM Towns F31 English CDATA | 65 | 365 | 300 |
| FM Towns F31 Japanese CJDATA | 65 | 365 | 300 |
| Amiga 3.3 Dungeon | 65 | 365 | 300 |

Release and ASan/UBSan produce identical metadata. Prefix bytes except the
count, the entire relocated suffix and all section offsets pass comparison.
The source files retain their hashes. Input bytes stay local and in memory;
only derived verification metadata is retained.

The enlarged dungeon structure requires rebuilding its consumers. The
focused builds rebuild all 64 affected M10 translation units, plus the
current shared compatibility corrections, using matching headers. Protected
libraries and unaffected archive members retain their hashes. The affected
frontend consumers were also rebuilt: 20 M11, 12 M12 and three CSB-v2 objects
per mode, including current generated-version consumers. Source-fixture
boot/handoff and the actual M11 projectile-frame gate pass both modes.
The handoff test skips four original-media branches; the legacy reference-I34
startup/resume test runs preflight checks but skips its resume branch. Those
skips do not establish original-media startup or resume parity.

The startup/resume fixture test now uses a bounded task scratch directory or
its working directory for generated files. Its gameplay/admission assertions
are unchanged. Earlier integration harness link failures were corrected
before test execution; final dependency checks bind the bundled miniz headers.

These results do not prove complete CSB gameplay or ending parity. The
borrowed-handle movement fallback's separate empty-row leak remains open.
