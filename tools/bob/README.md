# Bob modeling sources

Run Bob locally using its documented CLI. The DM2 creature volume study is an
editable, synthetic proportion reference for Modern rendering. It is not a
finished creature model or a runtime asset.

```sh
bob eval tools/bob/dm2_creature_volume.pipe --out /path/to/study.glb
```

The study uses Z-up coordinates. Firestaff's creature renderer uses Y-up
coordinates and source-selected silhouettes. Convert coordinates and validate
the silhouette and material before integrating an export. Keep generated
previews and original game data outside Git.
