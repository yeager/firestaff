# Theron scene surface table

The rectangle helper indexes an eight-byte surface table in mapped bank
$68. The JP helper at bank $70 $B8C3 loads $4842. The US helper at
$B946 loads $4848. The native reader checks the helper instruction prefix
and table address before copying entries from the caller's original
Track 02 image. The raw-sector conversion follows the same stage-2 layout
as the existing Track 02 reader.

The case 1 planner chooses entry X+3. This reader includes entries 0 through
10 for the planner's bounded host stages 0 through 7. A table entry does
not establish that a given stage reaches case 1. The caller still owns
the live stage, flags, bounds, selected champion and source dispatch.
The VDC bridge validates each selected surface before writing.

The source test uses hash-verified private JP and US media. No game data
is included in the repository.
