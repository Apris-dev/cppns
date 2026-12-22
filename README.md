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
