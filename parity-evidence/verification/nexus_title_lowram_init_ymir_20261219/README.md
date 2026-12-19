# Nexus low RAM initialization witness

The Ymir cold boot captured three master SH-2 writes to
`00200004..0020000B` through capture-loop frame 6829. They write the
bytes `4C 64` and the longword `00000001` at VDP1 frame 359. The
write receipt reports no dropped master or slave rows. The trace covers
the configured SH-2 write hooks and does not establish all bus writers.

The read trace filtered to PC `0601F16A` contains no rows in this run.
The capture therefore does not establish the later title-state read or
explain the value at frame 6826 in the earlier witness. The VDP1 frame
index and capture-loop frame index are distinct.

The run used the Yeager Ymir build with SHA-256
`3d9880480c0c34c53439544ef98a173d04a0530c66374b030b0d9f2396961cb6`,
the Japanese retail disc and its IPL. The isolated profile copied the
working title profile's configuration, ROMs and persistent state. Its
initial Japanese SMPC state had SHA-256
`ce6fc8be8756dc869d541709f7ea792862a2b8081c71a5706c1980a85a36c002`.
The capture used `--debug --capture-boot-frames 7600 --capture-no-present
--capture-no-instruction-trace --dump-memory`, with right inputs at
700, 720, 740, 760, 780 and 800, A at 830 and Start at 7000, each held
for two frames. The write range was `00200004:0020000C` and the
capture-loop range was `0:6830`. The read range was
`00200008:0020000C` with the PC filter above.
