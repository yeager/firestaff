0066a7: b9 cb 2a  lda  $2ACB,y
0066aa: 85 b1     sta  $B1
0066ac: b9 1b 2b  lda  $2B1B,y
0066af: 85 b2     sta  $B2
0066b1: b9 6b 2b  lda  $2B6B,y
0066b4: 85 b3     sta  $B3
0066b6: b9 bb 2b  lda  $2BBB,y
0066b9: 85 b4     sta  $B4
0066bb: 20 7b cf  jsr  $CF7B
0066be: a5 ba     lda  $BA
0066c0: c9 03     cmp  #$03
0066c2: f0 34     beq  $66F8
0066c4: 90 32     bcc  $66F8
0066c6: 38        sec
0066c7: e9 04     sbc  #$04
0066c9: 4a        lsr  a
0066ca: 4a        lsr  a
0066cb: a6 b9     ldx  $B9
0066cd: 20 8d 5b  jsr  $5B8D
0066d0: b9 cb 2a  lda  $2ACB,y
0066d3: 18        clc
0066d4: 65 b1     adc  $B1
0066d6: 85 b1     sta  $B1
0066d8: b9 1b 2b  lda  $2B1B,y
0066db: 65 b2     adc  $B2
0066dd: 85 b2     sta  $B2
0066df: b9 6b 2b  lda  $2B6B,y
0066e2: 65 b3     adc  $B3
0066e4: 85 b3     sta  $B3
0066e6: b9 bb 2b  lda  $2BBB,y
0066e9: 65 b4     adc  $B4
0066eb: 85 b4     sta  $B4
0066ed: 20 7b cf  jsr  $CF7B
0066f0: 46 b4     lsr  $B4
0066f2: 66 b3     ror  $B3
0066f4: 66 b2     ror  $B2
0066f6: 66 b1     ror  $B1
0066f8: a0 01     ldy  #$01
0066fa: a5 b4     lda  $B4
0066fc: 05 b3     ora  $B3
0066fe: d0 0c     bne  $670C
006700: a5 b2     lda  $B2
006702: c9 01     cmp  #$01
006704: b0 06     bcs  $670C
006706: a5 b1     lda  $B1
006708: c9 f4     cmp  #$F4
00670a: 90 0b     bcc  $6717
00670c: c8        iny
00670d: 46 b4     lsr  $B4
00670f: 66 b3     ror  $B3
006711: 66 b2     ror  $B2
006713: 66 b1     ror  $B1
006715: 80 e3     bra  $66FA
006717: 84 b6     sty  $B6
006719: a5 b7     lda  $B7
00671b: d0 59     bne  $6776
00671d: 20 60 5b  jsr  $5B60
006720: c9 fa     cmp  #$FA
006722: d0 02     bne  $6726
006724: e6 b6     inc  $B6
006726: c9 fa     cmp  #$FA
006728: d0 04     bne  $672E
00672a: e6 b6     inc  $B6
00672c: e6 b6     inc  $B6
00672e: a9 0a     lda  #$0A
006730: 20 62 5b  jsr  $5B62
006733: 85 b5     sta  $B5
006735: a5 ba     lda  $BA
006737: c9 03     cmp  #$03
006739: d0 0b     bne  $6746
00673b: a5 b5     lda  $B5
00673d: c9 fa     cmp  #$FA
00673f: d0 02     bne  $6743
006741: e6 b6     inc  $B6
006743: 4c 76 cf  jmp  $CF76
006746: c9 0f     cmp  #$0F
006748: d0 0b     bne  $6755
00674a: a5 b5     lda  $B5
00674c: c9 fa     cmp  #$FA
00674e: d0 02     bne  $6752
006750: e6 b6     inc  $B6
006752: 4c 76 cf  jmp  $CF76
006755: c9 0d     cmp  #$0D
006757: d0 11     bne  $676A
006759: a5 b5     lda  $B5
00675b: c9 fa     cmp  #$FA
00675d: d0 02     bne  $6761
00675f: e6 b6     inc  $B6
006761: c9 1b     cmp  #$1B
006763: d0 02     bne  $6767
006765: e6 b6     inc  $B6
006767: 4c 76 cf  jmp  $CF76
00676a: c9 0e     cmp  #$0E
00676c: d0 08     bne  $6776
00676e: a5 b5     lda  $B5
006770: c9 fa     cmp  #$FA
006772: d0 02     bne  $6776
006774: e6 b6     inc  $B6
006776: a6 b9     ldx  $B9
006778: a5 b6     lda  $B6
00677a: 60        rts
00677b: a5 b8     lda  $B8
00677d: d0 1b     bne  $679A
00677f: b9 2b 2a  lda  $2A2B,y
006782: 18        clc
006783: 65 b1     adc  $B1
006785: 85 b1     sta  $B1
006787: b9 7b 2a  lda  $2A7B,y
00678a: 65 b2     adc  $B2
00678c: 85 b2     sta  $B2
00678e: a5 b3     lda  $B3
006790: 69 00     adc  #$00
006792: 85 b3     sta  $B3
006794: a5 b4     lda  $B4
006796: 69 00     adc  #$00
006798: 85 b4     sta  $B4
00679a: 60        rts
; Theron's Quest Japan — static skill-rank evaluator candidate
; Source: authentic TQJP02.bin, MD5 b7afb338ad31be1025b53f9aff12d73a
; Raw source offset: $9A4F7; matched XP-read sequence in each of seven copies
; MAME unidasm -arch h6280 -basepc 0x66a7; 244-byte listing
; SHA-256 of listing: cc644d456c8b089610f491b6c068cec406217289bd037afa0b9298d1b02d57da
; Static candidate only. Runtime bank/MPR, caller, and helper semantics are
; not bound. In particular $5B8D, $5B62, $5B64, and $CF7B need same-session
; execution evidence before using this code to derive native skill levels.
