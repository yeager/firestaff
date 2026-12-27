# Couatl bite in Modern

On PC34 map 4, the live Couatl group at 0x102a turns toward a party
standing at (7,24). Its ACTIVE aspect selects the G626 bite without
a host damage flash. ReDMCSB DUNVIEW.C F0115:5330-5331 gives side
and back bitmaps precedence over the attack bitmap.

The source viewport now reads the Couatl's checked ACTIVE direction and
aspect, as it already does for the single Oitu and Vexirk. Modern
uses the bite pose only for the selected attack bitmap. The native
regression advances real ticks and checks three G626 frames through
the CPU and optional OpenGL presenters.

This verifies the map 4 single-member encounter. It does not establish
all Couatl group formations or retail attack timing parity.
