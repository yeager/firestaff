# Theron scene ground scan

The tile setup's ground-scan route enters $568D (JP) or $568F (US).
The loop tests $36/$37 for $FFFE, then calls $510C to extract bits 10–13
of the handle. Types 0–2 follow the little-endian word at record offset 0
through $5179/$517E. Type 3 first calls $51A2/$51A7, which reads record
byte 5 through $51C5/$51CA and shifts it right four places into $4D.
It then follows the same word. Types 4–15 and $FFFE reach $5705/$5707.
$FFFF is not the sentinel.

$5142/$5147 maps the table bank at $00+$0C, takes the stride and base
address from the regional tables, and adds the low ten handle bits times
the stride with 16-bit wrapping. The selected record bank is $00 plus the
regional bank-table entry. The adapter exposes the next handle, optional
$4D write, record address and resulting MPR3 shadow one iteration at a time.
It does not execute subsequent $5705/$5707 drawing or implement every
scratch-register effect of the source routines.

The caller supplies the live $36/$37, $00 and MPR3 after $5034. Bank views
must represent the current memory mapping and remain stable during a step.
A view may alias the table bank. Records crossing the mapped 8 KiB page,
unavailable views and invalid source identities are rejected without
changing state or output. The host chooses an iteration budget and applies
reported stores to its own state. The adapter does not prove that a
particular world supplies a given live handle or that the chain terminates.

The optional test authenticates JP and US Track 02 BIN or ISO images and
checks all 65,536 handles with the authentic regional table and record bank
mapped as a controlled read-only fixture. It also checks source rejection,
unavailable banks and world identity. This is a source-format regression,
not a captured live map traversal. Set the existing
FIRESTAFF_THERON_TRACK02_JP_RAW, FIRESTAFF_THERON_TRACK02_JP_ISO,
FIRESTAFF_THERON_TRACK02_RAW and FIRESTAFF_THERON_TRACK02_US_ISO
environment variables to the corresponding private images. The test
returns 77 if no image is configured.
