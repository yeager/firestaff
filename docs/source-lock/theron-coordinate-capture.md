# Theron coordinate capture

The coordinate verifier checks the bounded PCE Fast motion receipt against
the original Japanese Rev. 1 Track 02 payload. It checks paired instruction
boundaries at $C1FC and $C203, MPR1=$F8 and MPR6=$6E, the staged bytes
at $20B4/$20B5 and the destination at $2040/$2041. It reports changes
without assuming that a change is a single tile step. Teleports and initial
transfers can change coordinates by more than one tile.

The original Track 02 MODE1/2048 payload must have SHA-256
9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5.
The instruction at payload offset $1D9FC is 73 B4 20 40 20 02 00.
The same bytes occur in other dungeon payload regions. The observer
independently checks the mapped instruction bytes before recording a pair.
A trace header and matching source file do not authenticate the trace itself.

Use the separately built Mednafen 1.32.1 PCE Fast motion observer and
the existing capture_theron_motion_receipt.sh procedure from the motion
receipt tooling. Keep all media, firmware, raw traces and saves in a new
private directory outside the checkout. The capture procedure needs Xvfb
and xdotool on Linux. Set MEDNAFEN to the instrumented executable, SYSCARD
to the System Card 3 ROM, CUE to the original JP Rev. 1 CUE and TRACK02
to its MODE1/2048 payload.

    sh scripts/capture_theron_motion_receipt.sh "$MEDNAFEN" "$SYSCARD" "$CUE" "$WORK/capture"
    python3 scripts/verify_theron_coordinate_capture.py "$WORK/capture/motion.trace" --jp-track02 "$TRACK02"
    THERON_MOTION_TRACE="$WORK/capture/motion.trace" python3 tests/test_theron_coordinate_capture.py -v

A nonzero exit means the source or receipt did not meet the checks.
The input timing is sensitive to host speed. An absent movement receipt
is inconclusive. The tests mutate copies of the authentic receipt in
memory and do not modify the original.

For one cold JP run with the private observer, five paired transfers
included three position changes. The transfers changed (02,03) to
(03,03), (03,03) to (02,03), and (06,00) to (05,00). The receipt SHA-256 was
8c052c84ec04272d84d568d3257c35ed20faa3637a8e1a3098dd352e52c92678.
The raw receipt is not bundled. The observer does not establish a
specific input-to-movement causal link, collision behavior, active map
identity, or a stage-clear save. Its output is a research observation.
