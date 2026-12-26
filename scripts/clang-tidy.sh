#!/usr/bin/env sh
# clang-tidy with the experimental custom checks in .clang-tidy turned on. Pass it to run-clang-tidy-22 and
# clang-tidy-diff-22.py with -clang-tidy-binary, which can't add the flag themselves.
exec clang-tidy-22 --experimental-custom-checks "$@"
