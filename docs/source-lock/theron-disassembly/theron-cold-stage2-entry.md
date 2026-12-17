# Stage-two startup entry and service boundary

At $40E3 the source calls $4143. The latter writes eight bytes
to direct-page $F8–$FF and calls $E04E at $4163. The regional
source differs in the $FA/$FB pointer. The adapter checks both
source forms and retains their actual values.

System Card 3 identifies $E04E as BM_READ and $E054 as BM_DELETE.
The adapter stops at the first service boundary. A caller may
supply an actual RTS state at $4166 after owning the service and
its bus effects. The source compares A with zero. The zero path
branches to CLC/RTS, returns through $40E6/$40E8 and reaches
$4050. The nonzero path prepares $F8/$F9 and stops before the
$E054 call at $4172. Neither save service is implemented here.

The regional test authenticates game media and supplies explicit
stack and service-result fixtures to exercise both branches.
It does not establish a real BM_READ result or reach $40FA.
Source timing, IRQ arbitration and live memory remain caller owned.
