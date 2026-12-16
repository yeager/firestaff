# JP map-byte bit 4 lookup

The pure helper models the branch at `$4FD4` through the two indexed
reads at `$4FE7/$4FEC`, immediately before the call to `$50C7`.
It receives the already-read map byte, X, Page1 `$00`, and the
little-endian Page1 `$34/$35` pointer. It does not read or modify game
memory. A clear bit takes the `X=Y=$FF; RTS` path. A set bit loads
`A=$0C`, calls `$44E7`, and reads the pointer at Y values derived from
`(X << 1) & $FF` and the incremented eight-bit Y. The bank helper adds
Page1 `$00` to A with carry cleared and writes the low byte to MPR3.
The helper requires decimal mode to be clear at `$44EA`, as observed in the
bounded cold trace.
Address arithmetic wraps at 16 bits.
The MPR3 addition assumes binary arithmetic with the decimal flag clear.

```asm
4FD4  B1 14     LDA ($14),Y
4FD6  29 10     AND #$10
4FD8  D0 05     BNE $4FDF
4FDA  A2 FF     LDX #$FF
4FDC  A0 FF     LDY #$FF
4FDE  60        RTS
4FDF  A9 0C     LDA #$0C
4FE1  20 E7 44  JSR $44E7
4FE4  8A        TXA
4FE5  0A        ASL A
4FE6  A8        TAY
4FE7  B1 34     LDA ($34),Y
4FE9  85 BA     STA $BA
4FEB  C8        INY
4FEC  B1 34     LDA ($34),Y
4FEE  85 BB     STA $BB
44E7  08 48 18 65 00 53 08 68 28 60
```

The authenticated JP Track 02 SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.
The source test projects MODE1/2352 sectors to 2048-byte payloads and
checks the branch at six repeated candidate offsets and the bank helper.
The source copies do not establish which copy was loaded. The runtime
reference also observed `$B4` at physical `$0E8B14` at `$4FD4`, followed
by the `$0C` branch and a read of `$08` at `$0E897D` into `$BA`.
The later map scan can update `$BA/$BB`. The surrounding routine saves
and restores scratch, so these values cannot be assigned to the later
viewport mask setup from temporal proximity alone.

The helper only supplies the branch and read addresses. It does not
identify the map's gameplay meaning, select a party pose, read the
lookup values, execute `$50C7`, or render a viewport. This evidence
covers the JP branch only.
