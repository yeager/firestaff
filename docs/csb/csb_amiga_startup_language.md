# CSB Amiga multilingual startup language

ReDMCSB `SWITCH.C` F1288 calls F1298 on the initial A35M launch.
`APPBLANG.C` F1298 checks the Alt keys and, unless either is held,
F1291 searches the DungeonMaster volume for CSBGAMEF.DAT, CSBGAME.DAT
and CSBGAMEG.DAT in that order. A match bypasses the language selector.
After a selection, F1299 creates the corresponding marker on a writable
original volume and removes the other markers. A31M has no corresponding
automatic selection branch.

Firestaff currently shows the A35M selector on each launch. The original
media must remain read-only. Reproducing the remembered choice would
require a separate Firestaff setting and an equivalent way to force the
selector. No original disk marker is created or deleted.
