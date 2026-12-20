# CSB Atari ST title

The ST20/ST21 title path uses ReDMCSB `TITLE.C` F0437, `PALETTE.C`
F0436 and `BLTSHRNK.C` F0129. The source clock includes four eight-VBlank
palette transactions, 18 zoom frames, two hold VBlanks, the STRIKES
composition and the fade to black before the entrance handoff.

A local ST21 game-disk C001 decode was compared in memory with Hatari
ST/STE RGB captures using TOS 2.06. The PRESENTS frame and the completed
STRIKES composite each matched all 64,000 indexed source pixels after
sampling the doubled capture at the active-screen origin. The used
STRIKES palette entries also matched after expanding ST RGB3 components
by 34. No original media or captures are included in Git.

The focused M11 test covers both ST variants, palette boundaries,
fixed-point sampling and the entrance handoff. Intermediate zoom and
fade frames have no matched capture in this comparison. The initial
palette and CPU-dependent bitmap preparation time remain unverified.
The separate FTL boot logo is outside this comparison.
