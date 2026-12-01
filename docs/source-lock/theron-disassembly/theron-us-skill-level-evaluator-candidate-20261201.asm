006eba: b9 cc 2a  lda  $2ACC,y
006ebd: 85 b1     sta  $B1
006ebf: b9 1c 2b  lda  $2B1C,y
006ec2: 85 b2     sta  $B2
006ec4: b9 6c 2b  lda  $2B6C,y
006ec7: 85 b3     sta  $B3
006ec9: b9 bc 2b  lda  $2BBC,y
006ecc: 85 b4     sta  $B4
006ece: 20 8e cf  jsr  $CF8E
006ed1: a5 ba     lda  $BA
006ed3: c9 03     cmp  #$03
006ed5: f0 34     beq  $6F0B
006ed7: 90 32     bcc  $6F0B
006ed9: 38        sec
006eda: e9 04     sbc  #$04
006edc: 4a        lsr  a
006edd: 4a        lsr  a
006ede: a6 b9     ldx  $B9
006ee0: 20 8f 5b  jsr  $5B8F
006ee3: b9 cc 2a  lda  $2ACC,y
006ee6: 18        clc
006ee7: 65 b1     adc  $B1
006ee9: 85 b1     sta  $B1
006eeb: b9 1c 2b  lda  $2B1C,y
006eee: 65 b2     adc  $B2
006ef0: 85 b2     sta  $B2
006ef2: b9 6c 2b  lda  $2B6C,y
006ef5: 65 b3     adc  $B3
006ef7: 85 b3     sta  $B3
006ef9: b9 bc 2b  lda  $2BBC,y
006efc: 65 b4     adc  $B4
006efe: 85 b4     sta  $B4
006f00: 20 8e cf  jsr  $CF8E
006f03: 46 b4     lsr  $B4
006f05: 66 b3     ror  $B3
006f07: 66 b2     ror  $B2
006f09: 66 b1     ror  $B1
006f0b: a0 01     ldy  #$01
006f0d: a5 b4     lda  $B4
006f0f: 05 b3     ora  $B3
006f11: d0 0c     bne  $6F1F
006f13: a5 b2     lda  $B2
006f15: c9 01     cmp  #$01
006f17: b0 06     bcs  $6F1F
006f19: a5 b1     lda  $B1
006f1b: c9 f4     cmp  #$F4
006f1d: 90 0b     bcc  $6F2A
006f1f: c8        iny
006f20: 46 b4     lsr  $B4
006f22: 66 b3     ror  $B3
006f24: 66 b2     ror  $B2
006f26: 66 b1     ror  $B1
006f28: 80 e3     bra  $6F0D
006f2a: 84 b6     sty  $B6
006f2c: a5 b7     lda  $B7
006f2e: d0 59     bne  $6F89
006f30: 20 62 5b  jsr  $5B62
006f33: c9 fa     cmp  #$FA
006f35: d0 02     bne  $6F39
006f37: e6 b6     inc  $B6
006f39: c9 fa     cmp  #$FA
006f3b: d0 04     bne  $6F41
006f3d: e6 b6     inc  $B6
006f3f: e6 b6     inc  $B6
006f41: a9 0a     lda  #$0A
006f43: 20 64 5b  jsr  $5B64
006f46: 85 b5     sta  $B5
006f48: a5 ba     lda  $BA
006f4a: c9 03     cmp  #$03
006f4c: d0 0b     bne  $6F59
006f4e: a5 b5     lda  $B5
006f50: c9 fa     cmp  #$FA
006f52: d0 02     bne  $6F56
006f54: e6 b6     inc  $B6
006f56: 4c 89 cf  jmp  $CF89
006f59: c9 0f     cmp  #$0F
006f5b: d0 0b     bne  $6F68
006f5d: a5 b5     lda  $B5
006f5f: c9 fa     cmp  #$FA
006f61: d0 02     bne  $6F65
006f63: e6 b6     inc  $B6
006f65: 4c 89 cf  jmp  $CF89
006f68: c9 0d     cmp  #$0D
006f6a: d0 11     bne  $6F7D
006f6c: a5 b5     lda  $B5
006f6e: c9 fa     cmp  #$FA
006f70: d0 02     bne  $6F74
006f72: e6 b6     inc  $B6
006f74: c9 1b     cmp  #$1B
006f76: d0 02     bne  $6F7A
006f78: e6 b6     inc  $B6
006f7a: 4c 89 cf  jmp  $CF89
006f7d: c9 0e     cmp  #$0E
006f7f: d0 08     bne  $6F89
006f81: a5 b5     lda  $B5
006f83: c9 fa     cmp  #$FA
006f85: d0 02     bne  $6F89
006f87: e6 b6     inc  $B6
006f89: a6 b9     ldx  $B9
006f8b: a5 b6     lda  $B6
006f8d: 60        rts
006f8e: a5 b8     lda  $B8
006f90: d0 1b     bne  $6FAD
006f92: b9 2c 2a  lda  $2A2C,y
006f95: 18        clc
006f96: 65 b1     adc  $B1
006f98: 85 b1     sta  $B1
006f9a: b9 7c 2a  lda  $2A7C,y
006f9d: 65 b2     adc  $B2
006f9f: 85 b2     sta  $B2
006fa1: a5 b3     lda  $B3
006fa3: 69 00     adc  #$00
006fa5: 85 b3     sta  $B3
006fa7: a5 b4     lda  $B4
006fa9: 69 00     adc  #$00
006fab: 85 b4     sta  $B4
006fad: 60        rts
; Theron's Quest USA — static skill-rank evaluator candidate
; Source: authentic TQUS02.bin, MD5 f23601102138f87c33025877767ebf76
; Raw source offset: $9AE3A; matched XP-read sequence in each of seven copies
; MAME unidasm -arch h6280 -basepc 0x6eba; 244-byte listing
; SHA-256 of listing: e4318df763de6c8108c695225af55c143c9f19d9615f7d74eac60db6d7886c36
; Static candidate only. Runtime bank/MPR, caller, and helper semantics are
; not bound. In particular $5B8F, $5B62, $5B64, and $CF8E need same-session
; execution evidence before using this code to derive native skill levels.
