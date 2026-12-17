# Stage-two bank setup

The explicit zero-result startup branch returns to $4050. The source
loads the System Card 3 byte at $FFF5 ($80), maps page 3 to that bank,
and executes TII $4000→$6000 for $00E3 bytes. The two logical windows
alias the same bank at this point. The transfer still performs ordered
live reads and writes and saves/restores Y/A/X on the mapped stack.

The subsequent TAM/INA sequence establishes MPR2–6 as $80–$84.
BSR $40A9 reads the four source bytes at $40DC–$40DF into
$FC/$FE/$FD/$F8. It sets $FA/$FB to $3000 and $FF to 1, then calls
$E009. Both source return frames remain on the live stack.

The reference System Card 3 headered image has MD5
ff1a674273fe3540ccef576376407d1d. Its $FFF5 byte is $80.
No BIOS is required at runtime. The caller owns clock advancement,
IRQ arbitration and live memory. The adapter stops at $E009 and
supplies no CD-read result. The subsequent $40D0 retry branch and
$4080 CD_EXEC path remain unimplemented here.

The regional test authenticates game media and checks the bank state,
live parameters and stack with an explicit $4050 input fixture.
