#!/usr/bin/env python3
"""Replay optional private VDC IRQ port traces."""
import os
import subprocess
import sys


def main():
    trace = os.environ.get("FIRESTAFF_THERON_V1_SCENE_IRQ_VDC_TRACE")
    if not trace:
        return 77
    command = [sys.argv[1], trace]
    dma = os.environ.get("FIRESTAFF_THERON_V1_SCENE_IRQ_DMA_TRACE")
    if dma:
        command.append(dma)
    subprocess.run(command, check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
