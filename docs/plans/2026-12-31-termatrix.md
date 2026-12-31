# Plan: Termatrix in C

## Goal

Ship a C17 terminal program that draws falling digit/character streams ("matrix rain")
with a small, documented set of options and tests.

## Out of scope

- Flag-for-flag compatibility with earlier terminal rain programs.
- Sound, mouse input, config files, plugins, Windows older than Windows 10.

## Structure

- `include/termatrix/` public headers; `src/` implementation; `tests/` small C test programs.
- Pure, portable modules: RNG, glyph sets, option parser, rain simulation, frame renderer.
- Thin platform layer: Win32 console in `src/platform_win32.c`, termios/ioctl in
  `src/platform_posix.c`, shared declarations in `include/termatrix/terminal.h`.
- CMake builds `termatrix` plus one test executable per module and registers them with CTest.

## Steps

- [x] Read repository rules and toolchain; record brief and plan.
- [x] Implement RNG, glyph sets, palette, options; unit tests for each.
- [x] Implement rain simulation and pure frame renderer; unit tests.
- [x] Implement terminal/platform layer and main loop.
- [x] Build with warnings-as-errors, run tests, run non-interactive frame smoke checks.
- [x] Format, lint, sanitizer run; run the interactive program and inspect.
- [x] Write README, decisions, changelog, CI, check script; fill in `AGENTS.md` project section.
- [x] Prepare GitHub presentation: demo preview, README polish, community files, templates
  and cross-platform CI matrix.
- [x] Rename the project to Termatrix across code, public API, tests, docs and CI.

## Checks

- Each step: build + run the relevant test executable.
- Final: `python scripts/check.py` (format, lint, configure/build with tests, sanitizers on
  POSIX) and a manual interactive run.

## Risks

- Truecolor/ANSI differences across terminals: stick to 256-color SGR sequences and require
  VT processing on Windows.
- Raw-mode input differs by platform: keep the platform surface small and test all pure logic
  separately.
- No C compiler was on `PATH` at the start; portable w64devkit/CMake tools are fetched into
  the temp directory for local verification only, never committed.

## Outcome notes

- Windows build verified locally with w64devkit 2.12.1 (GCC 16.2, CMake 4.5.1, MinGW
  Makefiles): six CTest tests pass (five module tests plus the CLI smoke test); format and
  clang-tidy checks pass via `scripts/check.py`.
- Linux verification in WSL (Ubuntu, GCC 15.2, CMake 4.2.3): `python3 scripts/check.py`
  passes with AddressSanitizer and UndefinedBehaviorSanitizer enabled; six CTest tests pass.
- Interactive behaviour was exercised through a Windows ConPTY pseudo-terminal and a Linux
  pty: startup/exit escape sequences, 24x80 frame, resize to 30x100, pause/resume, `q`,
  `Ctrl-C`, screensaver key exit and interactive `--frames` exits all behaved as documented.
  A modified CSI key sequence was ignored on POSIX, and termination signals stopped finite
  runs promptly.
- GitHub presentation: `docs/demo.gif` is rendered from a deterministic `--frames` run with
  tooling kept outside the repository. The workflow adds Windows (MSVC) and macOS build/test
  jobs alongside the Ubuntu full check. Local verification is on Windows (MinGW) and
  Linux/WSL (GCC).
- Project rename: the executable, version/help/error strings, CMake targets and options,
  `include/termatrix/` headers, `tm_`/`TM_` API prefixes, tests and docs use Termatrix
  consistently.
