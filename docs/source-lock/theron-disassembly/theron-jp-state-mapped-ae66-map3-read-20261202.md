# JP state-mapped `$AE66` Map 3 read (2026-12-02)

## Code and data mapping

The reference state is the emulator-created Mednafen 1.32.1 PCE Fast save
with SHA-256
`212a58e41a90c284588e47240eccb938ff2c67e3fd8dc0d842243bf5d9a3553e`. Its
CPU MPR bytes are `ff f8 68 74 79 70 6d 00`: `$A000-$BFFF` (MPR5) maps bank
`$70`, and `$6000-$7FFF` (MPR3) maps bank `$74`. In the named
`HuC.ROMSpace + 0x68 * 8192` variable, the 160-byte runtime window at CPU
`$AE66` starts at offset `0x10e66` and has SHA-256
`319eae797a2fab60148087ec5e28469b38b0eae9d353565e3c9c1efa2a8c5b8f`.

The first 64 bytes have SHA-256
`277b5c0b064d5a53ec52539394ee02e4f4f3b976f9c6d2147bd8b94e83da6771` and
match exactly once in the authentic JP Rev. 1 Track 02 MODE1/2048 user-data
projection (BIN MD5 `b7afb338ad31be1025b53f9aff12d73a`) at offset `0x92666`.
The complete 160-byte window did not match the projection. Thus the entry
instruction and following 63 bytes are source-byte-matched; the full runtime
page/window is not claimed to be a unique retail source occurrence.

The first instruction is:

```asm
AE66: 7D F6 6D    ADC $6DF6,X
```

This absolute-indexed instruction reads logical `$6DF6 + X` through MPR3.
The authenticated Map 3 array spans logical `$6D6D..$6E08`, so the observed
indexed reads can be checked directly against its source bounds.

## Repeated runtime observation

Three fresh state-only PCE Fast loops r17–r19 passed the exact two-event
scripted-input verifier. Each retained 64 `$AE66` instruction contexts and
64 matching data reads, with no truncation. All contexts recorded MPR3=`$74`
and A=`$1E`; X was `$07` in 32 rows and `$09` in 32 rows. The resulting read
addresses were `$6DFD` and `$6DFF`, 32 occurrences each per loop. These
addresses map to physical `$0E8DFD` and `$0E8DFF` in CD-RAM bank `$74` and fall
within the authentic Map 3 source array. The same address/register counts
repeated in all three loops.

This pins the observed `$AE66` access to bytes inside Map 3 and source-matches
its code entry. It does not explain why this reader runs alongside the
`$50D2` path, identify whether Map 3 is active, bind either read to party pose,
or establish a rendered tile. In the same captures, the caller-filtered
`$50EC → $44E7` chain's immediate reads target Map 0; the two observed map
read paths remain distinct. See the [combined map-reader trace report](theron-jp-first-person-state-only-input-traces-20261202.md#caller-filtered-mpr3-helper-follow-up-r17r19).
