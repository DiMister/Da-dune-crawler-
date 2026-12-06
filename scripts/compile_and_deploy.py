"""Compile the Sesame firmware and upload it to the Lolin S2 Mini.

Usage, from anywhere:

    python scripts/compile_and_deploy.py
    python scripts/compile_and_deploy.py --port COM3
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from sesame_cli import compile_sketch, find_port, upload_sketch


def main() -> None:
    parser = argparse.ArgumentParser(description="Compile and upload the Lolin S2 Mini firmware.")
    parser.add_argument("--port", help="Serial port, for example COM3. Detected when omitted.")
    args = parser.parse_args()
    compile_sketch()
    upload_sketch(find_port(args.port))


if __name__ == "__main__":
    main()
