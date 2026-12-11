import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "tools" / "env_selftest" / "selftest_core.h"
SOURCE = ROOT / "tools" / "env_selftest" / "selftest_core.cpp"
TEST_SOURCE = ROOT / "tests" / "env_selftest_core_test.cpp"


for required in (HEADER, SOURCE):
    if not required.is_file():
        raise AssertionError(f"{required.relative_to(ROOT).as_posix()} is missing")

compiler = shutil.which("g++")
if compiler is None:
    raise RuntimeError("host g++ was not found")

binary_name = "env_selftest_core_test.exe" if os.name == "nt" else "env_selftest_core_test"

with tempfile.TemporaryDirectory() as tmpdir:
    test_binary = Path(tmpdir) / binary_name
    compile_result = subprocess.run(
        [
            compiler,
            "-std=c++17",
            "-Wall",
            "-Wextra",
            "-Werror",
            f"-I{HEADER.parent}",
            str(SOURCE),
            str(TEST_SOURCE),
            "-o",
            str(test_binary),
        ],
        text=True,
        capture_output=True,
    )
    if compile_result.returncode != 0:
        sys.stderr.write(compile_result.stdout)
        sys.stderr.write(compile_result.stderr)
        raise SystemExit(compile_result.returncode)

    run_result = subprocess.run(
        [str(test_binary)], text=True, capture_output=True, check=False
    )
    sys.stdout.write(run_result.stdout)
    sys.stderr.write(run_result.stderr)
    if run_result.returncode != 0:
        raise SystemExit(run_result.returncode)
