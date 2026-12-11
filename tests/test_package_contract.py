#!/usr/bin/env python3
"""Validate the one-file LoongArch/OpenCV 4.10 deployment contract."""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "project"
EXPECTED_OPENCV = {
    "libopencv_core.so.410",
    "libopencv_imgproc.so.410",
    "libopencv_imgcodecs.so.410",
    "libopencv_videoio.so.410",
}


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def require(condition: bool, message: str, failures: list[str]) -> None:
    if not condition:
        failures.append(message)


def find_readelf() -> Path | None:
    configured = os.environ.get("READELF")
    if configured:
        candidate = Path(configured)
        if candidate.is_file():
            return candidate

    candidates = list(
        (ROOT / "toolchain").glob(
            "loongson-gnu-toolchain-*/bin/loongarch64-linux-gnu-readelf"
        )
    )
    return candidates[0] if candidates else None


def run_readelf(readelf: Path, option: str, binary: Path) -> str:
    completed = subprocess.run(
        [str(readelf), option, str(binary)],
        check=False,
        capture_output=True,
        text=True,
        errors="replace",
    )
    if completed.returncode != 0:
        raise RuntimeError(
            f"readelf {option} failed with exit code {completed.returncode}: "
            f"{completed.stderr.strip()}"
        )
    return completed.stdout


def validate_static(failures: list[str]) -> None:
    cmake = read_text(PROJECT / "CMakeLists.txt")
    build_script = read_text(ROOT / "03_build_project.sh")
    gpio = read_text(PROJECT / "GPIO.cpp")

    find_package = re.search(
        r"find_package\s*\(\s*OpenCV\s+4\.10\s+REQUIRED\s+COMPONENTS\s+([^)]*)\)",
        cmake,
        flags=re.IGNORECASE | re.DOTALL,
    )
    require(find_package is not None, "CMake must require OpenCV 4.10 components", failures)
    if find_package:
        components = set(find_package.group(1).split())
        require(
            components == {"core", "imgproc", "imgcodecs", "videoio"},
            f"CMake OpenCV components are {sorted(components)}, expected exactly the four board modules",
            failures,
        )

    for flag in ("-ffunction-sections", "-fdata-sections", "--gc-sections", "--as-needed"):
        require(flag in cmake, f"CMake is missing linker/compiler flag {flag}", failures)

    require("calibration.yaml" in build_script, "Build script lacks the active-calibration guard", failures)
    required_block = re.search(r"for\s+required_lib\s+in\s+(.*?);\s*do", build_script, re.DOTALL)
    require(required_block is not None, "Build script lacks the required OpenCV library loop", failures)
    if required_block:
        required_libraries = set(re.findall(r"libopencv_[A-Za-z0-9_]+\.so\.410", required_block.group(1)))
        require(
            required_libraries == EXPECTED_OPENCV,
            f"Build script required modules are {sorted(required_libraries)}, expected exactly four board modules",
            failures,
        )
    require("/lib64/ld.so.1" in build_script, "Build script does not verify the board ELF interpreter", failures)

    gpio73_pattern = re.compile(r"\bGPIO\s+\w+\s*\(\s*73\s*\)")
    gpio73_locations: list[str] = []
    for source in PROJECT.rglob("*"):
        if source.suffix.lower() not in {".c", ".cc", ".cpp", ".cxx", ".h", ".hpp"}:
            continue
        for match in gpio73_pattern.finditer(read_text(source)):
            line = read_text(source)[: match.start()].count("\n") + 1
            gpio73_locations.append(f"{source.relative_to(ROOT)}:{line}")
    require(
        len(gpio73_locations) == 1,
        f"GPIO73 must have exactly one owner, found {gpio73_locations}",
        failures,
    )

    require("valueOpenAttempts" in gpio, "GPIO value-node retry limit is missing", failures)
    require("sleep_for" in gpio, "GPIO value-node retry delay is missing", failures)
    require("EBUSY" in gpio, "GPIO already-exported handling is missing", failures)


def validate_binary(failures: list[str]) -> None:
    output = ROOT / "output"
    entries = list(output.iterdir()) if output.is_dir() else []
    require(
        len(entries) == 1 and entries[0].name == "smartcar" and entries[0].is_file(),
        f"output must contain only output/smartcar, found {[entry.name for entry in entries]}",
        failures,
    )
    binary = output / "smartcar"
    if not binary.is_file():
        return

    readelf = find_readelf()
    require(readelf is not None, "Cannot find LoongArch readelf; set READELF=/path/to/readelf", failures)
    if readelf is None:
        return

    try:
        header = run_readelf(readelf, "-h", binary)
        program = run_readelf(readelf, "-l", binary)
        dynamic = run_readelf(readelf, "-d", binary)
    except (OSError, RuntimeError) as exc:
        failures.append(str(exc))
        return

    require("ELF64" in header, "smartcar is not ELF64", failures)
    require("LoongArch" in header, "smartcar is not a LoongArch ELF", failures)
    require("/lib64/ld.so.1" in program, "smartcar uses the wrong ELF interpreter", failures)

    needed = set(re.findall(r"Shared library: \[([^]]+)\]", dynamic))
    opencv_needed = {name for name in needed if name.startswith("libopencv_")}
    require(
        opencv_needed == EXPECTED_OPENCV,
        f"OpenCV NEEDED set is {sorted(opencv_needed)}, expected {sorted(EXPECTED_OPENCV)}",
        failures,
    )
    require(".so.413" not in dynamic, "smartcar still depends on OpenCV 4.13", failures)
    require("libopencv_calib3d" not in dynamic, "smartcar still depends on calib3d", failures)
    require("(RPATH)" not in dynamic and "(RUNPATH)" not in dynamic, "smartcar contains RPATH/RUNPATH", failures)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--static-only", action="store_true")
    args = parser.parse_args()

    failures: list[str] = []
    validate_static(failures)
    if not args.static_only:
        validate_binary(failures)

    if failures:
        for failure in failures:
            print(f"[FAIL] {failure}")
        print(f"PACKAGE_CONTRACT=FAIL count={len(failures)}")
        return 1

    print("PACKAGE_CONTRACT=PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
