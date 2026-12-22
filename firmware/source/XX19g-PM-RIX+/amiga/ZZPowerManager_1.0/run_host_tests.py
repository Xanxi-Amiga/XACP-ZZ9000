"""Optional developer test using a native host C compiler, not the Amiga build."""
from pathlib import Path
import os, subprocess, tempfile
p = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as td:
    exe = Path(td)/"test_engine"
    subprocess.run([os.environ.get("CC", "gcc"), "-std=c11", "-O2", "-Wall",
                    "-Wextra", "-Werror", "-fsanitize=undefined",
                    "-I", "tests/model", "-I", "src", "tests/test_engine.c",
                    "src/pm_engine.c", "-o", str(exe)],cwd=p,check=True)
    subprocess.run([str(exe)],cwd=p,check=True)
    options = Path(td)/"test_options"
    subprocess.run([os.environ.get("CC", "gcc"), "-std=c11", "-O2", "-Wall",
                    "-Wextra", "-Werror", "-fsanitize=undefined",
                    "tests/test_options.c", "-o", str(options)],cwd=p,check=True)
    subprocess.run([str(options)],cwd=p,check=True)
    status = Path(td)/"test_status"
    subprocess.run([os.environ.get("CC", "gcc"), "-std=c11", "-O2", "-Wall",
                    "-Wextra", "-Werror", "-fsanitize=undefined",
                    "tests/test_status.c", "-o", str(status)],cwd=p,check=True)
    subprocess.run([str(status)],cwd=p,check=True)
