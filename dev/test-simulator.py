#!/usr/bin/env python3
import argparse
import ctypes
import os
import signal
import subprocess
import tempfile
import time
from pathlib import Path

from PIL import Image
from Xlib import X, XK, display
from Xlib.ext import xtest

root = Path(__file__).resolve().parent.parent
parser = argparse.ArgumentParser()
parser.add_argument("--build", choices=("build-sim", "build-sim-asan"), default="build-sim")
args = parser.parse_args()
runtime = Path(tempfile.mkdtemp(prefix="ui-test-", dir=root / ".dev"))
connection = display.Display()
log = (runtime / "simulator.log").open("w")
binary = root / args.build / "infinisim"
symbols = subprocess.check_output(["nm", "-S", str(binary)], text=True)
monitor_offset = next(int(line.split()[0], 16) for line in symbols.splitlines() if line.endswith(" monitor"))
process = subprocess.Popen([str(binary), "--hide-status"], cwd=runtime, stdout=log, stderr=log)


class Monitor(ctypes.Structure):
    _fields_ = [
        ("window", ctypes.c_void_p),
        ("renderer", ctypes.c_void_p),
        ("texture", ctypes.c_void_p),
        ("refresh", ctypes.c_bool),
        ("frame", ctypes.c_uint32 * (240 * 240)),
    ]


def windows(parent):
    for child in parent.query_tree().children:
        yield child
        yield from windows(child)


def press(key):
    if process.poll() is not None:
        raise RuntimeError(f"Simulator exited; see {runtime / 'simulator.log'}")
    keycode = connection.keysym_to_keycode(XK.string_to_keysym(key))
    xtest.fake_input(connection, X.KeyPress, keycode)
    connection.sync()
    time.sleep(0.12)
    xtest.fake_input(connection, X.KeyRelease, keycode)
    connection.sync()
    time.sleep(0.6)


def click(x, y):
    window.warp_pointer(x * 2, y * 2)
    connection.sync()
    xtest.fake_input(connection, X.ButtonPress, 1)
    connection.sync()
    time.sleep(0.15)
    xtest.fake_input(connection, X.ButtonRelease, 1)
    connection.sync()
    time.sleep(0.8)


def screenshot(name):
    time.sleep(0.7)
    if process.poll() is not None:
        raise RuntimeError(f"Simulator exited; see {runtime / 'simulator.log'}")
    # Freeze our child before reading its CPU framebuffer. SDL's built-in 'i'
    # screenshot races SDL rendering on the simulator's display thread.
    os.kill(process.pid, signal.SIGSTOP)
    try:
        os.waitpid(process.pid, os.WUNTRACED)
        mappings = Path(f"/proc/{process.pid}/maps").read_text().splitlines()
        mapping = next(line for line in mappings if line.endswith(str(binary)) and line.split()[2] == "00000000")
        base = int(mapping.split("-")[0], 16)
        with Path(f"/proc/{process.pid}/mem").open("rb", buffering=0) as memory:
            memory.seek(base + monitor_offset + Monitor.frame.offset)
            pixels = memory.read(240 * 240 * 4)
    finally:
        os.kill(process.pid, signal.SIGCONT)
    image = Image.frombytes("RGBA", (240, 240), pixels, "raw", "BGRA")
    image.convert("RGB").save(runtime / f"{name}.png")
    time.sleep(1)


def check_glyphs(name):
    reference = {}
    source = root / ".dev/fonts/unifont-17.0.03/font/plane00/hangul-syllables.hex"
    for line in source.read_text().splitlines():
        code, bitmap = line.split(":")
        reference[int(code, 16)] = [int(bitmap[i:i + 4], 16) for i in range(0, 64, 4)]
    with Image.open(runtime / f"{name}.png").convert("RGB") as image:
        assert image.size == (240, 240)
        rows = []
        for y in range(240):
            row = 0
            for x in range(240):
                row = (row << 1) | (max(image.getpixel((x, y))) > 200)
            rows.append(row)
    for char in "한글알림":
        glyph = reference[ord(char)]
        found = any(
            all(((rows[y + i] >> (224 - x)) & 0xffff) == glyph[i] for i in range(16))
            for y in range(225)
            for x in range(225)
        )
        if not found:
            raise AssertionError(f"{name}: missing or incorrect glyph {char}")
    print(f"{name}: reference glyph pixels verified")


try:
    window = None
    for attempt in range(50):
        for candidate in windows(connection.screen().root):
            if candidate.get_wm_name() == "TFT Simulator":
                pid = candidate.get_full_property(connection.intern_atom("_NET_WM_PID"), X.AnyPropertyType)
                if pid is not None and int(pid.value[0]) == process.pid:
                    window = candidate
                    break
        if window is not None:
            break
        if process.poll() is not None:
            raise RuntimeError("Simulator exited before opening its window")
        time.sleep(0.1)
    if window is None:
        raise RuntimeError("Simulator X11 window not found")
    window.configure(stack_mode=X.Above)
    window.set_input_focus(X.RevertToParent, X.CurrentTime)
    connection.sync()
    time.sleep(1)
    press("Right")
    click(180, 185)
    for _ in range(3):
        press("Up")
    screenshot("settings")
    click(120, 147)
    screenshot("about-version")
    for _ in range(5):
        press("Up")
    screenshot("about-korean")
    press("n")
    screenshot("notification-korean")
    print(runtime, flush=True)
    check_glyphs("about-korean")
    check_glyphs("notification-korean")
finally:
    process.terminate()
    try:
        process.wait(timeout=5)
    except subprocess.TimeoutExpired:
        process.kill()
        process.wait()
    log.close()
    connection.close()

diagnostics = (runtime / "simulator.log").read_text()
if "runtime error:" in diagnostics or "ERROR: " in diagnostics:
    print(f"Pixel assertions passed; sanitizer diagnostics remain in {runtime / 'simulator.log'}")
