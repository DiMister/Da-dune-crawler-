"""Upload the last compiled Sesame firmware to the Lolin S2 Mini.

This does not compile. Run scripts/compile_and_deploy.py first after any
sketch change.

Usage, from anywhere:

    python scripts/deploy.py
    python scripts/deploy.py --port COM3
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from sesame_cli import find_port, upload_sketch


def main() -> None:
    parser = argparse.ArgumentParser(description="Upload the already compiled Lolin S2 Mini firmware.")
    parser.add_argument("--port", help="Serial port, for example COM3. Detected when omitted.")
    args = parser.parse_args()
    upload_sketch(find_port(args.port))


if __name__ == "__main__":
    main()
