# Decisions

## 1. C17, CMake and no runtime dependencies

The project uses only the C standard library plus the platform console API. This keeps the
build small and avoids requiring ncurses/PDCurses on Windows. CMake is the build system
because it drives the same sources on Windows (MinGW or MSVC) and POSIX.

## 2. One ANSI/VT renderer, two thin platform layers

All visual output is ANSI/VT escape sequence text using 256-color SGR codes. On Windows the
program turns on `ENABLE_VIRTUAL_TERMINAL_PROCESSING` and UTF-8 console output, so Windows
Terminal and modern conhost share the renderer with Linux/macOS terminals. Only terminal
sizing, raw keyboard input, timing, signals and writes are platform-specific
(`src/platform_win32.c`, `src/platform_posix.c`). Truecolor was not used because 256-color
codes are more widely supported and look nearly identical for a six-level fade.

## 3. Pure simulation and renderer modules

RNG, glyph handling, option parsing, rain state and frame rendering are pure C modules with
no console calls. The rain state is advanced by an explicit number of seconds supplied by the
caller, and all randomness comes from a seeded SplitMix64 generator. This makes the
simulation deterministic under tests and gives `--seed` + `--frames` the same repeatable
output on every run. The platform layer is the only untested-by-unit-test code; its
behaviour is exercised manually and its logic is deliberately minimal.

## 4. Column model

Each column stores a head row, trail length, an extra off-screen gap, fractional progress,
rows-per-second velocity and a ring buffer of glyphs. A cell at row `r` is visible when
`0 <= head - r < length`; its glyph is the ring slot `r % length`. That avoids a full cell
grid and makes an update cost proportional to the rows actually advanced, while cell
lookups stay O(1). New streams start at random rows so the screen is populated immediately;
after a stream leaves the bottom it waits a random gap before re-entering from above.

## 5. Trail colors

The head is white and bold by default (or the palette's brightest color with `--no-bold`).
Trail cells fade through six palette codes chosen from the xterm-256 cube. Rainbow mode
picks one of the six non-white palettes per stream at spawn. Palettes live in one table in
`src/palette.c`; changing colors does not touch simulation code.

## 6. Hand-written option parser

A hand-written parser avoids `getopt_long` portability problems on Windows and gives
consistent error messages with the invalid value included. Ranges are checked before the
values reach the simulation. Flags are intentionally close to cmatrix (`-c`, `-r`, `-s`,
`-u`, `-b`-like `-n`, `-C`), with `--chars`, `--seed` and `--frames` added for this clone.
`--rainbow` overrides `--color` rather than depending on option order.

## 7. Redirected output needs `--frames`

An interactive run requires an actual terminal on both input and output. A redirected
stdout is allowed only together with `--frames`, in which case the program uses a fixed
24x80 canvas and skips pacing delays, producing a repeatable ANSI recording instead of
failing. Without `--frames`, redirected output exits with an error explaining the situation.

## 8. Bounded sizes and glyph validation

Terminal dimensions are capped at 1000x1000 so allocation sizes stay bounded even if a
console reports nonsense; larger sizes produce an error. Custom glyphs are decoded with a
strict UTF-8 parser and rejected if they are control/whitespace characters, in the common
combining/format ranges, or in wide/fullwidth/emoji blocks that would break column
alignment. Half-width katakana are allowed because they occupy one column. Glyph sets are
capped at 256 entries.

## 9. Test setup

Each module has a small C test program registered with CTest, and a CMake script test runs
the built executable as a black box for CLI exit codes and deterministic `--frames` output.
A tiny shared header provides check macros, so no external test framework is needed.
Sanitizers are an explicit CMake
option (`CMATRIX_SANITIZE`) used by `scripts/check.py` on POSIX. The single check command
also runs `clang-format --dry-run --Werror` and `clang-tidy`. On Windows, w64devkit builds use
MinGW GCC and no sanitizers; Linux CI covers the sanitizer run. GitHub Actions runs the full
`scripts/check.py` check on Ubuntu and a Release configure/build/CTest job on Windows (MSVC)
and macOS, so all three supported platforms are covered without duplicating lint setup.

## 10. License

The project uses the MIT License, recorded in `LICENSE`. MIT was chosen because it is short,
permissive and widely understood, and it matches the project's dependency-free design.
Copyright is attributed to "cmatrix contributors".
