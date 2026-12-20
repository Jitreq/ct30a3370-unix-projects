# Demos

Each entry has a GIF recording and a tall PNG still showing all commands and
output from that clip. Tool details are in [P1-Warmup](../P1-Warmup/README.md),
[P2-Shell](../P2-Shell/README.md), and
[P3-Parallelzip](../P3-Parallelzip/README.md).

## Table of contents

- [P1-Warmup: reverse](#p1-warmup-reverse)
  - [Interactive stdin](#interactive-stdin)
  - [File reversal](#file-reversal)
- [P2-Shell: wish](#p2-shell-wish)
  - [Batch mode](#batch-mode)
  - [Interactive mode](#interactive-mode)
  - [Parallel commands](#parallel-commands)
  - [Redirection](#redirection)
- [P3-Parallelzip: pzip and punzip](#p3-parallelzip-pzip-and-punzip)
  - [Single-file round trip](#single-file-round-trip)
  - [Stdout round trip](#stdout-round-trip)
  - [Tree compression](#tree-compression)
  - [Stress test](#stress-test)

## P1-Warmup: reverse

### Interactive stdin

GIF:

![reverse interactive stdin](p1-reverse-stdin.gif)

Still:

![reverse interactive stdin still](p1-reverse-stdin.png)

`reverse` reads three lines from the terminal and prints them in reverse order
after Ctrl-D. The clip also runs `./build/reverse > reversed_stdin.txt` with two
more lines and shows the file with [`cat`](https://man7.org/linux/man-pages/man1/cat.1.html).

### File reversal

GIF:

![reverse file](p1-reverse-file.gif)

Still:

![reverse file still](p1-reverse-file.png)

`reverse` copies `P1-Warmup/src/cli.c` to `reversed_cli.c`. The clip prints both
files and runs [`tac`](https://man7.org/linux/man-pages/man1/tac.1.html) with [`cmp`](https://man7.org/linux/man-pages/man1/cmp.1.html) to check that the output matches.

## P2-Shell: wish

### Batch mode

GIF:

![wish batch mode](p2-wish-batch.gif)

Still:

![wish batch mode still](p2-wish-batch.png)

`wish` runs a batch file that prints `hello`, changes to `/tmp`, prints the
working directory, and exits.

### Interactive mode

GIF:

![wish interactive mode](p2-wish-interactive.gif)

Still:

![wish interactive mode still](p2-wish-interactive.png)

`wish` starts interactive mode, runs three parallel [`echo`](https://man7.org/linux/man-pages/man1/echo.1.html) commands, redirects
an [`echo`](https://man7.org/linux/man-pages/man1/echo.1.html) to `saved.txt`, prints that file with [`cat`](https://man7.org/linux/man-pages/man1/cat.1.html), and exits.

### Parallel commands

GIF:

![wish parallel commands](p2-wish-parallel.gif)

Still:

![wish parallel commands still](p2-wish-parallel.png)

A batch line starts ten [`echo`](https://man7.org/linux/man-pages/man1/echo.1.html) commands with `&`. The clip
runs the batch repeatedly until the output order changes and reports the
difference.

### Redirection

GIF:

![wish redirection](p2-wish-redirect.gif)

Still:

![wish redirection still](p2-wish-redirect.png)

A batch file runs [`echo`](https://man7.org/linux/man-pages/man1/echo.1.html) `redirected > out.txt` and
[`echo`](https://man7.org/linux/man-pages/man1/echo.1.html) `visible`. `out.txt`
contains `redirected`, and `visible` reaches the terminal.

## P3-Parallelzip: pzip and punzip

### Single-file round trip

GIF:

![pzip single-file round trip](p3-parallelzip-single.gif)

Still:

![pzip single-file round trip still](p3-parallelzip-single.png)

`pzip -o` compresses `codes.h` to `codes.z`. `punzip -o` restores it, and [`cmp`](https://man7.org/linux/man-pages/man1/cmp.1.html)
checks the result.

### Stdout round trip

GIF:

![pzip stdout round trip](p3-parallelzip-stdout.gif)

Still:

![pzip stdout round trip still](p3-parallelzip-stdout.png)

`pzip` writes the archive to stdout through `> codes.z`, and `punzip` writes
`codes.out`. The clip prints the restored header and compares it with the
source.

### Tree compression

GIF:

![pzip tree compression](p3-parallelzip-compress.gif)

Still:

![pzip tree compression still](p3-parallelzip-compress.png)

The clip prints `P3-Parallelzip/src/codes.h`, lists the source tree in sorted
order, and compresses the directory with `pzip -o src.z P3-Parallelzip/src`.
`punzip` output is compared with the sorted file contents and prints
`src round-trip OK`.

### Stress test

GIF:

![pzip stress test](p3-parallelzip-stress.gif)

Still:

![pzip stress test still](p3-parallelzip-stress.png)

The clip creates three files totalling about 10 GiB in `stress`: 1025 MiB of
random data and two sparse zero files. It records a [`b2sum`](https://man7.org/linux/man-pages/man1/b2sum.1.html) BLAKE2 checksum, runs
[poop](https://github.com/andrewrk/poop) for `pzip` and `punzip`, checks the
archive and output sizes, and verifies that the decoded checksum matches the
input.
