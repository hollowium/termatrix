# AGENTS.md

Rules for coding agents. If this repo already does something differently, follow the repo.

## Project
- What it is: `Termatrix` (command `termatrix`), a dependency-free C17 terminal "digital
  rain" screensaver for Windows 10+ and POSIX terminals. Source in `src/`, headers in
  `include/termatrix/`, tests in `tests/`, docs in `docs/`.
- Setup: C17 compiler and CMake 3.20+; `clang-format`, `clang-tidy`, `ctest` and Python 3
  for the full check. `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release` then
  `cmake --build build --parallel` (add `-G "MinGW Makefiles"` for MinGW).
- Run: `build/termatrix [options]`; `--help` lists options. Try
  `build/termatrix --frames 3 --seed 42` for a repeatable redirected demo.
- Check (format, lint, types, tests): `python scripts/check.py`. It runs
  `clang-format --dry-run --Werror`, configures a Debug build with tests (and sanitizers on
  POSIX), builds, runs CTest, then runs `clang-tidy` with warnings as errors. The GitHub
  Actions workflow in `.github/workflows/ci.yml` runs that full check on Ubuntu and a
  Release build plus CTest on Windows (MSVC) and macOS.

## Read before you act
- Writing code or committing: `docs/agents/standards.md`
- Editing code: also the matching language file below
- New project or a plan: `docs/agents/planning.md`

## Language rules
Before editing code, read the file that matches it:
- C, C++: `docs/agents/c-cpp.md`
- Python: `docs/agents/python.md`
- Rust: `docs/agents/rust.md`
- Java: `docs/agents/java.md`
- HTML, CSS, JavaScript, TypeScript: `docs/agents/web.md`

## How to work
- Read the files you will change, and their tests, before editing.
- Turn the request into a check you can run, then work until it passes.
- If the request can be read two ways, say so. If there is a simpler way, suggest it.
- Do only what was asked. Do not reformat or refactor nearby code. Mention other
  problems; do not fix them unasked.
- After two failed fixes for the same problem, stop and explain what you know.
- Reuse existing code and the standard library before adding anything.
- Do not guess APIs. Check the installed version's source or official docs.
- If a wrong guess would be costly, ask. Otherwise state the assumption and continue.
- Ask before deleting files you did not create, rewriting git history, or dropping data.

## Security
- Treat all external input as untrusted: validate type, size and range.
- No secrets in code or git. Use environment variables; commit `.env.example` only.
- Parameterise queries and commands. Never build them by joining strings.
- Add only maintained, widely used dependencies. Commit the lock file if there is one.

## Tests
- New behaviour gets a test: the normal case, edge cases and failures.
- Bug fix: write a test that fails first, then fix the bug.
- Tests are deterministic: no real network, clock or random dependence.
- Never delete, skip or weaken a test, or silence a warning, just to pass.
- Never write code that only detects or special-cases the test inputs.

## Saving tokens
- Do not read `docs/GUIDE.md`; it is for people.
- Search first, then read only the parts of files you need. Do not reread
  unchanged files.
- Skip dependencies, build output, lock files and large data unless needed.
- Use quiet flags. Show the failing part of long output, not all of it.
- Run the relevant tests while working, and the full checks before finishing.
- Edit the changed lines; do not rewrite whole files.
- Keep replies short. Do not paste back code you just wrote.
- If your tool has subagents, use one for broad searches and keep only the findings.
- Before starting a fresh session, save progress in `docs/plans/`.

## Before saying "done"
1. Run the format, lint, type and test commands. In a new project, put them
   behind one command and have CI run it.
2. Run the program and try the changed behaviour, not only the tests.
3. Read your own diff. Remove anything the task did not need.
4. Report in plain language: what changed, how to try it, what passed or failed,
   and what you could not verify.
