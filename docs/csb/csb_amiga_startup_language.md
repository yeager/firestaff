# CSB Amiga multilingual startup language

ReDMCSB `SWITCH.C` F1288 calls F1298 on the initial A35M launch.
`APPBLANG.C` F1298 checks the Alt keys and, unless either is held,
F1291 searches the DungeonMaster volume for CSBGAMEF.DAT, CSBGAME.DAT
and CSBGAMEG.DAT in that order. A match bypasses the language selector.
After a selection, F1299 creates the corresponding marker on a writable
original volume and removes the other markers. A31M has no corresponding
automatic selection branch.

Firestaff stores the selected A35M language in its local settings after
a successful native handoff. Hold Alt while starting CSB to show the
selector again. Missing or invalid settings also show the selector.
The A31M and single-language editions retain their original startup paths.
Original media remains read-only. Firestaff never creates or deletes
language markers on the game disk.
