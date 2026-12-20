# P2-Shell

`wish` is a small shell. With no arguments it reads commands interactively from stdin and prints a `wish>` prompt. With one argument it reads commands from that batch file without a prompt.

```sh
wish [batch-file]
```

## How it works

Each input line is parsed in place into a list of commands separated by `&`. A command is a sequence of whitespace-separated words with an optional `> file` redirect at the end. Limits are 64 commands per line, 64 arguments per command, and one redirect per command. There is no support for quotes, escapes, pipes, variables, globbing or comments. Operators do not need surrounding spaces, so `cmd>out` works. If a line has a syntax error, an error is printed and nothing on that line runs.

The built-ins `exit`, `cd` and `path` run inside the shell process:

- `exit` takes no arguments.
- `cd` takes one directory argument.
- `path [dir...]` replaces the command search path. It starts as `/bin`. Up to 32 directories are allowed, each up to 1024 characters. Invalid input leaves the old path unchanged.

Other commands are resolved against that search path (not the `PATH` environment variable), unless the name contains a `/`. Each external command gets a `fork()`. In the child, an optional redirect opens the target with `O_TRUNC`, points both stdout and stderr at it with `dup2()`, and then runs the program with `execv()`. The parent forks all commands from the line first and only then waits for them all, so `a & b` runs both at the same time. Exit statuses of children are collected but not reported or turned into the shell's exit code.

## Files

| File | Purpose |
| --- | --- |
| `src/bin/wish/main.c` | Main loop, prompt handling, reads lines with `getline()` |
| `src/cli.c`, `src/cli.h` | Parses the optional batch file argument |
| `src/parser.c`, `src/parser.h` | Turns a line into `CommandList`, handles `&` and `>` |
| `src/executor.c`, `src/executor.h` | Runs built-ins, forks externals, redirects, waits for children |
| `src/path.c`, `src/path.h` | Stores, validates and resolves the command search path |
| `src/error.c`, `src/error.h` | Error messages and reporting |
| `src/codes.h` | Exit and error codes |
| `bats/wish.bats` | Test suite run by `xmake test` |
