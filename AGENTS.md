# AGENTS.md: OS Systems Development

## Overview

Small C23 systems projects built with clang and xmake, each in its own top-level directory.

## Tooling

Run every build, format, test, and analysis command through the dev container, never
on the host. Use:

```sh
devcontainer exec --workspace-folder <repo> <cmd>
```

Do not invoke host clang, clang-format, xmake, bats, valgrind, or equivalent tools.
Inside the container, `xmake` builds targets, `xmake test` runs the bats suites, and
`xmake test-valgrind` runs the suites through valgrind wrappers in `build/valgrind/`.

## Layout

```
P1-Warmup/         # reverse (tac-like line reversal)
xmake.lua          # shared flags and targets
.clang-format      # LLVM base, attached braces, 4 spaces, 100 columns
.devcontainer/     # Ubuntu 24.04 toolchain image
AGENTS.md          # contributor notes (this file)
```

## Conventions

- Language: C23 (`-std=c23`), compiled with clang and warnings as errors.
- Indent with 4 spaces; opening braces attach on the same line.
- Check return values of I/O calls; print errors to `stderr`; define error codes in `codes.h`.
- Keep shared compiler flags in the `project.c` rule in `xmake.lua`.
