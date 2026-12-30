"""Store the creature maps compactly. The layout is in docs/dm1/modern-creature-skins.md."""

import numpy as np
from PIL import Image

QUALITY = dict(surface=86, slope=62, masks=78)


def half(channel):
    return np.asarray(Image.fromarray(channel).resize((channel.shape[1] // 2, channel.shape[0] // 2), Image.BOX))


def save_maps(folder, creature, surface, relief):
    """surface: RGB and roughness. relief: slope RG, occlusion, glow. Both uint8."""
    slope = np.concatenate([relief[..., 0], relief[..., 1]])
    masks = np.concatenate([half(c.copy()) for c in (surface[..., 3], relief[..., 2], relief[..., 3])])
    size = 0
    for name, pixels in (("surface", surface[..., :3].copy()), ("slope", slope), ("masks", masks)):
        path = f"{folder}/{creature:02d}_{name}.jpg"
        Image.fromarray(pixels).save(path, quality=QUALITY[name], optimize=True)
        with open(path, "rb") as file:
            size += len(file.read())
    return size
