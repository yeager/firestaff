# Theron direction display continuation

After the changed-direction prefix, JP $68:4F83 and US $68:4F88
double X and read the low and high tile-offset bytes from the live
MPR3 window. The low byte is stored in $2A. $4FA7 JP / $4FAC US
starts Y at $0C and repeatedly subtracts $20 while the byte's sign
bit is set, incrementing Y each time. The normalized byte and Y
are stored in $2B/$2C.

The routine then loads the little-endian word at $6971+2*X
(JP) or $6945+2*X (US), adds $6979 or $694D modulo 65536,
and stores the result in $34/$35. Here X is the original direction.
The output includes the doubled X left by the source routine.
The caller supplies the live bank after the prefix and owns CPU
scheduling and the rest of the machine state.

The 47-byte instruction span beginning $68:4F83 JP has SHA256
adf8faec13ed2c3e6bd418e93fd9c34dfb2e440c468c0ad3716c069846d43fd6.
The US span at $68:4F88 has SHA256
708f8fe6ed5db435897f0b19d8b249da108286c267ba139f6a35d314b3c39e00.
The source reader checks the regional instruction sequence against
authenticated Track 02 media. The focused test covers all 256 high
bytes for each direction with controlled live bank contents. It does
not infer when a direction changes or establish the US live mapping.
