# Nexus mouse startup in Ymir

A Japanese retail cold boot reached the title menu with a control pad for BIOS
startup and a Shuttle Mouse connected to port 1 at frame 14500. Mouse Start
was scheduled at frame 15000 and left at 15500. The final screenshot shows
New Game selected. SMPC recorded Start at frames 15001–15002 and left at
15501–15502. A previous run without mouse Start retained the Start prompt.
The endpoint does not isolate the effect of the later left button.

Two 90-frame runs loaded the resulting Ymir slot-3 state. Both connected the
mouse at frame 3. The second sent relative Y=20 at frame 10, observed by SMPC
at frame 11. The final screenshots were identical. The selected gameplay cursor
address range had no writes in either run, and the final high-WRAM snapshots
differed at two bytes outside that range. A separate control-pad Down run
selected Continue. These observations leave native mouse menu navigation
unverified. They do not establish original Saturn hardware behavior.

The capture uses the Yeager Ymir fork's --debug,
--capture-mouse-connect-frame and --capture-mouse-input options.
Firestaff's desktop pointer routing is a host input adapter and requires its
own runtime tests. The emulator is not a runtime dependency.

The retained captures include screenshots, a save state, SMPC reports, bounded
SH-2 write traces and WRAM snapshots. Keep these outside Git with the original
media. To verify the retained experiment, run

    python3 scripts/verify_nexus_ymir_mouse_startup.py /path/to/ymir_hotplug_20261218

The verifier checks the specific capture receipts and screenshots. It does not
prove general mouse support or complete menu and gameplay parity.
