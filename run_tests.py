import os
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parent
compiler = os.environ.get("CXX", "g++")
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "test_deskqueue"
    sources = [str(root / "tests/test_deskqueue.cpp"), str(root / "src/DispatchQueue.cpp"),
               str(root / "src/Cli.cpp")]
    build = [compiler, "-std=c++23", "-Wall", "-Wextra", "-pedantic", "-I", str(root / "src"),
             *sources, "-o", str(exe)]
    subprocess.run(build, check=True)
    sys.exit(subprocess.run([str(exe)], cwd=root).returncode)
