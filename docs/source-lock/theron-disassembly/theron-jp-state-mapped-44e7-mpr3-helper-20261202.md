# JP state-mapped `$44E7` MPR3 helper (2026-12-02)

## State mapping and disassembly

The reference bytes come from the emulator-created Mednafen 1.32.1 PCE Fast
state with SHA-256
`212a58e41a90c284588e47240eccb938ff2c67e3fd8dc0d842243bf5d9a3553e`. Its
CPU MPR bytes are `ff f8 68 74 79 70 6d 00`, mapping `$4000-$5FFF` through
MPR2 bank `$68`. At CPU `$44E7`, the 160-byte window in
`HuC.ROMSpace + 0x68 * 8192` begins at bank offset `$04E7` and has SHA-256
`c0401a929ec094f9f5c1ff30fa75e600bd0752c3c8fb79bc6b3c5b64e085a6a3`.
The state has zero preview dimensions and remains rejected by the project
state inspector. This offline code inspection does not promote the save to an
accepted gameplay fixture or establish loader provenance.

The RTS-bounded first ten bytes decode as:

```asm
44E7: 08          PHP
44E8: 48          PHA
44E9: 18          CLC
44EA: 65 00       ADC $00
44EC: 53 08       TAM #$08
44EE: 68          PLA
44EF: 28          PLP
44F0: 60          RTS
```

On HuC6280, `TAM #$08` transfers A to MPR3. The routine saves A and flags,
adds zero-page `$00` to A with carry cleared, updates MPR3 from the sum, then
restores A and flags before returning.

The ten-byte entry `08 48 18 65 00 53 08 68 28 60` has SHA-256
`372aad14b78c94fd5de68e166e7fff05a8b908a508a72bdb872905b0e4b1adc1` and
occurs in the authentic JP Rev. 1 Track 02 MODE1/2048 user-data projection at
`0x81ce7`, `0xc1ce7`, `0x101ce7`, `0x141ce7`, `0x181ce7`, `0x1c1ce7`, and
`0x201cea`. The complete 160-byte runtime window did not match the projection
at any offset. The short code entry is therefore source-byte-identical at
multiple candidate positions; a unique load or copy path is not established.

## Caller and runtime bank join

The source-matched `$50EB TYA; $50EC JSR $44E7` call returns to `$50EF`.
The trace observer reads the PCE Fast stack through `FastMap[MPR1]` and retains
`$44E7` context only when that return address is `$50EF`, distinguishing this
map-reader call from other uses of the same helper entry. It records
pre-instruction A, Page1 `$00`, MPR values, PC, and shared event sequence.

Three fresh state-only loops (r17–r19) passed scripted-input verification for
`right@61:1,up@181:120`. Each retained 1,005 caller-verified `$44E7` entries
without trace truncation. For every entry, A was `$0C` and Page1 `$00` was
`$68`; the sum is `$74`. In each loop, the next map-array read occurred exactly
two shared trace events later, had MPR3=`$74`, and resolved through physical
bank `$74`. Each corresponding following `$50D2` reader context also showed
MPR3=`$74` in all 1,004 pairs retained before the trace ended. During the
scripted UP interval, all three loops retained 238 such caller-to-array-read
joins among 314 bounded nearby read pairs. No movement-command or
movement-state write was observed.

The caller contexts retained Page1 `$2A/$2B`=`$6A99`; the matching
`$4FA7` return contexts had A=`$6B`, Y=`$0C`. Each `$44E7` call's next array
read targeted `$6Bxx` in Map 0. Those immediate reads were attributed to
`$4FD4` (290), `$50FE` (554), and `$4FFC` (161) per loop. The other Map 3
reads (64 per loop) came from the separate `$AE66` read site. The state-only
path therefore repeatedly maps bank `$74` before a Map 0 read, while the
trace leaves the pointer-list's role, active map, and pose binding unresolved.

This establishes repeatable execution of the bank-mapping helper before the
observed map-array reads. Bank `$74` contains all four authentic Akutuba map
arrays; the trace does not select which array is active, bind an index to
party pose, or establish a tile consumer or renderer output. The state and
raw traces remain private on TRV2. See the [map-reader trace report](theron-jp-first-person-state-only-input-traces-20261202.md#per-pc-context-quota-follow-up-r11r13).
