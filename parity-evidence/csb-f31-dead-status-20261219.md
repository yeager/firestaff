# CSB F31 dead status box

ReDMCSB `CHAMDRAW.C` F0292 blits C008 for a dead champion, then calls
F0650 for C163. The separate C159 fill belongs to the living branch.
F31E/J C008 contains C12 pixels at columns 41 and 42 of the name band.
The compositor preserves the bitmap outside the opaque name cells.

The original-media launcher test uses a controlled short name and compares
the remaining name band with C008 in both editions. It also checks the
living C159 clear. This is a bounded composition check, not a complete
interactive visual comparison.
