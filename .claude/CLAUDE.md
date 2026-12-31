# cppns — "(Let's make) C++ Not Suck"

A set of mostly header-only C++ libraries ("packages"). Minimum C++20. CI builds and tests every change with MSVC, GCC,
Clang and MinGW across x64, x86, arm64 and arm (Linux arm/x86 run under QEMU), mostly on C++23, with C++20 and CPU
level 3 on a subset (see `.github/workflows/cmake.yaml`).
Code that only works on the compiler in front of you is not done.

## Layout

- Packages live in `packages/`, optionally inside groups. `packages/io/CMakeLists.txt` is `add_group(io core archive)`,
  which adds `core` and `archive` as packages of the `io` group. Target names follow the path: `cppns-io-core`,
  `cppns-container`.
- A package's `CMakeLists.txt`: `add_interface_package(<name> include/<Header>.h ...)` (`add_static_package`/
  `add_shared_package` only for compiled sources), then `public_links(...)`/`private_links(...)` with paths such as
  `PROJECT cppns GROUP util PACKAGE core`, one `PROJECT ...` per link. A path that stops at `GROUP` or `PROJECT` links
  the whole group or project. `package_option(NAME "description" default)` adds an option that becomes a compile
  definition. Use these helpers rather than raw `add_library`/`target_link_libraries`.
- Headers live in `<package dir>/include/<Header>.h`. They are included through generated forwarding headers as
  `"cppns/<path under packages>/<Header>.h"`, e.g. `packages/io/core/include/Printer.h` → `"cppns/io/core/Printer.h"`.
- `<package dir>/test/`: added automatically, after every package exists, when `CPPNS_TEST` is on.
  `add_package_test(<Name> <Name>.cpp)` links the owning package. Follow it with `private_links(...)` for anything else
  the test uses.
- `packages/CMakeLists.txt` adds each top-level package or group with `add_subdirectory`, after everything it depends on.
- `packages/cppns/`: precompiled-header package (`Common.h`, `PlatformDefinition.h`, `Types.h`, `Paths.h`) applied to
  every target. Its macros (`USING_*`, `LINE_ENDING`, `cppns_main`, `constexpr_20/23`, `EXPORT`) and types
  (`uint8`…`int64`, `char8/16/32`) are available everywhere, so don't include these headers explicitly.
- Directories: `Path::get`/`Path::find` (`packages/util/core/include/Paths.h`) resolve an application's files from the
  layout its project chose (`define_project(... LAYOUT PORTABLE|USER|SERVICE)`, see Directories in `README.md`).
  `scripts/cppns/layout.cmake` generates one source per project with that choice, and `cppns-util-core` compiles it into
  every binary that links it. Binaries are built into `<build dir of their CMakeLists.txt>/<Config>/bin`, and a
  `resources` directory next to that `CMakeLists.txt` is staged beside `bin`. `Path::get(location)` is the
  directory to write to, in the layout's default scope unless given a `Path::Scope`. `Paths.h` documents what a program
  can count on in each. `DirectoryTest` checks `PORTABLE`, and `UserDirectoryTest` and `ServiceDirectoryTest` (in
  `scripts/cppns/test`, a project per layout) the others. Resource files are ignored by git until a `.gitignore`
  re-includes their extension.
- `scripts/packages.cmake` pulls in the helpers in `scripts/cppns/`. CPU levels (`define_project(... CPU_LEVEL n)` or
  `-DCPPNS_CPU_LEVEL=n`) are in `scripts/cppns/cpu.cmake` and documented in `README.md`.

## Conventions

- WSL has clang-format and clang-tidy 22, under versioned names only (`clang-format-22`, `clang-tidy-22`,
  `git-clang-format-22`, `run-clang-tidy-22`, `clang-tidy-diff-22.py`). Run git in WSL as `git -c core.autocrlf=true ...`:
  plain WSL git doesn't convert line endings, so it sees every CRLF file as changed.
- Formatting follows `.clang-format` and `.editorconfig` (4 spaces, 120 columns). Format only the lines you change, never
  whole files, so diffs stay about the change: `git -c core.autocrlf=true clang-format-22 --binary clang-format-22`.
- `.clang-tidy` enforces the naming rules below, `virtual ... override` on overriders (custom checks, which need
  clang-tidy 21+ and `--experimental-custom-checks`, so always run it through `scripts/clang-tidy.sh`) and catches common
  bugs. The existing code still has ~1,400 warnings, mostly parameter names, so don't fix old ones as a side effect of an
  unrelated change, but don't add new ones either. It needs a compile database from the GCC toolchain (Clang's precompiled
  header flags need the PCH built first):
  `cmake -S . -B bin/tidy -G Ninja -DCMAKE_TOOLCHAIN_FILE=scripts/toolchains/gcc-x64.cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_CXX_SCAN_FOR_MODULES=OFF`.
  Without the last option the database holds GCC-only module flags, which clang-tidy rejects as pathless
  `error: unknown argument` lines that are easy to miss when filtering its output.
  Check a change: `git -c core.autocrlf=true diff -U0 | clang-tidy-diff-22.py -p1 -path bin/tidy -quiet -clang-tidy-binary "$PWD/scripts/clang-tidy.sh"`.
  The whole codebase: `run-clang-tidy-22 -p bin/tidy -quiet -clang-tidy-binary "$PWD/scripts/clang-tidy.sh"`.
- Type prefixes: `C` classes (`CPrinter`), `T` templates and type aliases (`TVector`, `TType`), `S` plain structs
  (`SLineBuffer`), `E` free-standing enums (`EContainerType`). Enums scoped in a domain namespace drop the prefix
  (`File::OpenType`, `Path::Filter`).
- Members: `mName` for public/protected, `m_Name` for private. Existing code isn't fully consistent. Apply it to
  new and edited code, but don't mass-rename.
- Parameters: `inName` for inputs, `outName` for outputs.
- Functions are camelCase with `get`/`is`/`can` prefixes; mark getters `[[nodiscard]]`.
- One purpose per function, in any language: split a long function into functions that each do one thing, named for
  that thing, so the names read like comments. Reuse is welcome but not required for a split.
- Group free functions, enums and errors in domain namespaces: `File::`, `Path::`, `String::`, `Error::<Domain>::`, `Assert::`.
- Headers use `#pragma once`. Globals defined in headers must be `inline` (e.g. `inline class CPrinter {...} print;`).
- Platform branches use the project macros: `#if USING_WINDOWS` / `USING_MSVC` / `USING_MINGW` / `USING_APPLE` /
  `USING_LINUX` / `USING_64_BIT` / `USING_CRLF` / `USING_CXX23`. Never use raw `_WIN32`/`_MSC_VER` outside
  `PlatformDefinition.h`. MinGW is Windows but not MSVC: gate CRT `_s` functions on `USING_MSVC` and Win32 APIs on `USING_WINDOWS`.
- CPU instruction sets are `HAS_SSE2`, `HAS_SSE4_2`, `HAS_AVX2`, `HAS_FMA`, `HAS_AVX512`, `HAS_NEON`, ... (all in
  `PlatformDefinition.h`, always 1 or 0). They mean the build was compiled with that instruction set enabled (see CPU
  Levels in `README.md`), not that the CPU has it. cl.exe defines no macro for most extensions, so those read 0 there.
  Gate intrinsics on them, with a portable fallback in the `#else`, as `fast_float.h` does. CMake passes the level in as
  `CPPNS_CPU_LEVEL`, and `packages/cppns/test/CpuLevelChecks.h` static_asserts that each level turns on what `cpu.cmake`
  claims. Every build compiles it once per level 2 to 4 as plain targets (`cppns-pch-CpuLevelTest-2` to `-4`, which can't
  use the helpers or the pch, as those pass on the configured level's flags), and `cppns-pch-CpuLevelTest` checks the
  configured level. Nothing runs at level 4, so it works on a CPU without AVX-512. In CI the `test-linux`, `test-windows`
  and `test-mac` jobs run C++23 at level 1, `test-cpu-levels` runs GCC at level 3, and `test-legacy-cxx` runs C++20 on
  x64 GCC and MSVC. macOS runners are limited, so `test-mac` stays small.
- Use `constexpr_20` / `constexpr_23` for things that can only be `constexpr` on newer standards. Guard C++23-only
  library features with `USING_CXX23` so the C++20 CI jobs still build.

## Errors and assertions

- Define errors with `CREATE_ERROR_TYPE(Name, "Display Name", "Description with {} args", Error::Runtime);` inside
  `namespace Error::<Domain>`. Throw by value (`throw Error::File::Open(path)`), never `throw new`.
- Check invariants with `Assert::True(cond, "reason")`, `Assert::False`, `Assert::NoError(errno)` and `Assert::FileOK(file)`.
  They always run (they are not stripped by `NDEBUG`) and throw `Error::Runtime`.
- Don't use, include or redefine the standard `assert`/`<cassert>`. The presets build **Debug**, but Release builds
  (`--config Release`, and what consumers usually build) define `NDEBUG`, which removes standard asserts entirely, so one
  would pass in CI and vanish in a consumer's build. The vendored `util/conversions/include/fast_float.h` is the only exception; leave it as-is.

## Tests

- A test is an executable: `cppns_main() { ...; return 0; }`. A thrown exception (e.g. a failed `Assert::True`) fails it.
- CTest names are `<package target>-<TestName>` (e.g. `cppns-io-archive-IoTest`, `cppns-container-TestSequenced`).
- Print with `print << ... << EOL;` (`cppns-io-core`). `CPrinter` writes via `fwrite(stdout)`, so tests that check output
  must redirect `stdout` itself. See `captureStdout` in `packages/io/archive/test/IoTest.cpp`.
- `ctest` prints "No tests were found!!!" and still exits 0, so a run that finds 0 tests counts as a failure.

## CMake scripts (`scripts/cppns/`)

- Prefer `function()` to `macro()`. A macro's parameters and variables land in the caller and overwrite its variables
  of the same name. `set(... PARENT_SCOPE)` reaches exactly one function up, never further.
- Commands that work by setting a variable only affect the function they run in. `enable_testing()` (which sets
  `CMAKE_TESTING_ENABLED`) or `set(CMAKE_CXX_STANDARD ...)` inside a function are gone once it returns.
- The current project, group, package and test ("scope") are inherited DIRECTORY properties (`scope.cmake`). Read them
  with `get_project_scope`/`get_group_scope`/`get_package_scope`/`get_test_scope`/`get_current_scope`, never as
  variables. They follow `add_subdirectory`, not the call stack. `block()` doesn't end a package; creating the next
  package in the same directory does.
- To check that a refactor of these scripts changes nothing, configure the same preset into a build directory before
  and after, then diff the configure output and the generated `*.ninja` files with the directory name normalized.
  Identical files mean identical targets, flags and links. Also check `ctest -N` (see Tests).

## Building

- Presets are named `<arch>-<os>-<compiler>` (`x64-linux-gcc`, `arm64-linux-clang`, `x64-windows-msvc`), and the
  configure, build and test presets share the name. The `*-osx-clang` presets are only enabled on a macOS host. They use Ninja Multi-Config, and output goes to `bin/<preset>/`
  (gitignored), which holds every configuration. The build and test presets select `Debug`. For Release add
  `--config Release` to `cmake --build --preset <preset>` and `-C Release` to `ctest --preset <preset>`, which override
  the preset (`ctest` reports "Could not find executable .../Debug/..." when the configuration it runs wasn't built).
  Use `-B bin/<name>` for experiments with other cache options, so the preset directories stay as the user left them.
  A build or test preset only knows its own directory, so in a `-B` directory use
  `cmake --build bin/<name> --config <Config>` and `ctest --test-dir bin/<name> -C <Config>`.
- Claude builds and tests through **WSL**, the same checkout mounted at `/mnt/c/Repos/cppns`, via
  `wsl.exe -- bash -lc "cd /mnt/c/Repos/cppns && <command>"`. The `/test-package` skill wraps this. For long runs or
  several presets, use the `build-runner` agent, which keeps the build output out of your context.
- WSL has GCC 14 and Clang 19, plus cross compilers and QEMU for x86, arm and arm64. Every `*-linux-gcc` and `*-linux-clang`
  preset configures, builds and runs its tests there. MinGW isn't installed. The WSL CPU has AVX2 but not AVX-512, so CPU
  level 4 x86 builds compile but their tests can't run.
- Quoting: the Bash tool is Git Bash, and `wsl.exe` runs its arguments through another shell. A `$` is expanded at
  least once before `bash -lc` sees it, and Git Bash rewrites bare `/mnt/c/...` arguments into Windows paths. Keep inline
  commands free of `$`. For loops or variables, write a script into `bin/` and run it with the PowerShell tool:
  `wsl.exe -- bash /mnt/c/Repos/cppns/bin/<script>.sh`. The Write tool can't write to `%TEMP%`.
- MSVC is out of scope for Claude here: the toolset needs an interactive Visual Studio developer environment that
  isn't available non-interactively, and the user verifies MSVC themselves natively. Don't attempt the `*-windows-msvc` presets.
  The same applies to `x64-windows-clang-cl`, since `clang-cl` links the MSVC CRT/Windows SDK and needs the same environment.
- `CMakeUserPresets.json` holds personal CLion presets and is not tracked.

## Git

- Work on `feature/<name>` branches and open PRs into `dev`.  Only open a PR into `main` from `dev`.
- Edit code directly on the branch the user has checked out (`git branch --show-current`). Never create worktrees or
  branches, and never switch branches. If a change belongs on a different branch, say so and let the user switch.
- Never commit, push or open PRs yourself; the user does all of that. When work is ready, say what changed and stop.
  Before suggesting a commit, run the `cross-platform-reviewer` if the change needs it (see Review).
- Commit messages (written by the user) are plain sentence-style summaries with no conventional-commit prefixes.
- The root `.gitignore` ignores everything except `CMakeLists.txt`/`CMakePresets.json`. Each directory's own
  `.gitignore` re-includes its extensions: C/C++ sources in `packages/`, `.cmake`/`.sh`/`.json`/`.in` in `scripts/`,
  `.yaml`/`.md` in `.github/`, `.md`/`settings.json` in `.claude/`. Anything else is silently untracked, so check
  `git status` after adding files.
- Use the Bash tool for git/cmake/ctest; the read-only and build commands are pre-approved in `.claude/settings.json`.

## Review and agents

- Run the `cross-platform-reviewer` agent after non-trivial changes to headers, platform code or CMake, before committing.
- `build-runner` builds and tests presets through WSL and reports a short pass/fail summary. Several can run in parallel.
- `consumer-tester` checks cppns the way another project uses it, added with `add_subdirectory`. Run it after changes to
  `scripts/`, the root `CMakeLists.txt`, include paths or the README setup steps. CI never builds cppns as a dependency.
- `ci-inspector` reads GitHub Actions results with `gh` (installed and logged in) and reports each failing job's first
  error. It's the only way to see MSVC, MinGW and macOS results. Read-only `gh` commands are pre-approved in
  `settings.json`; anything that changes GitHub (rerun, cancel, comment, merge) needs the user.
