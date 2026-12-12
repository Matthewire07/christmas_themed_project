#!/usr/bin/env python3
"""Compile a sketch and upload it to the UNO R4 WiFi, pausing the bridge meanwhile.

Only one program can use the board's USB port at a time. This script asks a
running bridge to let go of the board, uploads, then lets the bridge reconnect
by itself, so nobody has to stop and restart it.

  python upload.py                        # uploads sketches/claude_gadget
  python upload.py sketches/my_idea       # another sketch folder
  python upload.py --port COM5            # if the board isn't found by itself

On Windows, type py instead of python; on a Mac or Linux, type python3.
"""

import argparse
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "bridge"))
from bridge import find_program  # noqa: E402  (finds arduino-cli even in an old terminal)

FQBN = "arduino:renesas_uno:unor4wifi"
PAUSE_FILE = ROOT / "bridge" / ".pause"   # the bridge watches for this file


def run(cmd):
    print("$ " + " ".join(cmd), flush=True)
    return subprocess.run(cmd).returncode


def find_board():
    try:
        from bridge import find_port
    except ImportError:
        return None
    try:
        return find_port()
    except Exception:
        return None


def main():
    parser = argparse.ArgumentParser(description="Compile and upload a sketch, pausing the bridge meanwhile.")
    parser.add_argument("sketch", nargs="?", default=str(ROOT / "sketches" / "claude_gadget"),
                        help="the sketch folder (default: sketches/claude_gadget)")
    parser.add_argument("--port", help="serial port, e.g. COM5 or /dev/cu.usbmodem1101")
    args = parser.parse_args()

    cli = find_program("arduino-cli")
    if not cli:
        sys.exit("Can't find arduino-cli. Ask Claude Code to follow SETUP.md, or see the README.")
    sketch = Path(args.sketch).resolve()
    if not sketch.is_dir():
        sys.exit(f"No sketch folder at {sketch}")

    # Compile first, while the bridge keeps running: the first compile takes a minute.
    if run([cli, "compile", "--fqbn", FQBN, str(sketch)]) != 0:
        sys.exit("Compile failed: nothing was uploaded. The errors are above.")

    PAUSE_FILE.write_text("upload in progress\n", encoding="utf-8")
    try:
        time.sleep(1.5)  # give a running bridge time to let go of the port
        port = args.port or find_board()
        if not port:
            sys.exit("No board found. Check the cable (taped = data cable), or pass --port.")
        if run([cli, "upload", "-p", port, "--fqbn", FQBN, str(sketch)]) != 0:
            sys.exit("Upload failed. Unplug the board, plug it back in, and try again.")
        print("Uploaded. If the bridge is running, it reconnects by itself in a few seconds.")
    finally:
        try:
            PAUSE_FILE.unlink()
        except FileNotFoundError:
            pass


if __name__ == "__main__":
    main()
