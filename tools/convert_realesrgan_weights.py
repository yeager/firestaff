#!/usr/bin/env python3
"""Convert realesr-general-x4v3.pth to the file that m11_neural_net.c reads.

Source: https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/realesr-general-x4v3.pth
(BSD 3-Clause, Copyright (c) 2021 Xintao Wang). Needs PyTorch and NumPy.
"""
import hashlib
import sys

import numpy as np
import torch

SOURCE_SHA256 = "8dc7edb9ac80ccdc30c3a5dca6616509367f05fbc184ad95b731f05bece96292"
LAYERS, FEATURES = 34, 64


def main():
    if len(sys.argv) != 3:
        raise SystemExit(f"usage: {sys.argv[0]} realesr-general-x4v3.pth OUTPUT")
    with open(sys.argv[1], "rb") as source:
        if hashlib.sha256(source.read()).hexdigest() != SOURCE_SHA256:
            raise SystemExit("not the expected realesr-general-x4v3.pth")
    state = torch.load(sys.argv[1], map_location="cpu", weights_only=True)
    state = state.get("params", state)
    out = [b"FSNETX4\x01", np.array([FEATURES, LAYERS], "<u4").tobytes()]
    for layer in range(LAYERS):
        names = [f"body.{2 * layer}.weight", f"body.{2 * layer}.bias"]
        if layer < LAYERS - 1:
            names.append(f"body.{2 * layer + 1}.weight")
        out += [state.pop(name).numpy().astype("<f2").tobytes() for name in names]
    if state:
        raise SystemExit(f"unexpected weights: {sorted(state)}")
    with open(sys.argv[2], "wb") as target:
        target.write(b"".join(out))


if __name__ == "__main__":
    main()
