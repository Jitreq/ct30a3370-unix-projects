#ifndef CLI_H
#define CLI_H

typedef struct Options {
    const char *batch; /* NULL means interactive mode. */
} Options;

/* Parse the optional batch file argument, exiting on usage errors. */
Options parse_cli(int argc, char *argv[]);

#endif // CLI_H
