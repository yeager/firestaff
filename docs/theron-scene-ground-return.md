# Ground scan return and draw entry

$5705 JP / $5707 US copies $36/$37 to $4B/$4C and returns.
The $5527/$5529 scratch frame restores $B6..$BB before the gate's
patched $B025/$B0A8 JSR enters $B09E/$B121. The entry copies
$2711/$2717 to $271D/$271E and tests $47. For zero it calls
$C1DF, returning to inline data at $B0B3/$B136. For nonzero it
sets X=0 and calls $AC24/$AC32, returning to $B0D6/$B159.

The adapter requires the pending source gate and a completed scan
with matching live $36/$37. It checks the patched JSR through the
live bus and restores the six caller-supplied bytes saved before
$5527. The caller owns the source stack, flags, trampoline self
modification, scheduling and execution of the returned call.
Only the listed RAM effects and call registers are projected. The
$AC24 descriptor lookup and $C1DF drawing work remain separate.

The optional test authenticates JP/US BIN/ISO source spans and checks
both branches, all $47 values, RAM effects and rejection of stale
handles or patched calls. Its live state and patched JSR are controlled
fixtures. No captured $5705-to-entry execution is established.
Set the four FIRESTAFF_THERON_TRACK02_{JP_RAW,JP_ISO,RAW,US_ISO}
environment variables to private images. The test returns 77 with
no media configured.
