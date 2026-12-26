# Bob modeling sources

Use Tripo Studio for monster and object generation, and Bob locally for
geometry editing and validation. Keep original game art and generated
studies outside Git. GPT-6.3 Astra is the requested modeling review agent.

`creature_from_mask.py` creates an editable, source-shaped Bob relief study
from a locally supplied RGBA PNG. The PNG must have the verified source palette
and transparent background. This tool does not infer a color key. It retains
holes and disconnected details and creates colored front surfaces. The study
is a relief, with no inferred anatomy or animation. It is not a production
creature mesh and is not loaded by the game.

```sh
python3 tools/bob/creature_from_mask.py /local/source.png /local/study.pipe
bob eval /local/study.pipe --out /local/study.glb
```

The script requires Pillow. Check Bob's solid diagnostics and compare the
result with the source in multiple views before authoring an animated model.
Bob uses Z-up coordinates. Convert to Firestaff's Y-up convention before
integrating any production mesh.
