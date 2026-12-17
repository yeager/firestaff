# US ground lookup candidate

The US initial bank $68 projection at $4FC0/$4FC7/$5007/$5039/$50CC
is qualified by five instruction-span fingerprints and the complete
regional Track 02 identity. The source bank starts at user offset $82000.
The $5039 candidate begins 44 05 86 and branches to $5040, which calls
$4FC7. On return it stores X/Y in $36/$37.

The distinct stage-two occurrence at raw $2BFDC9 begins 31 4F 20.
The historical US cold trace records only the three live bytes 44 05 86
at $0D1039 with MPR2=$68. This matches the initial-bank candidate
prefix, but does not authenticate the complete live routine or prove
its RAM source. See the existing US $C852 runtime call capture report.

The projection requires a matching authenticated world identity and
caller-owned live column, prefix and reference data. It does not
establish live execution or mutate RAM. Tests compare all initial
coordinates to the independent world ground-reference lookup and
exercise modified live inputs, mismatched identities and damaged media.
