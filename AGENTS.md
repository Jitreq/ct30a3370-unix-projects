# AGENTS.md: OS Systems Development

## Overview

Small C23 systems projects built with clang and xmake, each in its own top-level directory.

## Tooling

Run every build, format, test, and analysis command in the dev container, never on the host.

```sh
devcontainer exec --workspace-folder <repo> <cmd>
```

Do not invoke host clang, clang-format, xmake, bats, valgrind, or equivalent tools.
Inside, `xmake` builds, `xmake test` runs bats, and `xmake test-valgrind` wraps it in valgrind.

## Layout

```
P1-Warmup/         # reverse (tac-like line reversal)
P2-Shell/          # wish (built-ins, redirection, parallel commands)
common/            # shared I/O and path helpers
P3-Parallelzip/    # pzip/punzip (parallel RLE codec) and bats suites
xmake.lua          # shared flags and targets
.clang-format      # LLVM base, attached braces, 4 spaces, 100 columns
.devcontainer/     # Ubuntu 24.04 toolchain image
```

## Conventions

- C23 with clang (`-std=c23`); warnings are errors. Indent 4 spaces; attach opening braces.
- Check return values of I/O calls; print errors to `stderr`; define error codes in `codes.h`.
- Keep shared compiler flags in the `project.c` rule in `xmake.lua`.
- P2/P3 share `common/` and ship bats suites; P2 separates CLI, parsing, path lookup, execution.
