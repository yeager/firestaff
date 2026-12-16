# Theron JP scene pose projection

The bounded adapter projects the current native party pose into the
coordinate lookup used at $6A:CBC4 and $6A:CC1D. The caller supplies
stage 0 or 1. Stage 0 uses $40/$41 directly. Stage 1 sets $B8 to
($3F + 2) & 3, then $68:50AF adds the direction offsets at $5084/$5088
with byte wrapping before $5034. The adapter returns the initial ground
reference and ordinal. It does not resolve object chains or dispatch
drawing commands.

On the cold JP route $41F2/$41F6/$41FA initialize 1/0/0. At frame 4238,
$C2AF copies the teleport destination 2/3 to $2040/$2041. The native
startup route reports pose 2/3/1. The $57CC proximity routine temporarily
increments $3F and restores it at $5800. A separate $C490–$C4A0
commit writes party record 2/3/0/3, so that record alone does not
establish the live direction.

The caller must supply a world bound to the authenticated JP image.
The adapter accepts its identity label and checks the world's verified
ground directory through the existing lookup. It does not independently
hash the world. The cold $6A:CB9A path first resolves a text record.
A causal link from a live party pose to a complete scene draw and palette
selection remains unproven. Stages 2 and 3 require additional source
selection and are outside this adapter.
