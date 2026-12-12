#!/usr/bin/env python3
"""Check this laptop is ready for Hardware Build Day.

  python check_setup.py            # quick check (Windows: py, Mac and Linux: python3)
  python check_setup.py --full     # also builds the gadget's code for the UNO R4 and
                                   # asks Claude one question, exactly as on the day
  python check_setup.py --claude   # quick check plus a one-word test of your Claude login

It prints OK, FIX or NOTE for each item, and what to do about anything that
needs fixing. It doesn't install or change anything (--full only leaves Arduino
CLI's build files behind).
"""

import os
import platform
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "bridge"))
import bridge  # noqa: E402  (this also makes the bundled serial library importable)

SYSTEM = platform.system()  # "Windows", "Darwin" (Mac) or "Linux"
PY = "py" if SYSTEM == "Windows" else "python3"
FQBN = "arduino:renesas_uno:unor4wifi"
results = []


def report(status, what, fix=""):
    results.append(status)
    print(f"[{status:<4}] {what}", flush=True)
    for line in fix.splitlines():
        print(f"         {line}", flush=True)


def say(text):
    print(f"         {text}", flush=True)


def working_on(text):
    print(f"[ .. ] {text}", flush=True)


def output_of(cmd, timeout=60):
    try:
        done = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
        return done.returncode, (done.stdout or "") + (done.stderr or "")
    except (OSError, subprocess.TimeoutExpired) as exc:
        return 1, str(exc)


def check_python():
    v = sys.version_info
    if v >= (3, 8):
        report("OK", f"Python {v.major}.{v.minor}")
    else:
        report("FIX", f"Python {v.major}.{v.minor} is too old", "Install Python 3.9 or newer.")


def check_serial():
    try:
        import serial  # bundled in bridge/vendor
        report("OK", f"Serial library (pyserial {getattr(serial, '__version__', '?')}, comes with this folder)")
    except ImportError:
        report("FIX", "The serial library in bridge/vendor is missing",
               "Download and unzip the starter folder again.")


def check_claude(ping, full):
    claude = bridge.find_program("claude")
    if not claude:
        report("FIX", "Claude Code isn't installed (or can't be found)",
               "Install it with the command in the setup email, then log in.\n"
               "It needs a paid Claude plan (Pro or Max). No paid plan? That's fine:\n"
               "your teammate drives, you're the Maker, and bridge.py --offline works without Claude.")
        return None
    code, out = output_of([claude, "--version"])
    report("OK" if code == 0 else "FIX", "Claude Code " + (out.strip().splitlines() or ["?"])[0])
    if code != 0:
        return None
    if ping:
        code, out = output_of([claude, "-p", "--model", "haiku", "Reply with just the word OK"], timeout=90)
        if code == 0 and "ok" in out.lower():
            report("OK", "Claude Code is logged in and answering")
        else:
            report("FIX", "Claude Code didn't answer",
                   "Run claude once in a terminal and log in. Free plans can't use Claude Code.\n"
                   + out.strip()[:200])
    elif not full:
        report("NOTE", "Not asking Claude anything. Run with --full to test everything, Claude included.")
    return claude


def check_git():
    if SYSTEM != "Windows":
        return
    if shutil.which("git"):
        report("OK", "Git for Windows")
    else:
        report("NOTE", "Git for Windows not found (optional)",
               "Claude Code works without it, using PowerShell.")


def check_arduino():
    """Returns (path to arduino-cli or None, True if the board package and libraries are there)."""
    cli = bridge.find_program("arduino-cli")
    if not cli:
        report("FIX", "Arduino CLI isn't installed (or can't be found)",
               "Ask Claude Code to follow SETUP.md, or see \"Doing it by hand\" in the README.")
        return None, False
    code, out = output_of([cli, "version"])
    words = out.split()
    version = words[words.index("Version:") + 1] if "Version:" in words[:-1] else " ".join(words[:3])
    where = "" if shutil.which("arduino-cli") else f" (at {cli})"
    report("OK" if code == 0 else "FIX", f"Arduino CLI {version}{where}")
    if code != 0:
        return None, False

    code, out = output_of([cli, "core", "list"])
    core_ok = "arduino:renesas_uno" in out
    if core_ok:
        report("OK", "UNO R4 board package")
    else:
        report("FIX", "UNO R4 board package missing (a big download: use home Wi-Fi)",
               "arduino-cli core update-index\narduino-cli core install arduino:renesas_uno")

    code, out = output_of([cli, "lib", "list"])
    missing = [lib for lib in ("ArduinoGraphics", "Servo") if lib.lower() not in out.lower()]
    if missing:
        report("FIX", "Libraries missing: " + ", ".join(missing),
               "arduino-cli lib install " + " ".join(missing))
    else:
        report("OK", "ArduinoGraphics and Servo libraries")
    if "dht sensor library" in out.lower():
        report("OK", "DHT library (for the temperature sensor)")
    else:
        report("NOTE", "DHT library not installed (only needed for the temperature sensor)",
               'arduino-cli lib install "DHT sensor library" "Adafruit Unified Sensor"')
    return cli, core_ok and not missing


def check_compile(cli):
    working_on("Building the gadget's code for the UNO R4 (the first time takes up to a minute)...")
    started = time.time()
    code, out = output_of([cli, "compile", "--fqbn", FQBN, str(ROOT / "sketches" / "claude_gadget")],
                          timeout=900)
    if code == 0:
        report("OK", f"The gadget's code builds for the UNO R4 ({time.time() - started:.0f}s)")
    else:
        report("FIX", "The gadget's code didn't build", "\n".join(out.strip().splitlines()[-8:]))


def check_brain():
    """Ask Claude about a button press, exactly the way bridge.py does on the day."""
    prompt, _ = bridge.load_personality(ROOT / "bridge" / "personality.txt")
    working_on("Asking Claude one question, the way the gadget will...")
    started = time.time()
    reply, error = bridge.Claude(prompt, "haiku", 90).ask(bridge.event_prompt([], "button"))
    if reply and bridge.clean_text(reply.get("say", "")):
        report("OK", f"The gadget's brain works: Claude answered in {time.time() - started:.0f}s")
        say(f"Your gadget says: \"{bridge.clean_text(reply['say'])}\"")
        return
    error = str(error or "Claude sent back an empty line")
    low = error.lower()
    if "limit" in low:
        hint = "This account has hit its Claude usage limit. It resets every five hours: try again later."
    elif "log" in low or "auth" in low:
        hint = "Run claude in a terminal and log in with a Pro or Max account."
    else:
        hint = "Try again in a minute. If it fails again, show this message to an organiser."
    report("FIX", "Claude didn't answer the test question", hint + "\n" + error[:300])


def check_disk():
    try:
        free_gb = shutil.disk_usage(Path.home()).free / 1e9
    except OSError:
        return
    if free_gb < 2:
        report("FIX", f"Only {free_gb:.1f} GB free", "Free up at least 2 GB: the board package is large.")
    else:
        report("OK", f"{free_gb:.0f} GB free on this drive")


def check_linux_port_access():
    if SYSTEM != "Linux":
        return
    try:
        import grp
        groups = {grp.getgrgid(g).gr_name for g in os.getgroups()}
    except Exception:
        return
    if groups & {"dialout", "uucp"}:
        report("OK", "Allowed to use USB serial ports")
    else:
        report("FIX", "Not allowed to use USB serial ports yet",
               "sudo usermod -aG dialout $USER\nthen log out and back in.")


def check_board():
    try:
        port = bridge.find_port()
    except Exception:
        port = None
    if port:
        report("OK", f"Board found on {port}")
    else:
        report("NOTE", "No board plugged in (fine if you haven't got your board yet)",
               "On the day, use a taped cable: some USB-C cables only charge.")


def main():
    full = "--full" in sys.argv
    ping = "--claude" in sys.argv and not full
    print(f"Hardware Build Day setup check ({SYSTEM}, {platform.machine()})\n", flush=True)
    check_python()
    check_serial()
    claude = check_claude(ping, full)
    check_git()
    cli, arduino_ready = check_arduino()
    check_disk()
    check_linux_port_access()
    check_board()
    if full:
        if cli and arduino_ready:
            check_compile(cli)
        if claude:
            check_brain()
    fixes = results.count("FIX")
    print()
    if fixes:
        print(f"{fixes} thing{'s' if fixes != 1 else ''} to fix: see FIX above.")
        print("Stuck? Open Claude Code in this folder and say: \"Follow SETUP.md and fix what's missing.\"")
        sys.exit(1)
    if full:
        print("All good! Everything works, Claude included. Time to build.")
    else:
        print("All good! Time to build.")


if __name__ == "__main__":
    main()
