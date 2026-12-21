#!/usr/bin/env python3
"""Compare the native NBG2 format projection with the retail SH-2 routine."""
import sys

from verify_nexus_vdp2_format_sh2 import main


if __name__ == "__main__":
    sys.exit(main(2))
