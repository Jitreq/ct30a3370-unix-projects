# Unix projects

Small C23 projects for the CT30A3370 Unix Systems course, built with clang and xmake.

- `P1-Warmup/` - `reverse`, reverses lines like `tac`
- `P2-Shell/` - `wish`, a shell with built-ins, redirection and parallel command execution
- `P3-Parallelzip/` - `pzip` and `punzip`, a parallel run-length compression codec
- `common/` - shared I/O and path helpers

## Demos

GIF recordings and tall screenshots of the tools are in [docs/README.md](docs/README.md).

## Dev container

The dev container is the recommended way to work on this repo. It needs Docker or another container runtime that Dev Containers supports on the host. The image is based on Ubuntu 24.04 and includes `clang`, `xmake`, `bats`, `clang-format`, `clangd`, `gdb`, `lldb` and `valgrind`, so you don't need to install them yourself.

Open the repository in VS Code or Zed and reopen it in the container. If you have the Dev Containers CLI installed (see the [Dev Containers CLI repository](https://github.com/devcontainers/cli) for installation), these commands also work from the repository root:

```sh
devcontainer up --workspace-folder .
devcontainer exec --workspace-folder . xmake test
devcontainer exec --workspace-folder . bash
```

`devcontainer up` runs `xmake test` through the `postCreateCommand` setting when it creates the container.

## Build and test

Run these inside the dev container:

```sh
xmake
xmake test
xmake test-valgrind
```

`xmake test` runs the bats suites in each project. `xmake test-valgrind` runs the same tests through valgrind.
