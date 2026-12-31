# (Let's make) C++ Not Suck

A collection of libraries designed to make c++ usage less complicated and easier

## Requirements

cppns requires at least C++20, though it is recommended to use the latest c++ release for newer features.

## Setup

The recommended method is to use git submodules, but copying into your project should also work fine.

### Copy into project

You can copy cppns (or any of its packages, but be wary as they may depend on each other) into your project, and add subdirectory with cmake.

### Git Submodules

This setup may be more complex initially, but allows for a lot of freedom.  I recommend setting up the project as a subdirectory to avoid too much clutter in your main project.

Run git submodule like so, replace third_party/cppns with any name you want.

```
git submodule add https://github.com/Apris-dev/cppns.git third_party/cppns
```

If using CMake, use add_subdirectory in your project.
```
add_subdirectory(cppns)
```

Then link using either method:
```
# Link the overall library, this just includes all the packages at once
target_link_libraries(your_target cppns)
```

```
# Link an individual package.  This can be useful for larger projects that do not need each at once
target_link_libraries(your_target cppns-util-core)
target_link_libraries(your_target cppns-dependencyGraph)
target_link_libraries(your_target cppns-container)
...
```

## Directories

`Path::get` (in `cppns/util/core/Paths.h`) knows where an application's files go. Which directories it uses is chosen in `define_project`:

```
define_project(your_project packages LAYOUT USER)
```

Or when configuring, with an option named after the project: `-DYOUR_PROJECT_LAYOUT=USER`.

- `PORTABLE` (default) keeps everything in one directory that can be moved around as a whole. For programs that are unpacked and run from anywhere, containers, and tests, which shouldn't leave files in your home directory.
- `USER` keeps the files it writes in the current user's directories. For installed applications and command line tools, no matter if they are installed for one user or for all of them.
- `SERVICE` keeps the files it writes in the machine's directories. For services and daemons, whose account might not have a home directory.

The root is the parent of the directory the executable is in, so **the executable has to be in a `bin` directory** in every layout.

| `Path::Location` | For                                     | `PORTABLE`         | `USER`                             | `SERVICE`                |
|------------------|-----------------------------------------|--------------------|------------------------------------|--------------------------|
| `EXECUTABLE`     | The executable and its shared libraries | `<root>/bin`       | `<root>/bin`                       | `<root>/bin`             |
| `RESOURCES`      | Files shipped with it, maybe read-only  | `<root>/resources` | `<root>/share/<project>`           | `<root>/share/<project>` |
| `CONFIG`         | Settings                                | `<root>/config`    | The user's, and reads the machine's | The machine's           |
| `DATA`           | Files it makes and needs to keep        | `<root>/data`      | The user's                         | The machine's            |
| `CACHE`          | Files it can make again                 | `<root>/cache`     | The user's                         | The machine's            |

Windows programs don't have a `share` directory, so there the resources are in `<root>/resources` in every layout.

The layout only picks the default. A `USER` application can still ask for a directory of the machine, like for a cache that every user shares, with `Path::Scope::MACHINE`. These are the user's and the machine's directories:

| OS      | `CONFIG`, user                                      | `DATA`, user                                | `CACHE`, user                    |
|---------|-----------------------------------------------------|---------------------------------------------|----------------------------------|
| Linux   | `~/.config/<project>`                               | `~/.local/share/<project>/data`             | `~/.cache/<project>`             |
| Windows | `%APPDATA%\<project>`                               | `%LOCALAPPDATA%\<project>\data`             | `%LOCALAPPDATA%\<project>\cache` |
| macOS   | `~/Library/Application Support/<project>/config`    | `~/Library/Application Support/<project>/data` | `~/Library/Caches/<project>`  |

| OS      | `CONFIG`, machine                                                   | `DATA`, machine                      | `CACHE`, machine                      |
|---------|---------------------------------------------------------------------|--------------------------------------|---------------------------------------|
| Linux   | `/etc/<project>` if the root is `/usr`, else `<root>/etc/<project>` | `/var/lib/<project>`, same rule      | `/var/cache/<project>`, same rule     |
| Windows | `%ProgramData%\<project>\config`                                    | `%ProgramData%\<project>\data`       | `%ProgramData%\<project>\cache`       |
| macOS   | `/Library/Application Support/<project>/config`                     | `/Library/Application Support/<project>/data` | `/Library/Caches/<project>`  |

Linux also follows `XDG_CONFIG_HOME`, `XDG_DATA_HOME` and `XDG_CACHE_HOME`. User data has a `data` directory of its own, because a program installed for one user (in `~/.local`) has its resources in `~/.local/share/<project>`, the same place Linux keeps that user's data, and the two shouldn't mix. A `PORTABLE` layout has no machine scope, everything is in the root and both scopes give the same directory.

The machine's directories are for services and for files an administrator provides. They are not made for you: an installer or service manager creates them with the permissions the program needs (with systemd, `StateDirectory=` and friends).

### What a program can count on

As an ordinary user or the account of a service, in a `USER` or `SERVICE` layout:

| `Path::Location`       | Read            | Write                                                        |
|------------------------|-----------------|--------------------------------------------------------------|
| `EXECUTABLE`           | yes             | no, and a running executable can't be replaced on Windows    |
| `RESOURCES`            | yes             | **not guaranteed**, a system-wide install is read-only       |
| `CONFIG`, user         | yes             | yes                                                          |
| `CONFIG`, machine      | if it exists    | no, an administrator or installer edits it                   |
| `DATA`, user           | yes             | yes                                                          |
| `CACHE`, user          | yes             | yes, but it can be deleted at any time                       |
| `DATA`, `CACHE`, machine | if it exists  | only if an installer or service manager allowed it           |

A `PORTABLE` layout is as writable as the place it was unpacked in, which is not Program Files or `/usr`. Directories might not exist yet: `CPathArchive` creates them, nothing else does. A sandbox (Flatpak, a container, a read-only file system) can take any of this away, so use `CPathArchive::canCreate` where a program has to know.

### Installing

Installing for the current user or for every user is up to the installer, not the build. The directories are found from where the executable is, so the same build works in both. Install for every user in `/usr` (or `/usr/local`, `/opt/<project>`), `%ProgramFiles%` or `/Applications`, and for one user in `~/.local`, `%LOCALAPPDATA%\Programs` or `~/Applications`. With CMake that is `cmake --install --prefix <directory>`.

### Using them

`Path::get` is the directory to write to. To read a file use `Path::find`, which in a `USER` layout also looks at the machine's settings:

```
// std::optional, empty if there is no such file
const auto settings = Path::find(Path::Location::CONFIG, "settings.ini");

// CPathArchive creates directories that don't exist yet, Path::get and Path::find don't
CPathArchive save(Path::get(Path::Location::DATA));

// Not the layout's default, but the machine's directory
CPathArchive shared(Path::get(Path::Location::CACHE, Path::Scope::MACHINE));

// '~' is short for the resources
CPathArchive icon("~/icon.png");
```

### Resources

Put resources in a `resources` directory next to the `CMakeLists.txt` that calls `add_package_executable` or `add_package_test`. Building makes them show up where the executable looks for them, so running from an IDE works too. They are a link to the source directory, or on Windows without Developer Mode a copy that every build updates.

### Names

The directories of a `PORTABLE` layout can be renamed. `RESOURCES_DIR` also names the directory in the source tree, in every layout, and the installed one on Windows.

```
define_project(your_project packages
        RESOURCES_DIR assets
        CONFIG_DIR settings
        DATA_DIR saves
        CACHE_DIR temp
)
```

### Limits

- Executables that aren't made with `add_package_executable` always use the default `PORTABLE` layout. Putting them in a `bin` directory and their resources beside it is up to you.
- A project has one layout. A service and an application for users that come together have to be a project each.
- A shared library uses the layout of the project it was made in, so an application's shared libraries should come from the same project as its executable.
- cppns doesn't install anything. An `install` has to put files where the tables say.

## CPU Levels

A CPU level picks how new a CPU your binaries require. Higher levels let the compiler use newer instructions (like AVX2), but the result crashes on CPUs that don't have them. Levels are numbered the same on every architecture:

| Level | Meaning                                                                  |
|-------|--------------------------------------------------------------------------|
| 1     | The toolchain's default, runs on the most CPUs (default)                 |
| 2     | Drops very old CPUs that are rarely still in use                         |
| 3     | Recent mainstream CPUs, a good choice for performance sensitive software |
| 4     | The widest vector units, mostly servers and workstations                 |

Choose a level in your top level project:

```
define_project(your_project packages CPU_LEVEL 2)
```

Or override it when configuring, which also works if your project doesn't use `define_project`:

```
cmake --preset <preset> -DCPPNS_CPU_LEVEL=3
```

The level applies to every cppns target and everything that links one, since mixing levels in one binary is unsafe. Only the top level project's `CPU_LEVEL` is used.

In code, `CPPNS_CPU_LEVEL` is the level, and macros like `HAS_SSE4_2`, `HAS_AVX2`, `HAS_AVX512` and `HAS_NEON` (all in `PlatformDefinition.h`) are 1 or 0 for the instruction sets the compiler may use. They follow the compiler flags, not the CPU the program runs on. Every build also compiles the checks for levels 2 to 4 (the `cppns-pch-CpuLevelTest-2` to `-4` targets), which fail with the instruction set that is missing if a level doesn't turn on what the table below says.

What each level enables:

| Level | x86 / x64 (GCC, Clang)                        | x86 / x64 (MSVC) | ARM64 (GCC, Clang)                 | ARM64 (MSVC)    | ARM (GCC, Clang)                          |
|-------|-----------------------------------------------|------------------|------------------------------------|-----------------|-------------------------------------------|
| 2     | x86-64-v2: SSE4.2, POPCNT                     | `/arch:SSE4.2`   | `-march=armv8.2-a`                 | `/arch:armv8.2` | `-march=armv7-a -mfpu=neon`               |
| 3     | x86-64-v3: AVX2, BMI2, FMA                    | `/arch:AVX2`     | `-march=armv8.2-a+fp16+dotprod`    | `/arch:armv8.2` | `-march=armv8-a -mfpu=neon-fp-armv8`      |
| 4     | x86-64-v4: AVX-512 (F, BW, CD, DQ, VL)        | `/arch:AVX512`   | `-march=armv9-a+fp16` (SVE2)       | `/arch:armv8.2` | Same as level 3                           |

Roughly, the oldest CPUs each level runs on:

| Level | x86 / x64                                   | ARM64                                    | ARM                              |
|-------|---------------------------------------------|------------------------------------------|----------------------------------|
| 2     | Intel Nehalem (2008), AMD Bulldozer (2011)  | Cortex-A55/A75 (2017), Apple A11         | Cortex-A8/A9 with NEON (2008)    |
| 3     | Intel Haswell (2013), AMD Excavator (2015)  | Cortex-A76 (2018), Raspberry Pi 5        | ARMv8 CPUs running 32 bit code   |
| 4     | Intel Skylake-SP (2017), AMD Zen 4 (2022)   | Cortex-A710 (2021), AWS Graviton4        | Same as level 3                  |

Notes:

- Level 3 on x86 leaves out Intel Pentium and Celeron CPUs from before 2020, which shipped without AVX.
- Level 4 on x86 needs AVX-512, which most Intel consumer CPUs since 2021 lack (AMD added it with Zen 4 in 2022).
- macOS on ARM64 already targets Apple M1 or newer, so levels add nothing there.
- Microsoft documents `/arch:SSE4.2` for x64 only. Where `cl.exe` doesn't know an option it warns (D9002) and ignores it, so level 2 does nothing there. `cl.exe` also defines no macro for it, so `HAS_SSE4_2` stays 0 on `cl.exe` at level 2.
- MinGW GCC at level 3 and above also passes `-Wa,-muse-unaligned-vector-move` (binutils 2.38+) to work around GCC misaligning AVX values on the stack on Windows.
