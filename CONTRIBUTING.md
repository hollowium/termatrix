# Contributing

Thanks for taking the time to improve Termatrix. Bug reports, documentation fixes and focused
pull requests are welcome.

## Reporting issues

- Search existing issues before opening a new one.
- Use the issue templates and include the output of `termatrix --version`, your operating
  system, terminal and exact steps to reproduce.
- Report security problems privately as described in [`SECURITY.md`](SECURITY.md).

## Development setup

You need a C17 compiler, CMake 3.20 or newer, `ctest`, Python 3.10+, `clang-format` and
`clang-tidy`.

Run the complete check before opening a pull request:

```sh
python scripts/check.py
```

The script checks formatting, configures a Debug build with tests (and AddressSanitizer /
UndefinedBehaviorSanitizer on POSIX), builds, runs CTest and then runs clang-tidy.

## Guidelines

- Keep the program dependency-free at runtime. Use the C standard library and the existing
  platform layers before adding anything new.
- Keep simulation and rendering code independent of console APIs; platform-specific code
  belongs in `src/platform_win32.c` or `src/platform_posix.c`.
- New behaviour needs tests: the normal case, edge cases and failures. Tests must be
  deterministic and must not depend on a real clock, network or unseeded randomness.
- Follow the existing style: C17, warnings as errors, public symbols prefixed with `tm_` or
  `TM_`, and comments that explain why rather than what.
- For terminal or platform changes, run the program interactively and try pause/resume,
  resize and clean exit in a real terminal.
- Update `README.md`, `docs/decisions.md` and `CHANGELOG.md` when behaviour or usage changes.
- Use Conventional Commits (`feat:`, `fix:`, `docs:`, `test:`, `refactor:`, `chore:`) and
  keep pull requests focused on one logical change.

All participation is covered by [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md). Be respectful and
constructive in all project spaces.
