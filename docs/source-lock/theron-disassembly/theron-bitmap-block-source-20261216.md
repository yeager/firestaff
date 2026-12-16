# Bitmap block source resolution

The $69:C5E1 routine resolves one eight-byte TII source. It shifts
$9E right. With the old low bit set, $C5FF returns $A0/$A1 + Y and
advances Y by eight modulo 256. Otherwise it reads two bytes through
($A0),Y, incrementing Y between reads. The returned source is
((first + $A0) modulo 256) as the high byte and second & $FC as
the low byte. The $44FB JP / $4501 US helper adds zero-page $00
to $0A + (second & 3) and writes MPR5. Its PHP/PLP preserves the
clear carry used by the following ADC #$A0.

The $C672/$C685/$C698/$C6AB transfers write eight bytes each to
$2062/$206A/$2072/$207A. Dispatch at $C64B also has a conditional
$2082 transfer. The resolver handles one block only and assumes the CPU decimal flag is clear.
The sampled calls had decimal mode clear. The caller owns
dispatch, ordered pointer reads, MPR changes, TII reads and writes,
and timing. A source may be outside the MPR5 window after address
arithmetic. The caller must use the complete CPU mapping and preserve
TII alias behavior.

In the isolated cold JP trace, 603 consecutive resolver-to-transfer
pairs were consistent with the two branches. The trace did not record
the $9E value, so branch classification was inferred from the resolved
address and mapping. For example, $7DEC + $20 with bytes $00,$58
resolves to $A058 with MPR5=$72 when $00=$68. Another observed inline
address is $7E00. This does not establish a complete live producer
for $A0, Y, $9E or the other MPRs.

The sampled CD-RAM writes to banks $72–$78 came from System Card
$EA9C after $EA99 read the CD data port. All 329 sampled written bytes
matched the JP Track 02 projection at user offset
$81800 + (bank - $68) * $2000 + bank offset. This is a sampled
observation, not a proof of all CD reads or of mutable RAM contents.
The source verifier checks original JP and US code and pointer bytes
when private BINs are available. It exits 77 when neither is staged.
