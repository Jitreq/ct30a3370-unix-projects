#ifndef CLI_H
#define CLI_H

typedef struct Options {
    const char *input;  /* NULL means stdin. */
    const char *output; /* NULL means stdout. */
} Options;

/* Parse <input> <output>, reporting usage errors via fatal_usage. */
Options parse_cli(int argc, char *argv[], const char *program);

#endif // CLI_H
