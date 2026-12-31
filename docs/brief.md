# Brief

1. **Problem and users:** A terminal screensaver-style command line toy for people who
   want the classic falling-character "digital rain" effect in their terminal.
2. **First version:** Animated falling streams with per-stream speed, trail and palette;
   color/glyph/speed/density options; resize handling; clean exit on `q`, `Esc`, `Ctrl-C`;
   screensaver mode (any key exits); pause/resume; finite demo mode for tests/CI.
   Out of scope: flag-for-flag compatibility with earlier terminal rain programs, sound,
   mouse input, configuration files, plugins and Windows versions older than Windows 10.
3. **Platform:** Command-line program for Windows 10+ (Windows Terminal or conhost) and
   POSIX terminals (Linux, macOS, WSL).
4. **Language and tools:** C17, CMake, no third-party runtime dependencies. `clang-format`,
   `clang-tidy`, CTest, AddressSanitizer/UndefinedBehaviorSanitizer where supported.
5. **Data:** No persistent data, accounts, secrets or personal data. Only command-line
   arguments and a clock/random seed are read.
6. **Limits:** No external dependencies at runtime; terminal rendering uses standard ANSI/VT
   sequences. No deadline or contest rules given.
7. **Success:** Format, lint, sanitizer build and tests pass; the program runs interactively
   and renders a recognizable, configurable matrix rain; `--frames` gives a repeatable
   non-interactive smoke run (`--seed` plus `--frames` is deterministic).

## Assumptions

- The request already fixes the language (C) and product (a terminal "digital rain"
  screensaver), so the planning questions were answered from that and implementation
  continued without a separate approval round.
- The goal is the visual effect and core terminal controls, not flag-for-flag compatibility
  with earlier programs.
