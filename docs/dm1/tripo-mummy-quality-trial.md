# DM1 Mummy Tripo quality trial

One Tripo HD H3.5 multiview generation used the PC 3.4 Mummy records
G613 front, G614 profile and G615 rear. G616 is a strike pose and was
excluded from the camera inputs. The source images are private game media
and are not stored in the repository.

The requested settings were standard geometry, 4K textures and PBR.
The Tripo task was `01a2c131-19ed-79ba-b117-7a9246a37d0b` and the model
was `01a2c132-e58d-7a37-862e-9bc519239acc`. The documented estimate
was 55 credits against the user's limit of 90 per asset. The service did
not expose the actual charge. No paid edits or rigging were requested.

The private GLB is stored under
`~/.local/share/firestaff-private/dm1-tripo/Mummy.glb`.
Its SHA-256 is `a530509cc21f236d910521dccf0259ce839d03d0058734e259cdd8257acbfd25`.
The file contains one mesh, three embedded images and no skin. It is not
integrated into the game. Compare it with the native model and source
views before deciding whether to replace the existing rig.

## Review

The exported model's isolated orthographic silhouette overlaps the source
front, profile and rear by 83.1%, 88.0% and 88.8% after independent size
normalization. This comparison excludes placement. The model also turns
source floor shadows into protrusions at the hips and retains pixel-like
patches in its texture. It has no attack pose or rig. The trial is a
candidate for local cleanup and rigging, and its silhouette scores do not
establish an improvement in the rendered game.
