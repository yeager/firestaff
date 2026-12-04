# JP `$5D5F` cold source join (run 8, 2026-12-04)

## Scope and media identity

This report documents bounded code provenance from an isolated Mednafen PCE
Fast cold run using authentic Japanese Rev. 1 media. It is not a successful
game launch, gameplay capture, parity result, or evidence that `$5D5F` has a
pose-related meaning.

The CUE was
`/home/trv2/.cache/firestaff-theron-jp-save-acquisition-20261204/disc/TQJP.cue`;
its Track 02 INDEX 01 LBA is `3738`. The raw `TQJP02.bin` is 8,102,640 bytes,
MD5 `b7afb338ad31be1025b53f9aff12d73a`, SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`. Its
MODE1/2048 projection has MD5 `62a39bbf43415c9739c41c2481080a49`. The separate
System Card was `syscard3.pce`. No emulator state was loaded. The capture used
a fresh isolated profile and scripted input plan `run@480:300,i@900:300,i@1320:300`.

## Captured source-to-memory join

At logical PC `$5D5F` with `MPR2=$82`, the capture recorded the 64-byte code
window at physical `$105D5F-$105D9E`. Its candidate source projection offset is
`0x1F955F`. With this CUE's LBA geometry, that maps to candidate LBA `4748`
and raw BIN offset `0x2C4ECF` (the legacy verifier default LBA `3590` is not
valid for this CUE). The V5 context verifier found 171 complete contexts for
this candidate and resolved each to the same unique source projection window.

The CD-read/RAM-write verifier authenticated 64 byte-equal read-to-write joins
for the complete physical range `$105D5F-$105D9E`; all source reads came from
LBA `4748`. The logged reader PC is `$EA99` and writer PC is `$EA9C`. The
source join checks authentic media bytes against the observed data-port reads
and target writes. It does not show exclusive memory provenance, establish a
game-owned handoff, or prove that this window was reached through a gameplay
call path.

The bounded 64-byte HuC6280 disassembly, decoded from the authenticated ISO
projection with `unidasm -arch h6280 -basepc 0x5d5f`, is:

```text
005d5f: ce 2a 5e  dec  $5E2A
005d62: 20 93 5d  jsr  $5D93
005d65: 20 f5 5d  jsr  $5DF5
005d68: ee 29 5e  inc  $5E29
005d6b: a5 5c     lda  $5C
005d6d: 18        clc
005d6e: 69 20     adc  #$20
005d70: 85 5c     sta  $5C
005d72: 90 02     bcc  $5D76
005d74: e6 5d     inc  $5D
005d76: a5 5e     lda  $5E
005d78: 18        clc
005d79: 69 20     adc  #$20
005d7b: 85 5e     sta  $5E
005d7d: 90 02     bcc  $5D81
005d7f: e6 5f     inc  $5F
005d81: 68        pla
005d82: 3a        dea
005d83: d0 cc     bne  $5D51
005d85: ce 26 5e  dec  $5E26
005d88: d0 08     bne  $5D92
005d8a: ce 28 5e  dec  $5E28
005d8d: d0 03     bne  $5D92
005d8f: 9c 69 3b  stz  $3B69
005d92: 60        rts
005d93: c2        cly
005d94: a2 10     ldx  #$10
005d96: da        phx
005d97: 64 60     stz  $60
005d99: c8        iny
005d9a: b1 5e     lda  ($5E),y
005d9c: 4a        lsr  a
005d9d: 88        dey
005d9e: b1 5e     lda  ($5E),y
```

The window ends mid-helper. Do not assign routine semantics or names to
`$5C-$60`, `$5E26/$5E28/$5E29`, or `$3B69` from this excerpt. A stack-derived
return candidate `$8305` was observed in the contexts but is not a confirmed
caller relationship.

## Cold transition boundary

The broader run was rejected by the wrapper: BIOS `$E11D` launch branch was
not observed, CD IRQ callbacks were `0`, and no accepted handoff transition
was recorded. The run did record 256 other authenticated CD/RAM receipts,
417 target writes, 116,736 data-port reads, 116,736 source-bound reads, and
416,268 scripted-input transactions. Those aggregate counts do not promote
this run to gameplay evidence. Input events do not prove an input effect.

Selected trace hashes:

| Trace | SHA-256 |
| --- | --- |
| Transition receipt | `09e2eeef33f44dd9a26be4d5cf185f5593d0601b1c6c6658b80b767e7d97e955` |
| CD data-port reads | `9db7b3c0d27e19aa6cb53efad78ed60b26c11049d05681af4b386b68689f5eff` |
| CD RAM target writes | `887d1fd876603695874c17fae094126c34f9b402c4e7cdbbc4dca502034dd03a` |
| V5 movement contexts | `59db9e9f30d787b2df1cc1f2e94579c52e2d13d346fd468e00ecb0fb1bcf87c2` |
| Scripted input consumption | `e3f8d93bbe84164c581e7b9e2dc820a29caf44c27663c51e58cf0850445845b5` |

The next step is to capture a successful cold handoff and trace the downstream
consumer of the `$5D5F` bytes into independently source-bound active-map, pose,
and tile state. Until that is done, this result is code provenance only and
does not change native Firestaff behavior or the first-floor fallback gate.
