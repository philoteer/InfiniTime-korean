#!/usr/bin/env python3
import os
import select
import shutil
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
binary = shutil.which("Xvfb") or str(root / ".dev/xvfb/usr/bin/Xvfb")
environment = os.environ.copy()
server_environment = environment.copy()
server_environment["LD_LIBRARY_PATH"] = str(root / ".dev/xvfb/usr/lib/x86_64-linux-gnu")
read_fd, write_fd = os.pipe()
with (root / ".dev/xvfb.log").open("a") as log:
    server = subprocess.Popen(
        [binary, "-displayfd", str(write_fd), "-screen", "0", "800x600x24", "-nolisten", "tcp", "-ac"],
        pass_fds=(write_fd,), env=server_environment, stdout=log, stderr=log,
    )
    os.close(write_fd)
    try:
        if not select.select([read_fd], [], [], 10)[0]:
            raise RuntimeError("Xvfb did not start; see .dev/xvfb.log")
        number = os.read(read_fd, 64).decode().strip()
        if not number.isdecimal():
            raise RuntimeError("Xvfb startup failed; see .dev/xvfb.log")
        environment["DISPLAY"] = f":{number}"
        environment["SDL_VIDEODRIVER"] = "x11"
        result = subprocess.run(sys.argv[1:], env=environment)
        sys.exit(result.returncode)
    finally:
        os.close(read_fd)
        server.terminate()
        try:
            server.wait(timeout=5)
        except subprocess.TimeoutExpired:
            server.kill()
            server.wait()
