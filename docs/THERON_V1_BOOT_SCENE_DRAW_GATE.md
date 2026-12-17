# Cold boot scene draw dispatch

At JP $6A:CC9A / US $6A:CCAD, the nested $4200 allocator
uses the temporary $2EFB/$2EFC mode established by $4190.
For the cold alternate branch, $CD3F/$CD52 stores $BB=$A0
and $BA=$DA-1. $CD8C/$CD9F clears the regional busy byte
before calling $50AF/$50B4.

The boot adapter binds those values to the initialized scene
owner and active nested schedule. It requires the caller to enter
at the actual dispatch boundary, with the original pose still
live and the seeded clock outside an IRQ. It does not advance the
clock, schedule an IRQ, execute the scan, or publish a frame.
The source pose stored in the runtime is the pre-teleport pose;
the separate native world snapshot is checked for changes.

The test exercises the nested schedule and authenticated JP and US
BIN/ISO initialization. It checks the resulting call and busy clear,
rejects stale world state and decimal mode, and prevents duplicate
dispatch. The test supplies explicit startup clock and override inputs.
