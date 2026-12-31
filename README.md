# Termatrix

[![CI](https://github.com/hollowium/termatrix/actions/workflows/ci.yml/badge.svg)](https://github.com/hollowium/termatrix/actions/workflows/ci.yml)
![C17](https://img.shields.io/badge/C-17-00599C?style=flat-square)
![CMake](https://img.shields.io/badge/CMake-3.20%2B-064F8C?style=flat-square)
[![License](https://img.shields.io/badge/license-MIT-green?style=flat-square)](LICENSE)
[![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-4D4D4D?style=flat-square)](#platform-support)

A fast, dependency-free Matrix-style "digital rain" screensaver for your terminal, written
in C17. Glyph streams fall at their own pace, fading from a bright head through a six-step
trail, and adapt when the terminal is resized.

![Termatrix running in a terminal](docs/demo.gif)

Termatrix is an independent implementation inspired by the classic terminal screensaver. It
focuses on a small, portable codebase with a clear option set, deterministic demo output
and no third-party runtime dependencies.

## Highlights

- Per-column speed, trail length, gaps and glyph shimmer driven by a monotonic clock
- Seven colors, rainbow mode and four built-in glyph sets, or your own single-column glyphs
- Resize-aware; the rain restarts to fit the new terminal size
- Pause/resume, clean exit keys and a screensaver mode where any key quits
- Repeatable `--frames` output for recordings, smoke tests and documentation
- Only the C standard library and the platform console API (Win32 or termios/ioctl)

## Quick start

### Prerequisites

- A C17 compiler and CMake 3.20 or newer
- A terminal with 256-color ANSI/VT support
- For the full project check: Python 3.10+, `clang-format`, `clang-tidy` and `ctest`

### Build and run

Linux, macOS and WSL:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/termatrix
```

Windows with MinGW (PowerShell):

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
.\build\termatrix.exe
```

Windows with Visual Studio:

```powershell
cmake -S . -B build
cmake --build build --config Release --parallel
.\build\Release\termatrix.exe
```

To install the executable into a prefix such as `~/.local`:

```sh
cmake --install build --prefix "$HOME/.local"
```

## Usage

```sh
build/termatrix
build/termatrix --rainbow --chars katakana --speed 1.5
build/termatrix --color cyan --density 60 --trail 8 30
build/termatrix --screensaver
```

### Controls

| Key | Action |
| --- | --- |
| `q`, `Q`, `Esc`, `Ctrl-C` | Quit and restore the terminal |
| `p`, `P`, `Space` | Pause or resume |
| Any key | Quit when `--screensaver` is active |

Arrow and function keys are ignored in normal mode.

### Options

| Option | Description |
| --- | --- |
| `-h`, `--help` | Show help and exit |
| `-v`, `--version` | Show version and exit |
| `-c`, `--color COLOR` | `green` (default), `red`, `blue`, `cyan`, `magenta`, `yellow`, `white` |
| `-r`, `--rainbow` | Give each stream a random non-white palette (overrides `--color`) |
| `-C`, `--chars SET` | `ascii` (default), `digits`, `binary`, `katakana`, or custom glyphs |
| `-s`, `--screensaver` | Exit on any key |
| `-u`, `--speed FACTOR` | Speed multiplier from `0.1` to `10` (default `1.0`) |
| `-d`, `--density PERCENT` | Percentage of columns used, `1` to `100` (default `100`) |
| `-t`, `--trail MIN MAX` | Trail length range in rows, `1` to `1000` (default adapts to height) |
| `-f`, `--fps N` | Frames per second from `1` to `120` (default `30`) |
| `-n`, `--no-bold` | Do not draw stream heads in bold |
| `--seed N` | Decimal random seed, `0` to `18446744073709551615` |
| `--frames N` | Render `N` frames, then exit |

Long options accept both `--speed 2` and `--speed=2`; short options accept `-u2` and `-u 2`,
and flag-only short options can be grouped (`-rsn`). `--` ends option parsing; positional
arguments are not accepted. Invalid input exits with status `2` and prints a reason.

Exit status is `0` on success, `1` on a runtime error and `2` on an invalid command line.

### Repeatable demo mode

An interactive run needs a terminal on both input and output. When stdout is redirected,
the program refuses to run unless `--frames N` is given. With `--frames`, it renders a finite
24x80 ANSI recording with no timing delays, which is useful for smoke tests, recordings and
previews:

```sh
build/termatrix --frames 3 --seed 42 --fps 30 > frames.txt
```

Combining `--seed` with `--frames` produces identical bytes on repeated runs with the same
arguments. On an interactive terminal, `--frames N` animates at the requested FPS and exits
after `N` frames.

### Custom glyphs

`--chars` accepts a UTF-8 literal unless the value is one of the four built-in names. Each
glyph must be a printable character that occupies one terminal column. Control characters,
spaces, combining/format marks, and characters in wide CJK/fullwidth/emoji blocks are
rejected with a message naming the code point and byte offset. A custom set can hold up to
256 glyphs.

Built-in names take precedence, so the literal text `digits` cannot be used as a custom set;
supply the individual characters instead.

## Platform support

| Platform | Notes |
| --- | --- |
| Windows 10+ | Windows Terminal or conhost; the program enables VT processing and UTF-8 output while running and restores both on exit |
| Linux and WSL | Any VT/ANSI terminal with 256-color support |
| macOS | Any VT/ANSI terminal with 256-color support |

### Limits

- Terminal sizes up to 1000 rows by 1000 columns are supported; larger sizes stop with a
  clear error instead of attempting a huge allocation.
- Full frames are redrawn each tick. This is simple and flicker-free, but uses more
  bandwidth than a diff renderer; it is fine at normal terminal sizes and the default 30 FPS.
- Rain state restarts when the terminal is resized.
- Non-ASCII glyphs rely on the terminal's Unicode font.

## Development

Run the complete check (format, configure, build, tests, sanitizers on POSIX, then
clang-tidy):

```sh
python scripts/check.py
```

Tool lookup can be overridden with the `CMAKE`, `CLANG_FORMAT`, `CLANG_TIDY` and `CTEST`
environment variables; `CMAKE_GENERATOR` selects a CMake generator. On Windows with
w64devkit/MinGW, make sure `gcc`, `mingw32-make`, `cmake`, `ctest`, `clang-format` and
`clang-tidy` are on `PATH` (or set the variables) before running the script.

Smaller manual loop:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DTERMATRIX_SANITIZE=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Five module test programs cover the RNG, glyph parsing/encoding, CLI parsing, rain
simulation and frame renderer. A sixth CTest entry runs the built executable as a black box
for `--help`, `--version`, invalid arguments, redirected-output refusal and repeatable
`--frames` output. Sanitizers are enabled by `-DTERMATRIX_SANITIZE=ON` on GCC/Clang builds and
are not available with MSVC.

GitHub Actions runs the full check on Ubuntu and a Release build plus CTest on Windows
(MSVC) and macOS.

### Project layout

```text
include/termatrix/  Public headers for the core modules and terminal layer
src/                Core modules, main loop and platform backends
tests/              C module tests and the CLI smoke test
scripts/check.py    Single format, build, test and lint command
docs/               Brief, design decisions, plan and demo preview
```

See [`docs/decisions.md`](docs/decisions.md) for design rationale,
[`CONTRIBUTING.md`](CONTRIBUTING.md) for contribution guidelines,
[`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md) for community expectations and
[`SECURITY.md`](SECURITY.md) for how to report a vulnerability.

## License

MIT License. See [`LICENSE`](LICENSE).
