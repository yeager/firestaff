# Scene physical video I/O

This adapter connects the cold mapped bus's other-access callbacks to the
same VDC display, VCE palette and VCE control owners used by the host.
Bind the cold bus first, with the adapter as its other-context pointer,
then bind the adapter. All referenced objects must remain live.

The [Mednafen VCE register behavior](https://github.com/libretro-mirrors/mednafen-git/blob/master/src/pce/vce.cpp)
and [PCE I/O routing](https://github.com/libretro-mirrors/mednafen-git/blob/master/src/pce/pce.cpp)
support the VCE operations. The existing VDC device and display APIs
own VDC writes, VRR and status acknowledgement. Only the first VDC
$0000/$0002/$0003 and VCE $0400/$0402-$0405 windows are admitted,
including VCE data reads at $0404/$0405.

[Mednafen PCE CD I/O](https://github.com/libretro-mirrors/mednafen-git/blob/master/src/pce/pcecd.cpp)
models $1807 write bit 7 as setting the backup enable latch and
$1803 read as clearing it. The adapter uses the cold bus's existing
latch. The $1803 value is supplied by the external CD owner, and a
failed read leaves the latch unchanged. Other addresses, mirrors and
unsupported operations go to the caller's fallback, or fail explicitly
when no fallback exists. No CD controller or open-bus value is invented.

These callbacks represent actual accesses, including side effects.
They cannot be used for nonmutating peeks. The caller owns clocking,
I/O wait states, CD state and reset. The control pointer must be the
same byte used by the host line clock.
