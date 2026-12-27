---
name: test-package
description: Build and run the tests for one cppns package (or all of them) through WSL using the CMake presets. Use after changing a package to verify it compiles and its tests pass.
argument-hint: <package path with dashes, e.g. io-archive|all> [debug|release] [preset, default x64-linux-gcc]
---

Build and test: $ARGUMENTS

Defaults: package `all`, mode `debug` (the configuration the presets and CI use), preset `x64-linux-gcc`. `release`
adds `--config Release` to the build and `-C Release` to `ctest`, which is what a consumer's release build compiles
(`NDEBUG`). `x64-linux-clang` is the other confirmed-working option. MSVC is out of scope here — the user tests that
themselves on native Windows; don't attempt the `*-windows-msvc` presets.

Everything below runs inside WSL via `wsl.exe`, against the same files at `/mnt/c/Repos/cppns` (no separate clone,
no syncing needed). Every command is prefixed with `cd /mnt/c/Repos/cppns &&` for this reason.

1. Check the toolchain:
   `wsl.exe -- bash -lc "cmake --version && ninja --version"`
   and, matching the compiler of the preset you're targeting:
   `wsl.exe -- bash -lc "gcc --version && g++ --version"` (for `*-linux-gcc`)
   `wsl.exe -- bash -lc "clang --version && clang++ --version"` (for `*-linux-clang`)
   If anything is missing, stop and tell the user what's missing (e.g. `sudo apt install ninja-build` inside WSL).
   Don't try to install it yourself — `sudo` in this WSL install needs a password you can't supply. Don't fall back
   to a native Windows toolchain or guess at install paths.

2. Configure if `bin/<preset>/CMakeCache.txt` doesn't exist:
   `wsl.exe -- bash -lc "cd /mnt/c/Repos/cppns && cmake --preset <preset>"`

3. Build. For a single package, build only its test targets. Their names are `cppns-<package>-<TestName>`, where
   `<package>` is the package's path under `packages/` with dashes (`io-archive`, `container`) and `<TestName>` comes
   from each `add_package_test(...)` in `packages/<path>/test/CMakeLists.txt`:
   `wsl.exe -- bash -lc "cd /mnt/c/Repos/cppns && cmake --build --preset <preset> --target cppns-<package>-<TestName>"`
   For `all`, omit `--target`. For `release`, add `--config Release` to this command.

4. Run:
   `wsl.exe -- bash -lc "cd /mnt/c/Repos/cppns && ctest --preset <preset> -R '^cppns-<package>-' --output-on-failure"`
   For `all`, omit `-R`. For `release`, add `-C Release` and build Release first: `ctest` reports "Could not find
   executable .../Debug/..." when the configuration it runs was never built. "No tests were found!!!" exits 0 but is a
   failure: report it, don't call the run a pass.

5. If the change touches standard-sensitive code (`constexpr_23`, `USING_CXX23`, newer library features), also build
   once on C++20 since CI runs both standards, then reconfigure back to C++23 so the build directory is left as it
   was — same commands, with `-DCMAKE_CXX_STANDARD=20` then `-DCMAKE_CXX_STANDARD=23` appended to the configure step.

6. The `x86-linux-*`, `arm-linux-*` and `arm64-linux-*` presets (`gcc` and `clang`) also work in WSL: the cross
   compilers and QEMU are installed, and the tests run under emulation, which is slower. `x64-mingw-dynamic-mingw`
   isn't installed; tell the user rather than trying to install it. Commands with `$`, loops or variables break when passed inline through `wsl.exe` (see
   Building in `.claude/CLAUDE.md`): put them in a script under `bin/` and run that.

7. Report each test as passed or failed. For failures, quote the first compiler error or the thrown assertion
   message, with file:line, and say whether it looks platform-specific.
