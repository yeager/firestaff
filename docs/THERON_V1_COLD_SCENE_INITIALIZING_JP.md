# Cold JP scene gate inside startup initialization

The first cold JP gate runs synchronously inside $68:4190.
A private authenticated cold execution at frame 4232 recorded
stack bytes $21 $46 $69 $04 $42 $3F $40 at $6A:CB9A.
The return at $4621 belongs to the self-patched JSR at $461F.
The saved MPR6 is $69. The adjusted inline return $4204
belongs to the $45DD gateway at $4200 with descriptor $4B9A.
The outer $403F return belongs to JSR $4190 at $403D.
The first timer clear at $4053 occurs after this gate.

The observed gate had timer $07, RNG $2942 and zero $267C
overrides. Two RNG calls within the first allocation produced
$84E8 then $621A. This capture does not establish a universal
host IRQ schedule or the two timer samples.

The initializing adapter requires a live startup-wait owner
inside its $4190 call and a seeded clock. Its caller identifies
the precise nested $4200 position and supplies live overrides
and decimal state. Successful allocation commits the stage's
updated RNG to the clock without changing timer or phase.
Failure preserves the runtime, clock and receipt. Later source
gates and resumed states remain outside this adapter.

The test authenticates JP BIN and ISO startup source windows
and uses a stub for the cold allocation boundary. It checks
the observed seed and two RNG advances, rejection and atomicity.
The existing cold scene tests cover the underlying allocation.
