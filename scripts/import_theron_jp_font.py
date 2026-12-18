#!/usr/bin/env python3
"""Import the bitmap-only JP font from a user-owned System Card 3 image."""
import argparse
import hashlib
from pathlib import Path

CARD_SIZE = 262656
CARD_MD5 = "ff1a674273fe3540ccef576376407d1d"
FONT_START = 512 + 0x10000
FONT_SIZE = 3367 * 32
FONT_SHA256 = "81adcc7dbc2ed64bceb82f8e4501b543fb6c1b5e56e5a91e53fea78fe7bda0e9"


def extract(card: bytes) -> bytes:
    if len(card) != CARD_SIZE or hashlib.md5(card).hexdigest() != CARD_MD5:
        raise ValueError("Expected the authenticated headered System Card 3 image")
    font = card[FONT_START:FONT_START + FONT_SIZE]
    if hashlib.sha256(font).hexdigest() != FONT_SHA256:
        raise ValueError("Unexpected font bitmap data")
    return font


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("system_card", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    output = args.output.resolve()
    repo = Path(__file__).resolve().parents[1]
    if output == repo or repo in output.parents:
        parser.error("Write the user-local font outside the repository")
    try:
        # Read at most one byte beyond the authenticated image size.
        with args.system_card.open("rb") as source:
            card = source.read(CARD_SIZE + 1)
        font = extract(card)
        with output.open("xb") as destination:
            destination.write(font)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Font import failed: {error}\n")


if __name__ == "__main__":
    main()
