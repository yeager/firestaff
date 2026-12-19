# CSB F31 switch button selection

ReDMCSB `SWITCH.C` F2279 registers the button bounds. The input loop
calls F2280 for every hit before returning the exit status or repeating
the language loop. The compositor now draws the selected source bitmap
for all four buttons.

The original SWITCHTW.EXP test checks the decoded bitmap hash and pixels
outside its rectangle for both languages. The source does not wait for a
VBlank before an exit, so the duration of a visible pressed exit button
on physical hardware remains unverified.
