"""Tests for bridge.py, runnable without any hardware (Linux or macOS).

  python tests/test_bridge.py          # fast tests with canned replies
  python tests/test_bridge.py --real   # also asks real Claude once (uses your Claude Code login)

A pretend board is made from a pseudo-terminal pair: the bridge opens one end
as if it were the Arduino's USB port, and this script plays the board on the other.
"""

import json
import os
import select
import subprocess
import sys
import tempfile
import time
import tty
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "bridge"))
import bridge  # noqa: E402


def test_clean_text():
    assert bridge.clean_text("Hooray \U0001F389 it’s “live”") == "Hooray it's \"live\""
    long = bridge.clean_text("x" * 100)
    assert len(long) == bridge.MAX_SAY and long.endswith("...")
    assert bridge.clean_text("  two\nlines  ") == "two lines"
    assert bridge.clean_text("wait – what — no") == "wait - what - no"
    print("ok  clean_text")


def test_reply_to_commands():
    cmds = bridge.reply_to_commands({"say": "Hi \U0001F600", "servo": 999, "led": "red", "beep": 50})
    assert cmds == ["LED red", "SERVO 180", "BEEP 50", "SAY Hi"], cmds
    cmds = bridge.reply_to_commands({"say": "ok", "led": "pink"})
    assert cmds == ["SAY ok"], cmds
    print("ok  reply_to_commands")


def test_load_personality():
    with tempfile.TemporaryDirectory() as d:
        p = Path(d) / "p.txt"
        p.write_text("Character: grumpy.\n\nBackup lines:\n- NOT TONIGHT PAL.\n\n* Trainers? No.\nIt’s a no from me\n",
                     encoding="utf-8")
        prompt, backups = bridge.load_personality(p)
        assert prompt == "Character: grumpy.", prompt
        assert backups == ["NOT TONIGHT PAL.", "Trainers? No.", "It's a no from me"], backups
        p.write_text("Just a character, no backups.", encoding="utf-8")
        assert bridge.load_personality(p) == ("Just a character, no backups.", [])
    prompt, backups = bridge.load_personality(ROOT / "bridge" / "personality.txt")
    assert "BACKUP" not in prompt and len(backups) == 10, (prompt[-80:], backups)
    assert all(len(b) <= bridge.MAX_SAY and b.isascii() for b in backups), backups
    print("ok  load_personality (the shipped file has", len(backups), "backup lines)")


def test_call_budget():
    b = bridge.CallBudget(2, 60)
    assert b.try_spend(0) and b.try_spend(10)
    assert not b.try_spend(20) and b.used(20) == 2
    assert b.try_spend(61) and b.used(61) == 2   # the call at 0 has left the window
    assert bridge.CallBudget(0, 60).try_spend(0)  # 0 means no cap
    print("ok  call budget")


def read_board_side(fd, wanted, timeout, count=1):
    """Collect lines sent to the pretend board until `count` lines start with `wanted`."""
    got, buf, end = [], b"", time.time() + timeout
    while time.time() < end:
        ready, _, _ = select.select([fd], [], [], 0.2)
        if ready:
            try:
                buf += os.read(fd, 1024)
            except OSError:
                time.sleep(0.2)
                continue
            while b"\n" in buf:
                line, buf = buf.split(b"\n", 1)
                got.append(line.decode().strip())
            if sum(l.startswith(wanted) for l in got) >= count:
                return got
    return got


def start_bridge(extra_args, env=None):
    master, slave = os.openpty()
    tty.setraw(master)
    tty.setraw(slave)
    port = os.ttyname(slave)
    proc = subprocess.Popen(
        [sys.executable, "-u", str(ROOT / "bridge" / "bridge.py"), "--port", port] + extra_args,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env,
    )
    return master, slave, proc


def stop_bridge(master, slave, proc):
    proc.terminate()
    output = proc.communicate(timeout=10)[0]
    os.close(master)
    os.close(slave)
    return output


def run_with_pretend_board(extra_args, events, wait_for="SAY", timeout=15, count=1):
    master, slave, proc = start_bridge(extra_args)
    try:
        time.sleep(3)  # the bridge waits 2s for the board to boot
        for event in events:
            os.write(master, (event + "\n").encode())
            time.sleep(0.4)
        lines = read_board_side(master, wait_for, timeout, count)
    finally:
        output = stop_bridge(master, slave, proc)
    return lines, output


def test_serial_round_trip_fake():
    lines, output = run_with_pretend_board(["--fake", "--cooldown", "0"], ["LOG ready", "EVENT button"])
    assert any(l.startswith("SAY ") for l in lines), (lines, output)
    assert any(l.startswith("LED ") for l in lines), (lines, output)
    assert "board: ready" in output, output
    print("ok  serial round trip (canned replies):", lines)


def test_cooldown_skips_second_event():
    lines, output = run_with_pretend_board(
        ["--fake", "--cooldown", "30"], ["EVENT button", "EVENT button"])
    assert output.count("skipped: cooling down") == 1, output
    print("ok  cooldown skips a second event within 30s")


def test_cap_switches_to_backup_lines():
    _, backups = bridge.load_personality(ROOT / "bridge" / "personality.txt")
    lines, output = run_with_pretend_board(
        ["--fake", "--cooldown", "0", "--max-calls", "1"], ["EVENT near", "EVENT near"], count=2)
    says = [l[4:] for l in lines if l.startswith("SAY ")]
    assert len(says) == 2 and says[1] in backups, (says, output)
    assert "cap reached" in output, output
    print("ok  the call cap switches to the team's backup lines:", says)


def test_offline_needs_no_claude():
    """--offline works on a laptop with no Claude Code at all."""
    _, backups = bridge.load_personality(ROOT / "bridge" / "personality.txt")
    path = os.pathsep.join(p for p in os.environ.get("PATH", "").split(os.pathsep)
                           if p and not (Path(p) / "claude").exists())
    master, slave, proc = start_bridge(["--offline", "--cooldown", "0"], env=dict(os.environ, PATH=path))
    try:
        time.sleep(3)
        os.write(master, b"EVENT near distance=12\n")
        lines = read_board_side(master, "SAY", 10)
    finally:
        output = stop_bridge(master, slave, proc)
    says = [l[4:] for l in lines if l.startswith("SAY ")]
    assert says and says[0] in backups, (lines, output)
    assert "Offline mode" in output and "Can't find the 'claude' command" not in output, output
    assert "    " + says[0] in output, output   # the big copy of the line for demos
    print("ok  offline mode works with no Claude Code installed:", says)


def test_pause_and_reconnect():
    """upload.py's pause file makes the bridge let go of the port; removing it
    makes the bridge reconnect and carry on."""
    master, slave, proc = start_bridge(["--fake", "--cooldown", "0"])
    try:
        time.sleep(3)
        bridge.PAUSE_FILE.write_text("test\n", encoding="utf-8")
        time.sleep(1.5)
        bridge.PAUSE_FILE.unlink()
        time.sleep(3.5)  # reconnect, then the 2s boot wait
        os.write(master, b"EVENT button\n")
        lines = read_board_side(master, "SAY", 10)
    finally:
        if bridge.PAUSE_FILE.exists():
            bridge.PAUSE_FILE.unlink()
        output = stop_bridge(master, slave, proc)
    assert "letting go of the board" in output, output
    assert output.count("Connected to") == 2, output
    assert any(l.startswith("SAY ") for l in lines), (lines, output)
    print("ok  pauses for an upload, then reconnects and carries on")


def test_bundled_serial_library():
    """The serial library loads from bridge/vendor, with no Python packages installed."""
    code = ("import sys; sys.path.insert(0, sys.argv[1]); import bridge, serial; "
            "print(serial.__file__)")
    out = subprocess.run([sys.executable, "-S", "-c", code, str(ROOT / "bridge")],
                         capture_output=True, text=True, check=True).stdout
    assert str(ROOT / "bridge" / "vendor" / "serial") in out, out
    print("ok  the bundled serial library loads with no packages installed")


def test_find_program_outside_path():
    """A tool installed after the terminal opened (in ~/.local/bin) is still found."""
    with tempfile.TemporaryDirectory() as home:
        tool = Path(home) / ".local" / "bin" / "arduino-cli"
        tool.parent.mkdir(parents=True)
        tool.write_text("#!/bin/sh\necho fake\n")
        tool.chmod(0o755)
        code = ("import sys; sys.path.insert(0, sys.argv[1]); import bridge; "
                "print(bridge.find_program('arduino-cli'))")
        env = dict(os.environ, HOME=home, PATH="/usr/bin:/bin")
        out = subprocess.run([sys.executable, "-c", code, str(ROOT / "bridge")],
                             capture_output=True, text=True, env=env, check=True).stdout.strip()
        assert out == str(tool), out
    print("ok  find_program finds arduino-cli in ~/.local/bin when it isn't on PATH")


def test_tidy_choir_reply():
    r = bridge.tidy_choir_reply({"verdict": "nice", "name": "Mr Mince Pie \U0001F967", "mask": "coal",
                                 "say": "NICE! Sing up", "servo": 20})
    assert r["verdict"] == "NICE" and r["led"] == "green", r
    assert r["mask"] in bridge.MASKS["NICE"], r          # a naughty mask can't go with NICE
    assert r["servo"] == 130 and r["name"] == "Mr Mince Pie", r   # pulled onto the NICE side
    r = bridge.tidy_choir_reply({})
    assert r["verdict"] in ("NICE", "NAUGHTY") and r["say"] and r["mask"] in bridge.MASKS[r["verdict"]], r
    assert r["led"] == ("green" if r["verdict"] == "NICE" else "red"), r
    _, backups = bridge.load_personality(ROOT / "bridge" / "personality_choir.txt")
    assert len(backups) >= 8 and all(len(b) <= bridge.MAX_SAY and b.isascii() for b in backups), backups
    print("ok  choir replies are tidied, and the choir personality has", len(backups), "backup lines")


def post(port, data, content_type="application/json"):
    req = urllib.request.Request(f"http://127.0.0.1:{port}/api/choir", data=json.dumps(data).encode(),
                                 headers={"Content-Type": content_type})
    try:
        with urllib.request.urlopen(req, timeout=15) as resp:
            return resp.status, json.loads(resp.read())
    except urllib.error.HTTPError as exc:
        return exc.code, None


def wait_for_web(port):
    for _ in range(50):
        try:
            with urllib.request.urlopen(f"http://127.0.0.1:{port}/api/status", timeout=1) as resp:
                return json.loads(resp.read())
        except OSError:
            time.sleep(0.2)
    raise AssertionError("the camera page never came up")


def test_choir_web():
    """--choir serves the page; an arrival flashes the LED, gets a verdict and drives the board;
    a second arrival inside the cooldown is answered at once without asking Claude."""
    port = 8765
    master, slave, proc = start_bridge(["--choir", "--fake", "--cooldown", "30", "--web-port", str(port)])
    try:
        status = wait_for_web(port)
        assert status["bridge"] and status["mode"] == "fake", status
        time.sleep(2.5)   # the bridge waits 2s for the board to boot
        with urllib.request.urlopen(f"http://127.0.0.1:{port}/", timeout=5) as resp:
            assert b"Naughty or Nice Choir" in resp.read()
        code, first = post(port, {"event": "arrived", "faces": 1})
        assert code == 200 and first["source"] == "fake", first
        assert first["led"] == ("green" if first["verdict"] == "NICE" else "red"), first
        lines = read_board_side(master, "SAY", 5)
        assert lines[0] == "SCAN" and f"LED {first['led']}" in lines and f"SERVO {first['servo']}" in lines, lines
        code, second = post(port, {"event": "arrived", "faces": 2})
        assert code == 200 and second["source"] == "cooldown" and second["verdict"] in ("NICE", "NAUGHTY"), second
        lines = read_board_side(master, "LED", 3)
        assert lines[0] == "SCAN" and not any(l.startswith("SAY") for l in lines), lines
        assert post(port, {"event": "left", "faces": 0}) == (200, {"ok": True})
        assert "LED off" in read_board_side(master, "LED", 3)
        assert post(port, {"event": "arrived"}, content_type="text/plain")[0] == 403   # other websites can't
        assert post(port, {"event": "explode"})[1] == {"error": "unknown event"}
    finally:
        output = stop_bridge(master, slave, proc)
    assert "Camera page: open http://127.0.0.1:8765" in output, output
    assert "no Claude call: cooling down" in output, output
    print("ok  choir web page: arrival -> SCAN, LED, SERVO, SAY; cooldown answers at once; 403 for non-JSON")


def test_choir_cap_uses_backup_lines():
    _, backups = bridge.load_personality(ROOT / "bridge" / "personality_choir.txt")
    port = 8766
    master, slave, proc = start_bridge(["--choir", "--fake", "--cooldown", "0", "--max-calls", "1",
                                        "--web-port", str(port)])
    try:
        wait_for_web(port)
        time.sleep(2.5)
        assert post(port, {"event": "arrived", "faces": 1})[1]["source"] == "fake"
        code, reply = post(port, {"event": "arrived", "faces": 2})
        lines = read_board_side(master, "SAY", 5, count=2)
    finally:
        output = stop_bridge(master, slave, proc)
    assert reply["source"] == "backup" and reply["say"] in backups, reply
    assert f"SAY {reply['say']}" in lines and "cap reached" in output, (lines, output)
    print("ok  choir: past the cap, the verdict comes with a backup line:", reply["say"])


def test_choir_without_board():
    """With --choir the bridge keeps going with no board plugged in, so the page still works."""
    port = 8767
    proc = subprocess.Popen([sys.executable, "-u", str(ROOT / "bridge" / "bridge.py"), "--choir", "--fake",
                             "--port", "/dev/does-not-exist", "--web-port", str(port)],
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    try:
        status = wait_for_web(port)
        code, reply = post(port, {"event": "arrived", "faces": 1})
    finally:
        proc.terminate()
        output = proc.communicate(timeout=10)[0]
    assert status["board"] is False and code == 200 and reply["verdict"], (status, reply)
    assert "No board yet" in output and "board not connected, so this was dropped: SCAN" in output, output
    print("ok  choir works with no board plugged in")


def test_real_claude_choir():
    port = 8768
    master, slave, proc = start_bridge(["--choir", "--cooldown", "0", "--web-port", str(port)])
    try:
        wait_for_web(port)
        time.sleep(2.5)
        started = time.time()
        code, reply = post(port, {"event": "arrived", "faces": 1})
        took = time.time() - started
    finally:
        output = stop_bridge(master, slave, proc)
    print(output)
    assert code == 200 and reply["source"] == "claude", (reply, output)
    assert reply["name"] and reply["say"].isascii() and len(reply["say"]) <= bridge.MAX_SAY, reply
    print(f"ok  real Claude choir verdict in {took:.1f}s:", reply)


def test_real_claude_once():
    lines, output = run_with_pretend_board(["--cooldown", "0"], ["EVENT motion light=dim"], timeout=60)
    print(output)
    assert any(l.startswith("SAY ") for l in lines), (lines, output)
    assert "Claude problem" not in output, output
    say = next(l for l in lines if l.startswith("SAY "))[4:]
    assert say.isascii() and len(say) <= bridge.MAX_SAY, say
    print("ok  real Claude round trip:", lines)


if __name__ == "__main__":
    test_clean_text()
    test_reply_to_commands()
    test_load_personality()
    test_call_budget()
    test_bundled_serial_library()
    test_find_program_outside_path()
    test_serial_round_trip_fake()
    test_cooldown_skips_second_event()
    test_cap_switches_to_backup_lines()
    test_offline_needs_no_claude()
    test_pause_and_reconnect()
    test_tidy_choir_reply()
    test_choir_web()
    test_choir_cap_uses_backup_lines()
    test_choir_without_board()
    if "--real" in sys.argv:
        test_real_claude_once()
        test_real_claude_choir()
    print("all tests passed")
