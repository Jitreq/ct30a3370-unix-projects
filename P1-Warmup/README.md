# P1-Warmup

`reverse` prints the lines of a file or stdin in reverse order, similar to `tac`.

```sh
reverse [input [output]]
```

With no arguments it reads stdin and writes stdout. One argument sets the input, two set input and output. It prints an error if the output path is the same file as the input.

## How it works

`reverse` needs to produce the last line first, so it works backward from the end of the file. For a seekable input it scans in 64 KiB blocks using `fseeko()` and `memrchr()`, looking for newline boundaries. Complete lines that fit in one block are written straight out. A line that crosses a block boundary is copied forward from its start offset in a second pass with a small buffer.

If the input cannot be seeked, such as a pipe or terminal, it is first copied in 64 KiB blocks to an anonymous temporary file made with `tmpfile()`. The rest of the logic then treats that temp file like any other seekable input. A trailing newline is treated as part of the line before it, so output matches `tac` on newline-terminated files.

Errors (missing file, read or write failure, directory input, temp file failure) are reported on stderr and the program exits with a non-zero status.

## Files

| File | Purpose |
| --- | --- |
| `src/bin/reverse/main.c` | Entry point, opens input and output, same-file check, spooling non-seekable input |
| `src/cli.c`, `src/cli.h` | Parses the optional input and output arguments |
| `src/stream.c`, `src/stream.h` | Backward block scan and line writing |
| `src/error.c`, `src/error.h` | Error reporting and exit helpers |
| `src/codes.h` | Exit and error codes |
| `bats/reverse.bats` | Test suite run by `xmake test` |
