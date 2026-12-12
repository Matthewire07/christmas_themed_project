#!/usr/bin/env python3
"""Claude bridge for the CBC Hardware Build Day.

Connects an Arduino UNO R4 WiFi (over its USB cable) to Claude, using Claude
Code's non-interactive mode (`claude -p`) and the laptop's own Claude Code
login. No API key is needed.

The board and this script talk in plain text lines:

  Board -> laptop   EVENT <name> [key=value ...]    something happened
                    LOG <text>                      just printed here
  Laptop -> board   SAY <text>                      scroll text on the LED grid
                    SERVO <0-180>                   move the servo
                    LED <colour>                    off/red/green/blue/yellow/purple/white
                    BEEP <ms>                       sound the buzzer

It looks after the things that went wrong when we tested the day:
  - It lets go of the board while upload.py uploads new code, then reconnects.
  - It reconnects by itself when the board resets or is unplugged.
  - It caps how often it asks Claude (20 times in 10 minutes by default), so a
    sensor that fires all the time can't use up anyone's Claude limit. Past the
    cap, or when Claude has a problem, the gadget says one of the backup lines
    from the bottom of personality.txt instead.

Examples (Windows: py instead of python; Mac and Linux: python3):
  python bridge.py                      # find the board and start
  python bridge.py --keyboard           # no board: type events to test Claude
  python bridge.py --fake               # board, but canned replies (no Claude)
  python bridge.py --offline            # no Claude Code on this laptop: say the backup lines
  python bridge.py --personality roast.txt --cooldown 10 --max-calls 30
  python bridge.py --choir              # also serve the Naughty or Nice Choir camera page
                                        # on http://127.0.0.1:8000 (see web/index.html)

With --choir, the camera page tells the bridge when a new person arrives. The
bridge sends SCAN to the board (the LED flashes red and green), asks Claude for
a verdict through the same claude -p call, cooldown, cap and backup lines as
board events, then sends LED, SERVO and SAY to the board and the verdict back
to the page. If the bridge is busy, cooling down or capped, it still answers at
once (with a random verdict), and if it doesn't answer in time the page picks
its own, so the show never waits.
"""

import argparse
import collections
import http.server
import json
import os
import random
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import unicodedata
from pathlib import Path

COLOURS = ["off", "red", "green", "blue", "yellow", "purple", "white"]
MAX_SAY = 32  # characters; the 12x8 grid scrolls slowly, so keep lines short

REPLY_SCHEMA = {
    "type": "object",
    "properties": {
        "say": {"type": "string", "maxLength": MAX_SAY},
        "servo": {"type": "integer", "minimum": 0, "maximum": 180},
        "led": {"type": "string", "enum": COLOURS},
        "beep": {"type": "integer", "minimum": 0, "maximum": 2000},
    },
    "required": ["say"],
    "additionalProperties": False,
}

# The camera page's characters: the mask must match the verdict.
MASKS = {"NICE": ["santa", "reindeer", "snowman"], "NAUGHTY": ["devilelf", "coal", "grump"]}
MAX_NAME = 22

CHOIR_SCHEMA = {
    "type": "object",
    "properties": {
        "verdict": {"type": "string", "enum": ["NICE", "NAUGHTY"]},
        "name": {"type": "string", "maxLength": MAX_NAME},
        "mask": {"type": "string", "enum": MASKS["NICE"] + MASKS["NAUGHTY"]},
        "say": {"type": "string", "maxLength": MAX_SAY},
        "servo": {"type": "integer", "minimum": 0, "maximum": 180},
    },
    "required": ["verdict", "name", "mask", "say", "servo"],
    "additionalProperties": False,
}

# Santa's arm points at a NICE card on one side or a NAUGHTY card on the other.
SERVO_SIDE = {"NICE": (130, 170, 155), "NAUGHTY": (10, 50, 25)}   # (lowest, highest, default)
CHOIR_TIMEOUT = 8   # seconds; the camera page gives up and picks its own verdict at 10

FALLBACK_LINES = [
    "Thinking too hard. Poke me again!",
    "Brain on a break.",
    "Hmm. No words right now.",
]

HERE = Path(__file__).resolve().parent
WEB_DIR = HERE.parent / "web"   # the camera page, served with --choir
sys.path.insert(0, str(HERE / "vendor"))  # pyserial is bundled here: nothing to pip install
PAUSE_FILE = HERE / ".pause"   # upload.py creates this while it uploads
STALE_PAUSE_S = 300            # a pause file older than this is a leftover: ignore it


def log(msg):
    print(time.strftime("%H:%M:%S"), msg, flush=True)


def clean_text(text, limit=MAX_SAY):
    """Make text safe for the LED grid font: plain ASCII, one line, short."""
    text = (text or "").replace("’", "'").replace("‘", "'")
    text = text.replace("“", '"').replace("”", '"').replace("—", "-").replace("–", "-")
    text = unicodedata.normalize("NFKD", text).encode("ascii", "ignore").decode("ascii")
    text = " ".join(text.split())
    if len(text) > limit:
        text = text[: limit - 3].rstrip() + "..."
    return text


def load_personality(path):
    """Split personality.txt into (the character prompt, the backup lines).

    Everything above a line that says "BACKUP LINES:" is the character; each
    line below it is one backup line.
    """
    lines = Path(path).read_text(encoding="utf-8").splitlines()
    for i, line in enumerate(lines):
        if line.strip().rstrip(":").strip().lower() == "backup lines":
            prompt = "\n".join(lines[:i]).strip()
            backups = [clean_text(l.strip().lstrip("-*").strip()) for l in lines[i + 1:]]
            return prompt, [b for b in backups if b]
    return "\n".join(lines).strip(), []


class CallBudget:
    """At most `max_calls` Claude calls in any `window_s` seconds (0 = no cap)."""

    def __init__(self, max_calls, window_s):
        self.max_calls = max_calls
        self.window_s = window_s
        self.times = collections.deque()

    def _trim(self, now):
        while self.times and now - self.times[0] >= self.window_s:
            self.times.popleft()

    def try_spend(self, now=None):
        now = time.time() if now is None else now
        self._trim(now)
        if self.max_calls <= 0 or len(self.times) < self.max_calls:
            self.times.append(now)
            return True
        return False

    def used(self, now=None):
        self._trim(time.time() if now is None else now)
        return len(self.times)


def pause_requested():
    """True while upload.py is uploading (a fresh .pause file exists)."""
    try:
        age = time.time() - PAUSE_FILE.stat().st_mtime
    except OSError:
        return False
    return age < STALE_PAUSE_S


def _windows_saved_path():
    """The PATH folders saved in the Windows registry. A terminal opened before
    something was installed doesn't see these yet."""
    try:
        import winreg
    except ImportError:
        return []
    folders = []
    keys = ((winreg.HKEY_CURRENT_USER, r"Environment"),
            (winreg.HKEY_LOCAL_MACHINE, r"SYSTEM\CurrentControlSet\Control\Session Manager\Environment"))
    for root, key in keys:
        try:
            with winreg.OpenKey(root, key) as k:
                value = winreg.QueryValueEx(k, "Path")[0]
        except OSError:
            continue
        folders += [os.path.expandvars(p) for p in str(value).split(";") if p.strip()]
    return folders


def find_program(name):
    """Find a command such as claude or arduino-cli, even if it was installed
    after this terminal was opened: PATH first, then the usual install folders."""
    found = shutil.which(name)
    if found:
        return found
    home = Path.home()
    if os.name == "nt":
        local = Path(os.environ.get("LOCALAPPDATA") or home / "AppData" / "Local")
        folders = _windows_saved_path() + [
            local / "Programs" / "arduino-cli",          # where SETUP.md puts Arduino CLI
            home / ".local" / "bin",                     # Claude Code's installer
            local / "Microsoft" / "WinGet" / "Links",
            Path(os.environ.get("APPDATA") or home) / "npm",
        ]
    else:
        folders = [home / ".local" / "bin", home / "bin",
                   Path("/opt/homebrew/bin"), Path("/usr/local/bin")]
    for folder in folders:
        found = shutil.which(name, path=str(folder))
        if found:
            return found
    return None


def find_port():
    """Return the serial port of the first Arduino found, or None."""
    from serial.tools import list_ports

    ports = list(list_ports.comports())
    arduinos = [
        p for p in ports
        if p.vid == 0x2341 or "arduino" in f"{p.description} {p.manufacturer}".lower()
    ]
    if arduinos:
        if len(arduinos) > 1:
            log(f"Several Arduinos found, using {arduinos[0].device}. Pick one with --port.")
        return arduinos[0].device
    return None


class Claude:
    """Asks Claude through Claude Code's non-interactive mode."""

    def __init__(self, personality, model, timeout):
        self.claude = find_program("claude")
        if not self.claude:
            sys.exit("Can't find the 'claude' command. Install Claude Code and log in first,\n"
                     "or run the bridge on your teammate's laptop.")
        self.personality = personality
        self.model = model
        self.timeout = timeout
        # Run Claude from an empty folder so no project CLAUDE.md, hooks or
        # MCP servers get pulled in: faster, cheaper and safer.
        self.workdir = tempfile.mkdtemp(prefix="claude-bridge-")

    def ask(self, prompt, schema=REPLY_SCHEMA, timeout=None):
        """Return (reply_dict, None) on success or (None, error_text)."""
        timeout = timeout or self.timeout
        cmd = [
            self.claude, "-p",
            "--model", self.model,
            "--fallback-model", "sonnet",
            "--effort", "low",
            "--tools", "",                    # no file, shell or web tools: just talk
            "--disallowedTools", "mcp__*",
            "--strict-mcp-config",
            "--disable-slash-commands",
            "--no-session-persistence",
            "--system-prompt", self.personality,
            "--output-format", "json",
            "--json-schema", json.dumps(schema),
        ]
        # Don't add --bare: bare mode ignores your Claude login and needs an API key.
        try:
            done = subprocess.run(
                cmd, input=prompt, capture_output=True, text=True,
                encoding="utf-8", timeout=timeout, cwd=self.workdir,
            )
        except subprocess.TimeoutExpired:
            return None, f"Claude took longer than {timeout:g}s"
        except OSError as exc:
            return None, f"Couldn't start Claude Code: {exc}"

        out = done.stdout.strip()
        try:
            data = json.loads(out.splitlines()[-1] if out else "{}")
        except json.JSONDecodeError:
            return None, (out or done.stderr or "no output")[:300]

        if data.get("is_error") or not isinstance(data.get("structured_output"), dict):
            return None, str(data.get("result") or done.stderr or data)[:300]
        return data["structured_output"], None


def event_prompt(history, event):
    """What the gadget's brain is asked for each event."""
    return ("Recent events, oldest first:\n"
            + ("\n".join(history) or "(none)")
            + f"\n\nNew event: {event}\n"
            + f"Reply as the gadget. Keep 'say' to about four words (under {MAX_SAY} characters), plain ASCII.")


def choir_prompt(history, faces, part=""):
    """What Santa's List judge is asked when someone new steps in front of the camera."""
    return ("Recent events, oldest first:\n"
            + ("\n".join(history) or "(none)")
            + f"\n\nNew event: someone new just stepped in front of the camera. Faces in view now: {faces}."
            + (f" They will sing the {part} part." if part else "")
            + " Judge them and give them a festive character name."
            + f" Keep 'say' to about four words (under {MAX_SAY} characters), plain ASCII.")


def show_big(text):
    """Print the gadget's line where people can read it: zoom the terminal in
    (Ctrl and +, or Cmd and + on a Mac) for demos."""
    bar = "=" * (len(text) + 8)
    print(f"\n{bar}\n    {text}\n{bar}\n", flush=True)


def fake_reply(event):
    return {
        "say": random.choice(["Ooh, " + event.split()[0] + "!", "Hello there!", "Beep boop."]),
        "servo": random.randint(20, 160),
        "led": random.choice(COLOURS[1:]),
    }


def fake_choir_reply():
    verdict = random.choice(["NICE", "NAUGHTY"])
    return {"verdict": verdict, "mask": random.choice(MASKS[verdict]),
            "name": random.choice(["Test Tinsel", "Fake Figgy", "Pretend Pud"]),
            "say": verdict + "! Sing up!", "servo": SERVO_SIDE[verdict][2]}


def tidy_choir_reply(reply):
    """Make any reply safe and consistent: a known verdict, a mask that matches
    it, short ASCII text, green or red, and the servo on the right side."""
    reply = reply or {}
    verdict = str(reply.get("verdict", "")).upper()
    if verdict not in MASKS:
        verdict = random.choice(list(MASKS))
    mask = reply.get("mask") if reply.get("mask") in MASKS[verdict] else random.choice(MASKS[verdict])
    low, high, default = SERVO_SIDE[verdict]
    servo = reply.get("servo")
    servo = max(low, min(high, servo)) if isinstance(servo, int) else default
    return {
        "verdict": verdict,
        "name": clean_text(reply.get("name", ""), MAX_NAME),
        "mask": mask,
        "say": clean_text(reply.get("say", "")) or verdict + "!",
        "servo": servo,
        "led": "green" if verdict == "NICE" else "red",
    }


def reply_to_commands(reply):
    """Turn a reply into board commands. SAY goes last because scrolling
    blocks the board for a few seconds."""
    commands = []
    led = reply.get("led")
    if led in COLOURS:
        commands.append(f"LED {led}")
    servo = reply.get("servo")
    if isinstance(servo, int):
        commands.append(f"SERVO {max(0, min(180, servo))}")
    beep = reply.get("beep")
    if isinstance(beep, int) and beep > 0:
        commands.append(f"BEEP {min(beep, 2000)}")
    say = clean_text(reply.get("say", ""))
    if say:
        commands.append(f"SAY {say}")
    return commands


class Bridge:
    def __init__(self, args, send):
        self.args = args
        self.send = send                      # function(line) -> None
        self.history = collections.deque(maxlen=5)
        self.busy = threading.Lock()
        self.last_call = 0.0
        self.last_backup = None
        self.budget = CallBudget(args.max_calls, args.window * 60)
        prompt, self.backups = load_personality(args.personality)
        self.claude = None if (args.fake or args.offline) else Claude(prompt, args.model, args.timeout)
        if args.offline:
            log(f"Offline mode: no Claude, the gadget says your {len(self.backups) or len(FALLBACK_LINES)} backup lines.")

    def connected(self):          # is the board plugged in? run_serial replaces this with a real check
        return False

    def choir_event(self, data):
        """Handle a message from the camera page and return the JSON answer.

        {"event": "arrived", "faces": N}  someone new: SCAN, ask Claude, LED/SERVO/SAY
        {"event": "left", "faces": N}     someone went: LED off once nobody is left
        """
        event = str(data.get("event", ""))
        part = clean_text(str(data.get("part", "")), 20)
        try:
            faces = max(0, min(50, int(data.get("faces", 0))))
        except (TypeError, ValueError):
            faces = 0
        if event == "left":
            log(f"choir: someone left ({faces} in view)")
            self.history.append(f"someone left, faces={faces}")
            if faces == 0:
                self.send("LED off")
            return {"ok": True}
        if event != "arrived":
            return {"error": "unknown event"}

        log(f"choir: someone arrived ({faces} in view)")
        self.send("SCAN")                     # flash red and green while Santa decides
        source = "claude"
        if time.time() - self.last_call < self.args.cooldown:
            source = "cooldown"
        elif not self.busy.acquire(blocking=False):
            source = "busy"
        if source != "claude":
            log(f"  (no Claude call: {'cooling down' if source == 'cooldown' else 'still waiting for Claude'},"
                " so a random verdict)")
            reply = tidy_choir_reply({})
        else:
            try:
                self.last_call = time.time()
                reply = self._choir_ask(faces, part)
                if reply is None:
                    source = "backup"
                    reply = dict(tidy_choir_reply({}), say=self.backup_reply()["say"])
                elif self.args.fake:
                    source = "fake"
            finally:
                self.busy.release()

        commands = [f"LED {reply['led']}", f"SERVO {reply['servo']}"]
        if source not in ("cooldown", "busy"):   # SAY blocks the board while it scrolls: not for every arrival
            commands.append(f"SAY {reply['say']}")
        for command in commands:
            log("  -> " + command)
            self.send(command)
        if source not in ("cooldown", "busy"):
            show_big(reply["say"])
        self.history.append(f"someone arrived, faces={faces}: {reply['verdict']} {reply['name'] or '(no name)'}")
        return dict(reply, source=source)

    def _choir_ask(self, faces, part):
        """Ask Claude for a verdict. None means use a backup line."""
        if self.args.offline:
            return None
        if not self.budget.try_spend():
            log(f"  (cap reached: {self.args.max_calls} Claude calls in {self.args.window:g} min,"
                " so this is a backup line. Raise it with --max-calls.)")
            return None
        if self.args.fake:
            return tidy_choir_reply(fake_choir_reply())
        started = time.time()
        reply, error = self.claude.ask(choir_prompt(self.history, faces, part), CHOIR_SCHEMA,
                                       timeout=min(self.args.timeout, CHOIR_TIMEOUT))
        log(f"  Claude took {time.time() - started:.1f}s"
            f" (calls in the last {self.args.window:g} min: {self.budget.used()}/{self.args.max_calls})")
        if error:
            log("  Claude problem: " + error)
            return None
        return tidy_choir_reply(reply)

    def backup_reply(self):
        lines = self.backups or FALLBACK_LINES
        choices = [l for l in lines if l != self.last_backup] or lines
        self.last_backup = random.choice(choices)
        return {"say": self.last_backup}

    def handle_line(self, line):
        line = line.strip()
        if not line:
            return
        if line.startswith("LOG "):
            log("board: " + line[4:])
            return
        if not line.startswith("EVENT "):
            log("board says (ignored): " + line)
            return
        event = line[6:].strip()
        log("event: " + event)
        if time.time() - self.last_call < self.args.cooldown:
            log("  (skipped: cooling down)")
            return
        if not self.busy.acquire(blocking=False):
            log("  (skipped: still waiting for Claude)")
            return
        self.last_call = time.time()
        threading.Thread(target=self._respond, args=(event,), daemon=True).start()

    def _respond(self, event):
        try:
            if self.args.offline:
                reply = dict(self.backup_reply(), led=random.choice(COLOURS[1:]))
            elif not self.budget.try_spend():
                log(f"  (cap reached: {self.args.max_calls} Claude calls in {self.args.window:g} min,"
                    " so this is a backup line. Raise it with --max-calls.)")
                reply = self.backup_reply()
            elif self.args.fake:
                reply = fake_reply(event)
            else:
                started = time.time()
                reply, error = self.claude.ask(event_prompt(self.history, event))
                log(f"  Claude took {time.time() - started:.1f}s"
                    f" (calls in the last {self.args.window:g} min: {self.budget.used()}/{self.args.max_calls})")
                if error:
                    log("  Claude problem: " + error)
                    if "log in" in error.lower() or "not logged" in error.lower():
                        log("  Hint: run 'claude' once in a terminal and log in.")
                    if "limit" in error.lower():
                        log("  Hint: this account hit its usage limit. The gadget uses backup lines;"
                            " run the bridge on a teammate's laptop to get Claude back.")
                    reply = self.backup_reply()
            self.history.append(event)
            for command in reply_to_commands(reply):
                log("  -> " + command)
                self.send(command)
                if command.startswith("SAY "):
                    show_big(command[4:])
        finally:
            self.busy.release()


class ChoirWeb(http.server.SimpleHTTPRequestHandler):
    """Serves web/ and answers the camera page on /api/choir. Only for this
    laptop: it listens on 127.0.0.1, so nothing else on the network can reach it."""

    bridge = None

    def __init__(self, *a, **kw):
        super().__init__(*a, directory=str(WEB_DIR), **kw)

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")   # always the newest page after an edit
        super().end_headers()

    def _json(self, code, data):
        body = json.dumps(data).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _from_this_laptop(self):
        # Refuse requests that came via another website (a name other than localhost)
        host = (self.headers.get("Host") or "").rsplit(":", 1)[0]
        return host in ("127.0.0.1", "localhost")

    def do_GET(self):
        if self.path.split("?")[0] == "/api/status":
            if not self._from_this_laptop():
                return self._json(403, {"error": "forbidden"})
            b = self.bridge
            mode = "offline" if b.args.offline else "fake" if b.args.fake else "claude"
            return self._json(200, {"bridge": True, "mode": mode, "board": b.connected()})
        super().do_GET()

    def do_POST(self):
        if self.path != "/api/choir":
            return self._json(404, {"error": "not found"})
        # Asking for JSON makes browsers refuse other websites' requests to this one.
        if not self._from_this_laptop() or not (self.headers.get("Content-Type") or "").startswith("application/json"):
            return self._json(403, {"error": "forbidden"})
        try:
            length = int(self.headers.get("Content-Length") or 0)
            data = json.loads(self.rfile.read(min(length, 10000)) or b"{}")
            if not isinstance(data, dict):
                raise ValueError
        except ValueError:
            return self._json(400, {"error": "bad json"})
        self._json(200, self.bridge.choir_event(data))

    def log_message(self, fmt, *args):
        pass   # the bridge logs choir events itself; page loads would just be noise


def start_web(bridge, port):
    ChoirWeb.bridge = bridge
    try:
        server = http.server.ThreadingHTTPServer(("127.0.0.1", port), ChoirWeb)
    except OSError as exc:
        sys.exit(f"Couldn't start the camera page on port {port} ({exc}).\n"
                 "Something else is using it, maybe another bridge or 'python -m http.server'.\n"
                 "Close that, or pick another port with --web-port 8001.")
    server.daemon_threads = True
    threading.Thread(target=server.serve_forever, daemon=True).start()
    log(f"Camera page: open http://127.0.0.1:{port} in Chrome or Edge.")
    return server


def run_keyboard(args):
    bridge = Bridge(args, send=lambda line: log("  (no board in keyboard mode: " + line + ")"))
    if args.choir:
        start_web(bridge, args.web_port)
    log("Keyboard mode: type an event like 'button' or 'motion temp=19', or 'quit'.")
    for raw in sys.stdin:
        if raw.strip().lower() in {"quit", "exit"}:
            break
        bridge.handle_line("EVENT " + raw.strip())
        while bridge.busy.locked():
            time.sleep(0.1)


class Link:
    """The current serial connection, shared with the reply threads."""

    def __init__(self):
        self.ser = None
        self.lock = threading.Lock()

    def send(self, line):
        with self.lock:
            if self.ser is None:
                log("  (board not connected, so this was dropped: " + line + ")")
                return
            try:
                self.ser.write((line + "\n").encode("ascii", "ignore"))
            except Exception as exc:  # the board vanished mid-write
                log(f"  (couldn't send to the board: {exc})")

    def set(self, ser):
        with self.lock:
            self.ser = ser


def run_serial(args):
    try:
        import serial
    except ImportError:
        sys.exit("The serial library that comes in bridge/vendor is missing.\n"
                 "Download and unzip the starter folder again.")

    link = Link()
    bridge = Bridge(args, link.send)
    bridge.connected = lambda: link.ser is not None
    if args.choir:
        start_web(bridge, args.web_port)
    first_time = True
    told_paused = told_waiting = False

    try:
        while True:
            if pause_requested():
                if not told_paused:
                    log("Paused while new code uploads...")
                    told_paused = True
                time.sleep(0.3)
                continue
            told_paused = False

            port = args.port or find_port()
            ser = None
            problem = "no board found"
            if port:
                try:
                    ser = serial.Serial(port, args.baud, timeout=0.1)
                except (serial.SerialException, OSError) as exc:
                    problem = f"couldn't open {port}: {exc}"
            if ser is None:
                if first_time and not args.choir:
                    sys.exit("No board found, or its port is busy (" + problem + ").\n"
                             "Plug it in with a data cable, close any upload or serial monitor, "
                             "or pass --port.")
                if not told_waiting:
                    if first_time:
                        log(f"No board yet ({problem}). The camera page works without it;"
                            " plug the board in any time.")
                    else:
                        log(f"Waiting for the board to come back ({problem})...")
                    told_waiting = True
                time.sleep(1)
                continue

            told_waiting = False
            first_time = False
            log(f"Connected to {port}. Waiting for events... (Ctrl+C to stop)")
            time.sleep(2)  # let the board finish booting
            link.set(ser)
            buffer = b""
            try:
                while True:
                    if pause_requested():
                        log("Upload starting: letting go of the board.")
                        break
                    chunk = ser.read(256)
                    if not chunk:
                        continue
                    buffer += chunk
                    while b"\n" in buffer:
                        raw, buffer = buffer.split(b"\n", 1)
                        bridge.handle_line(raw.decode("ascii", "replace"))
            except (serial.SerialException, OSError) as exc:
                log(f"Lost the board ({str(exc)[:80]}). It probably reset or was unplugged. Reconnecting...")
            finally:
                link.set(None)
                try:
                    ser.close()
                except Exception:
                    pass
            time.sleep(1)
    except KeyboardInterrupt:
        log("Stopped.")


def main():
    parser = argparse.ArgumentParser(description="Connect an Arduino gadget to Claude via Claude Code.")
    parser.add_argument("--port", help="serial port, e.g. COM5 or /dev/cu.usbmodem1101 (found automatically if left out)")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--personality",
                        help="text file describing who the gadget is, with backup lines at the bottom"
                             " (default: personality.txt, or personality_choir.txt with --choir)")
    parser.add_argument("--model", default="haiku", help="haiku is fastest; sonnet is wittier but slower")
    parser.add_argument("--cooldown", type=float, default=8,
                        help="seconds to ignore new events after asking Claude")
    parser.add_argument("--max-calls", type=int, default=20,
                        help="most Claude calls per window before backup lines take over (0 = no cap)")
    parser.add_argument("--window", type=float, default=10, help="the window for --max-calls, in minutes")
    parser.add_argument("--timeout", type=float, default=45, help="seconds to wait for Claude")
    parser.add_argument("--keyboard", action="store_true", help="no board: type events yourself")
    parser.add_argument("--fake", action="store_true", help="canned replies instead of Claude")
    parser.add_argument("--offline", action="store_true",
                        help="no Claude at all: the gadget says your backup lines (for teams without Claude Code)")
    parser.add_argument("--choir", action="store_true",
                        help="serve the Naughty or Nice Choir camera page and judge the people it sees")
    parser.add_argument("--web-port", type=int, default=8000, help="port for the camera page (with --choir)")
    args = parser.parse_args()
    if not args.personality:
        args.personality = str(HERE / ("personality_choir.txt" if args.choir else "personality.txt"))

    if args.keyboard:
        run_keyboard(args)
    else:
        run_serial(args)


if __name__ == "__main__":
    main()
