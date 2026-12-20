# CSB Atari ST far-pit visibility

ReDMCSB `DUNVIEW.C` F0116–F0118 omits the D3 pit when M554 is set.
The visible D3L/R views use M754 and the center uses M755. The
nearer F0119–F0124 views have separate invisible-pit graphics.

A local, in-memory decode of the ST20 and ST21 game disks produced
identical M754 (80×8) and M755 (96×8) rasters. The adjacent M51/M52
control graphics also matched across editions. Original data was not
copied to Git or sent to the build host.

The focused layout test checks normal and invisible D3 selection and
mirroring. It failed before the correction and passed afterward on trv2.
A matched in-game D3 capture remains necessary for screen-pixel parity.
