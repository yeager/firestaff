# CPU IRQ1 entry and RTI

The bounded CPU entry follows the HuC6280 reference's eight-cycle IRQ
sequence: two dummy reads, PCH/PCL/P pushes, vector low/high reads and
the last cycle. The pushed P clears B. Entry sets I and clears D/T.
The live mapped $FFF8 vector points to $E870 on System Card 3.0.
The handler is caller-owned, and the VDC reservation remains active
until the source status read.

RTI checks the live opcode, pulls P then PC low/high and restores PC
without increment. It takes seven cycles in the reference core.
The bounded RTI projection requires stable stack RAM and mapping.
It follows logical pull order and does not model individual RTI bus
subcycles. The caller supplies live memory, clock advancement and
last-cycle IRQ sampling. It must prove the live frame and reach RTI
through the actual handler. No source handler execution is implied.

The optional System Card hash/byte test uses
FIRESTAFF_THERON_TEST_SYSCARD_PATH. CPU timing follows the HuC6280
reference's IRQ sequence and RTI opcode implementation.

The wait-step bridge executes a CMP or BEQ and enters IRQ1 immediately
when the live arbitration accepts the VDC. The caller resumes at the
mapped vector and owns the handler. Other IRQs remain explicit handoffs.
The wait's retained timer supplies A, so callers must only use the bridge
at the recurring wait boundary where that register is unchanged.

The mapped VDC adapter also binds a scene bitmap bus to the same CPU
mapping and device. MPR changes through the scene callback immediately
affect both buses. The direct scene test composes the plane and row prefix
through this shared mapping.
