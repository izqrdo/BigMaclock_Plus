#!/usr/bin/env python3
"""Run the production weather state machine against instrumented Toolbox stubs."""
import os
from pathlib import Path
import shlex
import subprocess
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parent.parent
with TemporaryDirectory(prefix="bigmaclock-mode-") as directory:
    work = Path(directory)
    for name in ("Events.h", "Files.h", "OpenTptInternet.h", "Processes.h", "Resources.h"):
        (work / name).write_text('#include "classic_mac_stubs.h"\n', encoding="ascii")
    binary = work / "weather_mode_test"
    command = shlex.split(os.environ.get("CC", "cc"))
    command += ["-std=c11", "-Wall", "-Wextra", "-Werror", "-Wno-multichar"]
    command += shlex.split(os.environ.get("CFLAGS", ""))
    command += ["-I", str(work), "-I", str(root), "-I", str(root / "tests")]
    command += ["weather_mac.c", "weather.c", "zipcodes.c", "tests/weather_mode_test.c", "-o", str(binary)]
    subprocess.run(command, cwd=root, check=True)
    subprocess.run([str(binary)], check=True)
