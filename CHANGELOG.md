# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and this
project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2026-12-31

### Added

- MIT License in `LICENSE`.
- Project name: Termatrix, with the `termatrix` command, `TERMATRIX_*` CMake options and
  `tm_`/`TM_` C API prefixes.
- Animated `docs/demo.gif` preview, README badges, quick-start instructions and platform
  notes.
- Contributing, code of conduct and security guides, bug/feature issue forms, a pull
  request template, Dependabot updates for GitHub Actions and `.gitattributes` line-ending
  rules.
- Falling-character rain simulation with per-column speed, trail length, gaps and glyph
  shimmer.
- 256-color ANSI frame renderer with seven palettes, rainbow mode and six fade levels.
- Glyph sets: `ascii`, `digits`, `binary`, `katakana`, and validated custom UTF-8 glyphs.
- Options for color, rainbow, glyphs, screensaver mode, speed, density, trail range, FPS,
  bold heads, seed and finite frame count.
- Interactive terminal handling for Windows 10+ (VT processing, raw console input) and POSIX
  (termios, `ioctl` sizing), including resize handling and clean mode restoration.
- Keys: `q`/`Esc`/`Ctrl-C` quit, `p`/`Space` pause, any key quits in screensaver mode.
- Deterministic RNG and simulation covered by five CTest module test programs plus a CLI
  smoke test for help, version, error exits and repeatable `--frames` output.
- `scripts/check.py` single check command (format, build, CTest, sanitizers on POSIX,
  clang-tidy), GitHub Actions CI workflow with a Linux full check plus Windows MSVC and
  macOS build/test jobs, and `TERMATRIX_SANITIZE` CMake option.
- Documentation: `README.md`, `docs/brief.md`, `docs/decisions.md`, this changelog and the
  implementation plan under `docs/plans/`.
