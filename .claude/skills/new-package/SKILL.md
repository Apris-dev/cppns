---
name: new-package
description: Scaffold a new cppns package (header, CMakeLists, test target, registration in its group or packages/CMakeLists.txt) following the repo's conventions. Use when the user asks to add or create a new package.
argument-hint: <[group/]package-name> [dependencies as paths, e.g. util/core container...]
---

Create a new cppns package from: $ARGUMENTS

The first argument is the package's path under `packages/`, in camelCase like the existing ones: `dependencyGraph` for
a top-level package, or `io/net` for a package inside the existing `io` group. Any further arguments are dependencies,
also as paths under `packages/` (`util/core`, `container`). If no name was given, or it's unclear what the primary
header should be called, ask before creating anything. Ask too before creating a new group; that isn't covered here.

1. Read `packages/CMakeLists.txt`, `packages/io/CMakeLists.txt` (a group), `packages/io/core/` (a package in a group)
   and `packages/memory/` (a top-level package) as the reference shapes. Confirm each dependency directory exists.

2. Create `packages/<path>/include/<Header>.h`:
   - `#pragma once`, then includes for the dependency headers it actually needs, written as
     `"cppns/<dependency path>/<Header>.h"` (forwarding headers map `packages/util/core/include/Pair.h` to `"cppns/util/core/Pair.h"`).
   - Don't include `Common.h`, `PlatformDefinition.h`, `Types.h` or `Paths.h`; the precompiled header provides them.
   - 4-space indentation and the naming conventions in `.claude/CLAUDE.md`.

3. Create `packages/<path>/CMakeLists.txt`. Give the package its own name, not its path; the group prefix is added
   automatically (`net` inside `io` becomes the target `cppns-io-net`):
   ```cmake
   add_interface_package(<name>
           include/<Header>.h
   )

   public_links(
           PROJECT cppns
           GROUP util
           PACKAGE core

           PROJECT cppns
           PACKAGE container
   )
   ```
   One `PROJECT cppns ...` path per dependency, with a `GROUP` for each group level in its path. Only use
   `add_static_package`/`add_shared_package` if the user asks for compiled sources.

4. Create `packages/<path>/test/CMakeLists.txt`:
   ```cmake
   add_package_test(<Name>Test
           <Name>Test.cpp
   )
   ```
   The test already links its own package. Add `private_links(...)` after it only for packages the new one doesn't
   already pull in. `PROJECT cppns GROUP io PACKAGE core`, for printing, is the usual one.

5. Create `packages/<path>/test/<Name>Test.cpp`:
   ```cpp
   #include "cppns/<path>/<Header>.h"

   cppns_main() {

       {
           Assert::True(/* condition */, "What should have held");
       }

       return 0;
   }
   ```
   Use `Assert::True`/`Assert::False` only, never the standard `assert`.

6. Register the package, after everything it depends on:
   - Top-level: add `add_subdirectory(<name>)` to `packages/CMakeLists.txt`, above the `if (CPPNS_TEST)` block.
   - In a group: add `<name>` to the list in that group's `add_group(...)`.

   The test directory is picked up automatically; don't add `add_subdirectory(test)`.

7. Run `git status` and confirm every new file shows up. The root `.gitignore` is a whitelist, so a file with an
   unusual extension would be silently ignored.

8. Verify with the `/test-package` flow. The CTest name is the target plus the test, e.g. `cppns-io-net-NetTest`.
