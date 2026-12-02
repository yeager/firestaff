# JP state-mapped `$4FA7` callee (2026-12-02)

## Evidence identity and boundary

The reference bytes were extracted offline from an emulator-created Mednafen
1.32.1 PCE Fast save state (SHA-256
`212a58e41a90c284588e47240eccb938ff2c67e3fd8dc0d842243bf5d9a3553e`) and
compared with authentic Japanese Rev. 1 Track 02 (MD5
`b7afb338ad31be1025b53f9aff12d73a`, 8,102,640 raw bytes). The state records
preview dimensions `0x0` and remains rejected by the project state inspector.
This diagnostic byte extraction does not make the state an accepted gameplay
fixture or establish cold-loader provenance. State and media remain private
on TRV2; no game data is included in Git.

The save state's CPU MPR bytes are `ff f8 68 74 79 70 6d 00`, so CPU
`$4000-$5FFF` (MPR2) maps bank `$68`. In the named
`HuC.ROMSpace + 0x68 * 8192` state variable, CPU address `$4FA7` corresponds
to offset `$0FA7`. The 160-byte runtime window at that offset has SHA-256
`ac9a461533de10cc0df57886a95ea557544550bf3bb74fe6c65d48565698833f`.
The first 11 bytes are the complete RTS-bounded callee reached by the
source-matched `$50E4 JSR $4FA7` call:

```asm
4FA7: 29 FF       AND #$FF
4FA9: 10 06       BPL $4FB1
4FAB: C8          INY
4FAC: 38          SEC
4FAD: E9 20       SBC #$20
4FAF: 80 F6       BRA $4FA7
4FB1: 60          RTS
```

The `$4FA7` entry bytes `29 FF 10 06 C8 38 E9 20 80 F6 60` have SHA-256
`7da84dd8ad71b944e82e71c4104187bc9df4b404fbe145ec42a99aa7001428fa`.
The authentic Track 02 MODE1/2048 user-data projection contains this exact
11-byte entry at seven offsets: `0x827a7`, `0xc27a7`, `0x1027a7`, `0x1427a7`,
`0x1827a7`, `0x1c27a7`, and `0x2027aa`. The complete 160-byte window occurs at
the first six offsets. Thus the state mapping and bytes are authenticated, but
the source occurrence is not unique and no particular load/copy path is
identified.

## Bounded static behavior

The callee masks A with `$FF`, then branches to its `RTS` when A's sign bit is
clear. While the sign bit is set, it increments Y, subtracts `$20` from A,
and repeats. For an 8-bit input this takes at most four iterations. The
bounded instruction sequence therefore performs a deterministic A/Y
normalization; it does not identify what the caller's data represents.

The source-matched caller at `$50E1-$50E9` loads Page1 `$2C`, exchanges A/Y
with `SAY`, calls `$4FA7`, then stores X and the returned A to Page1 `$14/$15`.
The following `$50EC` calls `$44E7` with the returned Y moved to A. This
narrows the candidate address-producing code path observed in the state-only
trace. It does not name `$2C`, `$14/$15`, or the indexed source bytes, and it
does not prove an active map, party position, collision rule, or tile use.

## Runtime observation

Three fresh state-only loops with the per-PC context quotas retained `$4FA7`
at 1,005–1,013 rows per run, alongside `$50D2/$50D6/$50E4/$50E7/$50E9`.
Every replay passed scripted-input guest-read verification. The matching
`$50E7/$50E9` outputs repeatedly precede map-array reads at the composed A:X
address, including 238 exact matches among 314 bounded nearby pairs during
frames 175–301. All observed array reads in these loops fell within authentic
Map 0 or Map 3 source spans. See the [per-PC trace report](theron-jp-first-person-state-only-input-traces-20261202.md#per-pc-context-quota-follow-up-r11r13).

The next evidence step is a same-run join from the `$44E7` consumer and its
source-backed selector to a pose-bound tile read, followed by atomic VDC/VCE/
VRAM state comparison. Keep the emulator-created state separate from accepted
save-state and cold-loader evidence.
