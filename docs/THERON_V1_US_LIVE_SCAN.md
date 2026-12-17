# Theron US live scene scan verification

The optional US scan tests replay live HuC6280 dispatch snapshots from an
authentic US disc run. Set `FIRESTAFF_THERON_US_SQUARE_SCAN_TRACE` to the
bank-inclusive capture and `FIRESTAFF_THERON_US_OPEN_SCAN_TRACE` to the
compact capture. Set `FIRESTAFF_THERON_TRACK02_RAW` and/or
`FIRESTAFF_THERON_TRACK02_US_ISO` to authenticated US media. The ISO is the
full Track 19 plus Track 02 tail representation accepted by the media reader.

The private compact capture has SHA-256
`05dc1228cf21d70b84d8939413ca5a287cacc712e61e40802346fb1691e405ae`.
The bank-inclusive capture has SHA-256
`819c3d763e959416c889d74f4b8fad9f9a82d846a4620693eae35bce4a73287b`.
Both contain 100 instruction-boundary snapshots from frame 5135. The
capture uses the live CPU X/Y registers, all eight MPRs and the 8192-byte
physical work RAM bank. MPR0/1/2/5/7 are FF/F8/68/70/00 throughout. MPR3,
MPR4 and MPR6 vary. The bank-inclusive capture additionally records
physical banks 68 through 87 inclusive at each square entry. These bytes
can differ from the initial CD data.

The square test checks 29 completed US $4FD3 to $502A scans and three
$552F to $5535 initialization transitions. It compares all work RAM
except the caller-owned CPU stack at $2100-$21FF, and checks the resulting
MPR3 through MPR6 and returned X/Y. The final square entry is truncated
by the capture limit. US square finish is not covered by this capture.
The open test checks two $55B3 to $55CD transitions with the same RAM
stack exclusion and MPR3 checks. The subsequent $560F events are outside
those calls. No $5805 external-call continuation was observed. Existing
JP capture coverage remains separate.

Private captures and disc bytes are not distributed. The tests establish
equivalence for these observed boundaries and supplied live banks.
They do not establish ownership of live bank mutation or a complete US
scene renderer.
