# JP initial scene slot window

The cold JP trace sampled $CD9A and each $CDBD return at frame 4233.
The last writer of $32 was $50BA in bank $68, within the adjacent
camera transform $50AF. The last writers of the three stored handles
were $D811/$D816 in bank $6A. Their $36/$37 inputs came from
$518A/$518F in bank $68, the linked-record read at $5179.
The remaining 27 direction-zero pairs were written by $D54D/$D552 in
bank $6C at frame 4232. These instructions clear the direction's 30
pairs to $FFFF with a stride of four. Other window bytes have separate
owners and are preserved by the helper.

The private window capture SHA-256 is
`671f716f5aef8ff60f966ea203123385c4d5f0cca5fb7bf1ad1ab845bcc7ab0d`.
The private input-write capture SHA-256 is
`28f8d8f51526e5ce424c20e56f7a3d77112201657ba3e977d92e954988b0af86`.
Both captures are excluded from the repository.

The helper composes the initial map chain and authenticated slot store.
It clears only the requested direction and accepts only type-6 chains
ending at $FFFE with direct, free stage selections. A fallback, an
unknown record, or an unsupported chain fails without publishing writes.
It does not model subsequent list mutation or all $D7D7 effects. The
caller owns the live $32/$33 values, using the camera helper at the
actual source call boundary. In the sampled cold path $32 remains $01
at each return. General handler calls may change it and require live
ownership.
