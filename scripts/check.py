#!/usr/bin/env python3
"""Run the project's format, lint, build and test checks with one command."""

from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path
from typing import NoReturn


ROOT = Path(__file__).resolve().parent.parent
BUILD_DIR = ROOT / "build" / "check"


def fail(message: str) -> NoReturn:
    print(f"check.py: {message}", file=sys.stderr)
    raise SystemExit(1)


def run(command: list[str], *, what: str) -> None:
    print(f"==> {what}: {' '.join(command)}", flush=True)
    result = subprocess.run(command, cwd=ROOT, check=False)
    if result.returncode != 0:
        fail(f"{what} failed (exit code {result.returncode})")


def find_tool(env_name: str, default: str) -> str:
    configured = os.environ.get(env_name)
    if configured:
        path = Path(configured)
        if path.is_file():
            return str(path)
        fail(f"{env_name} points to a missing file: {configured}")
    found = shutil.which(default)
    if found is None:
        fail(
            f"required tool '{default}' was not found on PATH; install it or set {env_name}"
        )
    return found


def source_files(suffixes: tuple[str, ...]) -> list[str]:
    files: list[Path] = []
    for folder in ("src", "include", "tests"):
        files.extend(
            path
            for path in (ROOT / folder).rglob("*")
            if path.is_file() and path.suffix in suffixes
        )
    return [str(path.relative_to(ROOT)) for path in sorted(files)]


def check_format(clang_format: str) -> None:
    files = source_files((".c", ".h"))
    if not files:
        fail("no C source files found to format-check")
    run(
        [clang_format, "--dry-run", "--Werror", "--style=file", *files],
        what="format",
    )


def configure() -> str:
    cmake = find_tool("CMAKE", "cmake")
    sanitize = sys.platform != "win32"
    command = [
        cmake,
        "-S",
        str(ROOT),
        "-B",
        str(BUILD_DIR),
        "-DCMAKE_BUILD_TYPE=Debug",
        "-DBUILD_TESTING=ON",
        "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
        f"-DTERMATRIX_SANITIZE={'ON' if sanitize else 'OFF'}",
    ]
    generator = os.environ.get("CMAKE_GENERATOR")
    if generator:
        command.extend(["-G", generator])
    elif sys.platform == "win32" and shutil.which("mingw32-make") is not None:
        command.extend(["-G", "MinGW Makefiles"])
    run(command, what="configure")
    return cmake


def compile_commands_entries() -> list[dict[str, str]]:
    path = BUILD_DIR / "compile_commands.json"
    if not path.is_file():
        fail(f"missing {path}; CMake did not export compile commands")
    import json

    with path.open(encoding="utf-8") as handle:
        return json.load(handle)


def tidy_extra_args() -> list[str]:
    """Help clang-tidy find MinGW headers when the Windows build uses w64devkit/GCC."""
    if sys.platform != "win32":
        return []
    gcc = shutil.which("gcc")
    if gcc is None:
        return []
    prefix = Path(gcc).resolve().parent.parent
    if not (prefix / "include" / "stdlib.h").is_file():
        return []
    return [
        "--extra-arg-before=--target=x86_64-w64-mingw32",
        f"--extra-arg-before=--sysroot={prefix.as_posix()}",
    ]


def check_tidy(clang_tidy: str) -> None:
    entries = compile_commands_entries()
    root = str(ROOT).replace("\\", "/").lower()
    other_platform = "platform_posix.c" if sys.platform == "win32" else "platform_win32.c"
    files: list[str] = []
    for entry in entries:
        file_name = entry.get("file", "").replace("\\", "/")
        if not file_name.lower().startswith(root + "/src/") or not file_name.endswith(".c"):
            continue
        if file_name.lower().endswith("/" + other_platform):
            continue
        files.append(file_name)
    if not files:
        fail("no src/*.c entries found in compile_commands.json")
    run(
        [
            clang_tidy,
            "-p",
            str(BUILD_DIR),
            "--quiet",
            *tidy_extra_args(),
            *files,
        ],
        what="lint",
    )


def main() -> int:
    clang_format = find_tool("CLANG_FORMAT", "clang-format")
    clang_tidy = find_tool("CLANG_TIDY", "clang-tidy")

    check_format(clang_format)
    cmake = configure()
    run([cmake, "--build", str(BUILD_DIR), "--config", "Debug", "--parallel"], what="build")
    ctest = find_tool("CTEST", "ctest")
    run(
        [ctest, "--test-dir", str(BUILD_DIR), "--build-config", "Debug", "--output-on-failure"],
        what="test",
    )
    check_tidy(clang_tidy)
    print("All checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
