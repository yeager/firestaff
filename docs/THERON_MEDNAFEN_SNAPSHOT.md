# Theron US private Mednafen snapshot

The offline verifier checks a specific original-game JP and US dungeon savestates and
its physical Backup RAM receipt. Neither file is included in the repository.
The state was captured from Mednafen 1.32.1 PCE Fast with original media.
Keep private inputs outside the checkout.

```sh
python3 scripts/verify_theron_mednafen_snapshot.py --state /private/verified-dungeon.mc0 --bram /private/TQUS.sav
```

Either argument can be used independently. The tool pins the compressed state
and physical BRAM SHA-256 values, checks the state section layout and memory
hashes, and validates the HUBM record checksum and selected slot. It prints
CPU registers, MPRs, the observed bytes at $2040/$2041 and memory hashes.
The US state records PC $40FE, SP $FF and MPRs FF F8 68 74 79 70 69 00.
The JP autosave records PC $45FE, SP $F7 and MPRs FF F8 68 74 79 70 6D 00.
Both record $2040/$2041 as 02/03. The decoder identifies the region from
the pinned state hash. The two physical BRAM files have the same hash.
The BRAM contains a DMS-SG.001 record with slot zero selected.

This is a provenance check for a bounded snapshot. It does not restore a
native machine, prove an input transition, or establish that a BRAM write
occurred at the instant of the state capture.

For optional authentic-input tests, set
`FIRESTAFF_THERON_JP_GAMEPLAY_STATE`,
`FIRESTAFF_THERON_US_GAMEPLAY_STATE` and
`FIRESTAFF_THERON_US_GAMEPLAY_BRAM` to the corresponding private paths, then run

```sh
python3 tests/test_verify_theron_mednafen_snapshot.py
```

The test for unpinned input runs without either file. Authentic tests skip
independently when their paths are absent.

## Optional JP movement pair

The second pinned JP autosave records $2040/$2041 as 03/03, following the
initial 02/03 snapshot. Its CPU state is PC $D34D, SP $FA. The ordered pair
can be checked with

```sh
python3 scripts/verify_theron_mednafen_snapshot.py   --state /private/verified-dungeon.mca --moved-state /private/verified-moved.mca
```

Set `FIRESTAFF_THERON_JP_MOVED_STATE` alongside
`FIRESTAFF_THERON_JP_GAMEPLAY_STATE` to run the optional paired test.
The pair establishes the observed position difference. The files alone do
not prove which input caused it.
