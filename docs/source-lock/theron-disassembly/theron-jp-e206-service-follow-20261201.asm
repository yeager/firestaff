; Theron's Quest JP Rev. 1 Track 02 source-locked HuC6280 disassembly.
; Authentic source MD5: b7afb338ad31be1025b53f9aff12d73a
; Source prefix uniquely located at raw Track 02 offset $080D36.
; Disassembled from the authenticated raw image using MAME unidasm:
;   unidasm TQJP02.bin -arch h6280 -basepc 0x2b26
;            -skip 0x80d36 -count 0x1a2
;   unidasm TQJP02.bin -arch h6280 -basepc 0x2cca
;            -skip 0x80eda -count 0x0b
; The post-call continuation at raw offset $080EDA is unique in the same BIN.
; The live service-follow trace observed PCs $2B26-$2CC7 under MPR1=$F8;
; every observed opcode byte within that bounded PC window matched the
; corresponding source byte.
; The runtime sidecar is event-sampled and omits instructions between events;
; this listing is a static sequential decode, not a claim that every row ran.
; Capture SHA-256: 6fa8f6214dccb70b69dd3ef78d5206e6eb6a1a1d8fc400f2ff639a370c28bdfe
; Verifier: scripts/verify_theron_syscard_service_follow.py
;
; Entry $2B26 clears Y, loads X=$4A and compares 74 bytes from pointers
; $3020 and $DFB6. A separate authentic operand trace identifies the bytes
; as the PC Engine CD-ROM/Hudson-NEC identification string, uniquely present
; at raw Track 02 offset $081360. The selected live run took all 74 equal
; branches. Downstream code tests metadata in $300D-$3018 and calls System
; Card helpers at $E009/$E033/$E03C/$E08A. The captured $E009 vector jumps
; to $EC05, but the live trace ends at that entry before the return value,
; the post-call branch, or BIOS $E209 is observed. A later bounded return-
; follow capture observed A=$00 at $2CCA, followed the zero branch through
; $2CD1, and resolved ($2007) to $4000 under MPR2=$80. A same-run bootstrap
; sidecar confirms the first $4000 dispatch; see the v3 cold-capture report.

002b26: c2                    cly
002b27: a2 4a                 ldx  #$4A
002b29: a9 20                 lda  #$20
002b2b: 85 fa                 sta  $FA
002b2d: a9 30                 lda  #$30
002b2f: 85 fb                 sta  $FB
002b31: a9 b6                 lda  #$B6
002b33: 85 fc                 sta  $FC
002b35: a9 df                 lda  #$DF
002b37: 85 fd                 sta  $FD
002b39: b1 fa                 lda  ($FA),y
002b3b: d1 fc                 cmp  ($FC),y
002b3d: f0 01                 beq  $2B40
002b3f: 60                    rts
002b40: c8                    iny
002b41: ca                    dex
002b42: d0 f5                 bne  $2B39
002b44: ad 0d 30              lda  $300D
002b47: d0 02                 bne  $2B4B
002b49: a9 60                 lda  #$60
002b4b: 85 00                 sta  $00
002b4d: 8f 00 02              bbs0 $00 $2B52
002b50: 80 76                 bra  $2BC8
002b52: 20 99 e0              jsr  $E099
002b55: ad 11 30              lda  $3011
002b58: f0 04                 beq  $2B5E
002b5a: c9 22                 cmp  #$22
002b5c: 90 02                 bcc  $2B60
002b5e: 80 1c                 bra  $2B7C
002b60: 73 0e 30 fc 20 03 00  tii  $300E $20FC $0003
002b67: 64 ff                 stz  $FF
002b69: 64 fa                 stz  $FA
002b6b: a9 38                 lda  #$38
002b6d: 85 fb                 sta  $FB
002b6f: 64 f8                 stz  $F8
002b71: a9 02                 lda  #$02
002b73: 85 f9                 sta  $F9
002b75: 20 09 e0              jsr  $E009
002b78: c9 00                 cmp  #$00
002b7a: f0 02                 beq  $2B7E
002b7c: 80 7c                 bra  $2BFA
002b7e: a9 10                 lda  #$10
002b80: 8d 22 22              sta  $2222
002b83: 8d 25 22              sta  $2225
002b86: a9 00                 lda  #$00
002b88: 8d 20 22              sta  $2220
002b8b: a9 38                 lda  #$38
002b8d: 8d 21 22              sta  $2221
002b90: a9 00                 lda  #$00
002b92: 8d 23 22              sta  $2223
002b95: a9 39                 lda  #$39
002b97: 8d 24 22              sta  $2224
002b9a: a9 02                 lda  #$02
002b9c: 8d 1f 22              sta  $221F
002b9f: ad 10 30              lda  $3010
002ba2: 18                    clc
002ba3: 69 01                 adc  #$01
002ba5: 85 fe                 sta  $FE
002ba7: ad 0f 30              lda  $300F
002baa: 69 00                 adc  #$00
002bac: 85 fd                 sta  $FD
002bae: ad 0e 30              lda  $300E
002bb1: 69 00                 adc  #$00
002bb3: 85 fc                 sta  $FC
002bb5: a9 ff                 lda  #$FF
002bb7: 85 ff                 sta  $FF
002bb9: a9 01                 lda  #$01
002bbb: 85 f8                 sta  $F8
002bbd: 64 fa                 stz  $FA
002bbf: 64 fb                 stz  $FB
002bc1: 20 09 e0              jsr  $E009
002bc4: c9 00                 cmp  #$00
002bc6: f0 02                 beq  $2BCA
002bc8: 80 32                 bra  $2BFC
002bca: ad 10 30              lda  $3010
002bcd: 18                    clc
002bce: 69 02                 adc  #$02
002bd0: 85 fe                 sta  $FE
002bd2: ad 0f 30              lda  $300F
002bd5: 69 00                 adc  #$00
002bd7: 85 fd                 sta  $FD
002bd9: ad 0e 30              lda  $300E
002bdc: 69 00                 adc  #$00
002bde: 85 fc                 sta  $FC
002be0: a9 ff                 lda  #$FF
002be2: 85 ff                 sta  $FF
002be4: ad 11 30              lda  $3011
002be7: 85 f8                 sta  $F8
002be9: ad 12 30              lda  $3012
002bec: 85 fa                 sta  $FA
002bee: ad 13 30              lda  $3013
002bf1: 85 fb                 sta  $FB
002bf3: 20 09 e0              jsr  $E009
002bf6: c9 00                 cmp  #$00
002bf8: f0 02                 beq  $2BFC
002bfa: 07 00                 rmb0 $00
002bfc: 1f 00 44              bbr1 $00 $2C43
002bff: 73 14 30 fc 20 03 00  tii  $3014 $20FC $0003
002c06: ad 17 30              lda  $3017
002c09: f0 38                 beq  $2C43
002c0b: c9 21                 cmp  #$21
002c0d: b0 34                 bcs  $2C43
002c0f: 85 f8                 sta  $F8
002c11: 64 ff                 stz  $FF
002c13: 64 fa                 stz  $FA
002c15: 64 fb                 stz  $FB
002c17: 20 33 e0              jsr  $E033
002c1a: c9 00                 cmp  #$00
002c1c: d0 25                 bne  $2C43
002c1e: ef 00 22              bbs6 $00 $2C43
002c21: 64 fa                 stz  $FA
002c23: 64 fb                 stz  $FB
002c25: 64 f8                 stz  $F8
002c27: ad 17 30              lda  $3017
002c2a: 0a                    asl  a
002c2b: 0a                    asl  a
002c2c: 0a                    asl  a
002c2d: d0 04                 bne  $2C33
002c2f: a9 ff                 lda  #$FF
002c31: 85 f8                 sta  $F8
002c33: 85 f9                 sta  $F9
002c35: ad 18 30              lda  $3018
002c38: 85 ff                 sta  $FF
002c3a: a5 00                 lda  $00
002c3c: 29 80                 and  #$80
002c3e: 85 fe                 sta  $FE
002c40: 20 3c e0              jsr  $E03C
002c43: df 00 06              bbs5 $00 $2C4C
002c46: 0f 00 03              bbr0 $00 $2C4C
002c49: 20 8a e0              jsr  $E08A
002c4c: a9 ff                 lda  #$FF
002c4e: 53 01                 tam  #$01
002c50: a9 f8                 lda  #$F8
002c52: 53 02                 tam  #$02
002c54: ad 08 30              lda  $3008
002c57: 18                    clc
002c58: 6d f5 ff              adc  $FFF5
002c5b: 53 04                 tam  #$04
002c5d: ad 09 30              lda  $3009
002c60: 18                    clc
002c61: 6d f5 ff              adc  $FFF5
002c64: 53 08                 tam  #$08
002c66: ad 0a 30              lda  $300A
002c69: 18                    clc
002c6a: 6d f5 ff              adc  $FFF5
002c6d: 53 10                 tam  #$10
002c6f: ad 0b 30              lda  $300B
002c72: 18                    clc
002c73: 6d f5 ff              adc  $FFF5
002c76: 53 20                 tam  #$20
002c78: ad 0c 30              lda  $300C
002c7b: 18                    clc
002c7c: 6d f5 ff              adc  $FFF5
002c7f: 53 40                 tam  #$40
002c81: 73 00 30 01 20 08 00  tii  $3000 $2001 $0008
002c88: a5 04                 lda  $04
002c8a: d0 0f                 bne  $2C9B
002c8c: 18                    clc
002c8d: a5 07                 lda  $07
002c8f: 69 00                 adc  #$00
002c91: 85 07                 sta  $07
002c93: a5 08                 lda  $08
002c95: 69 30                 adc  #$30
002c97: 85 08                 sta  $08
002c99: 80 33                 bra  $2CCE
002c9b: 73 01 20 fc 20 03 00  tii  $2001 $20FC $0003
002ca2: a9 01                 lda  #$01
002ca4: 85 ff                 sta  $FF
002ca6: a5 04                 lda  $04
002ca8: 85 f8                 sta  $F8
002caa: 64 f9                 stz  $F9
002cac: a9 ff                 lda  #$FF
002cae: c5 05                 cmp  $05
002cb0: a9 2f                 lda  #$2F
002cb2: e5 06                 sbc  $06
002cb4: 90 0a                 bcc  $2CC0
002cb6: 73 c0 2c e0 df 15 00  tii  $2CC0 $DFE0 $0015
002cbd: 4c e0 df              jmp  $DFE0
002cc0: 73 05 20 fa 20 02 00  tii  $2005 $20FA $0002
002cc7: 20 09 e0              jsr  $E009
002cca: c9 00                 cmp  #$00
002ccc: d0 06                 bne  $2CD4
002cce: a2 ff                 ldx  #$FF
002cd0: 9a                    txs
002cd1: 6c 07 20              jmp  ($2007)
002cd4: 60                    rts
