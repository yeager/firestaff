# Theron display geometry projection

The normal wide-clock System Card $E29D path accepts mode bit 0 set,
columns 16–44 and rows 10–30. It stores mode masked with $05 at
$2244 and dimensions at $2245–46. The $E341 subroutine writes VSR,
VDR and VCR, then writes VCE control from $2244 XOR $04. The caller
writes HSR and HDR at $E30B–E339, then $E272 merges $0A into the
existing $2242 shadow and writes the low MWR byte. The final BIOS
register-selection shadow is $09.

The caller supplies the input registers and prior MWR shadow. The
projection does not execute the System Card, wait for an interrupt
or apply later game writes. In the observed JP cold run the call
has A=$01, X=$28, Y=$19 and prior MWR shadow $50. The resulting
VSR=$2302, VDR=$00C7, VCR=$00E2, HSR=$0403, HDR=$0827,
MWR low=$5A and VCE control=$05. A later game-side write changes the HSR high byte to $05 and
the HDR high byte to $03. Apply those writes separately when their
source path executes. The source RAM stub at $3961 first waits through
$E07B, calls $E069 with A=$05, calls $E29D with A=$01 X=$28 Y=$19,
and performs those two direct writes. Its raw user-data offset is
$71161 in JP and $71961 in US. The $E069 projection updates the MWR
shadow before geometry setup. The direct writes leave BIOS shadows
unchanged. The projected intermediate HDR is not the
final visible display configuration.

Set THERON_SYSTEM_CARD to the headered System Card 3 firmware to
verify the source branch. Other clock modes and fallback paths are
outside this helper.
