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
SMALL_FONT_START = 512 + 0x30000
SMALL_FONT_SIZE = 3367 * 18
SMALL_FONT_SHA256 = "31d346d100b8616c26aa567df01239e58c5cce67f5f150bfa1620332861cc28d"


def extract(card: bytes, small: bool = False) -> bytes:
    if len(card) != CARD_SIZE or hashlib.md5(card).hexdigest() != CARD_MD5:
        raise ValueError("Expected the authenticated headered System Card 3 image")
    start, size, digest = ((SMALL_FONT_START, SMALL_FONT_SIZE, SMALL_FONT_SHA256)
                           if small else (FONT_START, FONT_SIZE, FONT_SHA256))
    font = card[start:start + size]
    if hashlib.sha256(font).hexdigest() != digest:
        raise ValueError("Unexpected font bitmap data")
    return font


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("system_card", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--small", action="store_true", help="export 12-by-12 bitmap data")
    args = parser.parse_args()
    output = args.output.resolve()
    repo = Path(__file__).resolve().parents[1]
    if output == repo or repo in output.parents:
        parser.error("Write the user-local font outside the repository")
    try:
        # Read at most one byte beyond the authenticated image size.
        with args.system_card.open("rb") as source:
            card = source.read(CARD_SIZE + 1)
        font = extract(card, args.small)
        with output.open("xb") as destination:
            destination.write(font)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Font import failed: {error}\n")


if __name__ == "__main__":
    main()
