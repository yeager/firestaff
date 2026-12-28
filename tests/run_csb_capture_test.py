#!/usr/bin/env python3
"""Run a CSB capture test when the optional Pillow dependency is installed."""

import importlib.util
import runpy
import sys


if __name__ == "__main__":
    if importlib.util.find_spec("PIL") is None:
        print("Pillow is required for CSB capture tests")
        raise SystemExit(77)
    test = sys.argv[1]
    sys.argv = [test]
    runpy.run_path(test, run_name="__main__")
