# Stage-two indexed store

The bounded $425C/$425E projection reads the live indirect pointer at
$201C/$201D plus Y through the caller's MPR mapping, then stores A at
$2780+X. It preserves read-before-write ordering for aliased banks.
The caller supplies the preceding operand-reader state and owns script
execution, interrupts and timing. The cold trace identifies this route as
a producer of the later $278A register seed. The test verifies regional
source instructions and exercises mapped, aliased and wrapping reads.
