#ifndef CLI_H
#define CLI_H

#include <stdbool.h>
#include <stddef.h>

enum { OUTPUT_MODE = 0666 };

typedef struct Options {
    char **paths;
    size_t count;
    const char *output;
} Options;

/* Parse -o/-- options and compact paths into argv. */
Options parse_cli(int argc, char *argv[], const char *program);
/* NULL or "-" means stdout. */
bool output_is_stdout(const char *path);

#endif // CLI_H
