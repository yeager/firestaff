# CSB Zytaz Tripo review

## Result

A single H3.5 multiview generation used the local F31E G647 front and G648
side references. The empty G649 record was excluded. The attack image was
excluded from the neutral multiview input. The source graphics were uploaded
with the user's authorization. The requested detailed geometry, standard
texture and PBR options were within the authorized 90-credit limit according
to the published feature prices. The task response did not report the
actual charge.

The exported GLB was inspected in Blender from four directions. Blender
reported one mesh, 2,724,836 vertices, 4,765,954 polygons, three materials,
five images and no armature. Its SHA-256 is
`c9d4f531c55fee7cd9f992c6e4a94b7d5a81d78e1811d853bfd2bae606568cc5`.
The shroud became a blocky set of visible cells and the eye was obscured
by the front geometry. The result is too dense and lacks a rig for the
Modern viewport. It was rejected for runtime use. The existing Bob-authored
Zytaz remains active.

## Reproduce locally

Keep the exported GLB and the four Blender review renders in a private
working directory. Do not commit the game references or the GLB. Import the
GLB in Blender, inspect mesh and armature counts, then view the front,
profile, back and opposite profile with studio lighting. Compare the eye
and shroud to G647, G648 and G650. Check the actual rig and runtime budget
before considering any replacement.

The generated result does not establish source fidelity, animation quality
or in-game performance. No second paid generation was submitted for this
asset. A future candidate needs clean nonpixelated reference preparation
and an authored rig before runtime acceptance.
